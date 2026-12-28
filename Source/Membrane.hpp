// SPDX-License-Identifier: MIT
#pragma once
#include "vendor/pulso/common/include/pm/dsp/modelling.hpp"
#include "vendor/pulso/common/include/pm/dsp/resonators.hpp"
#include "vendor/pulso/common/include/pm/dsp/radial_modes.hpp"
#include "Execution.hpp"
#include "Calibration.hpp"
#include "HeadResponse.hpp"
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
struct HeadMode {double weight,t60,initialLoss;};
constexpr HeadMode principal[]={
    {.21,.41,.54}, // air-loaded head mode
    {1.0,.58,.04},
    {.55,.56,.06}, // orthogonal component, split by the lugs
    {.30,.62,.10},
    {.16,.36,.35},
    {.22,.47,.27},
    {.11,.38,.40},
    {.10,.30,.40},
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

// Interpolate measured impulse levels in dB at velocities 1, 15, ... 127.
inline double impulseLevel(const Transfer& response,int velocity){
    const auto& curve=response.level;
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
    bool fitted=false;
    HeadStrike headStrike{};
    PalmImpact impact;
    SlapResponse slap;
    pm::model::Emission radiation;
    pm::model::Response responseModel;
    strikeHand::Aim strikePoint{};
    ContactTexture texture;
    double uncoverStart=.002,uncoverTime=.005;
    double fundamentalLoad=1,partialLoad=1;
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
            const double patch=(j==1||j==2)?fundamentalLoad:(j==4?partialLoad:1.);
            return (28.+120*loss+6*r)*(.42+.011*execution[cueroexec::HandArea])*handLossScale*patch;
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
    bool mutedHeadContact() const{
        using namespace cueroexec;
        return execution.contact==MutedContact&&!execution[Face]&&!execution[Action];
    }
    double mutedLoad() const{
        // A held grip already covers the striking pad. Transfer the load to
        // the closing hand, then let the grip envelope handle early lifts.
        using namespace cueroexec;
        if(!execution[CloseOn]||at*1000>=execution[CloseDelay]+execution[CloseTime])return grip;
        return std::max(grip,fingerLoad*limit((.052-at)/.020));
    }
    void takeover(float value){
        if(mutedHeadContact()){
            grip=mutedLoad();
            fingerLoad=0;
        }
        envelopeStart=grip;at=0;execution.set(cueroexec::Grip,value);execution.set(cueroexec::CloseOn,1);execution.set(cueroexec::CloseDelay,0);execution.set(cueroexec::CloseTime,5);execution.set(cueroexec::ReleaseOn,0);
    }
    void tune(const float* p,const float* a,double rate,int set){
        const auto& d=model(p);
        const auto& head=tuning(p,set);
        f0=pitch(p,set);
        tail=head.decay*p[Decay]*.01;
        tail*=skin(p)==Thick?.87:skin(p)==Fibre?1.09:1.;
        double port=.01*p[Port],ratio=p[Belly]*.01*d.belly;
        double speed=(331+.6*a[Temperature])/344.2;
        double hollow=wood(p)==Frame?.10:1.;
        // (1,1) sets the open pitch. Air loading lowers (0,1) and the
        // bottom opening contributes a second resonance. The remaining
        // radial roots approach the ideal membrane with bending dispersion.
        double scale=std::sqrt(30./height(p))*speed*1.17/ratio;
        const auto& hzTable=head.hz;
        double bass=hzTable[0]*f0/hzTable[1]*(.47+.068*port+.026*scale)/.552;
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
                hz=j==0?bass:hzTable[j]*f0/hzTable[1]*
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
            if(fitted&&j>=8){
                // Short resonances of the hand-loaded patch. Follow the
                // drum's pitch and decay controls while the palm is on it.
                constexpr double partials[]={169,219,348,433,507,607};
                constexpr double times[]={.105,.12,.084,.062,.095,.083,.076,.05};
                const auto& fit=headFits[set][drumIndex(p)][execution.contact==cueroexec::MutedContact];
                hz=(j<14?partials[j-8]:fit.upperHz[j-14])*f0/hzTable[1];
                decay=times[j-8]*tail/head.decay;
            }
            if(j==2)hz*=1+imbalance;
            if(j>2)hz*=1+imbalance*.18*std::sin(double(j)*2.7);
            if(j==0)decay*=.63+.47*port;
            v.tune(hz,decay,rate);
            if(j<int(std::size(principal))){
                lossAtRest[j]=v.loss;
                double loading=principal[j].initialLoss;
                if(execution.contact==cueroexec::OpenContact)loading=head.loading;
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
    double impulseGain=1,noiseGain=1,cavityGain=1,handCover=0;
    double initialPressure=1,residualPressure=1,textureDrive=0,fingerLoad=0;
    double envelopeStart=0,contactAge=0,outputGain=1,excitationGain=1;
    struct HandContact {double z=0,velocity=0,mass=.04,stiffness=8000,damping=8,area=.2,load=0;};
    HandContact contacts[2];
    double projection[2][N]{},gradientX[2][N]{},gradientY[2][N]{};
    double chartCm=30;
    bool contacting=false;
    double maximumForce=0,normalImpulse=0;
    // Set 3 Tumba. The broad pad loads the two polarizations together.
    // Moving inward also changes the phase of the trapped air relative
    // to the skin. Rotate only the new impulse, preserving ringing modes.
    void tumbaContact(bool muted,double lateral,double inward,double rate){
        uncoverStart=muted?.0026:.0005;
        uncoverTime=muted?.00349:.00452;
        texture.damping=std::exp(-1/(rate*(muted?.04146:.03283)));
        texture.kShade=-std::expm1(-2*pi*(muted?542.:1490.)/rate);
        texture.impactGain*=muted?1.462:1.786;
        for(int j:{3,4}){
            const double scale=1+(muted?.26:.16)*inward;
            headStrike.drive[j].velocity*=scale;
            headStrike.drive[j].displacement*=scale;
        }
        if(!muted){
            for(int j=8;j<16;j++){
                headStrike.drive[j].velocity*=1+.33*lateral;
                headStrike.drive[j].displacement*=1+.33*lateral;
            }
            return;
        }
        const double phase=.22*inward+.13*lateral;
        const double c=std::cos(phase),s=std::sin(phase);
        const double load=.2934*std::exp(.42*inward+.16*lateral);
        for(int j:{16,17}){
            auto& drive=headStrike.drive[j];
            drive={c*drive.velocity-s*drive.displacement,s*drive.velocity+c*drive.displacement};
            m[j].sensitivity*=load;
        }
    }
    void strike(const float* p,const float* a,int art,int velocity,double rate,strikeHand::Aim aim={}){
        auto q=cueroexec::preset(art);
        if(aim.point.face){q.set(cueroexec::Face,aim.point.face-1);q.set(cueroexec::X,aim.point.x);q.set(cueroexec::Y,aim.point.y);}
        strikeResolved(p,a,q,velocity,rate);
    }
    void strikeResolved(const float* p,const float* a,const cueroexec::Recipe& q,int velocity,double rate,int midi=-1,int set=0){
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
        const int drum=drumIndex(p);
        const auto& fit=headFits[set][drum][q.contact==MutedContact];
        fitted=!q[Face]&&(q.contact==MutedContact||q.contact==OpenContact)&&fit.active();
        if(fitted)headStrike=fit.interpolate(velocity);
        const bool thirdTumba=fitted&&set==2&&drum==0;
        const bool mute=q.contact==MutedContact;
        // Offset from each stroke's nominal contact, in five-unit steps.
        const double inward=thirdTumba?std::clamp((q[Y]-(mute?34.:16.))/5.,-1.,1.):0.;
        fundamentalLoad=thirdTumba&&mute?2.348*std::exp(.2*inward):1.;
        partialLoad=thirdTumba&&mute?.708:1.;
        uncoverStart=.002;uncoverTime=.005;
        tune(p,a,rate,set);
        texture.tune(rate);
        age=0;alive=int(rate*std::clamp(1.7*tail+.6,1.,5.));
        contacting=true;contactAge=0;maximumForce=normalImpulse=0;
        stretch=0;tight=std::exp(-1./(.024*rate));env=0;
        double palm=q[Palm]*.01,firm=q[Firmness]*.01,tilt=q[cueroexec::Angle]*pi/180.;
        // A moved recipe on the shell or hoop keeps its original wall response.
        static constexpr ContactCoupling mutedHead{{1,.25,.18,.8,1,1,1.6,1.5},.6,1,.5};
        const auto& voicing=!q[Face]&&q.contact==MutedContact?mutedHead:sound::coupling[q.contact];
        const auto& response=!q[Face]&&q.contact!=GeneralContact
            ?transfer[set][drum][int(q.contact)-1]:neutral;
        handCover=0;
        noiseGain=std::lerp(response.noise[0],response.noise[1],velocityRatio);
        cavityGain=response.palmResponse;
        impulseGain=fitted?gain(fit.levelDb(velocity)):impulseLevel(response,velocity);
        if(fitted)noiseGain=headStrike.noise;
        // The hand screens the first few milliseconds of the radiating skin.
        if(!fitted&&!q[Face]&&q.contact==OpenContact)
            handCover=limit(tuning(p,set).cover+.45*(palm-.2));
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
                impact.begin(drum,rate,f0/tuning(p,set).hz[1],palm,q[cueroexec::Cup]*.01,p[Port]*.01);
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
                // The loaded head radiates a lower band of contact noise.
                texture.lo=-std::expm1(-2*pi*160/rate);
                texture.hi=-std::expm1(-2*pi*1660/rate);
                texture.impactGain*=4.;
                textureDrive=.0016+.0008*velocityRatio;
                // A vented contact transmits changes in load. The palm screens
                // the first oscillation until the fingers spread.
                impact.vent=-std::expm1(-2*pi*220/rate);
                fingerLoad=q[Grip]*.01;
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
                {1,1,2.45,1.20,1.38,1.,1.02},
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
            if(q.contact==ShortContact&&drum==1)initialPressure*=.86;
            if(q.contact==ShortContact)
                residualPressure*=.35;
        }
        if(fitted){
            initialPressure=headStrike.pressure;
            residualPressure=headStrike.restingLoss;
            handCover=limit(headStrike.cover+.5*(palm-(q.contact==MutedContact?.46:.2)));
        }else initialPressure*=std::lerp(response.pressure[0],response.pressure[1],velocityRatio);
        if(!q[Face]&&q.contact==MutedContact){
            // Surface friction persists under a resting hand. Its loss is
            // distinct from the loss of coherent head motion under that pad.
            struct Mute { double shadeHz, gripLoss, resting, texture; };
            static constexpr Mute pads[setCount][drumCount]={
                {{650,61.5,1.,1.},{650,61.5,.8,.85},{528,61.5,1.,.85}},
                {{650,61.5,.8,.85},{528,61.5,1.2,1.},{792,82,1.2,1.}},
                {{418,25,1.,1.2},{528,61.5,1.,1.},{792,82,1.,1.}}
            };
            const auto& pad=pads[set][drum];
            texture.kShade=-std::expm1(-2*pi*pad.shadeHz/rate);
            texture.gripLoss=pad.gripLoss/rate;
            noiseGain*=pad.texture;
            residualPressure*=pad.resting;
        }
        if(!q[Face]&&q.contact==OpenContact){
            // The smaller drums screen the onset longer while the fingers lift.
            if(drum==2&&set!=1)handCover=limit(handCover+.16);
            if(drum==1)noiseGain*=.65;
            else if(drum==2)texture.damping=std::exp(-1/(.0293*rate));
            else if(set!=1)texture.damping=std::exp(-1/(.048*rate));
        }
        // Head gradients belong to this strike. Rim/shell contacts do not use
        // them, including when the previous strike was on the membrane.
        for(auto& row:gradientX)std::fill(std::begin(row),std::end(row),0.);
        for(auto& row:gradientY)std::fill(std::begin(row),std::end(row),0.);
        // Position-dependent transverse pickup of the two sides of the skin.
        const double lateral=std::clamp((q[X]-64.)/5.,-1.,1.);
        double skew=0;
        if(thirdTumba){
            tumbaContact(mute,lateral,inward,rate);
            skew=(mute?-.4645:-.25)*lateral;
        }else if(!q[Face]&&mute&&drum==0&&set==0)skew=.12*lateral;
        double gap=.012*std::sin(tilt)*q[cueroexec::Cup]*.01;
        if(slap.strength){
            double arch=(velocityRatio-.73)/.15;
            gap*=.15+.85*limit((velocityRatio-.34)/.28)+.32*std::exp(-arch*arch);
        }
        for(int k=0;k<2;k++){
            auto& c=contacts[k];double share=k?palm:1-palm;
            c.mass=.008+.09*share;c.area=k?.25+.65*palm:.025+.22*q[Spread]*.01;
            c.stiffness=(2500+18000*firm)*(.3+.7*share);
            if(thirdTumba)c.stiffness*=mute?.5708:.8419;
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
                    // A broad pad couples a shared radial motion into the
                    // local shape. Keep the transverse polarization signed.
                    auto coupling=[&](double pos,double phi){
                        if(fitted&&j>=8)return 1.-.6*pos*pos;
                        double point=shape(j,pos)*(j==2?std::sin(phi):std::cos(modes[j].m*phi));
                        return fitted&&j!=2?.73*shape(1,pos)+.27*point:point;
                    };
                    double base=pads.project(coupling);
                    double blur=fitted?(j>=8?std::exp(-.08*c.area*(j-7)):1.)
                                      :std::exp(-.013*c.area*modes[j].root*modes[j].root);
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
                if(fitted&&j<HeadStrike::count)weight=1.;
                if(j<16&&skew)weight*=1+skew*std::sin(2.4*j);
                if(j>=8&&j<16&&q.contact==OpenContact&&drum==1&&!q[Face]&&set!=0)
                    weight*=.85;
                w*=weight;
                gradientX[k][j]*=weight;
                gradientY[k][j]*=weight;
                projection[k][j]=share*w*limit((rate*.485-m[j].hz)/(.10*rate));
            }
        }
        ++count;code=gestures::feedback(count,left,hitRadius(strikeHand::Disk(aim.point).radius()),action,velocity);
    }
    void couple(double impulse,const float* p,const float* a,double rate,int set=0){
        if(!alive){
            grip=stretch=0;age=0;contact=.5;fitted=false;
            fundamentalLoad=partialLoad=1;
            uncoverStart=.002;uncoverTime=.005;
            tune(p,a,rate,set);
            alive=int(.6*rate);
        }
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
        const bool muted=mutedHeadContact();
        double pressure=muted?limit(mutedLoad()+aftertouch)
                             :limit(grip+aftertouch+fingerLoad*limit(1.-at/.066));
        double loss=pressure*std::sqrt(pressure);
        // The mass of the resting pad offsets the tension rise under a mute.
        double bend=.28*stretch+(muted?-.003:.015)*pressure;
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
                double rise=std::max(0.,force-c.load);
                palmRise+=(k==1?1.:.4)*rise;
                c.load=force;load+=force;
                double acc=execution[Follow]-(contactAge*1000>=execution[WithdrawAfter]?execution[Withdraw]:0);
                c.velocity+=(acc-force/c.mass)/rate;c.z+=c.velocity/rate;
                double drive=impact.vent?impact.dynamicForce(k,force):force;
                if(!drive&&!rise)continue;
                const double impulse=drive*(8.*excitationGain/rate);
                for(int j=0;j<N;j++){
                    double w=std::clamp(projection[k][j]+gradientX[k][j]*dx+gradientY[k][j]*dy,-2.,2.);
                    if(fitted&&j<HeadStrike::count){
                        // Head and air follow the force integral. The short
                        // patch resonances respond to increases in force.
                        const double push=w*(j>=8&&j<16?.001*rise*impulseGain:impulse);
                        m[j].y-=push*headStrike.drive[j].velocity;
                        m[j].x-=push*headStrike.drive[j].displacement;
                    }else m[j].y-=w*drive*(8.*excitationGain/rate);
                }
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
        // Under a mute the broad impact patch shrinks to the resting pads
        // between 12 and 42 ms. Remaining losses still follow live pressure.
        const double release=muted?limit((t-.012)/.030)
                                  :std::lerp(settling,limit((t-.046)/.042),limit(2*fingerLoad));
        const double patch=std::lerp(initialPressure,residualPressure,release);
        double contactSound=texture.tick(randSigned(),loss);
        if(textureDrive)contactSound*=limit(t/.016);
        transient=(transient+contactSound)*noiseGain;
        double slapTone=slap.tick(palmRise*impulseGain*cavityGain,loss);
        if(impact.fit)transient+=impact.tick(m[0],m[16],palmRise*impulseGain*cavityGain,loss);
        double x=transient+slapTone;
        radiation={transient,0,0,0};
        radiation.body+=slapTone;
        for(int j=0;j<N;j++){
            auto& mode=m[j];
            if(j<int(std::size(principal)))mode.loss=std::lerp(lossAtOnset[j],lossAtRest[j],settling);
            responseModel.rotate(mode.x,mode.y,j,-mode.s);
            double pressureLoss=j<16?loss*(fitted&&j>=8?.55:patch):loss;
            double part=mode.tick(pressureLoss,j<16?std::min(.35,bend):0.);
            x+=part;
            if(!j)radiation.port+=part;
            else if(j<16)radiation.body+=part;
            else radiation.shell+=part;
        }
        if(handCover&&t<.010){
            double lift=limit((t-uncoverStart)/uncoverTime);
            double gain=1-handCover*(1-lift*lift*(3-2*lift));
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
