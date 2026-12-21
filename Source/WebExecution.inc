// SPDX-License-Identifier: MIT
// Both renderers edit the same native draft and use the same save transaction.
void browserLayout(bool) override {
 EM_ASM({Module.cueroLayout=({key:null,slots:$0});},slots(wk.a));
 if(wk.keyEditor.open()){
  auto b=wk.book();wk.keyEditor.ensure(b);auto& d=wk.keyEditor.draft;
  EM_ASM({Module.cueroLayout.key=({note:$0,part:$1,profile:$2,layout:$3,copy:!!$4,copyLayout:!!$5,error:UTF8ToString($6),specs:[],values:[],profiles:[],layouts:[],affected:[],mode:$7,scene:!!$8,silent:!!$9});},d.note,d.part,d.profile,d.layout,d.copy,d.copyLayout,d.error.c_str(),d.mode,wk.keyEditor.sceneEdit,d.silent);
  for(int f=0;f<cueroexec::Fields;f++){auto s=cueroexec::specs[f];EM_ASM({Module.cueroLayout.key.specs.push({name:UTF8ToString($0),unit:UTF8ToString($1),min:$2,max:$3,group:$4});Module.cueroLayout.key.values.push($5);},s.name,s.unit,s.lo,s.hi,s.group,d.recipe[f]);}
  for(int p=0;p<16;p++){char text[25];b.name({d.part,p},text);EM_ASM({Module.cueroLayout.key.profiles.push({id:$0,name:UTF8ToString($1)});},p,text);}
  for(int l=0;l<13;l++)if(b.layoutUsed(l)){char text[25];b.layoutName(l,text);EM_ASM({Module.cueroLayout.key.layouts.push({id:$0,name:UTF8ToString($1)});},l,text);}
  d.affected(b,[&](int l,int n,int p){EM_ASM({Module.cueroLayout.key.affected.push({layout:$0,note:$1,part:$2});},l,n,p);});
 }
 EM_ASM({Module.onLayout(Module.cueroLayout);});
}
void browserAction(int action,float value,float other) override {
 if(!std::isfinite(value)||!std::isfinite(other))return;
 auto& e=wk.keyEditor;auto& d=e.draft;
 if(action==20){if(value<0){e.note=d.note=-1;}else if(value<128){e.choose(int(value),wk.current);e.ensure(wk.book());}repaint();return;}
 if(!e.open())return;
 switch(action){
 case 21:d.part=std::clamp(int(value),0,slots(wk.a)-1);d.select(wk.book(),int(other));break;
 case 22:if(value>=0&&value<13&&wk.book().layoutUsed(int(value)))d.layout=int(value);break;
 case 23:d.mode=std::clamp(int(value),0,2);break;
 case 24:if(value>=0&&value<float(cueroexec::Fields))d.recipe.set(int(value),other);break;
 case 26:d.copy=value!=0;d.copyLayout=other!=0;break;
 case 27:case 28:{if(value<0||value>=8||other<0||other>16777215)return;auto& s=action==27?d.name:d.layoutName;if(value==0)s.clear();unsigned w=unsigned(other);for(int j=0;j<3;j++,w>>=8)if((w&255)>=32&&(w&255)<127)s+=char(w&255);break;}
 case 29:if(d.save(wk.book(),[&](int i,float v){write(i,v);}))e.note=d.note=-1;break;
 case 30:e.audition=true;flushContact();break;
 case 31:e.sceneEdit=value!=0;break;
 case 32:d.silent=value!=0;break;
 }
 dirty=true;repaint();
}
