// SPDX-License-Identifier: MIT
#include "Engine.hpp"
#include "Canonical.hpp"
#include <cassert>
#include <memory>
#include <numeric>
struct Event{unsigned frame;unsigned char data[3];unsigned size=3;};
static std::vector<float> render(Engine& e,int frames=24000,int block=128,bool note=true){
 std::vector<float> out(frames*2);for(int t=0;t<frames;t+=block){unsigned n=std::min(block,frames-t);float* channels[]={out.data()+t,out.data()+frames+t};Event ev{0,{144,48,110}};e.run(nullptr,channels,n,&ev,note&&t==0?1:0,48000);}
 for(float x:out)assert(std::isfinite(x)&&std::abs(x)<=1);return out;
}
static double energy(const std::vector<float>& x){return std::inner_product(x.begin(),x.end(),x.begin(),0.);}
static void recipe(Engine& e,cueroexec::Recipe q,int index=0){for(int f=0;f<cueroexec::Fields;f++)e.setParameterValue(cueroexec::id(index,f),q[f]+1);}
int main(){
 using namespace cueroexec;
 // Reset exactly the default quadrature and contact state without creating
 // a compiler-sensitive temporary array of inherited mode aggregates.
 auto resetMode=[](const sound::Mode& m){
  assert(m.x==0&&m.y==0&&m.hz==0&&m.c==1&&m.s==0&&m.loss==1&&m.rotation==0&&m.sensitivity==0);
 };
 sound::SlapResponse slap;
 slap.begin(48000,220,.7,.8,.9);slap.tick(10,.1);slap.sealTime=.02;slap.low=1;slap.gain=.5;slap.reset();
 assert(slap.strength==0&&slap.low==0&&slap.cutoff==0&&slap.gain==1&&slap.sealTime==0);
 for(const auto& m:slap.modes)resetMode(m);
 sound::PalmImpact impact;
 impact.begin(0,48000,1,.7,.3,1);impact.dynamicForce(0,1);impact.projection=1;impact.reset();
 assert(!impact.fit&&impact.opening==0&&impact.projection==0&&impact.vent==0&&impact.slow[0]==0&&impact.slow[1]==0&&impact.seal==0&&impact.cosine==1&&impact.sine==0);
 for(const auto& m:impact.pocket)resetMode(m);
 auto engine=std::make_unique<Engine>();auto& e=*engine;
 e.setParameterValue(slotsId,3);
 auto q=preset(Open);q.set(XVar,0);q.set(YVar,0);recipe(e,q);
 auto a=render(e);assert(energy(a)>1e-5);e.activate();assert(a==render(e,24000,511));
 // Live takeover during a mute starts at the loaded pad, even when the
 // closing envelope is still waiting. Releasing early removes the pad.
 {
  sound::Voice voice{};
  auto mute=preset(Muffled);
  const auto* drum=e.a+baseFor(0);
  voice.strikeResolved(drum,e.a,mute,85,48000);
  for(int i=0;i<480;i++)voice.tick(drum,48000);
  assert(voice.grip==0&&std::abs(voice.mutedLoad()-.79)<1e-6);
  voice.takeover(0);
  voice.tick(drum,48000);
  assert(voice.mutedLoad()>.78);
  for(int i=0;i<240;i++)voice.tick(drum,48000);
  assert(voice.mutedLoad()==0);
  mute.set(CloseDelay,0);mute.set(CloseTime,2);
  mute.set(ReleaseOn,1);mute.set(ReleaseTime,4);
  voice.strikeResolved(drum,e.a,mute,85,48000);
  for(int i=0;i<480;i++)voice.tick(drum,48000);
  assert(voice.mutedLoad()==0);
 }
 // A moving shell/rim hit must not inherit membrane gradients from an earlier head contact.
 for(int technique:{ShellTap,Rim}){
  sound::Voice fresh{},prior{};auto head=preset(Open);prior.strikeResolved(e.a+baseFor(0),e.a,head,110,48000);
  auto hit=preset(technique);hit.set(Speed,35);fresh.strikeResolved(e.a+baseFor(0),e.a,hit,110,48000);prior.strikeResolved(e.a+baseFor(0),e.a,hit,110,48000);
  for(int k=0;k<2;k++)for(int j=0;j<16;j++)assert(prior.gradientX[k][j]==0&&prior.gradientY[k][j]==0);
  for(int j=0;j<128;j++)assert(fresh.tick(e.a+baseFor(0),48000)==prior.tick(e.a+baseFor(0),48000));
 }
 // Drum assignment preserves an unsaved recipe; all point-edit paths project immediately.
 Draft edit;edit.load(e.book(),48,0);edit.edit(Palm,83);edit.assign(e.book(),1,edit.profile);assert(edit.part==1&&edit.recipe[Palm]==83);
 edit.place(0,0);assert(pm::play::Profile::radius(int(edit.recipe[X]),int(edit.recipe[Y]))<=1);
 edit.edit(X,127);assert(pm::play::Profile::radius(int(edit.recipe[X]),int(edit.recipe[Y]))<=1);
 edit.edit(Face,2);edit.place(0,0);assert(edit.recipe[X]==0&&edit.recipe[Y]==0);edit.edit(Face,0);assert(pm::play::Profile::radius(int(edit.recipe[X]),int(edit.recipe[Y]))<=1);
 assert(!edit.recipe.enabled(Velocity)&&edit.recipe.enabled(VelocityVar));edit.edit(Fixed,1);assert(edit.recipe.enabled(Velocity));
 edit.edit(CloseOn,0);assert(!edit.recipe.enabled(CloseTime));edit.edit(ReleaseOn,0);assert(!edit.recipe.enabled(ReleaseTime));
 // Only physical input changes audio; retired technique controls cannot resurrect old synthesis.
 e.activate();e.setParameterValue(::Snap,100);e.setParameterValue(::SlapDelay,8);e.setParameterValue(::Art,Slap);assert(a==render(e));
 for(int f:{Palm,Firmness,cueroexec::Angle,Spread,cueroexec::Cup,Follow,Withdraw,Grip,HandX,HandArea,Speed,Direction}){
  auto lo=q,hi=q;lo.set(Grip,35);hi.set(Grip,35);lo.set(ReleaseOn,0);hi.set(ReleaseOn,0);
  if(f==Direction){lo.set(Speed,30);hi.set(Speed,30);}lo.set(f,specs[f].lo);hi.set(f,f==HandX?80:specs[f].hi);
  e.activate();recipe(e,lo);auto x=render(e);e.activate();recipe(e,hi);auto y=render(e);
  if(x==y){std::fprintf(stderr,"Inactive profile field: %s\n",specs[f].name);std::abort();}
 }
 // Close, hold and release use one equation, including zero-duration boundaries.
 q.set(Grip,80);q.set(CloseOn,1);q.set(CloseTime,100);q.set(CloseDelay,20);q.set(ReleaseDelay,30);q.set(ReleaseTime,100);q.set(Remaining,25);
 assert(q.pressure(0)==0&&q.pressure(120)==.8&&q.pressure(150)==.8&&std::abs(q.pressure(250)-.2)<1e-12);
 q.set(ReleaseOn,0);assert(q.pressure(1000)==.8);
 // Closing a hand on an already-muted head starts with the loaded
 // finger pad and never opens an intervening gap in pressure.
 for(int drum=0;drum<3;++drum){
  auto subject=std::make_unique<Engine>();
  const auto* patch=subject->a+baseFor(drum);
  sound::Voice held{};
  held.strikeResolved(patch,subject->a,preset(Muffled),85,48000);
  for(int i=0;i<576;++i)held.tick(patch,48000);
  const double loaded=held.mutedLoad();
  assert(loaded>.7);
  auto pressed=held;
  pressed.strikeResolved(patch,subject->a,preset(Choke),100,48000);
  assert(pressed.envelopeStart>=loaded);
  double dry=0,stop=0;
  for(int i=0;i<9600;++i){
   const double a=held.tick(patch,48000),b=pressed.tick(patch,48000);
   if(i>=720){dry+=a*a;stop+=b*b;}
  }
  assert(dry>0&&stop<.8*dry);
 }
 // Choke adds no impact and preserves modal/source state at the event boundary.
 e.activate();q=preset(Open);recipe(e,q);render(e,2000);auto& v=e.voices[0];double before=v.m[1].y;auto point=v.strikePoint.point.pack();
 e.execute(0,preset(Choke),110,48000);assert(v.m[1].y==before&&v.strikePoint.point.pack()==point&&!v.contacting);
 auto choked=render(e,24000,128,false);e.activate();q=preset(Open);recipe(e,q);render(e,2000);auto ringing=render(e,24000,128,false);assert(energy(choked)<energy(ringing));
 // Draft audition is transient and cannot write the saved recipe or binding.
 e.activate();auto saved=std::vector<float>(e.executionData,e.executionData+size);auto legacy=std::vector<float>(e.a,e.a+total);
 e.drafts.push({0,112,preset(Bass)});assert(energy(render(e,2000,128,false))>0);assert(std::equal(saved.begin(),saved.end(),e.executionData)&&std::equal(legacy.begin()+Executions::first,legacy.end(),e.a+Executions::first));
 // Shared edit affects bindings across layouts. Copy changes only this key.
 auto b=e.book();e.setParameterValue(b.routeId(1,48),pm::play::Route{1,0}.code());Draft d;d.load(b,48,0);int affected=0;d.affected(b,[&](int,int,int){affected++;});assert(affected>1);
 d.recipe.set(Firmness,77);assert(d.save(b,[&](int i,float x){e.setParameterValue(i,x);}));assert(e.book().recipe(0)[Firmness]==77);
 d.load(e.book(),48,0);d.copy=true;d.name="My contact";d.recipe.set(Firmness,21);assert(d.save(e.book(),[&](int i,float x){e.setParameterValue(i,x);}));auto r=e.book().route(48);assert(r.index>=12&&e.book().recipe(0)[Firmness]==77&&e.book().recipe(r.index)[Firmness]==21);
 d.load(e.book(),48,0);d.copy=true;d.name="My contact";auto original=std::vector<float>(e.executionData,e.executionData+size);assert(!d.save(e.book(),[&](int i,float x){e.setParameterValue(i,x);}));assert(std::equal(original.begin(),original.end(),e.executionData));
 // Recall does not depend on write order.
 auto restored=std::make_unique<Engine>();for(int i=size-1;i>=0;i--)restored->setParameterValue(first+i,e.executionData[i]);for(int i=total-1;i>=0;i--)if(!meter(i))restored->setParameterValue(i,e.a[i]);e.activate();assert(render(e)==render(*restored));
 // Silent assignments and bad indices are safe.
 restored->activate();restored->setParameterValue(restored->book().routeId(0,48),1);assert(energy(render(*restored))==0);
 // Rotated scatter stays inside its requested area and playable head.
 pm::dsp::Performance rng;auto area=preset(Open);area.set(X,20);area.set(Y,30);area.set(XVar,60);area.set(YVar,4);area.set(Rotation,35);area.project();
 for(int j=0;j<1000;j++){auto point=area;point.samplePosition(rng);double a=area[Rotation]*.017453292519943295,dx=point[X]-area[X],dy=point[Y]-area[Y],u=std::cos(a)*dx+std::sin(a)*dy,v=std::cos(a)*dy-std::sin(a)*dx;assert(pm::play::Profile::radius(int(point[X]),int(point[Y]))<=1);assert(u*u/std::pow(1.27*area[XVar],2)+v*v/std::pow(1.27*area[YVar],2)<=1.00000001);}
 // Old user names and authored fields reserve their slots and are translated.
 auto migrated=std::make_unique<Engine>();auto old=migrated->book();int offset=old.base+old.start({0,12});
 migrated->setParameterValue(offset+pm::play::Gesture,2);migrated->setParameterValue(offset+pm::play::X,45);migrated->setParameterValue(offset+pm::play::Fields,'O'+('l'<<8)+('d'<<16));
 char name[25];migrated->book().name({0,12},name);assert(std::string(name)=="Old"&&migrated->book().used(12)&&migrated->book().recipe(12)[X]==44);
 // Production Common integration excludes its duplicate material/contact response.
 auto production=std::make_unique<Engine>();production->studio.options.setup(pm::model::conga,modelStart);recipe(*production,preset(Open));production->activate();auto reference=render(*production);
 production->studio.options.set(pm::model::mass,120);production->studio.options.set(pm::model::angle,65);production->studio.options.set(pm::model::wear,100);production->activate();assert(reference==render(*production));
 // All-sound-off also cancels contact and the existing resonator state.
 Event panic{0,{176,120,0}};float l[128]{},rbuf[128]{};float* channels[]={l,rbuf};production->run(nullptr,channels,128,&panic,1,48000);for(float value:l)assert(value==0);for(auto& voice:production->voices)assert(!voice.alive&&!voice.contacting);
 std::puts("Canonical contact, pressure, retained-control audibility, draft isolation, copies and recall passed");
}
