// SPDX-License-Identifier: MIT
#include "Engine.hpp"
#include "vendor/pulso/common/include/pm/midi/order.hpp"
#include <cassert>
#include <chrono>
#include <memory>
#include <numeric>

struct Event {unsigned frame; unsigned char data[3]; unsigned size=3;};
using Sequence=std::vector<Event>;
using Samples=std::vector<float>;
static Samples render(Engine& e,Sequence events,int frames=20000,int block=256,double rate=48000,
                      double tempo=0,bool playing=true){
    Samples out(frames*2);
    unsigned k=0;
    for(int f=0;f<frames;f+=block){
        unsigned next=k,n=std::min(block,frames-f);
        while(next<events.size()&&events[next].frame<f+n)events[next++].frame-=f;
        float* stereo[]={out.data()+f,out.data()+frames+f};
        e.run(nullptr,stereo,n,next==k?nullptr:&events[k],next-k,rate,tempo,f*tempo/(60*rate),playing);
        k=next;
    }
    for(float x:out)assert(std::isfinite(x)&&std::abs(x)<=1);
    return out;
}
static double power(const Samples& s){
    return std::inner_product(s.begin(),s.end(),s.begin(),0.);
}
static void timing(){
    auto e=std::make_unique<Engine>();
    e->setParameterValue(Humanize,12);e->setParameterValue(Swing,36);
    e->setParameterValue(ClockMode,1);
    for(int pattern=0;pattern<6;pattern++){
        e->setParameterValue(Preset,pattern);
        e->activate();auto a=render(*e,{},256000,113);
        e->activate();auto b=render(*e,{},256000,512);
        assert(a==b&&power(a)>0);
    }
    e->setParameterValue(ClockMode,2);e->activate();
    assert(power(render(*e,{},44100,96,44100,120,false))==0);
    assert(power(render(*e,{},44100,96,44100,120,true))>0);
    e->setParameterValue(ClockMode,0);
    e->setParameterValue(slotsId,7);
    Sequence hits;
    for(int j=0;j<7;j++){
        int b=baseFor(j);
        e->setParameterValue(b+Wood,5);
        for(int i:{Tune,Rigidity,Decay,Volume})e->setParameterValue(b+i,spec(i).high);
        for(int i:{Diameter,Mass})e->setParameterValue(b+i,spec(i).low);
    }
    for(int j=0;j<450;j++)hits.push_back({unsigned(j*90),{144,(unsigned char)(48+j%6),127}});
    for(int rate:{22050,44100,48000,96000,192000})render(*e,hits,48000,127,rate);
}
static void endpoints(){
 for(int id:std::initializer_list<int>{Tune,Decay,Diameter,Height,Belly,Wood,Head,Mass,Rigidity,Port,Split,Mic,Distance,Axis,Pan,Volume,Master,Room,Width}){
  auto lo=std::make_unique<Engine>(),hi=std::make_unique<Engine>();auto spec=::spec(id);
  if(id==Width){lo->setParameterValue(Pan,40);hi->setParameterValue(Pan,40);}
  lo->setParameterValue(id,spec.low);hi->setParameterValue(id,spec.high);
  auto a=render(*lo,{{0,{144,48,103}},{4000,{144,52,107}}});auto b=render(*hi,{{0,{144,48,103}},{4000,{144,52,107}}});
  if(a==b){std::fprintf(stderr,"Inactive retained control %s\n",spec.name);std::abort();}
 }
 {
  auto e=std::make_unique<Engine>();
  e->setParameterValue(Profile,27);assert(e->getParameterValue(Profile)==0);
  for(unsigned char note:{48,49,50,51,52,53}){e->activate();assert(power(render(*e,{{0,{144,note,105}}},8000))>0);}
  e->activate();auto soft=render(*e,{{0,{144,48,25}}});e->activate();auto loud=render(*e,{{0,{144,48,115}}});assert(power(soft)<power(loud));
 }
}
static void calibratedOpen(){
    auto e=std::make_unique<Engine>();
    assert(e->getParameterValue(Room)==0);
    auto dry=render(*e,{{0,{144,48,127}}},24000);
    assert(std::equal(dry.begin(),dry.begin()+24000,dry.begin()+24000));
    e->activate();
    e->setParameterValue(Room,100);
    auto y=render(*e,{{0,{144,48,127}}},24000);
    auto energy=[&](int first,int end,bool side=false){
        double sum=0;
        for(int i=first;i<end;i++){
            double l=y[i],r=y[24000+i],v=side?(l-r)*.5:(l+r)*.5;
            sum+=v*v;
        }
        return sum/(end-first);
    };
    // A hard open note must have a body and a stereo tail after the impact.
    assert(energy(2880,4800)>energy(0,960)*.18);
    const double width=energy(1920,8640,true)/energy(1920,8640);
    assert(width>.12&&width<2.);
}
static void factoryBalance(){
    // Dry Set 1, mean of three reference takes, first 120 ms at velocity 127.
    struct Target {unsigned char note;double rms;};
    for(auto target:{Target{48,-22.1},Target{60,-25.8},Target{72,-21.2},Target{76,-30.6}}){
        auto e=std::make_unique<Engine>();
        e->studio.options.setup(pm::model::conga,cueroexec::modelStart);
        e->activate();
        auto hit=render(*e,{{0,{144,target.note,127}}},5760);
        assert(std::abs(10*std::log10(power(hit)/hit.size())-target.rms)<1.);
        if(target.note==72){
            double peak=0;
            for(double v:hit)peak=std::max(peak,std::abs(v));
            assert(std::abs(20*std::log10(peak)+12.1)<1.5);
        }
    }
}
static void calibratedSets(){
    auto e=std::make_unique<Engine>();
    e->studio.options.setup(pm::model::conga,cueroexec::modelStart);
    constexpr int id=cueroexec::setId;
    assert(e->getParameterValue(id)==0);
    e->setParameterValue(id,49);assert(e->getParameterValue(id)==2);
    e->setParameterValue(id,NAN);assert(e->getParameterValue(id)==0);
    constexpr double targets[][drumCount]={{220,265,364},{242,315,394},{231,303,365}};
    for(int set=0;set<setCount;++set){
        e->setParameterValue(id,set);
        for(int d=0;d<drumCount;++d)for(int stroke=0;stroke<cueroexec::sourceCount;++stroke){
            auto note=static_cast<unsigned char>(48+12*d+stroke);
            double previous=0,anchor=0;
            // Check every step between layers for cancellation or sudden gain changes.
            const bool head=stroke==0||stroke==4;
            for(int v=1;v<=127;v+=head?1:14){
                const auto velocity=static_cast<unsigned char>(v);
                e->activate();
                auto audio=render(*e,{{0,{144,note,velocity}}},5760);
                assert(std::abs(e->voices[d].f0-targets[set][d])<1);
                const double energy=power(audio);
                if((v-1)%14==0){
                    assert(energy>anchor);
                    anchor=energy;
                }
                // Player gain can clamp consecutive velocities to 127.
                if(head&&previous>0)assert(energy>=previous&&energy<2*previous);
                previous=energy;
            }
        }
    }
    // Automated set changes only retune on the next attack.
    e->activate();render(*e,{{0,{144,48,107}}},256);
    auto ringing=e->voices[0].f0;
    e->setParameterValue(id,1);render(*e,{},256);
    assert(e->voices[0].f0==ringing);
    render(*e,{{0,{144,48,107}}},256);
    assert(std::abs(e->voices[0].f0-242)<1);
}
static void calibratedMutes(){
    // Exercise repeated mutes as well as the first stroke after reset.
    // Freeze gain scatter to isolate pad placement and pressure.
    auto e=std::make_unique<Engine>();
    e->studio.options.setup(pm::model::conga,cueroexec::modelStart);
    for(int set=0;set<setCount;++set){
        e->setParameterValue(cueroexec::setId,set);
        for(int d=0;d<drumCount;++d){
            e->setParameterValue(baseFor(d)+VVolume,0);
            const auto note=static_cast<unsigned char>(52+12*d);
            e->activate();
            double minEnergy=1e10,maxEnergy=0,body=0,tail=0;
            for(int hit=0;hit<6;++hit){
                auto sound=render(*e,{{0,{144,note,85}}},14400);
                auto energy=[&](int from,int to){
                    return std::inner_product(sound.begin()+from*48,sound.begin()+to*48,
                                              sound.begin()+from*48,0.);
                };
                double total=energy(0,150);
                minEnergy=std::min(minEnergy,total);
                maxEnergy=std::max(maxEnergy,total);
                body+=energy(12,60)/total;
                tail+=energy(80,150)/total;
            }
            // Keep the 12–60 ms body without leaving an open ring. Small
            // changes of aim should not cause a level swing of 6 dB or more.
            assert(minEnergy>0&&maxEnergy<4*minEnergy);
            assert(body/6>.075&&tail/6<.12);
        }
    }
}
static void thirdTumbaDecay(){
    // Compare the same head resonance in the first and third 40 ms windows.
    // At velocity 85 the reference loses about 6 dB open and 34 dB muted.
    auto e=std::make_unique<Engine>();
    e->studio.options.setup(pm::model::conga,cueroexec::modelStart);
    e->setParameterValue(cueroexec::setId,2);
    for(int rate:{44100,48000,96000}){
        const int window=rate/25;
        for(unsigned char note:{48,52}){
            e->activate();
            auto hit=render(*e,{{0,{144,note,85}}},3*window,256,rate);
            auto band=[&](int start){
                double x=0,y=0;
                for(int i=0;i<window;i++){
                    const double phase=2*sound::pi*230*i/rate;
                    const double v=hit[start+i]*(1-std::cos(2*sound::pi*i/(window-1)));
                    x+=v*std::cos(phase);
                    y+=v*std::sin(phase);
                }
                return x*x+y*y;
            };
            const double loss=10*std::log10(band(0)/band(2*window));
            if(note==48)assert(loss>4&&loss<9);
            else assert(loss>25&&loss<42);
        }
    }
}
static void calibratedSlap(){
    auto e=std::make_unique<Engine>();
    e->studio.options.setup(pm::model::conga,cueroexec::modelStart);
    auto hit=render(*e,{{0,{144,49,127}}});
    auto powerAt=[&](int ms,int length){
        double sum=0;
        for(int i=ms*48;i<(ms+length)*48;++i)sum+=hit[i]*hit[i];
        return sum/length;
    };
    double decay=10*std::log10(powerAt(80,20)/powerAt(0,20));
    assert(decay>-14&&decay<-5);
    // A pitched head tail must retain some of the slap's high frequencies.
    double high=0;
    for(int i=720;i<4080;i++){
        double delta=hit[i]-2*hit[i-1]+hit[i-2];
        high+=delta*delta;
    }
    assert(high>powerAt(15,70)*70*.001);
}
static void sourceStrokes(){
    auto e=std::make_unique<Engine>();
    e->setParameterValue(slotsId,maxSlots);
    constexpr int contacts[]={cueroexec::OpenContact,cueroexec::BrightContact,cueroexec::LowContact,
                             cueroexec::DryContact,cueroexec::MutedContact,cueroexec::ShortContact};
    std::vector<Samples> takes;
    for(int i=0;i<cueroexec::keyCount;i++){
        const int part=i/cueroexec::sourceCount;
        const int stroke=i%cueroexec::sourceCount;
        auto key=static_cast<unsigned char>(cueroexec::sourceNote(i));
        auto route=e->book().route(key);
        assert(route.part==part&&route.index==cueroexec::sourceProfiles[stroke]);
        e->activate();auto loud=render(*e,{{0,{144,key,127}}},14400);
        assert(e->voices[part].execution.contact==contacts[stroke]);
        assert(cueroexec::feedbackKey(e->voices[part].code)==key);
        e->activate();auto soft=render(*e,{{0,{144,key,43}}},14400);
        assert(power(soft)>0&&power(soft)<power(loud));
        for(auto& other:takes)assert(other!=loud);
        takes.push_back(std::move(loud));
    }
}
static void routing(){
 auto e=std::make_unique<Engine>();e->setParameterValue(slotsId,7);e->setParameterValue(Coupling,0);
 auto b=e->book();
 // A recalled out-of-range binding must remain silent on every channel.
 e->setParameterValue(b.routeId(0,36),pm::play::Route{0,0}.code());
 e->setParameterValue(b.routeId(0,54),pm::play::Route{1,0}.code());
 Sequence outside;
 for(int note=0;note<128;note++)if(!cueroexec::sourceKey(note))
     for(int channel=0;channel<16;channel++)
         outside.push_back({0,{static_cast<unsigned char>(144+channel),static_cast<unsigned char>(note),125}});
 assert(power(render(*e,outside,256))==0);
 for(int d=0;d<7;d++){
     e->setParameterValue(b.routeId(0,48),pm::play::Route{d,0}.code());
     e->activate();render(*e,{{31,{144,48,100}}},128);
     for(int j=0;j<7;j++)assert((e->voices[j].count>0)==(j==d));
     assert(cueroexec::feedbackKey(e->voices[d].code)==48);
 }
 e->setParameterValue(Room,100);
 e->activate();float storage[30][256]{};float* bus[30];for(int j=0;j<30;j++)bus[j]=storage[j];Event ev{71,{144,48,116}};e->run(nullptr,bus,256,&ev,1,48000,0,0,true,true);
 for(int j=0;j<16;j++){for(int t=0;t<71;t++)assert(bus[j][t]==0);assert((power(Samples(bus[j],bus[j]+256))>0)==(j>=12&&j<16));}
 e->setParameterValue(b.routeId(0,48),pm::play::Route{1,0}.code());
 for(int mode=0;mode<3;mode++){
  e->activate();e->setParameterValue(b.base+pm::play::Book::modeId,mode);
  for(int f:{cueroexec::XVar,cueroexec::YVar})e->setParameterValue(cueroexec::id(0,f),1);
  render(*e,{{0,{178,102,76}},{0,{178,112,15}},{1,{146,48,100}}},256);
  assert(e->voices[1].strikePoint.point.face==strikeHand::head&&e->voices[0].count==0);
 }
}
int main(){endpoints();sourceStrokes();calibratedOpen();factoryBalance();calibratedSets();calibratedMutes();thirdTumbaDecay();calibratedSlap();routing();timing();std::puts("Retained controls, drum models, MIDI routing, sample offsets, transport and sample-rate stress passed");}
