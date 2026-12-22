// SPDX-License-Identifier: MIT
// Product schema and actions stay native; Common owns both editor views.
void browserLayout(bool catalog) override {
 EM_ASM({Module.cueroLayout=({key:null,slots:$0});},slots(wk.a));
 browserPanels(catalog);
 pm::ui::browser::execution(wk.keyEditor,wk.book());
 EM_ASM({Module.cueroLayout.key=Module.pulsoExecution;Module.onLayout(Module.cueroLayout);});
}
void browserAction(int action,float value,float other) override {
 if(!std::isfinite(value)||!std::isfinite(other))return;
 if(action==20&&value>=0&&(value>127||!cueroexec::sourceKey(int(value))))return;
 if(browserPanelAction(action,value,other)){dirty=true;repaint();return;}
 if(pm::ui::browser::executionAction(wk.keyEditor,wk.book(),action,value,other,[&](int id,float v){write(id,v);},wk.current)){
  flushContact();dirty=true;repaint();
 }
}
