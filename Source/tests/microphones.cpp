// SPDX-License-Identifier: MIT
#include <random>
#include "Engine.hpp"
#include "Art.hpp"
#include "vendor/pulso/common/include/pm/ui/storage.hpp"
struct MidiDrag{void start(const char*){}};
#include "Panel.hpp"
#include "vendor/pulso/common/include/pm/dsp/radiation.hpp"
#include "vendor/pulso/common/include/pm/dsp/studio.hpp"
#include <cassert>
#include <cstdio>
#include <memory>
struct Rig {
    struct Vec{float x=0,y=0,z=0;};
    struct Pickup{Vec position,axis,across;int pattern=0,model=0;bool active=false;} pickup[2];
    float r=11.75f/12,h=30.f/6,axis=20,dist=24;
    int mic=0;
};
int main(){
    namespace fx=pm::dsp::studio;namespace a=pm::acoustic;
    assert(fx::Recording{}.slot[0][fx::elA]==0); // Other products keep Common defaults.
    auto rack=std::make_unique<fx::Rack<1>>();rack->options.setup(pm::model::conga,0);rack->options.instrumentOwned=true;
    auto engine=std::make_unique<Engine>();auto workshop=std::make_unique<Workshop>();
    for(int d=0;d<maxSlots;++d){
        assert(engine->studio.slot[d][fx::elA]==cuero::microphones::defaultElevation);
        assert(workshop->studioPanel.values.slot[d][fx::elA]==cuero::microphones::defaultElevation);
        engine->studio.write(int(fx::globalCount)+d*fx::localCount+fx::elA,0);
        workshop->studioPanel.values.write(int(fx::globalCount)+d*fx::localCount+fx::elA,0);
    }
    engine->activate(); // Re-activation must retain serialized side coordinates.
    for(int d=0;d<maxSlots;++d)assert(engine->studio.slot[d][fx::elA]==0&&workshop->studioPanel.values.slot[d][fx::elA]==0);
    Rig rig;
    cuero::microphones::defaults(*rack,1);
    assert(rack->slot[0][fx::elA]==cuero::microphones::defaultElevation);
    cuero::microphones::place(rig,*rack,rack->options,0);
    assert(rig.pickup[0].active&&rig.pickup[0].position.y>rig.h*.5);
    const auto scene=a::drum(rig.r*cuero::microphones::centimetres,rig.h*cuero::microphones::centimetres,1,.5,.5);
    auto incidence=[&]{auto p=rack->place(0,false);a::Capsule c(p,rig.axis);return a::Ray::trace(scene.contact,c.radial*(c.surface(scene.half)+rig.dist),c.back,p.type(),48000);};
    const auto above=incidence();
    // A serialized zero remains an intentional side placement after recall.
    rack->write(int(fx::globalCount)+int(fx::elA),0);assert(rack->slot[0][fx::elA]==0);
    const auto side=incidence();assert(above.treble>side.treble&&above.delay<side.delay);
    cuero::microphones::place(rig,*rack,rack->options,0);assert(std::abs(rig.pickup[0].position.y)<1e-6);
    auto place=[&]{cuero::microphones::place(rig,*rack,rack->options,0);};
    rack->options.set(pm::model::sources,0);place();
    assert(!rack->physical(0)&&!rig.pickup[0].active&&!rig.pickup[1].active);
    rack->slot[0][fx::polarB]=a::cardioid;place();
    rack->begin(48000);rack->prepare(0,1,rig.dist,rig.axis);
    assert(rack->physical(0)&&!rack->field.input[0].goal&&rack->other.input[0].goal);
    assert(!rig.pickup[0].active&&rig.pickup[1].active);
    rack->options.set(pm::model::sources,1);place();assert(rig.pickup[0].active&&rig.pickup[0].pattern==a::omni);
    rack->options.set(pm::model::sources,0);
    for(float radius:{.65f,1.f,1.2f})for(float height:{.5f,2.67f,5.f})
    for(float az:{-160.f,0.f,70.f})for(float el:{-90.f,0.f,35.f,90.f})for(float distance:{4.f,24.f,100.f}){
        rig.r=radius;rig.h=height;rig.dist=distance;
        for(int j=0;j<2;++j){auto& s=rack->slot[0];s[j?fx::polarB:fx::polarA]=a::cardioid;s[j?fx::azB:fx::azA]=az;s[j?fx::elB:fx::elA]=el;s[j?fx::backB:fx::backA]=j;s[fx::cmB]=distance;s[fx::angleB]=rig.axis;}
        auto before=static_cast<const fx::Recording&>(*rack);place();
        assert(std::equal(&before.slot[0][0],&before.slot[0][0]+fx::localCount,&rack->slot[0][0]));
        const auto scene=a::drum(radius*cuero::microphones::centimetres,height*cuero::microphones::centimetres,1,.5,.5);
        for(int j=0;j<2;++j){
            auto p=rack->place(0,j);a::Capsule capsule(p,rig.axis);
            auto expected=capsule.radial*(capsule.surface(scene.half)+distance);
            auto visual=rig.pickup[j].position;
            const double scale=cuero::microphones::centimetres;
            assert(std::abs(visual.x*scale-expected.x)<2e-5&&std::abs(visual.y*scale-expected.y)<2e-5&&std::abs(visual.z*scale-expected.z)<2e-5);
            assert(std::abs(rig.pickup[j].axis.x-capsule.back.x)<1e-6&&std::abs(rig.pickup[j].axis.y-capsule.back.y)<1e-6&&std::abs(rig.pickup[j].axis.z-capsule.back.z)<1e-6);
            if(el==90)assert(std::abs((visual.y-rig.h*.5)*scale-distance)<2e-5); // Art head-relative offset.
        }
    }
    std::puts("Cuero microphone: classic rig, B-only/physical capability, exact audio/visual cm and head origin passed");
}
