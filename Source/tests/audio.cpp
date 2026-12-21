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
    for(unsigned char p=30;p<=35;p++){
        Sequence hits={{51,{144,p,102}}};
        e->activate();auto a=render(*e,hits,256000,113);
        e->activate();auto b=render(*e,hits,256000,512);
        assert(a==b&&power(a)>0&&e->a[phraseMeter]==0);
    }
    e->setParameterValue(ClockMode,2);e->activate();
    assert(power(render(*e,{},44100,96,44100,120,false))==0);
    assert(power(render(*e,{},44100,96,44100,120,true))>0);
    e->setParameterValue(slotsId,7);
    Sequence hits;
    for(int j=0;j<7;j++){
        int b=baseFor(j);
        e->setParameterValue(b+Profile,17);
        for(int i:{Tune,Rigidity,Decay,Volume})e->setParameterValue(b+i,spec(i).high);
        for(int i:{Diameter,Mass})e->setParameterValue(b+i,spec(i).low);
    }
    for(int j=0;j<450;j++)hits.push_back({unsigned(j*90),{144,(unsigned char)(36+j%84),127}});
    for(int rate:{22050,44100,48000,96000,192000})render(*e,hits,48000,127,rate);
}
static void endpoints(){
 for(int id:std::initializer_list<int>{Tune,Decay,Diameter,Height,Belly,Wood,Head,Mass,Rigidity,Port,Split,Mic,Distance,Axis,Pan,Volume,Master,Width}){
  auto lo=std::make_unique<Engine>(),hi=std::make_unique<Engine>();auto spec=::spec(id);
  lo->setParameterValue(id,spec.low);hi->setParameterValue(id,spec.high);
  auto a=render(*lo,{{0,{144,36,103}},{4000,{144,40,107}}});auto b=render(*hi,{{0,{144,36,103}},{4000,{144,40,107}}});
  if(a==b){std::fprintf(stderr,"Inactive retained control %s\n",spec.name);std::abort();}
 }
 for(int d=0;d<drumCount;d++){
  auto e=std::make_unique<Engine>();e->setParameterValue(Profile,d);
  for(unsigned char note:{36,37,38,39,40,41,42,43,44}){e->activate();assert(power(render(*e,{{0,{144,note,105}}},8000))>0);}
  e->activate();auto soft=render(*e,{{0,{144,36,25}}});e->activate();auto loud=render(*e,{{0,{144,36,115}}});assert(power(soft)<power(loud));
 }
}
static void routing(){
 auto e=std::make_unique<Engine>();e->setParameterValue(slotsId,7);e->setParameterValue(Coupling,0);
 for(int d=0;d<7;d++){e->activate();render(*e,{{31,{144,(unsigned char)(36+d*12),100}}},128);for(int j=0;j<7;j++)assert((e->voices[j].count>0)==(j==d));}
 e->activate();float storage[16][256]{};float* bus[16];for(int j=0;j<16;j++)bus[j]=storage[j];Event ev{71,{144,108,116}};e->run(nullptr,bus,256,&ev,1,48000,0,0,true,true);
 for(int j=0;j<16;j++){for(int t=0;t<71;t++)assert(bus[j][t]==0);assert((power(Samples(bus[j],bus[j]+256))>0)==(j==12||j==13));}
 e->activate();auto b=e->book();e->setParameterValue(b.routeId(0,126),pm::play::Route{1,0}.code());
 for(int mode=0;mode<3;mode++){
  e->activate();e->setParameterValue(b.base+pm::play::Book::modeId,mode);
  for(int f:{cueroexec::XVar,cueroexec::YVar})e->setParameterValue(cueroexec::id(0,f),1);
  render(*e,{{0,{178,102,76}},{0,{178,112,15}},{1,{146,126,100}}},256);
  assert(e->voices[1].strikePoint.point.face==strikeHand::head&&e->voices[0].count==0);
 }
}
int main(){endpoints();routing();timing();std::puts("Retained controls, drum models, MIDI routing, sample offsets, transport and sample-rate stress passed");}
