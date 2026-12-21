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
// Frequencies of three secondary modes, relative strike weights and
// transient drive for open tones. Heights are fitted through the contact
// model, so these weights need not equal the measured spectral ratios.
struct Voicing {double hz[3],weight[6],noise,rings=1;};
constexpr int firstFit=18;
constexpr Voicing fits[]={
    {{367,278,554},{.27,1.23,.6,.24,.31,.26},1},     // Studio low
    {{311,458,645},{.42,1,.8,.81,1.65,.58},3.0},
    {{627,480,943},{.37,1,.6,.52,.48,.32},2.2,.9},
    {{432,282,346},{.64,1,.65,.44,.64,.29},5.3,1.17},   // Stand quinto
    {{261,430,316},{1.2,1,.6,.16,.33,.18},5.6,1.21},
    {{217,357,303},{.96,1,.6,.41,.92,.38},4.9,1.19},
    {{300,463,423},{.28,1,.6,.23,.4,.12},3.1,1.07},   // Performer
    {{544,603,387},{.27,1,.6,.12,.28,.14},3.0},
    {{323,474,703},{.36,1,.6,.93,.97,.36},2.6}
};
static_assert(firstFit+std::size(fits)==drumCount);
inline const Voicing* fitted(const float* p){
    int i=int(p[Profile])-firstFit;
    return i>=0&&i<int(std::size(fits))?fits+i:nullptr;
}
struct Voice {
    pm::model::Emission radiation;
    pm::model::Response responseModel;
    strikeHand::Aim strikePoint{};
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
            return (28.+120*loss+6*r)*(.42+.011*execution[cueroexec::HandArea]);
        }
        return (28.+120*near*near+6*r)*(.42+.011*execution[cueroexec::HandArea]);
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
        auto fit=fitted(p);
        double port=.01*p[Port],ratio=p[Belly]*.01*d.belly;
        double speed=(331+.6*a[Temperature])/344.2;
        double hollow=wood(p)==Frame?.10:1.;
        // (1,1) sets the open pitch. Air loading lowers (0,1) and the
        // bottom opening contributes a second resonance. The remaining
        // radial roots approach the ideal membrane with bending dispersion.
        double scale=std::sqrt(30./height(p))*speed*1.17/ratio;
        double bass=f0*(.47+.068*port+.026*scale);
        double cavity=102*scale*std::sqrt(.14+.92*port)*std::sqrt(11.75/diameter(p));
        double imbalance=.00075*p[Split];
        for(int j=0;j<16;j++){
            auto& v=m[j];auto& b=modes[j];
            double r=b.root/3.831706;
            double hz=j==0?bass:f0*r*std::sqrt(1.+p[Rigidity]*.00086*(r*r-1));
            if(fit&&j>=3&&j<=5)
                hz=fit->hz[j-3]*f0/d.open*std::sqrt(1.+(p[Rigidity]-25)*.00086*(r*r-1));
            if(j==2)hz*=1+imbalance;
            if(j>2)hz*=1+imbalance*.18*std::sin(double(j)*2.7);
            double decay=tail*(j==0?.63:j==1?1.10:j==2?.86:.75/std::pow(r,1.16));
            if(fit&&j>=3&&j<=5)decay=tail*(j==3?.76:.55);
            if(j==0)decay*=.63+.47*port;
            v.tune(hz,decay,rate);
            v.sensitivity=handLoss(j,p)/rate;
        }
        m[16].tune(cavity,tail*(.26+.24*port),rate);
        m[17].tune(cavity*2.64,tail*.29,rate);
        constexpr double materialPitch[]={1,1.12,1.29,.92,1.42};
        double shell=455*materialPitch[wood(p)]*11.75/diameter(p)/ratio;
        m[18].tune(shell,.108+.012*wood(p),rate);
        m[19].tune(shell*2.72,.076,rate);
        m[16].sensitivity=m[17].sensitivity=62/rate;
        m[18].sensitivity=m[19].sensitivity=11/rate;
        air=hollow*(.22+.95*port);
    }
    cueroexec::Recipe execution;
    double envelopeStart=0,contactAge=0,outputGain=1;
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
    void strikeResolved(const float* p,const float* a,const cueroexec::Recipe& q,int velocity,double rate){
        using namespace cueroexec;
        execution=q;chartCm=diameter(p)*2.54;envelopeStart=grip;at=0;aftertouch=0;
        pressPoint={strikeHand::head,uint8_t(q[HandX]),uint8_t(q[HandY])};
        contact=strikeHand::Disk(pressPoint).radius();
        for(int j=0;j<16;j++)m[j].sensitivity=handLoss(j,p)/rate;
        if(q[Action]){contacting=false;env=0;return;}
        strikeHand::Aim aim;aim.point={strikeHand::Area(1+int(q[Face])),uint8_t(q[X]),uint8_t(q[Y])};
        aim.turn=int(q[cueroexec::Angle]*127/75);aim.spread=int(q[Spread]*1.27);strikePoint=aim;
        double v=velocity/127.;
        f0=pitch(p);tail=model(p).decay*p[Decay]*.01;
        tail*=skin(p)==Thick?.87:skin(p)==Fibre?1.09:1.;
        if(auto fit=fitted(p))tail*=fit->rings;
        tune(p,a,rate);
        age=0;alive=int(rate*std::clamp(1.7*tail+.6,1.,5.));
        contacting=true;contactAge=0;maximumForce=normalImpulse=0;
        stretch=0;tight=std::exp(-1./(.024*rate));env=0;
        double palm=q[Palm]*.01,firm=q[Firmness]*.01,tilt=q[cueroexec::Angle]*pi/180.;
        // Head gradients belong to this strike. Rim/shell contacts do not use
        // them, including when the previous strike was on the membrane.
        for(auto& row:gradientX)std::fill(std::begin(row),std::end(row),0.);
        for(auto& row:gradientY)std::fill(std::begin(row),std::end(row),0.);
        for(int k=0;k<2;k++){
            auto& c=contacts[k];double share=k?palm:1-palm;
            c.mass=.008+.09*share;c.area=k?.25+.65*palm:.025+.22*q[Spread]*.01;
            c.stiffness=(2500+18000*firm)*(.3+.7*share);
            // Damping ratio comes from compliance; no forced second impulse.
            c.damping=2*std::sqrt(c.mass*c.stiffness)*(.7-.48*firm);
            c.z=k?-.012*std::sin(tilt)*q[cueroexec::Cup]*.01:0;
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
                    if(auto fit=fitted(p))w*=j<6?fit->weight[j]:.52;
                }else if(j==16&&!q[Face])w=air*(1-.8*r)*(.2+.6*q[cueroexec::Cup]*.01);
                else if(j==17&&!q[Face])w=.3*air*(1-.8*r);
                else if(j>=18){double edge=pm::engines::strike::edgeOverlap(1-r,.05+.15*c.area);w=(q[Face]?1:edge*.3)*(j==18?1:.48)*strikeHand::wallMode(point,j-18);}
                projection[k][j]=share*w*limit((rate*.485-m[j].hz)/(.10*rate));
            }
        }
        ++count;code=gestures::feedback(count,left,int(255*strikeHand::Disk(aim.point).radius()),Open,velocity);
    }
    void couple(double impulse,const float* p,const float* a,double rate){
        if(!alive){grip=stretch=0;f0=pitch(p);tail=model(p).decay*p[Decay]*.01;contact=.5;tune(p,a,rate);alive=int(.6*rate);}
        m[0].y-=impulse;m[1].y-=.52*impulse;
    }
    double tick(const float*,double rate){
        if(!alive)return 0;
        using namespace cueroexec;
        at+=1./rate;
        grip=execution.pressure(at*1000,envelopeStart);
        double pressure=limit(grip+aftertouch),loss=pressure*std::sqrt(pressure);
        double bend=stretch+.12*pressure;
        stretch*=tight;
        double transient=0;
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
                force=std::min(force,300.);c.load=force;load+=force;
                double acc=execution[Follow]-(contactAge*1000>=execution[WithdrawAfter]?execution[Withdraw]:0);
                c.velocity+=(acc-force/c.mass)/rate;c.z+=c.velocity/rate;
                for(int j=0;j<N;j++)m[j].y-=std::clamp(projection[k][j]+gradientX[k][j]*dx+gradientY[k][j]*dy,-2.,2.)*force*(8./rate);
            }
            maximumForce=std::max(maximumForce,load);normalImpulse+=load/rate;
            double friction=load*execution[Speed]*.00006;
            transient=randSigned()*friction;
            // Contact noise scales continuously with load rate and compliance.
            transient+=randSigned()*std::abs(load-env)*.00045;
            env=load;stretch=std::max(stretch,std::min(.08,load*.0002));
            contactAge+=1./rate;
            if(contactAge>=.12){contacting=false;env=0;}
        }
        double x=transient;
        radiation={transient,0,0,0};
        for(int j=0;j<N;j++){
            auto& mode=m[j];
            responseModel.rotate(mode.x,mode.y,j,-mode.s);
            double part=mode.tick(loss,j<16?std::min(.35,bend):0.);
            x+=part;
            if(!j)radiation.port+=part;
            else if(j<16)radiation.body+=part;
            else radiation.shell+=part;
        }
        motion=std::max(motion*(1.-32/rate),std::abs(x));
        if(!--alive){for(auto& q:m)q.x=q.y=0;motion=0;}
        ++age;
        radiation=radiation.scaled(outputGain);
        return x*outputGain;
    }
};
}
