// SPDX-License-Identifier: MIT
#include <random>
#include "DistrhoUI.hpp"
#include <sstream>
#ifdef PULSO_BROWSER_UI
#include "studio-panels.hpp"
#include "execution-editor.hpp"
#endif
#include "vendor/pulso/common/include/pm/ui/studio.hpp"
#include "vendor/pulso/common/include/pm/dsp/performance.hpp"
#include "vendor/pulso/common/include/pm/engines/strike/gestures.hpp"
#include "vendor/pulso/common/include/pm/ui/hand_surface.hpp"
#include "vendor/pulso/common/include/pm/ui/piano.hpp"
#include "vendor/pulso/common/include/pm/ui/execution_editor.hpp"
#include "vendor/pulso/common/include/pm/ui/surface_pad.hpp"
#include <vector>
#ifdef CUERO_PORTABLE_UI
#include "Art.hpp"
#include "standalone/font.inc"
#define STB_TRUETYPE_IMPLEMENTATION
#define STBTT_STATIC
#include "vendor/bgfx/3rdparty/stb/stb_truetype.h"
// Define pm::ui beside the shared controls, before entering the DPF namespace.
#include "vendor/pulso/common/include/pm/ui/software_surface.inc"
#else
#include "Scene.hpp"
#endif
#include <chrono>
#include "vendor/pulso/common/include/pm/ui/storage.hpp"
#include "vendor/pulso/common/include/pm/ui/file_drag.hpp"
using MidiDrag = pm::ui::FileDrag;
#include <cstdio>
#include "MicGeometry.hpp"

#include <pm/ui/native_workspace.hpp>
#ifdef CUERO_PORTABLE_UI
#include <pm/ui/native_software.inc>
#else
#include <pm/ui/native_cairo.hpp>
#endif

