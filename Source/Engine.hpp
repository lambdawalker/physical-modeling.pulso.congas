// SPDX-License-Identifier: MIT
#pragma once
#include "vendor/pulso/common/include/pm/dsp/studio.hpp"
#include "vendor/pulso/common/include/pm/dsp/radiation.hpp"
#include <bitset>
#include "Patterns.hpp"
#include "Membrane.hpp"
#include "MicGeometry.hpp"

#include "vendor/pulso/common/include/pm/audio/event_queue.hpp"
struct Engine {
    pm::dsp::studio::Rack<maxSlots> studio{.96,.97,.82};
    pm::audio::EventQueue<strikeHand::Touch,64> auditions;
    strikeHand::Aim aims[16]{};
    // Strike coordinates follow the note channel. A resting hand belongs
    // to a physical drum, like its existing live pressure controller.
    void place(int d,strikeHand::Location p,double rate){
        if(d>=0&&d<slots(a))voices[d].place(p,a+baseFor(d),rate);
    }
    bool spatialCC(int ch,int cc,int v,double rate){
        auto& aim=aims[ch];
        if(cc==121){displacement.receive(book().mode(),ch,cc,v);aim={};place(ch,{},rate);return true;}
        displacement.receive(book().mode(),ch,cc,v);
        if(!a[FactoryCC])return false;
        if(cc==20){aim.point={};if(ch<maxSlots){a[aimId(ch,2)]=0;changes.set(aimId(ch,2));}return false;}
        if(cc>=102&&cc<=104){aim.position(cc-102,v);return true;}
        if(cc==108){aim.turn=v;return true;}
        if(cc==109){aim.spread=v;return true;}
        if((cc==106||cc==107)&&ch<slots(a)){
            auto point=voices[ch].damper;
            point.face=strikeHand::head;
            if(cc==106)point.x=v;else point.y=v;
            place(ch,point,rate);return true;
        }
        return false;
    }
    pm::play::Controls displacement;
    float executionData[cueroexec::size]{};
    cueroexec::Book book()const{return cueroexec::book(a,executionData,slots(a));}
    pm::audio::EventQueue<cueroexec::Audition,16> drafts;
    float a[total]{};
    pm::dsp::Performance human[maxSlots];
    std::bitset<total> changes;
    sound::Voice voices[maxSlots];
    double phase=0,groove=0;
    bool hostPhrase=false;
    int previousClock=0;
    float phraseVelocity=1;
    double lastRate=0;
    struct Channel {double l,r,gain;};
    Channel mix[maxSlots]{};
    double master=0;
    int nextStep[maxSlots]{};
    double due[maxSlots]{};
    Step next[maxSlots]{};
    Engine(){
        for(int i=0;i<total;i++)a[i]=spec(i).start;
        studio.options.instrumentOwned=true;
        cuero::microphones::defaults(studio,maxSlots);
        activate();
    }
    void stopPhrase(){a[phraseMeter]=0;hostPhrase=false;groove=0;a[stepMeter]=0;}
    void resetVoice(int b){
        human[b].seed(unsigned(a[Seed]),b);
        studio.reset(b);
        voices[b]=sound::Voice{};voices[b].seed(unsigned(a[Seed]),b);
    }
    void activate(){
        studio.clear();
        displacement.reset();
        std::fill(std::begin(aims),std::end(aims),strikeHand::Aim{});
        for(int b=0;b<maxSlots;b++)resetVoice(b);
        phase=0;lastRate=0;previousClock=0;
        stopPhrase();a[Peak]=a[ccMeter]=0;
    }
    float getParameterValue(int i)const{
        if(i<0)return 0;
        if(i>=cueroexec::first&&i<cueroexec::end)return executionData[i-cueroexec::first];
        if(i<slotsId&&i%stride==Hit)return float(voices[slotOf(i)].code);
        if(i<slotsId&&i%stride==Energy)return float(std::min(1.,voices[slotOf(i)].motion));
        if(i>=total)return 0;
        if(i>=gestureStart)return a[i];
        if(i>=handMeter){
            auto& hit=voices[i-handMeter].strikePoint;
            return float(hit.turn+128*hit.spread);
        }
        if(i>=restMeter)return float(voices[i-restMeter].damper.pack());
        if(i>=pointMeter)return float(voices[i-pointMeter].strikePoint.point.pack());
        return a[i];
    }
    void setParameterValue(int i,float value){
        if(i>=cueroexec::first&&i<cueroexec::end){executionData[i-cueroexec::first]=cueroexec::clean(i,value);return;}
        if(i<0||i>=total||meter(i))return;
        float v=clean(i,value);
        if(v==a[i])return;
        if(i==slotsId)for(int b=int(v);b<slots(a);b++)resetVoice(b);
        // Retired pressure is recalled for migration only; live CC takeover is handled in run().
        if(i==FactoryCC&&!v){
            std::fill(std::begin(aims),std::end(aims),strikeHand::Aim{});
            for(int b=0;b<maxSlots;b++)place(b,{},lastRate?lastRate:48000.);
        }
        if(i==Seed)for(int b=0;b<maxSlots;b++)voices[b].seed(unsigned(v),b);
        a[i]=v;
    }
    void route(double rate){
        studio.begin(rate);
        master=sound::gain(a[Master])*.39;
        bool solo=false;
        for(int d=0;d<slots(a);d++)solo|=bool(a[baseFor(d)+Solo]);
        for(int d=0;d<slots(a);d++){
            auto p=a+baseFor(d);
            auto& q=mix[d];
            double pan=std::clamp(p[Pan]*a[Width]*.0001,-1.,1.);
            q.l=std::sqrt(.5-.5*pan);q.r=std::sqrt(.5+.5*pan);
            double axis=std::cos(p[Axis]*sound::pi/180);
            double distance=p[Distance];
            q.gain=(p[Muted]||(solo&&!p[Solo]))?0:sound::gain(p[Volume])*(studio.physical(d)?1:(.68+.32*axis)*41/(distance+20));
            voices[d].responseModel.update(studio.options,d,rate);
            studio.prepare(d,int(p[Mic])+1,distance,p[Axis]);
            if(!studio.field.input[d].scene.half.x)radiate(d,p,{});
        }
    }
    void radiate(int b,const float* p,strikeHand::Aim aim){
        auto q=aim.point;
        double x=q.face?q.x/127.:.5,y=q.face?q.y/127.:.5-.5*p[Position]*.01;
        studio.emit(b,pm::acoustic::drum(diameter(p)*1.27,height(p)*2.54,q.face,x,y));
    }
    void hit(int b,int art,int velocity,double rate,strikeHand::Aim aim={},const pm::play::Profile* execution=nullptr){
        if(b<0||b>=slots(a)||!velocity)return;
        if(art>=strokes&&(!Gestures::drum(b)||!Gestures::direct(art)))return;
        auto q=cueroexec::preset(art);
        if(execution){q.set(cueroexec::X,(*execution)[pm::play::X]);q.set(cueroexec::Y,(*execution)[pm::play::Y]);q.set(cueroexec::Grip,(*execution)[pm::play::Pressure]);q.set(cueroexec::ReleaseTime,(*execution)[pm::play::Release]);}
        if(aim.point.face){q.set(cueroexec::Face,aim.point.face-1);q.set(cueroexec::X,aim.point.x);q.set(cueroexec::Y,aim.point.y);}
        execute(b,q,velocity,rate);
    }
    void execute(int b,cueroexec::Recipe q,int velocity,double rate,int ch=-1){
        using namespace cueroexec;
        if(b<0||b>=slots(a))return;
        auto& rng=human[b];
        if(q[Fixed])velocity=int(q[cueroexec::Velocity]);
        velocity=rng.midi(velocity,q[VelocityVar],1);
        if(ch>=0){displacement.select(book().mode());q.set(X,q[X]+displacement.delta(ch,0));q.set(Y,q[Y]+displacement.delta(ch,1));}
        q.samplePosition(rng);
        q.set(Grip,rng.apply(q[Grip],0,100,q[GripVar]));
        auto& voice=voices[b];
        if(!q[Action]){
            auto player=studio.perform(b,true);voice.responseModel=studio.emitters[b].response;
            velocity=player.velocity(velocity);q.set(X,q[X]+player.dx);q.set(Y,q[Y]+player.dy);q.set(Firmness,q[Firmness]-30*player.soft);
        }
        if(!q[Face]){pm::play::Profile position{};position.v[pm::play::X]=int(q[X]);position.v[pm::play::Y]=int(q[Y]);position.project(pm::play::Cuero);q.set(X,position[pm::play::X]);q.set(Y,position[pm::play::Y]);}
        float patch[stride];std::copy_n(a+baseFor(b),stride,patch);
        for(int f:{Tune,Decay}){int depth=variationId(b,f);if(depth>=0)patch[f]=rng.apply(patch[f],fields[f].low,fields[f].high,a[depth]);}
        if(!q[Action]){
            if(voice.responseModel.restart)for(auto& mode:voice.m)mode.x=mode.y=0;
            voice.outputGain=sound::gain(rng.apply(patch[Volume],fields[Volume].low,fields[Volume].high,a[baseFor(b)+VVolume])-patch[Volume]);
        }
        voice.strikeResolved(patch,a,q,velocity,rate);
        if(!q[Action])radiate(b,patch,voice.strikePoint);
        if(!q[Action]&&studio.options.linked()&&a[Coupling]>0)for(int d=0;d<slots(a);d++)if(d!=b)
            voices[d].couple(.00115*a[Coupling]*velocity/127./(1+std::abs(d-b)),a+baseFor(d),a,rate);
    }
    void schedule(int d,double time,int preset,double bpm){
        int s=std::max(0,int(time)-1);
        for(;s<32;s++){
            auto h=score(a,preset,d,s);
            if(!h.velocity)continue;
            double t=stepTime(a,h,d,s,bpm);
            if(t<time-1.e-8)continue;
            due[d]=t;next[d]=h;nextStep[d]=s;
            return;
        }
        due[d]=33;
    }
    void scheduleAll(double time,int preset,double bpm){
        for(int d=0;d<slots(a);d++)schedule(d,time,preset,bpm);
    }
    static float protect(double x){return float(x/std::sqrt(1.+x*x));}
    template<class Event>void run(const float**,float** out,unsigned frames,const Event* ev,unsigned count,
            double rate=48000,double hostBpm=0,double beat=0,bool playing=true,bool multi=false){
        changes.reset();
        if(lastRate&&lastRate!=rate)activate();
        lastRate=rate;
        if(multi)for(int i=0;i<16;i++)std::fill_n(out[i],frames,0.f);
        if(hostPhrase&&!playing)stopPhrase();
        double bpm=0,inc=0;
        bool running=false;
        auto update=[&](int frame){
            studio.bpm=hostBpm>0?hostBpm:a[Bpm];route(rate);
            bool sync=a[ClockMode]==2&&hostBpm>0;
            running=a[ClockMode]==1||(sync&&playing);
            bpm=(sync||(a[phraseMeter]&&hostBpm>0&&a[ClockMode]!=1))?std::clamp(hostBpm,20.,400.):a[Bpm];
            inc=bpm/(rate*15.);
            if(sync&&playing){
                double t=4*beat+frame*inc;
                t-=32*std::floor(t/32);
                if(previousClock!=2||std::abs(t-phase)>.015)phase=t;
            }else if(!running)phase=0;
            previousClock=running?int(a[ClockMode]):0;
            if(!running&&!a[phraseMeter])a[stepMeter]=0;
            if(a[phraseMeter]||running)scheduleAll(a[phraseMeter]?groove:phase,int(a[phraseMeter])-1,bpm);
        };
        update(0);
        if(frames)auditions.drain([&](const strikeHand::Touch& t){
            if(t.velocity)hit(t.part,t.art,t.velocity,rate,t.aim);
            else place(t.part,t.aim.point,rate);
        });
        if(frames)drafts.drain([&](const cueroexec::Audition& d){execute(d.part,d.recipe,d.velocity,rate);});
        double peak=0;
        unsigned e=0;
        for(unsigned t=0;t<frames;t++){
            while(e<count&&ev[e].frame<=t){
                const auto& msg=ev[e++];auto bytes=msg.data;
                if(msg.size<2)continue;
                int s=bytes[0]&240,ch=bytes[0]&15,k=bytes[1]&127,v=msg.size>=3?bytes[2]&127:0;
                if(s==176&&msg.size>=3){
                    if(k==123||k==120){
                        stopPhrase();
                        for(int d=0;d<slots(a);d++)if(voices[d].alive)hit(d,Choke,100,rate);
                        if(k==120){for(int d=0;d<maxSlots;d++)resetVoice(d);studio.clear();route(rate);}
                        update(t);continue;
                    }
                    if(k==121){spatialCC(ch,k,v,rate);continue;}
                    if(k>=120)continue;
                    a[ccMeter]=float(((int(a[ccMeter])/16384+1)%1024)*16384+k*128+v);
                    int id=mapped(a,ch,k);
                    if((id<0||(k==20&&id==baseFor(ch)+Position))&&spatialCC(ch,k,v,rate))continue;
                    if(id>=0){
                        float value=ccValue(id,v);
                        if(id<slotsId&&id%stride==Pressure)voices[slotOf(id)].takeover(value);
                        // An explicit legacy selection wins even if CC26 repeats its value.
                        if(id<slotsId&&id%stride==Art&&Gestures::drum(slotOf(id))){
                            int g=Gestures::id(slotOf(id));
                            setParameterValue(g,0);changes.set(g);
                        }
                        setParameterValue(id,value);changes.set(id);
                        update(t);
                    }else if(k==64&&ch<maxSlots)voices[ch].aftertouch=v/127.;
                }else if(s==208&&ch<maxSlots)voices[ch].aftertouch=k/127.;
                else if(s==160){
                    auto r=book().route(k);
                    if(r.assigned())voices[r.part].aftertouch=v/127.;
                    else if(!r.silent()&&k>=firstNote&&k<firstNote+phraseBase)voices[(k-firstNote)/12].aftertouch=v/127.;
                }
                else if(s==144&&v){
                    auto r=book().route(k);
                    if(r.silent())continue;
                    if(r.assigned()){
                        execute(r.part,book().recipe(r.index,r.part),v,rate,ch);
                        continue;
                    }
                    if(k>=phraseNote&&k<firstNote){
                        a[phraseMeter]=k-phraseNote+1;groove=0;phraseVelocity=v/110.f;
                        hostPhrase=playing&&hostBpm>0&&a[ClockMode]!=1;
                        update(t);
                    }else if(k>=firstNote&&k<firstNote+phraseBase){
                        int d=(k-firstNote)/12,art=(k-firstNote)%12;
                        hit(d,art?art:selectedAction(a,d),v,rate,aims[ch]);
                    }else if(Gestures::drum(ch)&&Gestures::direct(k)){
                        hit(ch,k,v,rate,aims[ch]);
                    }else if(k>=24&&k<=27&&ch<maxSlots)hit(ch,k==27?Open:MutedSlap+k-24,v,rate,aims[ch]);
                }
            }
            if(running||a[phraseMeter]){
                bool one=a[phraseMeter]>0;
                double now=one?groove:phase;
                int preset=int(a[phraseMeter])-1;
                a[stepMeter]=1+int(now);
                for(int d=0;d<slots(a);d++)if(now+1.e-8>=due[d]){
                    Step h=next[d];
                    hit(d,h.art,std::clamp(int(h.velocity*(one?phraseVelocity:1)+.5),1,127),rate);
                    schedule(d,due[d]+.00001,preset,bpm);
                }
                if(running){phase+=inc;if(phase>=32){phase-=32;if(!one)scheduleAll(0,-1,bpm);}}
                if(one&&(groove+=inc)>=32){
                    stopPhrase();update(t+1);
                }
            }
            double dry[maxSlots]{},l=0,r=0;
            int n=slots(a);
            for(int d=0;d<n;d++){
                auto& q=mix[d];auto& voice=voices[d];
                // Let the mic and compressor settle silently after a choke.
                if(!voice.alive&&!studio.physical(d)){studio.process(d,0);continue;}
                double value=voice.alive?voice.tick(a+baseFor(d),rate):0;
                dry[d]=q.gain*studio.process(d,value,voice.alive?voice.radiation:pm::model::Emission{});
            }
            for(int d=0;d<n;d++){
                auto& q=mix[d];
                if(!q.gain)continue;
                double x=master*dry[d];
                if(multi&&studio.options.split()){
                    auto write=[&](int lane,double sample){
                        double u=master*q.gain*sample*q.l,v=master*q.gain*sample*q.r;
                        studio.limit(u,v,lane);out[2*lane][t]=protect(u);out[2*lane+1][t]=protect(v);
                    };
                    write(d,studio.capsuleA[d]);write(maxSlots+1+d,studio.capsuleB[d]);
                }else if(multi){double u=x*q.l,v=x*q.r;studio.limit(u,v,d);out[2*d][t]=protect(u);out[2*d+1][t]=protect(v);}
                l+=x*q.l;r+=x*q.r;
            }
            double wl=0,wr=0;
            studio.returns(.5*(l+r),wl,wr);
            studio.monitor(.5*(l+r+wl+wr));
            if(multi)studio.limit(wl,wr);
            else {l+=wl;r+=wr;studio.limit(l,r);wl=wr=0;}
            if(multi){out[14][t]=protect(wl);out[15][t]=protect(wr);}
            else {out[0][t]=protect(l+wl);out[1][t]=protect(r+wr);}
            peak=std::max({peak,std::abs(l+wl),std::abs(r+wr)});
        }
        a[Peak]=protect(peak);
    }
};
