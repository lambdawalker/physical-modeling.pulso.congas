// SPDX-License-Identifier: MIT
#pragma once
#include <array>
#include <algorithm>
#include <cmath>

namespace sound {

// Early stereo reflections only. Later decay belongs to the reverb return.
// The input is the live synthesized drum. No measured impulse is replayed.
class CongaSpace {
    struct Path {double ms,mid,side;};
    static constexpr Path paths[]={
        {  1.02, 0.0802, 0.1056}, {  2.43,-0.0182,-0.0180},
        {  4.62,-0.1190,-0.3270}, {  7.22,-0.1030, 0.1616},
        { 10.76,-0.1128, 0.4025}, { 14.48, 0.1980, 0.1936},
        { 19.22, 0.0817,-0.3197}, { 25.73,-0.1066,-0.0384},
        { 32.25, 0.0010,-0.1382}, { 40.89, 0.0287,-0.1606},
    };
    static constexpr unsigned capacity=32768,mask=capacity-1;
    std::array<float,capacity> history{};
    unsigned position=0,available=0;
    std::array<unsigned,std::size(paths)> delays{};
    double rate=0,slew=0,mix=0,wantedMix=0,width=1,wantedWidth=1;
public:
    void clear(){position=available=0;}
    void prepare(double sampleRate,double stereoWidth,double amount){
        if(rate!=sampleRate){
            rate=sampleRate;clear();
            for(size_t i=0;i<delays.size();i++)
                delays[i]=unsigned(std::clamp(std::round(paths[i].ms*.001*rate),1.,double(mask)));
            slew=-std::expm1(-1/(rate*.012));
        }
        wantedMix=std::clamp(amount,0.,1.);
        wantedWidth=stereoWidth;
        if(!available){mix=wantedMix;width=wantedWidth;}
    }
    void add(double input,double& left,double& right){
        if(!wantedMix&&mix<1e-6){clear();return;}
        mix+=slew*(wantedMix-mix);
        width+=slew*(wantedWidth-width);
        double mid=0,side=0;
        for(size_t i=0;i<delays.size()&&delays[i]<=available;i++){
            double sample=history[(position-delays[i])&mask];
            mid+=paths[i].mid*sample;
            side+=paths[i].side*sample;
        }
        history[position]=float(input);
        position=(position+1)&mask;
        available=std::min(available+1,mask);
        left+=mix*(mid+width*side);
        right+=mix*(mid-width*side);
    }
};

}
