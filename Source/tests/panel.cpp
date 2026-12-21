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
 assert(draft.recipe[cueroexec::Fixed]==1); // Second contact control is the Fixed velocity switch.
 p.keyEditor.page=0;auto map=cueroexec::Editor::map;p.down(map.cx(),map.cy(),true,-1,write);assert(p.keyEditor.audition);
 p.keyEditor.audition=false;click(cueroexec::Editor::cancelBox);
 p.kit(1,write);write(cueroexec::id(0,cueroexec::Palm),2);p.kit(2,write);assert(p.book().recipe(0)[cueroexec::Palm]==80);
 struct Brush:pm::ui::theme::Brush{int lines=0;void fill(pm::ui::Rect,unsigned,int)override{}void line(int,int,int,int,unsigned,double)override{lines++;}int measure(const char*,pm::ui::Type)override{return 0;}void text(int,int,const char*,unsigned,pm::ui::Type)override{}} g;
 p.keyEditor.choose(36,0);p.scene(p.pose);p.draw(g,p.pose,false,true);assert(g.lines>300);
 std::puts("Native draft editing, cancel/save, audition, kit recall, retired-control exclusion and graphs passed");
}
