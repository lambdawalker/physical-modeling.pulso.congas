// SPDX-License-Identifier: MIT
#pragma once
#include "Execution.hpp"
namespace canonical {
inline bool retired(int id){
 if(id<slotsId){int f=id%stride;for(int old:{Firm,Position,Pressure,Angle,VFirm,VPosition,VPressure,VAngle,Hand,Span,Cup,Snap,Rebound,Slide,SlapDelay,Contact,Release,Delay,FinalGrip,Curve,ReleaseVar,Art,Bleed,Send})if(f==old)return true;}
 if(id==Accent||id==Drift||id==Humanize||id==VelocityCurve||id==Fatigue||id==Room||id==RoomSize)return true;
 if(id>=gestureStart&&id<Executions::first)return true;
 if(Depths::depth(id)){int f=Depths::source(id);return f<stride&&retired(f);}
 return false;
}
}
