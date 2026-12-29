// SPDX-License-Identifier: MIT
// Product geometry and parameter policy shared by the plug-in, WebAssembly and SDL.
static pm::ui::NativeWorkspace makeWorkspace(){
    pm::ui::NativeWorkspace native{{650,66,470,518},{16,84,628,42},{16,126,628,446},584,42,true};
    native.tooltip.enabled=true;
    native.randomizeOne="Randomize selected drum";
    native.randomizeAll="Randomize all drums (up to 20%)";
    native.focus.enable(ui::tabs,ui::keyboard,ui::articulation);
    return native;
}
static void configureWorkspace(pm::ui::NativeWorkspace& native,Workshop& wk,pm::ui::Canvas<> canvas){
    native.mapRight=true;
#ifdef PULSO_BROWSER_UI
    if(pm::ui::browser::sceneOnly){native.setView(canvas,false);return;}
#endif
    native.setView(canvas,wk.stripVisible()&&!wk.studioPanel.open);
    wk.overlayPad=native.visible;
    native.orient(wk.pose,&wk.pose.focus);
}
// Invert the same region mapping that routed the pointer, including
// the right-hand dock and the enlarged surface when 3D is off.
static pm::ui::SurfacePad::Dot screenDot(const pm::ui::NativeWorkspace& native,const Workshop& wk){
    auto dot=wk.previewDot();
    if(!native.visible||!dot.r)return {};
    const auto layout=native.layout();
    for(const auto& [src,dst]:layout.regions){
        if(!src.contains(dot.x,dot.y))continue;
        const double sx=double(dst.w)/src.w,sy=double(dst.h)/src.h;
        return {dst.x+int((dot.x-src.x+.5)*sx),dst.y+int((dot.y-src.y+.5)*sy),
                std::max(2,int(std::lround(dot.r*std::min(sx,sy))))};
    }
    return {};
}
static bool updateTooltip(pm::ui::NativeWorkspace& native,const Workshop& wk){
    using Tip=pm::ui::Tooltip;
    return native.updateTooltip([&](int x,int y)->std::string{
        auto over=[&](ui::Rect r){return r.contains(x,y);};
        auto padLabel=[&](const pm::ui::SurfacePad& pad,bool draft)->std::string{
            for(int i=0;i<3;++i)if(over(pad.face(i)))
                return std::string("Select surface - ")+cueroexec::choice(cueroexec::Face,i);
            return pad.tooltip(x,y,draft?"Audition draft (Space)":"Play selected point (Space)");
        };
        if(wk.keyEditor.open()&&!wk.keyEditor.sceneEdit)
            return wk.keyEditor.affectedPage<0?padLabel(wk.keyEditor.pad,true):"";
        if(over(ui::toggle(0)))return Tip::action(Tip::View,wk.threeD);
        if(over(ui::toggle(1)))return Tip::action(Tip::Vibration,wk.pose.vibrate);
        if(over(ui::toggle(2)))return Tip::action(Tip::Hands,wk.pose.hands);
        if(over(ui::toggle(3)))return Tip::action(Tip::Microphones,wk.pose.mics);
        if(wk.keyEditor.open())return {};
        if(over(ui::minusDrum))return "Remove last drum";
        if(over(ui::plusDrum))return "Add drum";
        if(over(wk.rackSlots.bounds))return wk.rackSlots.tooltip(x,y,slots(wk.a),"Add drums through this slot");
        if(over(wk.dockPad.box))return padLabel(wk.dockPad,false);
        if(!wk.threeD&&over(wk.auditionPad.box))return padLabel(wk.auditionPad,false);
        if(wk.pointPad.open)return wk.pointPad.tooltip(x,y,true);
        if(wk.studioPanel.open)return {};
        if(wk.page==8){
            for(int d=0;d<slots(wk.a);++d)for(int i=0;i<16;++i)if(over(ui::cell(i,d))){
                auto hit=score(wk.a,-1,d,16*wk.bar+i);
                if(!hit.velocity)return "Add hit";
                return std::string(actionName(d,hit.art))+" - right-click to clear";
            }
        }
        if(over(ui::randomize))return native.randomizeOne;
        if(over(ui::randomizeAll))return native.randomizeAll;
        return {};
    });
}
static void populateWorkspace(pm::ui::NativeWorkspace& native,Workshop& wk){
    native.catalog.clear();
    const int page=wk.page;
    for(wk.page=0;wk.page<8;++wk.page)for(int i:wk.shown()){
        auto k=spec(i);
        if(canonical::retired(i)||!k.name||i==ClockMode||i==Preset||i==custom)continue;
        int v=i<slotsId?variationId(wk.current,i-wk.base()):-1;
        if(wk.page==0&&i<slotsId)v=i+VTune-Tune;
        if(v>=0&&canonical::retired(v))v=-1;
        pm::ui::NativeControl c{i,v,wk.controller(i),v>=0?wk.controller(v):-1,k.name,Workshop::names[wk.page],{},wk.a[i],k.low,k.high,k.start,v>=0?wk.a[v]:0,wk.units(i)};
        if(k.choices){c.discrete=true;c.choice=k.choices[int(wk.a[i])];}
        native.add(std::move(c));
    }
    wk.page=page;
    native.filter();
}
