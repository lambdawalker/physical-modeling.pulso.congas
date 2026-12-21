// SPDX-License-Identifier: MIT
#pragma once
#include "vendor/pulso/common/include/pm/dsp/recording.hpp"
#include "vendor/pulso/common/include/pm/dsp/modelling.hpp"

namespace cuero::microphones {
// Conga Art uses diameter/12 and height/6, so every visual unit is 15.24 cm.
// The pickup proxy is body-centred; Art subtracts half the height because its
// head is at y=0. Keep this projection identical to the audio Capsule path.
constexpr double centimetres=15.24;
constexpr float defaultElevation=65;
// Initial values only: host recall and recording-preset loads write over these.
inline void defaults(pm::dsp::studio::Recording& recording,int slots){
    for(int i=0;i<slots;++i)recording.slot[i][pm::dsp::studio::elA]=defaultElevation;
}
template<class Instrument>
void place(Instrument& drum,const pm::dsp::studio::Recording& recording,
           const pm::model::Options& options,int slot) {
    namespace fx=pm::dsp::studio;
    const pm::acoustic::Vec half{drum.r*centimetres,drum.h*.5*centimetres,drum.r*centimetres};
    const bool spatial=options.enabled(pm::model::sources);
    for(int j=0;j<2;++j){
        auto p=recording.place(slot,j!=0);auto& proxy=drum.pickup[j];
        // Classic A retains Art's top-mounted rig. B-only does not turn A's
        // classic audio path into a spatial capsule. Modal sources do.
        proxy.active=p.type()!=0||(!j&&spatial);
        proxy.pattern=proxy.active?std::max(1,p.type()):0;
        if(!proxy.active)continue;
        const auto& s=recording.slot[slot];
        pm::acoustic::Capsule capsule(p,j?s[fx::angleB]:drum.axis);
        const double distance=j?s[fx::cmB]:drum.dist;
        auto convert=[](pm::acoustic::Vec v){return decltype(proxy.axis){float(v.x),float(v.y),float(v.z)};};
        proxy.position=convert(capsule.radial*((capsule.surface(half)+distance)/centimetres));
        proxy.axis=convert(capsule.back);proxy.across=convert(capsule.across);
        proxy.model=j?int(s[fx::modelB]):drum.mic;
    }
}
} // namespace cuero::microphones
