// SPDX-License-Identifier: MIT
#pragma once
#include "Execution.hpp"
#include "vendor/pulso/common/include/pm/ui/key_editor.hpp"
namespace cueroexec {
struct Editor:pm::ui::KeyEditor {
 mutable Draft draft;bool sceneEdit=false;int page=0;bool audition=false;int editName=0;double dragValue=0;int dragY=0,dragX=0,affectedPage=-1;double startX=0,startY=0;
 void ensure(Book b)const{if(open()&&draft.note!=note)draft.load(b,note,preferred);}
 void choose(int n,int d){pm::ui::KeyEditor::choose(n,d);draft.note=-1;page=0;sceneEdit=false;affectedPage=-1;editName=0;}
 pm::play::Route selection(Book b)const{ensure(b);return {draft.part,draft.profile};}
 pm::play::Profile point(Book b)const{ensure(b);auto p=b.read(selection(b));p.v[pm::play::X]=int(draft.recipe[X]);p.v[pm::play::Y]=int(draft.recipe[Y]);p.v[pm::play::Face]=int(draft.recipe[Face]);p.v[pm::play::SpreadX]=int(draft.recipe[XVar]*1.27);p.v[pm::play::SpreadY]=int(draft.recipe[YVar]*1.27);p.v[pm::play::Rotation]=int(draft.recipe[Rotation]);p.v[pm::play::Shape]=int(draft.recipe[Shape]);return p;}
 template<class Build>void project(pm::ui::theme::Brush& g,pm::ui::Rect view,Book b,Build build){ensure(b);if(!sceneEdit){guide.clear();return;}guide.begin(view,draft.part);build(guide,b.type(draft.part));guide.paint(g,point(b));}
 void legend(pm::ui::theme::Brush&,Book,int)const{}
 static constexpr pm::ui::Rect box{20,76,1080,690},map{40,235,310,310},saveBox{930,716,145,32},cancelBox{770,716,145,32};
 std::vector<int> fields()const{std::vector<int> r;for(int f=0;f<Fields;f++)if(specs[f].group==page&&f!=XVar&&f!=YVar&&f!=VelocityVar&&f!=GripVar&&f!=Fixed&&f!=Action)r.push_back(f);return r;}
 static pm::ui::Rect cell(int row){return {385+(row%3)*230,235+(row/3)*112,215,104};}
 static int variation(int f){return f==X?XVar:f==Y?YVar:f==Velocity?VelocityVar:f==Grip?GripVar:-1;}
 static pm::ui::Dial dial(int row,bool paired=false,bool outer=false){auto r=cell(row);return {{r.cx()-25,r.y+22,50,50},{r.x+12+(paired&&outer?96:0),r.y+76,paired?91:r.w-24,22},{},paired?(outer?2:1):0};}
 std::vector<std::string> affectedKeys(Book b)const{
  std::vector<std::string> lines;draft.affected(b,[&](int l,int n,int part){char name[25],line[100];b.layoutName(l,name);std::snprintf(line,sizeof line,"%s / MIDI %d / Drum %d",name,n,part+1);lines.emplace_back(line);});return lines;
 }
 bool scroll(int x,int y,double step,bool ctrl,bool shift){
  if(!open())return false;
  if(affectedPage>=0){affectedPage=std::max(0,affectedPage+(step>0?-1:1));return true;}
  if(ctrl){auto fs=fields();for(int j=0;j<int(fs.size());j++)if(cell(j).contains(x,y)){int f=fs[j];if(shift&&variation(f)>=0)f=variation(f);if(draft.recipe.enabled(f))draft.edit(f,draft.recipe[f]+(step>0?1:-1));break;}}
  return true;
 }
 void paint(pm::ui::theme::Brush& g,const pm::ui::Entry& input,Book b){
  using namespace pm::ui;using namespace theme;ensure(b);char text[128],name[25];
  if(sceneEdit){g.frame({660,74,444,498},backgroundColor,10);g.text(680,110,"Position on the instrument",teal,title);g.text(680,154,"Drag on the assigned drum to edit this draft.",paper);g.text(680,184,"Right-click to audition. Middle-drag to orbit.",paper);std::snprintf(text,sizeof text,"Drum %d / %s / X %.0f / Y %.0f",draft.part+1,pm::play::surface(pm::play::Cuero,int(draft.recipe[Face])),draft.recipe[X],draft.recipe[Y]);g.text(680,225,text,amber);g.button({680,270,400,40},"Return to profile editor");return;}

  g.frame(box,backgroundColor,10);g.text(40,104,"Execution profile",paper,title);
  std::snprintf(text,sizeof text,"MIDI %d / Drum %d",note,draft.part+1);g.text(360,104,text,teal);g.button({720,84,355,27},draft.silent?"Key disabled":"Key enabled",!draft.silent);
  b.layoutName(draft.layout,name);g.button({40,124,210,32},draft.copyLayout?draft.layoutName.c_str():name);
  g.button({255,124,90,32},draft.copyLayout?"New":"Edit",draft.copyLayout);
  b.name({draft.part,draft.profile},name);g.button({370,124,230,32},draft.copy?draft.name.c_str():name);
  g.button({605,124,90,32},draft.copy?"Copy":"Shared",draft.copy);
  std::snprintf(text,sizeof text,"Drum %d",draft.part+1);g.button({720,124,160,32},text);
  g.button({890,124,185,32},"Audition");
  int affected=0;draft.affected(b,[&](int,int,int){affected++;});
  std::snprintf(text,sizeof text,"%s / %d affected assignments",draft.copy?"New profile for this key":"Edit shared profile",draft.copy?1:affected);
  g.button({40,163,640,25},text);g.button({720,163,160,25},pm::play::modes[draft.mode]);g.button({890,163,185,25},choice(Action,int(draft.recipe[Action])),draft.recipe[Action]);
  constexpr const char* tabs[]={"Position","Contact","Motion","Grip / closing","Release"};
  for(int i=0;i<5;i++)g.button({40+i*207,194,199,28},tabs[i],page==i);
  g.frame(map,well,8);if(!draft.recipe[Face])g.arc(map.cx(),map.cy(),map.w/2-3,0,6.2831853,edge,2);g.line(map.cx(),map.y,map.cx(),map.y+map.h,edge);g.line(map.x,map.cy(),map.x+map.w,map.cy(),edge);
  auto q=draft.recipe;double a=q[Rotation]*.01745329252;int px=0,py=0;
  for(int j=0;j<=64;j++){double t=j*6.2831853/64,u=std::cos(t),v=std::sin(t);if(q[Shape]){double m=std::max(std::abs(u),std::abs(v));u/=m;v/=m;}double dx=u*q[XVar]*1.27,dy=v*q[YVar]*1.27;int x=map.x+int((q[X]+dx*std::cos(a)-dy*std::sin(a))*map.w/127),y=map.y+map.h-int((q[Y]+dx*std::sin(a)+dy*std::cos(a))*map.h/127);if(j)g.line(std::clamp(px,map.x,map.x+map.w),std::clamp(py,map.y,map.y+map.h),std::clamp(x,map.x,map.x+map.w),std::clamp(y,map.y,map.y+map.h),teal);px=x;py=y;}
  g.arc(map.x+int(q[X]*map.w/127),map.y+map.h-int(q[Y]*map.h/127),5,0,6.2831853,amber,3);
  g.button({40,550,310,30},"Edit on 3D instrument");
  double duration=std::max(100.,(q[CloseOn]?q[CloseDelay]+q[CloseTime]:0)+q[ReleaseDelay]+q[ReleaseTime]);
  for(int j=1;j<=300;j++)g.line(40+j-1,690-int(q.pressure(duration*(j-1)/300)*85),40+j,690-int(q.pressure(duration*j/300)*85),teal,2);
  g.text(40,597,"Hand pressure / starts from 0 in this preview",muted,smallBold);
  auto fs=fields();for(int j=0;j<int(fs.size());j++){
   int f=fs[j];auto r=cell(j);g.text(r.x+8,r.y+16,specs[f].name,q.enabled(f)?paper:muted,smallBold);
   if(f==CloseOn||f==ReleaseOn){g.button({r.x+12,r.y+35,r.w-24,32},q[f]?"On":"Off",q[f]);continue;}
   int var=variation(f);auto control=dial(j,var>=0);
   if(f==Velocity){g.button({r.x+102,r.y+1,105,21},choice(Fixed,int(q[Fixed])));}
   control.paint(g,input,50000+f,q[f],specs[f].lo,specs[f].hi,{specs[f].unit},-1);
   if(var>=0)dial(j,true,true).paint(g,input,50000+var,q[var],0,100,{"%"});
   if(f==Velocity&&!q[Fixed]){g.fill(control.value,backgroundColor);g.text(control.value.x+5,control.value.y+16,"Incoming",amber,smallBold);}
   if(auto label=choice(f,int(q[f]))){g.fill(control.value,backgroundColor);g.text(control.value.x+5,control.value.y+16,label,amber,smallBold);}
  }
  if(editName){g.text(385,691,editName==1?draft.name.c_str():draft.layoutName.c_str(),amber);}
  else if(!draft.error.empty())g.text(385,691,draft.error.c_str(),amber);
  g.button(cancelBox,"Cancel");g.button(saveBox,"Save",true);
  if(affectedPage>=0){
   auto rows=affectedKeys(b);affectedPage=std::clamp(affectedPage,0,std::max(0,(int(rows.size())-1)/15));
   g.frame({365,230,710,470},backgroundColor,10);g.text(385,258,"Shared profile assignments",teal,title);
   for(int j=0;j<15&&affectedPage*15+j<int(rows.size());j++)g.text(385,287+j*24,rows[affectedPage*15+j].c_str(),paper);
   g.button({385,655,160,30},"Previous");g.button({555,655,160,30},"Next");g.button({890,655,160,30},"Close list");
  }
 }
 template<class Write>bool type(unsigned key,pm::ui::Entry& input,Book b,Write){
  if(!open())return false;ensure(b);
  if(editName){auto& s=editName==1?draft.name:draft.layoutName;if(key==13||key==27){editName=0;return true;}if(key==8||key==127){if(!s.empty())s.pop_back();}else if(key>=32&&key<127&&s.size()<24)s+=char(key);return true;}
  if(key==27){if(sceneEdit){sceneEdit=false;return true;}if(affectedPage>=0)affectedPage=-1;else note=draft.note=-1;return true;}
  input.key(key,[&](int i,float v){draft.edit(i-50000,v);},[](int,int){});return true;
 }
 template<class Write>bool move(int x,int y,Book b,Write){
  if(!open())return false;ensure(b);if(drag>=200&&drag<200+Fields){int f=drag-200;draft.edit(f,dragValue+(dragY-y)*(specs[f].hi-specs[f].lo)/160.);}if(drag==100){draft.place(127.*(x-map.x)/map.w,127.*(map.y+map.h-y)/map.h);}
  if(drag==101){draft.recipe.set(XVar,startX+100.*(x-dragX)/map.w);draft.recipe.set(YVar,startY-100.*(y-dragY)/map.h);draft.dirty=true;}return true;
 }
 template<class Write>bool down(int x,int y,bool right,pm::ui::Entry& input,Book b,Write write,bool=false){
  if(!open())return false;ensure(b);
  if(sceneEdit){if(pm::ui::Rect{680,270,400,40}.contains(x,y))sceneEdit=false;return true;}
  if(pm::ui::Rect{40,550,310,30}.contains(x,y)){sceneEdit=true;return true;}
  if(affectedPage>=0){if(pm::ui::Rect{385,655,160,30}.contains(x,y))affectedPage=std::max(0,affectedPage-1);else if(pm::ui::Rect{555,655,160,30}.contains(x,y))affectedPage++;else if(pm::ui::Rect{890,655,160,30}.contains(x,y))affectedPage=-1;return true;}
  if(!box.contains(x,y)){note=draft.note=-1;return true;}
  if(pm::ui::Rect{40,163,640,25}.contains(x,y)){affectedPage=0;return true;}
  if(pm::ui::Rect{890,163,185,25}.contains(x,y)){draft.edit(Action,!draft.recipe[Action]);return true;}
  if(pm::ui::Rect{720,163,160,25}.contains(x,y)){draft.mode=(draft.mode+1)%3;return true;}
  if(pm::ui::Rect{720,84,355,27}.contains(x,y)){draft.silent=!draft.silent;return true;}
  if(cancelBox.contains(x,y)){note=draft.note=-1;return true;}
  if(saveBox.contains(x,y)){if(draft.save(b,write))note=draft.note=-1;return true;}
  if(pm::ui::Rect{890,124,185,32}.contains(x,y)){audition=true;return true;}
  if(pm::ui::Rect{40,124,210,32}.contains(x,y)){if(draft.copyLayout)editName=2;else{draft.layout=(draft.layout+1)%13;while(!b.layoutUsed(draft.layout))draft.layout=(draft.layout+1)%13;}return true;}
  if(pm::ui::Rect{255,124,90,32}.contains(x,y)){draft.copyLayout=!draft.copyLayout;if(draft.copyLayout){draft.layoutName="";editName=2;}return true;}
  if(pm::ui::Rect{370,124,230,32}.contains(x,y)){if(draft.copy)editName=1;else draft.select(b,(draft.profile+1)%16);return true;}
  if(pm::ui::Rect{605,124,90,32}.contains(x,y)){draft.copy=!draft.copy;if(draft.copy){draft.name="";editName=1;}return true;}
  if(pm::ui::Rect{720,124,160,32}.contains(x,y)){draft.assign(b,(draft.part+1)%b.slots,draft.profile);return true;}
  for(int i=0;i<5;i++)if(pm::ui::Rect{40+i*207,194,199,28}.contains(x,y)){page=i;return true;}
  if(map.contains(x,y)){if(right)audition=true;else{drag=pm::ui::shiftDialDrag?101:100;dragX=x;dragY=y;startX=draft.recipe[XVar];startY=draft.recipe[YVar];move(x,y,b,write);}return true;}
  auto fs=fields();for(int j=0;j<int(fs.size());j++)if(cell(j).contains(x,y)){
   int f=fs[j],var=variation(f);auto r=cell(j);
   if(f==Velocity&&pm::ui::Rect{r.x+102,r.y+1,105,21}.contains(x,y)){draft.edit(Fixed,!draft.recipe[Fixed]);return true;}
   if(f==CloseOn||f==ReleaseOn){draft.edit(f,!draft.recipe[f]);return true;}
   bool outer=var>=0&&(pm::ui::shiftDialDrag||dial(j,true,true).contains(x,y));auto control=dial(j,var>=0,outer);if(outer)f=var;
   if(!draft.recipe.enabled(f))return true;
   if(control.value.contains(x,y)&&choice(f,int(draft.recipe[f]))){draft.edit(f,draft.recipe[f]>=specs[f].hi?specs[f].lo:draft.recipe[f]+1);return true;}
   if(control.value.contains(x,y))input.begin(50000+f,pm::ui::Entry::Value,{specs[f].unit});
   else if(right)draft.edit(f,specs[f].initial);
   else if(specs[f].hi==1)draft.edit(f,!draft.recipe[f]);
   else {drag=200+f;dragY=y;dragValue=draft.recipe[f];}return true;
  }
  return true;
 }
};
}