START_NAMESPACE_DISTRHO
namespace {
#include "Patterns.hpp"
#include "Panel.hpp"
using namespace cuero;
using Clock=std::chrono::steady_clock;
#ifdef CUERO_PORTABLE_UI
#include "SoftwareCanvas.hpp"
#else
Renderer renderer;
struct CairoPainter final : ui::Painter {
    cairo_t* c;
    explicit CairoPainter(cairo_t* context):c(context){}
    void color(unsigned rgb){
        cairo_set_source_rgb(c,(rgb>>16)/255.,((rgb>>8)&255)/255.,(rgb&255)/255.);
    }
    void tint(ui::Rect r,unsigned rgb,int opacity) override {
        cairo_set_source_rgba(c,(rgb>>16)/255.,((rgb>>8)&255)/255.,(rgb&255)/255.,opacity/255.);
        cairo_rectangle(c,r.x,r.y,r.w,r.h);
        cairo_fill(c);
    }
    void fill(ui::Rect r,unsigned rgb,int radius=0) override {
        if(r.w<=0||r.h<=0)return;
        color(rgb);
        if(radius<=0)cairo_rectangle(c,r.x,r.y,r.w,r.h);
        else{
            double rad=std::min(double(radius),.5*std::min(r.w,r.h));
            constexpr double halfPi=1.5707963267948966;
            cairo_new_sub_path(c);
            cairo_arc(c,r.x+r.w-rad,r.y+rad,rad,-halfPi,0);
            cairo_arc(c,r.x+r.w-rad,r.y+r.h-rad,rad,0,halfPi);
            cairo_arc(c,r.x+rad,r.y+r.h-rad,rad,halfPi,2*halfPi);
            cairo_arc(c,r.x+rad,r.y+rad,rad,2*halfPi,3*halfPi);
            cairo_close_path(c);
        }
        cairo_fill(c);
    }
    void line(int x,int y,int x2,int y2,unsigned rgb,double weight) override {
        color(rgb);cairo_set_line_width(c,weight);cairo_set_line_cap(c,CAIRO_LINE_CAP_ROUND);
        cairo_move_to(c,x,y);cairo_line_to(c,x2,y2);cairo_stroke(c);
    }
    void arc(int x,int y,int r,double from,double to,unsigned rgb,double weight) override {
        color(rgb);cairo_set_line_width(c,weight);cairo_set_line_cap(c,CAIRO_LINE_CAP_ROUND);
        cairo_new_sub_path(c);cairo_arc(c,x,y,r,from,to);cairo_stroke(c);
    }
    void font(ui::Type type){
        cairo_select_font_face(c,type==ui::mono?"DejaVu Sans Mono":"DejaVu Sans",CAIRO_FONT_SLANT_NORMAL,
                               type==ui::regular?CAIRO_FONT_WEIGHT_NORMAL:CAIRO_FONT_WEIGHT_BOLD);
        cairo_set_font_size(c,ui::sizes[type]);
    }
    int measure(const char* s,ui::Type type) override {
        font(type);
        cairo_text_extents_t extents{};
        cairo_text_extents(c,s,&extents);
        return int(std::lround(extents.x_advance));
    }
    void text(int x,int y,const char* s,unsigned rgb,ui::Type type=ui::regular) override {
        font(type);color(rgb);cairo_move_to(c,x,y);cairo_show_text(c,s);
    }
    void backdrop(){
        auto r=ui::stage;
        double x=r.x+r.w*.49,y=r.y+r.h*.41;
        auto grad=cairo_pattern_create_radial(x,y,0,x,y,r.w*.6);
        cairo_pattern_add_color_stop_rgb(grad,0,17/255.,35/255.,42/255.);
        cairo_pattern_add_color_stop_rgb(grad,1,8/255.,13/255.,16/255.);
        cairo_set_source(c,grad);cairo_rectangle(c,r.x,r.y,r.w,r.h);
        cairo_fill(c);cairo_pattern_destroy(grad);
    }
};
#endif
#include "Workspace.inc"
class Editor final : public UI {
    Canvas view() const {return {int(getWidth()),int(getHeight())};}
    pm::ui::NativeWorkspace native=makeWorkspace();
#ifdef CUERO_PORTABLE_UI
    pm::ui::NativeSoftwareBrush nativeOutput;
#endif
    void syncNative(){configureWorkspace(native,wk,view());}
    void refreshNative(){populateWorkspace(native,wk);}
    Workshop wk;
    Pose& pose=wk.pose;
    bool& threeD=wk.threeD;
    bool& dirty=wk.dirty;
    int active=-1,learning=0,editing=-1;
    bool held[26]{},spaceHeld=false,pointerDown=false;
    Clock::time_point lastFrame{};
#ifdef CUERO_PORTABLE_UI
    SoftwareCanvas display;
#else
    Renderer::Surface viewport;
    std::vector<uint32_t> pixels;
    bool available=false;
#endif

