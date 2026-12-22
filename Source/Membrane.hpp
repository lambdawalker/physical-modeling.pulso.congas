// SPDX-License-Identifier: MIT
#pragma once
#include "vendor/pulso/common/include/pm/dsp/modelling.hpp"
#include "vendor/pulso/common/include/pm/dsp/resonators.hpp"
#include "vendor/pulso/common/include/pm/dsp/radial_modes.hpp"
#include "Execution.hpp"
#include "vendor/pulso/common/include/pm/engines/strike/hand.hpp"
#include "vendor/pulso/common/include/pm/engines/strike/excitation.hpp"
namespace strikeHand = pm::engines::strike::hand;
#include "vendor/pulso/common/include/pm/dsp/variation.hpp"

namespace sound {
using pm::dsp::modes;
constexpr double pi=3.141592653589793;
inline double limit(double v){return std::clamp(v,0.,1.);}
inline double gain(double db){return std::exp(db*.11512925464970229);}
inline double shape(int j,double r){
    double x=std::clamp(r*64.,0.,63.999999);
    auto a=modes[j].shape;int k=int(x);
    return a[k]+(a[k+1]-a[k])*(x-k);
}
// Damped quadrature rotations. Changing pitch or loss preserves modal energy.
using Mode = pm::dsp::MembraneMode;
// Measured head modes. Frequencies are scaled by tension and size.
// T60 values are nominal decay times after the initial loss has settled.
struct HeadMode {double hz,weight,t60,initialLoss;};
constexpr HeadMode principal[]={
    {118, .21,.41,.54}, // air-loaded head mode
    {220, 1.0,.58,.04},
    {220, .55,.56,.06}, // orthogonal component, split by the lugs
    {367, .30,.62,.10},
    {305, .16,.36,.35},
    {556, .22,.47,.27},
    {185, .11,.38,.40},
    {735, .10,.30,.40},
};
constexpr double referencePitch=220;
constexpr double handLossScale=.79;
constexpr double headWeightUpper=.28;

// Each calibrated hand contact couples differently to the same membrane.
struct ContactCoupling {
    double head[std::size(principal)],upper,body,texture,level=1;
};
constexpr ContactCoupling coupling[]={
    {{1,1,1,1,1,1,1,1},1,1,1},                // General
    {{.049, 1.564, .622, .996, .997, .822, .423, 2.348}, .972, .442, 1.72}, // C / open
    {{.06, .6, .08, 2.9, 3.2, 2.9, .28, 12}, 1.088, .15, .16, 3.7}, // C sharp / bright
    {{.611, .081, .26, 2.054, 1.561, 1.375, 1.309, .999}, 1.566, 1.959, 2.35, 2.2}, // D / low
    {{.817, .035, 1.266, .862, 7, 4.101, .314, .913}, 4.768, .54, .85, .9}, // D sharp / dry
    {{.214, .035, 1.23, .221, 4.193, 1.263, 1.142, 4.099}, .786, 3.264, .417, 2.7}, // E / muted
    {{.057, .039, .035, .123, 7, 1.254, 3.213, 4.953}, .754, .992, .296, 2.8}, // F / short bright
};
static_assert(std::size(coupling)==cueroexec::contactKinds);

// Per-stroke transfer relative to the Tumba. Each row scales the eight
// principal head modes, upper modes, shell, contact noise and slap cavity.
struct Transfer {
    double head[8],upper,body,noise,cavity;
};
constexpr Transfer neutral{{1,1,1,1,1,1,1,1},1,1,1,1};
constexpr Transfer transfer[]={
    {{0.744, 0.297, 0.477, 1.254, 5.277, 1.001, 1.291, 0.763}, 2.042, 0.539, 1.325, 1.0}, // MIDI 60
    {{0.94, 0.121, 0.864, 0.264, 2.16, 1.567, 3.003, 2.992}, 0.953, 1.455, 1.002, 0.91}, // MIDI 61
    {{0.231, 0.198, 0.575, 1.503, 2.728, 0.944, 1.08, 0.949}, 4.47, 1.049, 2.038, 1.0}, // MIDI 62
    {{0.071, 0.754, 0.202, 3.786, 0.45, 1.349, 1.071, 16.445}, 0.936, 0.624, 0.559, 1.0}, // MIDI 63
    {{0.219, 0.507, 0.327, 2.777, 1.534, 0.807, 1.179, 2.02}, 4.996, 0.287, 2.346, 1.0}, // MIDI 64
    {{0.553, 0.258, 1.199, 1.28, 8.703, 2.598, 0.08, 2.456}, 2.925, 0.271, 1.291, 1.0}, // MIDI 65
    {{0.89, 1.36, 1.233, 0.775, 2.123, 0.594, 1.769, 0.601}, 1.036, 0.694, 0.896, 1.0}, // MIDI 72
    {{1.045, 0.22, 0.96, 0.632, 0.72, 0.358, 13.416, 0.466}, 5.17, 3.36, 0.656, 0.39}, // MIDI 73
    {{0.381, 0.8, 0.79, 0.913, 0.61, 3.533, 1.232, 1.002}, 1.843, 0.573, 1.634, 1.0}, // MIDI 74
    {{0.34, 0.247, 1.103, 2.316, 0.787, 0.464, 7.767, 0.978}, 0.518, 1.368, 2.364, 1.0}, // MIDI 75
    {{1.287, 0.196, 0.642, 2.549, 3.194, 0.246, 5.415, 0.681}, 1.13, 0.547, 1.353, 1.0}, // MIDI 76
    {{2.347, 0.366, 0.791, 8.167, 0.31, 0.671, 0.19, 1.252}, 2.216, 0.91, 1.806, 1.0}, // MIDI 77
};
static_assert(std::size(transfer)==(drumCount-1)*cueroexec::sourceCount);

// Relative impulse levels fitted to dry Set 1 hits, in dB at MIDI
// velocities 1, 15, ... 127. Interpolation keeps the full dynamic range.
inline double impulseLevel(int drum,cueroexec::ContactKind contact,int velocity){
    constexpr double levels[][10]={
        // Tumba in C through F order
        {-31, -23, -19, -14, -11, -9, -7, -5, -2.6, -0.6},
        {-15, -14, -11, -7.5, -7.2, -6.8, -6.2, -5, -2, -1},
        {-21, -20, -18, -17, -14, -12, -7, -6, -2, -1},
        {-20, -19, -16, -15, -13, -12, -9, -8, -4, -3.5},
        {-26, -19, -16, -14, -8, -7, -4.5, -2.5, -2, -0.6},
        {-23, -21, -15, -14, -13, -10, -8, -7, -2, -1},
        // Conga in C through F order
        {-25, -17, -13.5, -9.5, -7, -5, -3, -0.2, 3.9, 6.4},
        {-29, -27, -21, -13.5, -11.2, -6.8, -1.4, 0, 2.7, 4},
        {-31, -29, -27, -25, -19, -17, -12, -11, -6, -5},
        {-26, -24, -20, -18, -12, -10, -7, -6, 0, 1},
        {-34, -29, -26, -23, -16, -14, -9.5, -7.5, -7, -5.6},
        {-27, -26, -19, -14, -12, -5, -2, -1, 3, 4},
        // Quinto in C through F order
        {-38, -30, -25, -20, -16, -14, -12, -9, -5.6, -0.8},
        {-17, -15, -10, -4.5, -3.2, -0.8, 1.8, 1, 3, 4},
        {-24, -23, -21, -21, -20, -19, -16, -16, -14, -14},
        {-28, -26, -23, -22, -19, -18, -15, -14, -8, -7.5},
        {-29, -23.5, -20.5, -18.5, -12.5, -10.5, -7, -3.5, -3.5, -1.6},
        {-30, -28, -21, -18, -17, -14, -12, -12, -8, -7},
    };
    static_assert(std::size(levels)==drumCount*cueroexec::sourceCount);
    if(contact==cueroexec::GeneralContact)return 1;
    const auto& curve=levels[drum*cueroexec::sourceCount+int(contact)-1];
    double index=(std::clamp(velocity,1,127)-1)/14.;
    int lower=std::min(8,int(index));
    return gain(std::lerp(curve[lower],curve[lower+1],index-lower));
}

// The band between these two one-pole filters carries the short texture
// from the fingers loading the skin. It is driven by fresh noise on each
// strike, and its energy follows contact force and subsequent loss.
struct ContactTexture {
    double energy=0,slow=0,fast=0,shade=0,damping=0,gripLoss=0,lo=0,hi=0,kShade=0,edge=0,edgeLoss=0,impactGain=0,amount=1;
    void tune(double rate){
        damping=std::exp(-1/(.067*rate));
        gripLoss=130/rate;
        lo=-std::expm1(-2*pi*1550/rate);
        hi=-std::expm1(-2*pi*8200/rate);
        kShade=-std::expm1(-2*pi*2200/rate);
        edgeLoss=std::exp(-1/(.0045*rate));
    }
    void begin(double firmness,double spread,double gain){
        amount=gain;
        // Firm contacts with a small pad load the high-frequency band quickly.
        const double hard=std::clamp((firmness-.40)/.60,0.,1.);
        impactGain=.00035+.018*hard*hard*hard*(1.-.55*spread);
    }
    void hit(double force,double rise,double hardness){
        energy=std::max(energy,amount*force*(.000035+.00011*hardness));
        edge+=std::clamp(rise,0.,300.)*impactGain*amount;
    }
    double tick(double noise,double grip){
        energy*=damping*std::max(0.,1-gripLoss*grip);
        slow+=lo*(noise-slow);
        fast+=hi*(noise-fast);
        shade+=kShade*(fast-slow-shade);
        edge*=edgeLoss*std::max(0.,1-gripLoss*grip);
        return shade*energy+(fast-slow)*edge;
    }
};
// A cupped slap compresses the air under the palm. The rapid load
// change also excites upper head modes that a broad palm would average out.
struct SlapResponse {
    struct Partial { double hz, t60, drive; };
    static constexpr Partial partials[]={
        {155,.060,.007}, {280,.27,.0028}, {510,.11,.009}, {734,.22,.0028}, {950,.26,.0013},
        {1297,.14,.0015}, {1487,.14,.0014}, {1810,.12,.0013}
    };
    Mode modes[std::size(partials)]{};
    double strength=0, low=0, cutoff=0, gain=1;
    double sealTime=0;
    void reset() noexcept {
        // GCC can ICE when assigning an aggregate temporary containing an
        // array of inherited Mode aggregates. Reset the same state directly.
        for(auto& mode:modes)static_cast<pm::dsp::ModeState&>(mode)=pm::dsp::ModeState{};
        strength=low=cutoff=sealTime=0;
        gain=1;
    }
    double radiationGain(double seconds)const{
        if(seconds>=sealTime)return 1;
        double open=limit((seconds/sealTime-.61)/.39);
        return .10+.90*open*open*(3-2*open);
    }
    void begin(double rate,double pitch,double cup,double firmness,double velocity){
        reset();
        strength=cup*firmness*(.63+.37*velocity);
        if(!strength)return;
        cutoff=-std::expm1(-2*pi*126/rate);
        for(size_t i=0;i<std::size(partials);++i){
            auto& mode=modes[i];
            const auto& p=partials[i];
            double hz=p.hz*(i?pitch/referencePitch:1.);
            if(hz>=.45*rate)continue;
            mode.tune(hz,p.t60,rate);
            mode.sensitivity=75/rate;
        }
    }
    double tick(double rise,double pressure){
        if(!strength)return 0;
        double sum=0;
        for(size_t i=0;i<std::size(partials);++i){
            auto& mode=modes[i];
            if(!mode.hz)continue;
            mode.y-=rise*strength*partials[i].drive;
            sum+=mode.tick(pressure,0);
        }
        return sum;
    }
};
// A broad palm briefly traps air against the skin. The vented pocket
// responds to a change in load, while sustained pressure damps the head.
struct PalmImpact {
    struct Fit {
        double ventHz,head,air,upper;
        double frequency[3],drive[3];
    };
    static constexpr Fit fits[]={
        {160,1.887,1.782,.05,{210,520,1310},{.00168,.00270,-.00139}},
        {160,1.158,2.093,.05,{178,478,1120},{-.00314,.00664,.00255}},
        {240,1.154,1.516,.05,{290,535,1280},{-.00047,-.00247,.00244}}
    };
    const Fit* fit=nullptr;
    Mode pocket[3]{};
    double opening=0,projection=0,vent=0,slow[2]{},seal=0,cosine=1,sine=0;
    void reset() noexcept {
        for(auto& mode:pocket)static_cast<pm::dsp::ModeState&>(mode)=pm::dsp::ModeState{};
        fit=nullptr;
        opening=projection=vent=slow[0]=slow[1]=seal=sine=0;
        cosine=1;
    }
    void begin(int drum,double rate,double pitchRatio,double palm,double cup,double port){
        fit=&fits[drum];
        seal=palm*(.6+cup);
        opening=.0035*palm;
        vent=-std::expm1(-2*pi*fit->ventHz/rate);
        double angle=2*pi*22*seal*port/rate;
        cosine=std::cos(angle);
        sine=std::sin(angle);
        constexpr double decay[]={.052,.041,.029};
        for(int i=0;i<3;i++){
            pocket[i].tune(std::min(.45*rate,fit->frequency[i]*pitchRatio),decay[i],rate);
            pocket[i].sensitivity=160/rate;
        }
    }
    double dynamicForce(int pad,double force){
        slow[pad]+=vent*(force-slow[pad]);
        return force-slow[pad];
    }
    double tick(Mode& head,Mode& cavity,double rise,double loss){
        // Rotate the two velocities to exchange energy without creating it.
        double velocity=head.y;
        head.y=cosine*velocity-sine*cavity.y;
        cavity.y=sine*velocity+cosine*cavity.y;
        double sound=0;
        for(int i=0;i<3;i++){
            pocket[i].y-=rise*seal*fit->drive[i];
            sound+=pocket[i].tick(loss,0);
        }
        return sound;
    }
};
struct Voice {
    PalmImpact impact;
    SlapResponse slap;
    pm::model::Emission radiation;
    pm::model::Response responseModel;
    strikeHand::Aim strikePoint{};
    ContactTexture texture;
    double lossAtOnset[std::size(principal)]{},lossAtRest[std::size(principal)]{};
    strikeHand::Location damper{},pressPoint{};
    void place(strikeHand::Location point,const float* p,double rate){
        damper=point;
        if(!alive)return;
        // Update only the loss weights, including while a previous hit rings.
        for(int j=0;j<16;j++)m[j].sensitivity=handLoss(j,p)/rate;
    }
    double handLoss(int j,const float*)const{
        double r=modes[j].root/3.831706;
        double near=shape(j,contact);
        auto point=damper.face?damper:pressPoint;
        if(point.face){
            double radial=shape(j,strikeHand::Disk(point).radius());
            double loss=strikeHand::damping(point,j,modes[j].m,radial);
            return (28.+120*loss+6*r)*(.42+.011*execution[cueroexec::HandArea])*handLossScale;
        }
        return (28.+120*near*near+6*r)*(.42+.011*execution[cueroexec::HandArea])*handLossScale;
    }
    static constexpr int N=20;
    Mode m[N];
    unsigned rng=1,code=0;
    int age=0,count=0,alive=0;
    double f0=0,tail=0,env=0,air=0;
    double at=0,aftertouch=0;
    double grip=0,contact=0,stretch=0,tight=0;
    double motion=0;
    bool left=false;
    double randSigned(){
        rng^=rng<<13;rng^=rng>>17;rng^=rng<<5;
        return double(rng)/2147483648.-1.;
    }
    void seed(unsigned seed,int d){rng=(seed+7919u*(d+1))*2654435761u|1u;}
    void takeover(float value){
        envelopeStart=grip;at=0;execution.set(cueroexec::Grip,value);execution.set(cueroexec::CloseOn,1);execution.set(cueroexec::CloseDelay,0);execution.set(cueroexec::CloseTime,5);execution.set(cueroexec::ReleaseOn,0);
    }
    void tune(const float* p,const float* a,double rate){
        const auto& d=model(p);
        double port=.01*p[Port],ratio=p[Belly]*.01*d.belly;
        double speed=(331+.6*a[Temperature])/344.2;
        double hollow=wood(p)==Frame?.10:1.;
        // (1,1) sets the open pitch. Air loading lowers (0,1) and the
        // bottom opening contributes a second resonance. The remaining
        // radial roots approach the ideal membrane with bending dispersion.
        double scale=std::sqrt(30./height(p))*speed*1.17/ratio;
        // Dominant head and cavity resonances measured on Set 1.
        static constexpr double frequencies[][8]={
            {118,220,220,367,305,556,185,735},
            {117,265,265,467,311,645,190,693},
            {168,364,364,589,272,872,492,798}
        };
        const auto& hzTable=frequencies[drumIndex(p)];
        double bass=hzTable[0]*f0/d.open*(.47+.068*port+.026*scale)/.552;
        double cavity=120*scale*std::sqrt(.14+.92*port)*std::sqrt(d.diameter/diameter(p));
        double imbalance=.00075*p[Split];
        for(int j=0;j<16;j++){
            auto& v=m[j];auto& b=modes[j];
            double r=b.root/3.831706;
            double bend=std::sqrt(1.+p[Rigidity]*.00086*(r*r-1));
            double hz=f0*r*bend;
            double decay=tail*.75/std::pow(r,1.16);
            if(j<int(std::size(principal))){
                const auto& mode=principal[j];
                hz=j==0?bass:hzTable[j]*f0/d.open*
                    std::sqrt(1.+(p[Rigidity]-25)*.00086*(r*r-1));
                decay=tail*mode.t60/.59;
                if(drumIndex(p)&&execution.contact!=cueroexec::OpenContact)
                    decay*=1.28;
                if(drumIndex(p)==1&&execution.contact==cueroexec::BrightContact)decay*=1.45;
                if(drumIndex(p)==1&&execution.contact==cueroexec::DryContact)
                    decay*=1.95;
            }
            if(execution.contact==cueroexec::BrightContact&&!execution[cueroexec::Face]&&!drumIndex(p))
                hz*=j==7?.961:.989;
            if(j==2)hz*=1+imbalance;
            if(j>2)hz*=1+imbalance*.18*std::sin(double(j)*2.7);
            if(j==0)decay*=.63+.47*port;
            v.tune(hz,decay,rate);
            if(j<int(std::size(principal))){
                lossAtRest[j]=v.loss;
                double loading=principal[j].initialLoss;
                if(drumIndex(p)&&execution.contact==cueroexec::OpenContact)
                    loading=drumIndex(p)==1?.82:.72;
                lossAtOnset[j]=1-(1-v.loss)*loading;
                v.loss=lossAtOnset[j];
            }
            v.sensitivity=handLoss(j,p)/rate;
        }
        m[16].tune(cavity,tail*(.26+.24*port),rate);
        m[17].tune(cavity*2.0,tail*.29,rate);
        constexpr double materialPitch[]={1,1.12,1.29,.92,1.42};
        double shell=455*materialPitch[wood(p)]*11.75/diameter(p)/ratio;
        m[18].tune(shell,.108+.012*wood(p),rate);
        m[19].tune(shell*2.72,.076,rate);
        m[16].sensitivity=m[17].sensitivity=62/rate;
        m[18].sensitivity=m[19].sensitivity=11/rate;
        air=hollow*(.22+.95*port);
    }
    cueroexec::Recipe execution;
    double impulseGain=1,noiseGain=1,cavityGain=1,openCover=0;
    double initialPressure=1,residualPressure=1,textureDrive=0,fingerLoad=0;
    double envelopeStart=0,contactAge=0,outputGain=1,excitationGain=1;
    struct HandContact {double z=0,velocity=0,mass=.04,stiffness=8000,damping=8,area=.2,load=0;};
    HandContact contacts[2];
    double projection[2][N]{},gradientX[2][N]{},gradientY[2][N]{};
    double chartCm=30;
    bool contacting=false;
    double maximumForce=0,normalImpulse=0;
    void strike(const float* p,const float* a,int art,int velocity,double rate,strikeHand::Aim aim={}){
        auto q=cueroexec::preset(art);
        if(aim.point.face){q.set(cueroexec::Face,aim.point.face-1);q.set(cueroexec::X,aim.point.x);q.set(cueroexec::Y,aim.point.y);}
        strikeResolved(p,a,q,velocity,rate);
    }
    void strikeResolved(const float* p,const float* a,const cueroexec::Recipe& q,int velocity,double rate,int midi=-1){
        using namespace cueroexec;
        execution=q;chartCm=diameter(p)*2.54;envelopeStart=grip;at=0;aftertouch=0;
        pressPoint={strikeHand::head,uint8_t(q[HandX]),uint8_t(q[HandY])};
        contact=strikeHand::Disk(pressPoint).radius();
        for(int j=0;j<16;j++)m[j].sensitivity=handLoss(j,p)/rate;
        int action=sourceKey(midi)?sourceFeedbackStart+midi%12:contactStroke(q.contact);
        auto hitRadius=[midi](double radius){
            int value=int(255*radius);
            return sourceKey(midi)?(value&~7)|((midi-sourceFirst)/12):value;
        };
        if(q[Action]){
            initialPressure=residualPressure=1;
            fingerLoad=0;
            contacting=false;env=0;
            if(sourceKey(midi))code=gestures::feedback(++count,left,hitRadius(contact),action,velocity);
            return;
        }
        strikeHand::Aim aim;aim.point={strikeHand::Area(1+int(q[Face])),uint8_t(q[X]),uint8_t(q[Y])};
        aim.turn=int(q[cueroexec::Angle]*127/75);aim.spread=int(q[Spread]*1.27);strikePoint=aim;
        double velocityRatio=velocity/127.;
        // Quiet taps still reach the skin. Scale the effective impulse
        // separately so low velocities cannot defer contact indefinitely.
        double v=q[Face]||q.contact==GeneralContact?velocityRatio:.25+.75*velocityRatio;
        f0=pitch(p);tail=model(p).decay*p[Decay]*.01;
        tail*=skin(p)==Thick?.87:skin(p)==Fibre?1.09:1.;
        tune(p,a,rate);
        texture.tune(rate);
        age=0;alive=int(rate*std::clamp(1.7*tail+.6,1.,5.));
        contacting=true;contactAge=0;maximumForce=normalImpulse=0;
        stretch=0;tight=std::exp(-1./(.024*rate));env=0;
        double palm=q[Palm]*.01,firm=q[Firmness]*.01,tilt=q[cueroexec::Angle]*pi/180.;
        int drum=drumIndex(p);
        const auto& voicing=sound::coupling[q.contact];
        const auto& response=drum&&!q[Face]&&q.contact!=GeneralContact
            ?transfer[(drum-1)*sourceCount+int(q.contact)-1]:neutral;
        openCover=0;
        noiseGain=response.noise;
        cavityGain=response.cavity;
        impulseGain=q[Face]?1:impulseLevel(drum,q.contact,velocity);
        // On the small head, more of the open stroke is heard after finger lift.
        if(drum==2&&!q[Face]&&q.contact==OpenContact){
            openCover=limit(.38+.45*palm);
            impulseGain*=1.15;
        }
        excitationGain=voicing.level*impulseGain;
        texture.begin(firm,q[Spread]*.01,voicing.texture*excitationGain);
        impact.reset();
        initialPressure=residualPressure=1;
        textureDrive=fingerLoad=0;
        if(!q[Face]){
            // The hand damps early motion most strongly while its contact
            // patch is wide. The smaller resting patch keeps absorbing energy.
            switch(q.contact){
            case OpenContact:
                texture.impactGain*=.32;
                texture.amount*=.75;
                break;
            case LowContact:
                impact.begin(drum,rate,f0/model(p).open,palm,q[cueroexec::Cup]*.01,p[Port]*.01);
                if(drum==1)impact.opening*=limit((1.-velocityRatio)*2.4);
                if(drum==2){
                    impact.opening*=1.7*velocityRatio*velocityRatio;
                    impact.projection=.42*velocityRatio*velocityRatio;
                }
                fingerLoad=.16*palm;
                if(drum==0)noiseGain*=1.57;

                textureDrive=.0008-.00028*velocityRatio;
                initialPressure=.84+.4*velocityRatio;residualPressure=.08+.32*velocityRatio;
                if(drum==0)residualPressure+=.35;
                break;
            case DryContact:
                textureDrive=.00026-.00009*velocityRatio;
                initialPressure=1.16;residualPressure=.10;
                break;
            case MutedContact:
                textureDrive=.00074-.00041*velocityRatio;
                // The striking fingers linger before the other hand closes.
                fingerLoad=(.88+.4*velocityRatio)*(1-std::pow(velocityRatio,6))*q[Grip]*.01;
                initialPressure=2.05;residualPressure=.13;
                break;
            case ShortContact:
                textureDrive=.0011;
                initialPressure=1.42+.27*velocityRatio;residualPressure=.06;
                break;
            default:break;
            }
        }
        if(textureDrive){
            texture.gripLoss=44/rate;
            texture.damping=std::exp(-1/(.082*rate));
        }
        if(q.contact==BrightContact&&!q[Face]){
            slap.begin(rate,f0,q[cueroexec::Cup]*.01,firm,v);
            // The cupped hand briefly covers the radiating patch. Fast
            // accents release it earlier, light touches barely seal it.
            double seal=limit((velocityRatio-.31)/.30);
            slap.sealTime=q[cueroexec::Cup]*.01*seal*(.004+.005*limit((1-velocityRatio)/.24));
            // A softer slap leaves more of the hand resting on the head.
            const double soft=limit((.72-velocityRatio)/.58);
            double loading=(velocityRatio-.64)/.20;
            initialPressure=1.9+6.9*soft*soft+1.65*std::exp(-loading*loading);
            residualPressure=.18;
            excitationGain*=.78+.22*v;
            slap.gain=.58+.13*soft;
            texture.damping=std::exp(-1/(.11*rate));
            texture.gripLoss=(45+170*soft*soft)/rate;
            // Slap snap peaks where the fingers land in quick succession.
            double speedOffset=(velocityRatio-.66)/.18;
            texture.impactGain*=.15+2.02*velocityRatio+2.15*std::exp(-speedOffset*speedOffset);
            texture.edgeLoss=std::exp(-1/(.0026*rate));
        }else slap.reset();
        if(drum&&!q[Face]){
            static constexpr double pressureScale[][contactKinds]={
                {1,1,1,1,1,1,1},
                {1,1,2.45,1.20,1.38,1.14,1.02},
                {1,1,1.95,.95,.98,1.,1.08}
            };
            initialPressure*=pressureScale[drum][q.contact];
            if(q.contact==BrightContact){
                slap.sealTime*=.5;
                // These two heads have less fingertip noise at medium force.
                double hard=limit((velocityRatio-.7)/.3);
                texture.impactGain*=drum==1?.17+1.1*hard:.15+.52*hard;
                texture.gripLoss=64/rate;
                initialPressure+=1.5+hard;
                double light=limit(1-velocityRatio/.79);
                noiseGain*=1-.70*light;
                if(drum==1)initialPressure*=1-.58*light;
                else initialPressure*=1.16-.31*light;
            }
            if(q.contact==OpenContact)texture.damping=std::exp(-1/(.041*rate));
            if(q.contact==ShortContact||q.contact==LowContact||q.contact==DryContact)
                texture.gripLoss=68/rate;
            if(q.contact==DryContact){
                if(drum==1)initialPressure*=.76+.31*velocityRatio;
                else {
                    noiseGain*=2.4-2.08*limit((velocityRatio-.61)/.26);
                    residualPressure=.23;
                }
            }
            if(q.contact==MutedContact){
                fingerLoad=std::max(fingerLoad,.44*q[Grip]*.01);
                texture.gripLoss=79/rate;
                initialPressure*=drum==1?.85:1.04;
            }
            if(q.contact==ShortContact&&drum==1)initialPressure*=.86;
            if(q.contact==ShortContact||q.contact==MutedContact)
                residualPressure*=.35;
        }
        // Head gradients belong to this strike. Rim/shell contacts do not use
        // them, including when the previous strike was on the membrane.
        for(auto& row:gradientX)std::fill(std::begin(row),std::end(row),0.);
        for(auto& row:gradientY)std::fill(std::begin(row),std::end(row),0.);
        double gap=.012*std::sin(tilt)*q[cueroexec::Cup]*.01;
        if(slap.strength){
            double arch=(velocityRatio-.73)/.15;
            gap*=.15+.85*limit((velocityRatio-.34)/.28)+.32*std::exp(-arch*arch);
        }
        for(int k=0;k<2;k++){
            auto& c=contacts[k];double share=k?palm:1-palm;
            c.mass=.008+.09*share;c.area=k?.25+.65*palm:.025+.22*q[Spread]*.01;
            c.stiffness=(2500+18000*firm)*(.3+.7*share);
            // Damping ratio comes from compliance; no forced second impulse.
            c.damping=2*std::sqrt(c.mass*c.stiffness)*(.7-.48*firm);
            c.z=k?-gap:0;
            c.velocity=(.2+3.8*v)*std::cos(tilt);c.load=0;
            auto point=aim.point;
            if(!q[Face])point.y=std::clamp(point.y+(k?int(12*palm):0),0,127);
            strikeHand::Aim local=aim;local.point=point;
            strikeHand::Fingers pads(local,c.area);
            double r=!q[Face]?strikeHand::Disk(point).radius():.9;
            for(int j=0;j<N;j++){
                double w=0;
                if(j<16&&!q[Face]){
                    auto coupling=[&](double pos,double phi){return shape(j,pos)*(j==2?std::sin(phi):std::cos(modes[j].m*phi));};
                    double base=pads.project(coupling),blur=std::exp(-.013*c.area*modes[j].root*modes[j].root);
                    auto shifted=local;shifted.point.x=std::min(127,int(point.x)+1);strikeHand::Fingers px(shifted,c.area);
                    shifted=local;shifted.point.y=std::min(127,int(point.y)+1);strikeHand::Fingers py(shifted,c.area);
                    gradientX[k][j]=share*(px.project(coupling)-base)*blur;
                    gradientY[k][j]=share*(py.project(coupling)-base)*blur;w=base*blur;
                }else if(j==16&&!q[Face])w=air*(1-.8*r)*(.2+.6*q[cueroexec::Cup]*.01);
                else if(j==17&&!q[Face])w=.3*air*(1-.8*r);
                else if(j>=18){double edge=pm::engines::strike::edgeOverlap(1-r,.05+.15*c.area);w=(q[Face]?1:edge*.3)*(j==18?1:.48)*strikeHand::wallMode(point,j-18);}
                double weight=headWeightUpper*voicing.upper;
                if(j<int(std::size(principal))){
                    weight=principal[j].weight*voicing.head[j];
                    // Softer slaps transfer less energy to the 365 Hz partial.
                    if(slap.strength&&j==3)weight*=.39+1.06*v*v;
                    if(slap.strength&&j==5)weight*=1.+.85*limit((1.-v)/.38);
                    if(slap.strength&&j==7)weight*=1.1-.56*v;
                }
                else if(j>=16)weight=(j<18?.085:q[Face]?1.:.16)*voicing.body;
                weight*=j<8?response.head[j]:j<16?response.upper:response.body;
                if(impact.fit){
                    const auto& fit=*impact.fit;
                    weight*=(j==0||j==16)?fit.air:(j<8?fit.head:fit.upper);
                }
                w*=weight;
                gradientX[k][j]*=weight;
                gradientY[k][j]*=weight;
                projection[k][j]=share*w*limit((rate*.485-m[j].hz)/(.10*rate));
            }
        }
        ++count;code=gestures::feedback(count,left,hitRadius(strikeHand::Disk(aim.point).radius()),action,velocity);
    }
    void couple(double impulse,const float* p,const float* a,double rate){
        if(!alive){grip=stretch=0;age=0;f0=pitch(p);tail=model(p).decay*p[Decay]*.01;contact=.5;tune(p,a,rate);alive=int(.6*rate);}
        m[0].y-=impulse;m[1].y-=.52*impulse;
    }
    // Reject quasi-static hand pressure below the slap resonances.
    void removeSlapLoad(double& x){
        slap.low+=slap.cutoff*(x-slap.low);
        x-=slap.low;
        radiation.body-=slap.low;
    }
    double tick(const float*,double rate){
        if(!alive)return 0;
        using namespace cueroexec;
        at+=1./rate;
        grip=execution.pressure(at*1000,envelopeStart);
        double fingers=fingerLoad*limit(1.-at/.066);
        double pressure=limit(grip+aftertouch+fingers),loss=pressure*std::sqrt(pressure);
        double bend=.28*stretch+.015*pressure;
        stretch*=tight;
        double transient=0,palmRise=0;
        if(contacting){
            double load=0;
            double distance=execution[Speed]*contactAge*127/chartCm,angle=execution[Direction]*pi/180;
            double dx=distance*std::cos(angle),dy=distance*std::sin(angle);
            double x=execution[X]+dx,y=execution[Y]+dy;
            if(x<0||x>127||y<0||y>127||(!execution[Face]&&pm::play::Profile::radius(int(x),int(y))>1))contacting=false;
            for(int k=0;k<2;k++){
                auto& c=contacts[k];
                // Unilateral spring contact: the hand can push but cannot pull the membrane.
                double force=contacting&&c.z>=0?std::max(0.,c.stiffness*c.z+c.damping*c.velocity):0;
                force=std::min(force,300.);
                palmRise+=(k==1?1.:.4)*std::max(0.,force-c.load);
                c.load=force;load+=force;
                double acc=execution[Follow]-(contactAge*1000>=execution[WithdrawAfter]?execution[Withdraw]:0);
                c.velocity+=(acc-force/c.mass)/rate;c.z+=c.velocity/rate;
                double drive=impact.fit?impact.dynamicForce(k,force):force;
                for(int j=0;j<N;j++)m[j].y-=std::clamp(projection[k][j]+gradientX[k][j]*dx+gradientY[k][j]*dy,-2.,2.)*drive*(8.*excitationGain/rate);
            }
            maximumForce=std::max(maximumForce,load);normalImpulse+=load/rate;
            double friction=load*execution[Speed]*.00006;
            transient=randSigned()*friction*excitationGain;
            // Contact noise scales continuously with load rate and compliance.
            transient+=randSigned()*std::abs(load-env)*.00045*texture.amount;
            texture.hit(load,load-env,execution[Firmness]*.01);
            if(textureDrive)texture.energy=std::max(texture.energy,load*textureDrive*impulseGain);
            if(slap.strength){
                // The contact patch keeps vibrating after the fingertip snap.
                texture.energy=std::max(texture.energy,load*.0017*impulseGain*slap.strength*slap.strength*slap.strength);
            }
            env=load;stretch=std::max(stretch,std::min(.08,load*.0002));
            contactAge+=1./rate;
            if(contactAge>=.12){contacting=false;env=0;}
        }
        // The two contact masses excite a short, reactive head response.
        // Loss approaches the free-ring rate without introducing energy.
        const double t=age/rate;
        const double u=limit((t-.053)/.085);
        const double settling=u*u*(3-2*u);
        const double release=std::lerp(settling,limit((t-.046)/.042),limit(2*fingerLoad));
        const double patch=std::lerp(initialPressure,residualPressure,release);
        double contactSound=texture.tick(randSigned(),loss);
        if(textureDrive)contactSound*=limit(t/.016);
        transient=(transient+contactSound)*noiseGain;
        double slapTone=slap.tick(palmRise*impulseGain*cavityGain,loss);
        if(impact.fit)transient+=impact.tick(m[0],m[16],palmRise*impulseGain,loss);
        double x=transient+slapTone;
        radiation={transient,0,0,0};
        radiation.body+=slapTone;
        for(int j=0;j<N;j++){
            auto& mode=m[j];
            if(j<int(std::size(principal)))mode.loss=std::lerp(lossAtOnset[j],lossAtRest[j],settling);
            responseModel.rotate(mode.x,mode.y,j,-mode.s);
            double part=mode.tick(j<16?loss*patch:loss,j<16?std::min(.35,bend):0.);
            x+=part;
            if(!j)radiation.port+=part;
            else if(j<16)radiation.body+=part;
            else radiation.shell+=part;
        }
        if(openCover&&t<.010){
            double lift=limit((t-.006)/.004);
            double gain=1-openCover*(1-lift*lift*(3-2*lift));
            x*=gain;
            radiation=radiation.scaled(gain);
        }
        if(impact.fit&&t<.016){
            // Air escapes as the perimeter of the palm lifts.
            double open=t<impact.opening?t/impact.opening:1.;
            double lift=limit((t-.009)/.007);
            double gain=(.28+.72*open*open*(3-2*open))
                       *(1+impact.projection*(1-lift*lift*(3-2*lift)));
            x*=gain;
            radiation=radiation.scaled(gain);
        }
        if(slap.strength){
            removeSlapLoad(x);
        }
        motion=std::max(motion*(1.-32/rate),std::abs(x));
        if(!--alive){for(auto& q:m)q.x=q.y=0;texture={};slap.reset();impact.reset();motion=0;}
        ++age;
        const double gain=outputGain*slap.gain*slap.radiationGain(t);
        radiation=radiation.scaled(gain);
        return x*gain;
    }
};
}
