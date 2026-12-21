// SPDX-License-Identifier: MIT
#include <cassert>
#include <chrono>
#include "Patterns.hpp"
#include "Art.hpp"
#include "vendor/pulso/common/include/pm/ui/storage.hpp"
struct MidiDrag{void start(const char*){}};
#include "Panel.hpp"
int main(){
 Workshop p;
 auto write=[&](int i,float v){if(i>=cueroexec::first)p.executionData[i-cueroexec::first]=cueroexec::clean(i,v);else p.feedback(i,clean(i,v));};
 auto key=p.keyboard();for(int n=firstNote;n<firstNote+slots(p.a)*12;n++){auto r=p.book().route(n);assert(r.assigned()&&r.part==(n-firstNote)/12);}
 // Every ordinary native control is retained; execution-owned fields are reachable only in the draft.
 for(int page=0;page<8;page++){p.page=page;for(int i:p.shown())assert(!canonical::retired(i));}
 p.keyEditor.choose(36,0);p.keyEditor.ensure(p.book());auto original=p.book().recipe(0);
 auto click=[&](pm::ui::Rect r){p.down(r.cx(),r.cy(),false,-1,write);p.up(r.cx(),r.cy(),write);};
 auto& draft=p.keyEditor.draft;draft.recipe.set(cueroexec::Palm,80);
 assert(p.book().recipe(0)[cueroexec::Palm]==original[cueroexec::Palm]);
 click(cueroexec::Editor::cancelBox);assert(!p.keyEditor.open()&&p.book().recipe(0)[cueroexec::Palm]==original[cueroexec::Palm]);
 p.keyEditor.choose(36,0);p.keyEditor.ensure(p.book());draft.recipe.set(cueroexec::Palm,80);
 click(cueroexec::Editor::saveBox);assert(!p.keyEditor.open()&&p.book().recipe(0)[cueroexec::Palm]==80);
 p.keyEditor.choose(36,0);p.keyEditor.ensure(p.book());p.keyEditor.page=1;
 // Readout editing changes the draft, never the saved value until Save.
 click(cueroexec::Editor::dial(1).value);assert(p.input.active());p.type('5',write);p.type('0',write);p.type(13,write);
 assert(draft.recipe[cueroexec::Palm]==50);
 p.keyEditor.page=0;auto map=cueroexec::Editor::map;p.down(map.cx(),map.cy(),true,-1,write);assert(p.keyEditor.audition);
 p.keyEditor.audition=false;click(cueroexec::Editor::cancelBox);
 p.kit(1,write);write(cueroexec::id(0,cueroexec::Palm),2);p.kit(2,write);assert(p.book().recipe(0)[cueroexec::Palm]==80);
 // Retained picker, CC, score, numeric entry and MIDI-export regressions.
 p.keyEditor.note=p.keyEditor.draft.note=-1;p.page=0;p.select(0);
 for(int i=0;i<drumCount;i++){click(ui::profileName);assert(p.picking);click(ui::choice(i));assert(p.a[Profile]==menu[i]&&!p.picking);}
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
 p.keyEditor.choose(36,0);p.scene(p.pose);p.draw(g,p.pose,false,true);assert(g.lines>300);
 std::puts("Native draft editing, cancel/save, audition, kit recall, retired-control exclusion and graphs passed");
}
