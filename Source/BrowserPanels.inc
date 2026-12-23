// SPDX-License-Identifier: MIT
// Native-owned presentation data and actions for the HTML interface.
int browserCatalogSlot=-1,browserVisiblePanel=0;
void browserWrite(int id,float value){
 if(id<0||id>=cueroexec::end||!std::isfinite(value))return;
 if(id>=total&&id<cueroexec::first){editParameter(id,true);parameterChanged(id,value);setParameterValue(id,value);editParameter(id,false);}
 else write(id,value);
}
void browserPanels(bool catalog){
 namespace fx=pm::dsp::studio;auto& p=wk.studioPanel;auto mic=wk.micStrip();
 bool rebuild=catalog||browserCatalogSlot!=wk.current;browserCatalogSlot=wk.current;
 pm::ui::browser::studio(p,rebuild);pm::ui::browser::recording(p,mic,rebuild,browserVisiblePanel==1);
 if(rebuild){
  EM_ASM({Module.cueroCatalog=({groups:{},owners:{},categories:{},choices:{},profiles:[],work:{arrange:[],strokes:[]}});});
  for(int b=0;b<maxSlots;b++)for(int f=0;f<stride;f++){
   int id=baseFor(b)+f;if(canonical::retired(id)||meter(id))continue;
   EM_ASM({Module.cueroCatalog.owners[$0]=({slot:$1,mic:$2?"A":""});},id,b,f==Mic||f==Distance||f==Axis);
   auto s=spec(id);if(s.choices){EM_ASM({Module.cueroCatalog.choices[$0]=[];},id);for(int v=int(s.low);v<=int(s.high);v++)EM_ASM({Module.cueroCatalog.choices[$0].push(UTF8ToString($1));},id,s.choices[v]);}
  }
  static constexpr const char* groups[]={"Play","Body","Contact","Release","Mix","Environment","Player","Groove"};
  int saved=wk.page;for(int page=0;page<8;page++){
   wk.page=page;for(int id:wk.shown())EM_ASM({(Module.cueroCatalog.groups[UTF8ToString($0)]||=[]).push(String($1));},groups[page],id);
   for(int b=0;b<maxSlots;b++)for(int j=0;j<(page==1?9:page==3?6:7);j++){int id=Workshop::list[page][j];if(id<stride)id+=baseFor(b);if(canonical::retired(id)||meter(id))continue;EM_ASM({(Module.cueroCatalog.categories[$0]||=[]).push(UTF8ToString($1));},id,groups[page]);}
  }wk.page=saved;
  for(int f=pm::model::hands;f<=pm::model::rightTouch;f++)EM_ASM({(Module.cueroCatalog.groups.Player||=[]).push(String($0));(Module.cueroCatalog.categories[$0]||=[]).push('Player','Hands','Humanize');},p.options.base+f);
  for(int b=0;b<maxSlots;b++)for(int f=0;f<fx::localCount;f++){auto m=mic;m.slot=b;EM_ASM({Module.cueroCatalog.owners[$0]=({slot:$1,mic:UTF8ToString($2)});Module.cueroCatalog.categories[$0]=Array.of('Mics','Microphones','Recording');},p.local(m,f),b,f<=fx::backA||f==fx::levelA||f==fx::muteA?"A":f==fx::alignTime?"A/B":"B");}
  for(int f=0;f<fx::microphone;f++)EM_ASM({Module.cueroCatalog.categories[$0]=Array.of('FX','Strip','Recording');},p.base+f);
  for(int f=0;f<fx::globalCount;f++)EM_ASM({Module.cueroCatalog.categories[$0]=[$1?'Room Space FX Recording':'Shape FX Recording'];},p.global(f),f>=fx::syncNote&&f<=fx::impulse);
  for(int f=0;f<pm::model::fields;f++)if(p.options.exposes(f))EM_ASM({(Module.cueroCatalog.categories[$0]||=[]).push('Model','Studio','I/O');},p.options.base+f);
  EM_ASM({Module.cueroCatalog.profiles.push({id:0,name:UTF8ToString($0)});},model(wk.values()).name);
  for(int id:{int(ClockMode),int(Bpm),int(Preset),int(custom),int(Swing)}){
   auto s=spec(id);EM_ASM({Module.cueroCatalog.work.arrange.push(String($0));},id);
   if(s.choices){EM_ASM({Module.cueroCatalog.choices[$0]=[];},id);for(int v=int(s.low);v<=int(s.high);v++)EM_ASM({Module.cueroCatalog.choices[$0].push(UTF8ToString($1));},id,s.choices[v]);}
  }
  for(int i=0;i<strokes;i++)EM_ASM({Module.cueroCatalog.work.strokes.push(UTF8ToString($0));},i==Flam?"Rebound":strokeNames[i]);
  EM_ASM({Module.cueroCatalog.work.setNames=[];});
  for(auto name:setNames)EM_ASM({Module.cueroCatalog.work.setNames.push(UTF8ToString($0));},name);
  EM_ASM({Object.assign(Module.cueroCatalog.work,{transport:String($0),tempo:String($1),pattern:String($2),edited:String($3),seed:String($4),factoryCC:String($5),peak:$6,stepMeter:$7});},ClockMode,Bpm,Preset,custom,Seed,FactoryCC,Peak,stepMeter);
 }
 EM_ASM({Object.assign(Module.cueroLayout,{slot:$0,count:$1,max:$2,profile:$3,defaultNote:$9,catalog:Module.cueroCatalog,studio:Module.pulsoStudio,recording:Module.pulsoRecording,work:{...Module.cueroCatalog.work,slot:$4,step:$5,bar:$6,learn:$7,message:UTF8ToString($8),cells:[]}});},wk.current,slots(wk.a),maxSlots,int(wk.values()[Profile]),wk.slot,wk.step,wk.bar,wk.learn,wk.message,wk.book().defaultMidi(wk.current));
 EM_ASM({Module.cueroLayout.work.setIndex=$0;Module.cueroLayout.slots=[];},wk.selectedSet());
 for(int b=0;b<slots(wk.a);++b)EM_ASM({Module.cueroLayout.slots.push({name:UTF8ToString($0),code:UTF8ToString($1)});},model(wk.a+baseFor(b)).name,ui::drumCode[drumIndex(wk.a+baseFor(b))]);
 EM_ASM({Module.cueroLayout.camera=({yaw:$0,pitch:$1,zoom:$2,x:$3,y:$4,focus:!!$5});Module.cueroLayout.aim=({x:$6,y:$7,face:$8,velocity:$9});},pose.yaw,pose.pitch,pose.zoom,pose.pan.x,pose.pan.y,pose.focus,wk.surfaces[wk.current].aim.point.x,wk.surfaces[wk.current].aim.point.y,wk.surfaces[wk.current].aim.point.face,wk.surfaces[wk.current].velocity);
 EM_ASM({Object.assign(Module.cueroLayout.camera,{vibration:!!$0,hands:!!$1});},pose.vibrate,pose.hands);
 const auto& scatter=wk.auditionSettings[wk.current];
 EM_ASM({Object.assign(Module.cueroLayout.aim,{spreadX:$0,spreadY:$1,rotation:$2,variationShape:$3,surfaces:[]});},scatter.x,scatter.y,scatter.rotation,scatter.shape);
 for(int face=0;face<3;face++){pm::ui::browser::surface(wk.book().surface(wk.current,face));EM_ASM({Module.cueroLayout.aim.surfaces.push(Object.assign({id:$0,label:UTF8ToString($1)},Module.pulsoSurface));},face+1,cueroexec::choice(cueroexec::Face,face));}
 if(browserVisiblePanel==2)for(int b=0;b<slots(wk.a);b++)for(int j=0;j<32;j++){auto s=score(wk.a,-1,b,j);EM_ASM({Module.cueroLayout.work.cells.push({art:$0,velocity:$1,ms:$2});},s.art,s.velocity,s.ms);}
}
bool browserPanelAction(int action,float value,float other){
 auto write=[&](int id,float v){browserWrite(id,v);};
 if(pm::ui::browser::recordingAction(wk.studioPanel,wk.micStrip(),action,value,write))return true;
 switch(action){
 case 0:if(value>=0&&value<maxSlots){if(value>=slots(wk.a))write(slotsId,int(value)+1);wk.select(int(value));}break;
 case 1:write(slotsId,std::clamp(int(value),1,maxSlots));wk.select(std::min(wk.current,slots(wk.a)-1));break;
 case 4:{cueroexec::Recipe p;p.set(cueroexec::Face,std::max(0,int(wk.surfaces[wk.current].aim.point.face)-1));p.set(cueroexec::X,value);p.set(cueroexec::Y,other);p.project();wk.surfaces[wk.current].aim.point={pm::engines::strike::hand::Area(1+int(p[cueroexec::Face])),uint8_t(p[cueroexec::X]),uint8_t(p[cueroexec::Y])};break;}
 case 5:wk.surfaces[wk.current].velocity=std::clamp(int(value),1,127);break;
 case 6:wk.surfaces[wk.current].aim.point.face=pm::engines::strike::hand::Area(std::clamp(int(value),1,3));break;
 case 7:wk.tap(wk.current,false);flushContact();break;
 case 8:pose.focus=!pose.focus;break;
 case 9:pose=cuero::Pose{};break;
 case 10:pose.vibrate=!pose.vibrate;break;
 case 11:pose.hands=!pose.hands;break;
 case 12:pose.yaw=value;pose.pitch=std::clamp(other,-1.5f,1.5f);break;
 case 13:pose.zoom=std::clamp(value,.45f,2.1f);pose.focus=other!=0;break;
 case 14:pose.pan.x=value;pose.pan.y=other;break;
 case 15:wk.auditionSettings[wk.current].x=std::clamp(double(value),0.,100.);wk.auditionSettings[wk.current].y=std::clamp(double(other),0.,100.);break;
 case 16:wk.auditionSettings[wk.current].rotation=std::clamp(double(value),0.,179.);break;
 case 17:wk.auditionSettings[wk.current].shape=std::clamp(int(value),0,1);break;
 case 50:{int index=int(value);if(index<0||index>=slots(wk.a)*32)break;wk.select(index/32);wk.step=index%32;wk.bar=wk.step/16;auto h=wk.selectedStep();if(other)h={};else if(!h.velocity)h={Open,100};wk.edit(h,write);break;}
 case 51:case 52:case 53:{auto h=wk.selectedStep();if(action==51)h.art=std::clamp(int(value),0,int(strokes)-1);else if(action==52)h.velocity=std::clamp(int(value),1,127);else h.ms=std::clamp(int(value),-24,24);if(action==51&&!h.velocity)h.velocity=100;wk.edit(h,write);break;}
 case 54:for(int i=Gestures::end;i<Gestures::total;i++)write(i,0);for(int b=0;b<maxSlots;b++)for(int s=0;s<32;s++)write(grid(b,s),factoryStep(int(wk.a[Preset]),b,s,slots(wk.a)).pack());write(custom,1);break;
 case 56:wk.bar=std::clamp(int(value),0,1);wk.step=wk.step%16+16*wk.bar;break;
 case 60:wk.slot=std::clamp(int(value),1,8);break;
 case 61:if(value>=1&&value<libraryRows)wk.kit(int(value),write);break;
 case 62:{wk.saveMidi();EM_ASM({try{Module.pulsoDownload=FS.readFile(UTF8ToString($0));}catch{Module.pulsoDownload=null;}},wk.file);break;}
 case 63:write(cueroexec::setId,value);break;
 case 70:if(value==0)wk.kit(4,write);else if(value==1)wk.kit(5,write);break;
 case 71:if(wk.learn==-2&&value>=0&&value<Executions::first&&!meter(int(value))&&!canonical::retired(int(value))){wk.learn=int(value);wk.message="Move a MIDI controller";}break;
 case 72:wk.randomizeDrums(false,write);break;
 case 73:wk.randomizeDrums(true,write);break;
 case 90:browserVisiblePanel=std::clamp(int(value),0,2);break;
 default:return false;
 }return true;
}