    int studioEdit=-1;
    void endStudio(){
        if(studioEdit>=0)editParameter(studioEdit,false);
        studioEdit=-1;
    }
    void writeStudio(int i,float v){
        if(studioEdit!=i){endStudio();editParameter(i,true);studioEdit=i;}
        parameterChanged(i,v);setParameterValue(i,v);
        if(wk.studioPanel.drag<0)endStudio();
    }
    void parameterChanged(uint32_t i,float value) override {
        if(i>=cueroexec::first&&i<cueroexec::end){wk.executionData[i-cueroexec::first]=cueroexec::clean(i,value);dirty=true;repaint();return;}
        auto& model=wk.studioPanel;
        if(model.modelChange(i,value)){

            if(i<unsigned(model.options.base+pm::model::fields)||model.open){dirty=true;repaint();}
            return;
        }
        if(i>=total){
            wk.studioPanel.values.set(i-total,value,pm::dsp::studio::microphone);
            dirty=true;repaint();return;
        }
        if(i>=total)return;
        wk.feedback(i,clean(i,value));
    }
    void finish(){
        if(editing>=0){editParameter(editing,false);editing=-1;}
    }
    void write(int i,float v){
        if(i>=cueroexec::first){editParameter(i,true);parameterChanged(i,v);setParameterValue(i,cueroexec::clean(i,v));editParameter(i,false);return;}
        float value=clean(i,v);
        if(wk.a[i]==value)return;
        bool drag=wk.drag==Workshop::Parameter||wk.drag==Workshop::Timing||wk.drag==Workshop::Velocity;
        if(editing!=i){
            finish();editParameter(i,true);editing=i;
        }
        wk.feedback(i,value);setParameterValue(i,value);
        drag=drag||native.dragActive();
        if(!drag)finish();
    }
    void flushContact(){
        if(wk.keyEditor.audition){
            wk.keyEditor.audition=false;auto& d=wk.keyEditor.draft;std::ostringstream out;out<<d.part<<" "<<112;
            for(double v:d.recipe.v)out<<" "<<v;out<<" "<<int(d.recipe.contact);setState("executionPreview",out.str().c_str());
        }
        if(wk.sendPreview){
            wk.sendPreview=false;const auto& q=wk.pendingPreview;std::ostringstream out;out<<q.part<<" "<<q.velocity;
            for(double v:q.recipe.v)out<<" "<<v;out<<" "<<int(q.recipe.contact);setState("executionPreview",out.str().c_str());
        }
        if(!wk.sendTouch)return;
        char value[64];wk.pending.encode(value);
        setState("handContact",value);wk.sendTouch=false;
    }
    void play(int n){
        flushContact();
        if(n<0)return;
        int k=n-128;
        auto route=wk.book().route(k);
        if(route.silent())return;
        int part=route.assigned()?route.part:n<phraseBase?n/12:-1;
        if(part>=0){
            if(route.assigned()){wk.current=part;wk.rackSlots.reveal(part);wk.dirty=true;}
            else wk.select(part);
        }
        int velocity=part>=0?wk.surfaces[part].velocity:108;
        sendNote(0,k,velocity);sendNote(0,k,0);
    }
    void uiFocus(bool focus,CrossingMode) override {
        if(!focus){pointerDown=false;finish();native.blur();wk.padPointer(-1,-1);}
        if(!focus){endStudio();wk.studioPanel.blur();wk.keyEditor.drag=-1;}
        if(focus)return;
        finish();wk.drag=Workshop::Idle;wk.target=-1;
        spaceHeld=false;
        std::fill_n(held,std::size(held),false);
        wk.input.cancel();dirty=true;
    }
    bool onKeyboard(const KeyboardEvent& e) override {
        syncNative();
        const bool find=(e.mod&(kModifierControl|kModifierSuper))&&(e.key=='f'||e.key=='F');
        const bool modified=e.mod&(kModifierControl|kModifierAlt|kModifierSuper);
        if(native.routeKey(e.key,e.press,modified,find,wk.input)){repaint();return true;}
        if(e.key==' '){
            if(!e.press&&spaceHeld){spaceHeld=false;return true;}
            if(e.press&&!modified&&wk.hoveredPad()){
                if(!spaceHeld){
                    spaceHeld=true;
                    wk.strikePad();flushContact();
                    native.focus.performance();dirty=true;repaint();
                }
                return true;
            }
            if(e.press&&wk.keyEditor.open()&&!wk.keyEditor.editName&&!wk.input.active()&&
               !(e.mod&(kModifierControl|kModifierAlt|kModifierSuper))){
                if(spaceHeld)return true;
                spaceHeld=true;
            }
        }
        const bool studioEditing=wk.studioPanel.input.active();
        if(e.press&&!wk.input.active()&&wk.stripVisible()&&
           !(e.mod&(kModifierControl|kModifierAlt|kModifierSuper))&&
           wk.studioPanel.key(pose,threeD,e.key==kKeyHome,
               pm::ui::editorKey(e.key,kKeyPad0,kKeyPad1,kKeyPadEnter,kKeyPadDecimal,kKeyPadSubtract),
               [this](int i,float v){writeStudio(i,v);})){
            native.focus.pulse(studioEditing?pm::ui::PanelFocus::Controls:pm::ui::PanelFocus::Scene);
            dirty=true;repaint();return true;
        }
        if((wk.input.active()||wk.keyEditor.open())&&e.press){
            if(e.mod&(kModifierControl|kModifierAlt|kModifierSuper))return false;
            if(native.visible)native.focus.pulse(pm::ui::PanelFocus::Controls);
            wk.type(pm::ui::editorKey(e.key,kKeyPad0,kKeyPad1,kKeyPadEnter,kKeyPadDecimal,kKeyPadSubtract),[this](int i,float v){write(i,v);});
            flushContact();
            dirty=true;repaint();return true;
        }
        if(e.mod&(kModifierControl|kModifierAlt|kModifierSuper))return false;
        int n=wk.letter(e.key,e.mod&kModifierShift);
        const int key=(e.key>='A'&&e.key<='Z'?e.key-'A':int(e.key)-'a');
        if(key<0||key>=26)return false;
        if(n<0&&!held[key])return false;
        if(e.press&&!held[key]){
            if(native.visible)native.focus.performance();
            play(n);
        }
        held[key]=e.press;return true;
    }
    void uiIdle() override {
        if(wk.studioPanel.loadIR){wk.studioPanel.loadIR=false;requestStateFile("pulsoIR");}
        if(wk.studioPanel.inspecting()){wk.studioPanel.phase+=.13;dirty=true;repaint();}
        wk.dragFile.poll();
        if(int(wk.a[ccMeter])!=learning){
            learning=int(wk.a[ccMeter]);
            wk.learnCC([&](int i,float v){write(i,v);});
        }
        if(Clock::now()-lastFrame<std::chrono::milliseconds(25))return;
        if(updateTooltip(native,wk))dirty=true;
        if(wk.moving()||wk.fading||native.focus.moving())dirty=true;
        // A breathing target can reuse the last rendered 3D frame.
        if(dirty||(wk.hoveredPad()&&Clock::now()-lastFrame>=std::chrono::milliseconds(50)))repaint();
    }
    bool onMouse(const MouseEvent& e) override {
        pointerDown=e.press;
        pm::ui::DialModifiers modifiers(e.press&&e.button==kMouseButtonLeft&&(e.mod&kModifierShift));
        syncNative();
        const int px=e.pos.getX(),py=e.pos.getY();
        if(!e.press&&(native.dragActive()||native.state.handle!=pm::ui::WorkspaceInteraction::Handle::None)){finish();native.release();repaint();return true;}
        if(e.press){refreshNative();
            if(native.press(px,py,e.button==kMouseButtonRight,wk.input,[this](int id,float v){write(id,v);},[this](bool all){wk.randomizeDrums(all,[this](int id,float v){write(id,v);});})){repaint();return true;}
            native.capture(px,py);
        }
        const auto [x,y]=native.point(px,py,true);
        if(!e.press)native.release();
        if(e.press&&native.visible&&ui::tabs.contains(x,y)){native.state.all=false;native.state.search.clear();}
        if(wk.studioPanel.mouse(wk.micStrip(),wk.stripVisible(),threeD,x,y,e.press,
                           e.button==kMouseButtonMiddle,e.mod&kModifierShift,e.mod&kModifierControl,
                           [this](int i,float v){writeStudio(i,v);})){
            if(e.press)wk.input.cancel();
            else endStudio();
            dirty=true;repaint();return true;
        }
        if(e.press&&e.button==kMouseButtonLeft&&(e.mod&kModifierControl)){
            int index=wk.keyboard().indexAt(x,y);if(cueroexec::sourceKey(index)){wk.keyEditor.choose(index,wk.current);wk.keyEditor.ensure(wk.book());dirty=true;repaint();return true;}
        }
        auto update=[&](int i,float v){write(i,v);};
        if(e.press){
            finish();
            bool before=threeD;
            int item=-1;
            if(threeD&&!wk.keyEditor.open()&&ui::stage.contains(x,y))item=wk.hitTest(x,y);
            play(wk.down(x,y,e.button==kMouseButtonRight,item,update));
#ifndef CUERO_PORTABLE_UI
            if(before!=threeD){if(threeD)renderer.open();else renderer.close(&viewport);}
#else
            (void)before;
#endif
        }else{
            play(wk.up(x,y,update));finish();
        }
        repaint();return true;
    }
    bool onMotion(const MotionEvent& e) override {
        syncNative();
        const int px=e.pos.getX(),py=e.pos.getY();
        if(native.focusedPointer(px,py))repaint();
        if(pointerDown)native.tooltip.dismiss();
        if(native.visible&&native.focus.hovered()!=pm::ui::PanelFocus::Pad&&native.focus.hovered()!=pm::ui::PanelFocus::Scene)
            wk.padPointer(-1,-1);
        if(native.move(px,py,[this](int id,float v){write(id,v);})){repaint();return true;}
        const auto [x,y]=native.point(px,py,true);
        if(wk.studioPanel.move(pose,x,y,[this](int i,float v){writeStudio(i,v);})){
            dirty=true;repaint();return true;
        }
        wk.move(x,y,[&](int i,float v){write(i,v);});
        flushContact();
        if(dirty||wk.padMoved)repaint();
        return wk.drag!=Workshop::Idle;
    }
    bool onScroll(const ScrollEvent& e) override {
        native.tooltip.dismiss();
        syncNative();
        const int px=e.pos.getX(),py=e.pos.getY();
        refreshNative();
        if(native.scroll(px,py,e.delta.getY()?e.delta.getY():e.delta.getX(),e.mod&kModifierControl,e.mod&kModifierShift,[this](int id,float v){write(id,v);})){repaint();return true;}
        const auto [x,y]=native.point(px,py);
        double delta=e.delta.getY()?e.delta.getY():e.delta.getX();
        if(wk.keyEditor.scroll(x,y,delta,e.mod&kModifierControl,e.mod&kModifierShift,wk.book())){dirty=true;repaint();return true;}
        return wk.wheel(x,y,delta);
    }
#ifdef CUERO_PORTABLE_UI
    void onDisplay() override {
        auto canvas=view();
        if(canvas.w<2||canvas.h<2)return;
        syncNative();
        const auto dot=screenDot(native,wk);
        const bool cursorOnly=dot.r&&!dirty&&!native.focus.moving()&&
            nativeOutput.screen.w==canvas.w&&nativeOutput.screen.h==canvas.h;
        if(!cursorOnly){
            refreshNative();
            const auto raster=native.visible?native.rasterView<Canvas>():canvas;
            wk.scene(pose);display.paint(raster,wk,pose,active,threeD);
            if(native.visible)nativeOutput.compose(native,display,wk.input);
            else native.tooltip.paint(display,canvas,false);
            wk.fading=wk.moving();dirty=false;lastFrame=Clock::now();
        }else if(!wk.moving()&&!wk.fading)lastFrame=Clock::now();
        wk.padMoved=false;
        auto& screen=native.visible?nativeOutput.screen:display.screen;
        glClearColor(17.f/255,19.f/255,21.f/255,1);
        glClear(GL_COLOR_BUFFER_BIT);
        glDisable(GL_BLEND);
        glMatrixMode(GL_PROJECTION);glLoadIdentity();
        glMatrixMode(GL_MODELVIEW);glLoadIdentity();
        glRasterPos2f(native.visible?-1.f:-1.f+2.f*canvas.x()/canvas.w,native.visible?1.f:1.f-2.f*canvas.y()/canvas.h);
        glPixelZoom(1,-1);
        auto present=[&](ui::Rect){
            glDrawPixels(screen.w,screen.h,0x80E1 /* BGRA */,GL_UNSIGNED_BYTE,screen.data.data());
        };
        if(dot.r)nativeOutput.presentOverlay(dot,present);
        else present({});
        glPixelZoom(1,1);
    }
#else
    void paintLegacy(cairo_t* c,Canvas canvas){
        if(canvas.w<2||canvas.h<2)return;
        cairo_save(c);
        CairoPainter g(c);
        g.color(ui::backgroundColor);cairo_paint(c);
        cairo_translate(c,canvas.x(),canvas.y());
        cairo_scale(c,canvas.scale(),canvas.scale());
        wk.background(g,active,threeD);
        if(threeD){
            g.backdrop();
            double sx=1,sy=1;
            cairo_surface_get_device_scale(cairo_get_target(c),&sx,&sy);
            double dx=W,dy=H;
            cairo_user_to_device_distance(c,&dx,&dy);
            int width=std::max(1,int(std::lround(dx*sx)));
            int height=std::max(1,int(std::lround(dy*sy)));
            if(dirty||viewport.w!=width||viewport.h!=height){
                wk.scene(pose);
                pixels.resize(size_t(width)*height);
                available=renderer.draw(pose,pixels.data(),width,height,&viewport);
            }
            if(available){
                auto image=cairo_image_surface_create_for_data(reinterpret_cast<unsigned char*>(pixels.data()),
                            CAIRO_FORMAT_ARGB32,width,height,width*4);
                cairo_surface_set_device_scale(image,double(width)/W,double(height)/H);
                cairo_set_source_surface(c,image,ui::stage.x,ui::stage.y);cairo_paint(c);cairo_surface_destroy(image);
            }else g.center(ui::stage,"3D unavailable  /  Use the piano below",ui::paper);
        }
        wk.draw(g,pose,active>=0&&active!=4,threeD);
        float alpha=wk.opacity();
        if(alpha>0){
            auto r=ui::caption;
            cairo_save(c);cairo_rectangle(c,r.x,r.y,r.w,r.h);cairo_clip(c);cairo_push_group(c);
            wk.caption(g);
            cairo_pop_group_to_source(c);cairo_paint_with_alpha(c,alpha);cairo_restore(c);
        }
        if(!wk.padMoved||dirty||(!wk.moving()&&!wk.fading))lastFrame=Clock::now();
        wk.fading=wk.moving();dirty=false;wk.padMoved=false;
        cairo_restore(c);
    }
    void onCairoDisplay(const CairoGraphicsContext& context) override {
        syncNative();refreshNative();
        pm::ui::paintNativeCairo(context.handle,native,wk.input,[this](cairo_t* c,Canvas canvas){paintLegacy(c,canvas);});
        pm::ui::NativeCairoBrush overlay(context.handle);
        if(!native.visible){
            auto canvas=view();
            cairo_save(context.handle);
            cairo_translate(context.handle,canvas.x(),canvas.y());
            cairo_scale(context.handle,canvas.scale(),canvas.scale());
            native.tooltip.paint(overlay,canvas,false);
            cairo_restore(context.handle);
        }
        screenDot(native,wk).paint(overlay);
    }
#endif
public:
#ifdef PULSO_BROWSER_UI
#include "cc-adapter.inc"
#include "BrowserPanels.inc"
#include "WebExecution.inc"
#endif
    Editor():UI(Canvas::width,Canvas::height){
        wk.studioPanel.options.multi=DISTRHO_PLUGIN_NUM_OUTPUTS>2;
        static_assert(Canvas::width==DISTRHO_UI_DEFAULT_WIDTH&&Canvas::height==DISTRHO_UI_DEFAULT_HEIGHT);
#ifdef PULSO_BROWSER_UI
        setGeometryConstraints(Canvas::width*3/4,Canvas::height*3/4,true,false,false);
#else
        setGeometryConstraints(pm::ui::NativeWorkspace::minimumWidth,pm::ui::NativeWorkspace::minimumHeight,false,false,false);
#endif
        wk.scene(pose);
#ifndef CUERO_PORTABLE_UI
        renderer.open();
#endif
    }
#ifndef CUERO_PORTABLE_UI
    ~Editor() override {if(threeD)renderer.close(&viewport);}
#endif
};
}
UI* createUI(){return new Editor;}
END_NAMESPACE_DISTRHO
