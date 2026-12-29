// SPDX-License-Identifier: MIT
#include <random>
#include <cassert>
#include <chrono>
#include <fstream>
#include "Patterns.hpp"
#include "Art.hpp"
#include "vendor/pulso/common/include/pm/ui/storage.hpp"
struct MidiDrag{void start(const char*){}};
#include "Panel.hpp"
static void surfacePlaying(){
 Workshop p;
 using Pad=pm::ui::SurfacePad;
 namespace hand=pm::engines::strike::hand;
 auto& aim=p.surfaces[0].aim.point;
 auto box=p.dockPad.plot();
 auto initial=aim;
 p.overlayPad=true;p.dirty=false;
 for(int x=box.cx()-32;x<=box.cx()+26;++x){
     p.padMoved=false;
     p.padPointer(x,box.cy()-13);
     assert(p.padMoved&&!p.dirty); // no scene invalidation during a sweep
     auto cursor=p.previewDot();
     assert(cursor.r&&std::abs(cursor.x-x)<=1&&std::abs(cursor.y-(box.cy()-13))<=1);
 }
 auto dot=p.padTarget(p.dockPad,p.auditionState());
 assert(dot&&aim==initial&&!p.sendTouch);
 p.strikePad();
 assert(p.sendTouch&&p.pending.aim.point==aim&&aim.x==std::lround(dot->x*127)&&aim.y==std::lround(dot->y*127));
 auto placed=aim;
 p.sendTouch=false;
 p.padPointer(box.x,box.y);
 assert(!p.padTarget(p.dockPad,p.auditionState())&&!p.previewDot().r);
 p.strikePad();assert(p.sendTouch&&p.pending.aim.point==placed);
 p.sendTouch=false;
 p.padPointer(ui::stage.cx(),ui::stage.cy());
 p.strikePad();assert(!p.sendTouch);
 p.threeD=false;
 assert(p.hoveredPad()==&p.auditionPad);
 p.auditionChange(Pad::Face,1,0);
 p.auditionChange(Pad::Variation,12,8);
 auto plot=p.auditionPad.plot();
 p.padPointer(plot.cx(),plot.cy());
 assert(!p.padTarget(p.auditionPad,p.auditionState())); // hole in the rim
 p.strikePad();
 assert(p.sendPreview&&!p.sendTouch&&p.pendingPreview.recipe[cueroexec::XVar]==12);
 assert(p.pendingPreview.recipe[cueroexec::Face]==1&&aim.x==placed.x);
 p.sendPreview=false;
 p.keyEditor.choose(48,0);
 p.strikePad();assert(!p.sendPreview&&!p.sendTouch);
 p.keyEditor.cancel();
 // Both host meter orders and repeated hits at one location.
 auto source=[&](int counter){p.feedback(Hit,float(gestures::feedback(counter,false,32,cueroexec::sourceFeedbackStart,108)));};
 hand::Location a{hand::shell,21,96},b{hand::head,53,17};
 p.feedback(pointMeter,float(a.pack()));source(1);assert(aim==a);
 source(2);p.feedback(pointMeter,float(b.pack()));assert(aim==b);
 p.auditionChange(Pad::Position,71,45);source(3);assert(aim==b);
 assert(p.a[aimId(0,0)]==64&&p.a[aimId(0,1)]==64);
}
int main(){
 surfacePlaying();
 Workshop p;
 auto write=[&](int i,float v){if(i>=cueroexec::first)p.executionData[i-cueroexec::first]=cueroexec::clean(i,v);else p.feedback(i,clean(i,v));};
 for(int n=0;n<128;n++){
     const bool enabled=cueroexec::sourceKey(n)&&n<84;
     auto route=p.book().route(n);
     assert(route.assigned()==enabled&&route.silent()!=enabled);
     assert(p.pianoLabel(n).unused!=enabled);
 }
 assert(slots(p.a)==3);
 assert(p.book().defaultMidi(1)==60&&p.book().defaultMidi(2)==72);
 write(slotsId,1);
 assert(p.book().route(60).silent()&&p.book().route(72).silent());
 write(slotsId,3);
 // Every ordinary native control is retained; execution-owned fields are reachable only in the draft.
 for(int page=0;page<8;page++){p.page=page;for(int i:p.shown())assert(!canonical::retired(i));}
 p.keyEditor.choose(48,0);p.keyEditor.ensure(p.book());auto original=p.book().recipe(0);
 auto click=[&](pm::ui::Rect r){p.down(r.cx(),r.cy(),false,-1,write);p.up(r.cx(),r.cy(),write);};
 assert(p.letter('u')<0&&p.letter('q',true)<0);
 p.keyEditor.cancel();
 assert(p.selectedSet()==0);
 click(pm::ui::profile);assert(p.selectedSet()==1);
 p.down(pm::ui::profile.cx(),pm::ui::profile.cy(),true,-1,write);
 p.up(pm::ui::profile.cx(),pm::ui::profile.cy(),write);assert(p.selectedSet()==0);
 p.page=9;click(ui::setButton(2));
 assert(p.selectedSet()==2&&pitch(p.values(),p.selectedSet())==231);
 p.page=0;
 click(ui::plusDrum);
 assert(p.current==3&&p.letter('u')==128+84);
 click(ui::randomize);
 assert(p.a[baseFor(0)+Tune]==spec(Tune).start);
 assert(p.a[baseFor(3)+Port]>=65&&p.a[baseFor(3)+Port]<=98);
 assert(p.book().route(84).part==3);
 write(slotsId,maxSlots);
 for(int i=0;i<cueroexec::keyCount;i++){
     const int note=cueroexec::sourceNote(i);
     assert(p.letter(Workshop::letters[i],Workshop::letters[i]>='a')==128+note);
     assert(p.pianoLabel(note).part==i/cueroexec::sourceCount&&p.pianoLabel(note).shortcut==Workshop::letters[i]);
 }
 write(slotsId,3);
 assert(p.letter('u')<0&&p.letter('q',true)<0);
 p.keyEditor.choose(48,0);p.keyEditor.ensure(p.book());
 // Q and W must identify the MIDI key even when the recipe is shared.
 write(p.book().routeId(0,49),pm::play::Route{0,0}.code());
 for(int note:{48,49}){
     std::fill_n(p.playedMidi,cueroexec::keyCount,Workshop::Time::time_point{});
     unsigned code=gestures::feedback(note,false,32,cueroexec::sourceFeedbackStart+note-cueroexec::sourceFirst,108);
     write(Hit,float(code));
     for(int key=0;key<128;key++)assert(p.pianoLabel(key).lit==(key==note));
     p.scene(p.pose);assert(p.pose.drums[0].art==Open);
 }
 write(p.book().routeId(0,49),0);
 auto& draft=p.keyEditor.draft;draft.recipe.set(cueroexec::Palm,80);
 assert(p.book().recipe(0)[cueroexec::Palm]==original[cueroexec::Palm]);
 click(cueroexec::Editor::cancelBox);assert(!p.keyEditor.open()&&p.book().recipe(0)[cueroexec::Palm]==original[cueroexec::Palm]);
 p.keyEditor.choose(48,0);p.keyEditor.ensure(p.book());draft.recipe.set(cueroexec::Palm,80);
 click(cueroexec::Editor::saveBox);assert(!p.keyEditor.open()&&p.book().recipe(0)[cueroexec::Palm]==80);
 p.keyEditor.choose(48,0);p.keyEditor.ensure(p.book());p.keyEditor.page=1;
 // Readout editing changes the draft, never the saved value until Save.
 click(cueroexec::Editor::dial(1).value);assert(p.input.active());p.type('5',write);p.type('0',write);p.type(13,write);
 assert(draft.recipe[cueroexec::Palm]==50);
 p.type(' ',write);assert(p.keyEditor.audition&&draft.recipe[cueroexec::Palm]==50&&p.book().recipe(0)[cueroexec::Palm]==80);
 p.keyEditor.audition=false;p.keyEditor.editName=1;draft.name="Test";
 p.type(' ',write);assert(!p.keyEditor.audition&&draft.name=="Test ");p.type(13,write);
 p.keyEditor.page=0;auto map=cueroexec::Editor::map;p.down(map.cx(),map.cy(),true,-1,write);assert(p.keyEditor.audition);
 p.keyEditor.audition=false;click(cueroexec::Editor::cancelBox);
 // Emulate an older saved kit which included a factory drum index.
 p.a[Profile]=27;p.kit(1,write);p.a[Profile]=0;
 write(cueroexec::setId,0);
 write(cueroexec::id(0,cueroexec::Palm),2);p.kit(2,write);
 assert(p.selectedSet()==2);
 // A v7 kit has all the contact data but no trailing set index.
 {
     std::ifstream saved(p.file);
     std::vector<std::string> lines;
     for(std::string line;std::getline(saved,line);)lines.push_back(line);
     assert(lines.front()=="CUERO 8"&&lines.back()=="2");
     saved.close();lines.pop_back();lines.front()="CUERO 7";
     std::ofstream old(p.file);
     for(const auto& line:lines)old<<line<<'\n';
 }
 p.kit(2,write);
 assert(p.selectedSet()==0);
 assert(p.book().recipe(0)[cueroexec::Palm]==80&&p.a[Profile]==0);
 p.keyEditor.note=p.keyEditor.draft.note=-1;
 p.feedback(Profile,27);
 assert(slots(p.a)==3&&p.a[Profile]==0);
 p.page=0;p.select(0);
 auto enter=[&](pm::ui::Rect r,const char* text){click(r);assert(p.input.active());for(const char* c=text;*c;c++)p.type(*c,write);p.type(13,write);};
 enter(ui::playDial(2).value,"-7.5");assert(p.a[Volume]==-7.5f);
 enter(ui::playDial(2).cc,"43");assert(mapped(p.a,0,43)==Volume);
 click(ui::playDial(2).cc);p.type(127,write);assert(mapped(p.a,0,43)<0);
 p.learn=Volume;p.feedback(ccMeter,49*128+112);p.learnCC(write);assert(mapped(p.a,0,49)==Volume);
 click(ui::slot(6));assert(p.current==6&&slots(p.a)==7);
 click(ui::tab(8));click(ui::cell(1,6));assert(p.a[custom]);
 enter(ui::stepDial(ui::stepControl(0)).value,"97");enter(ui::stepDial(ui::stepControl(1)).value,"-6");assert(p.selectedStep().velocity==97&&p.selectedStep().ms==-6);
 p.saveMidi();auto midi=std::fopen(p.file,"rb");char magic[4];assert(midi&&std::fread(magic,1,4,midi)==4&&!std::memcmp(magic,"MThd",4));std::fclose(midi);
 p.scene(p.pose);cuero::Mesh mesh;mesh.build(p.pose);assert(!mesh.triangles.empty());for(auto v:mesh.triangles)assert(std::isfinite(v.x)&&std::isfinite(v.y)&&std::isfinite(v.z));
 struct Brush:pm::ui::theme::Brush{int lines=0;void fill(pm::ui::Rect,unsigned,int)override{}void line(int,int,int,int,unsigned,double)override{lines++;}int measure(const char*,pm::ui::Type)override{return 0;}void text(int,int,const char*,unsigned,pm::ui::Type)override{}} g;
 write(slotsId,6);
 float before[slotsId];std::copy_n(p.a,slotsId,before);
 const int selected=p.current;
 click(ui::randomizeAll);
 assert(p.current==selected&&slots(p.a)==6);
 for(int part=0;part<maxSlots;++part){
     bool changed=false;
     for(int field=0;field<stride;++field){
         const int id=baseFor(part)+field;
         const float delta=std::abs(p.a[id]-before[id]);
         if(part==6)assert(delta==0);
         switch(field){
             case Tune:case Decay:case Diameter:case Height:case Belly:
             case Mass:case Rigidity:case Port:case Split:
                 assert(delta<=.2f*std::abs(before[id])+1e-5f);
                 changed|=delta>0;
                 break;
             default:assert(delta==0);
         }
     }
     assert(changed==(part<6));
 }
 p.keyEditor.choose(48,0);p.scene(p.pose);p.draw(g,p.pose,false,true);assert(g.lines>300);
 std::puts("Native draft editing, cancel/save, audition, kit recall, retired-control exclusion and graphs passed");
}
