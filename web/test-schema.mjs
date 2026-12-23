// SPDX-License-Identifier: MIT
// Exercise the real Wasm native editor boundary, including scene-only picking.
import fs from 'node:fs';
import path from 'node:path';
import {pathToFileURL} from 'node:url';
import assert from 'node:assert/strict';
const root=path.resolve(process.argv[2]);
const {default:create}=await import(pathToFileURL(path.join(root,'editor.js')));
let state;const writes=[],auditions=[],piano=[];
const editor=await create({wasmBinary:fs.readFileSync(path.join(root,'editor.wasm')),onLayout:x=>state=x,onParameter:(...args)=>writes.push(args),onPiano(...key){piano[key[0]]=key;},onMidi(){},onState:(key,value)=>{if(key==='executionPreview')auditions.push(value.split(' ').map(Number));}});
const layout=()=>editor._pulso_ui_layout(0),action=(id,value=0,other=0)=>{editor._pulso_ui_action(id,value,other);layout();};
editor._pulso_ui_init(1120,800,48000);editor._pulso_ui_layout(1);
assert.equal(state.slots.length,3);
assert.equal(state.defaultNote,48);
assert.equal(state.slots[0].code,'TUMBA');
assert.deepEqual(state.catalog.profiles,[{id:0,name:'Tumba (Low)'}]);
assert.deepEqual(state.work.setNames,['Set 1','Set 2','Set 3']);
assert.equal(state.work.setIndex,0);
action(63,2);assert.equal(state.work.setIndex,2);
action(63,0);assert.equal(state.work.setIndex,0);
action(61,6);
assert.equal(state.slots.length,3);
action(1,2);assert.equal(state.slots.length,2);
editor._pulso_ui_parameter(48,23);layout();
assert.equal(state.slots[1].code,'CONGA');
action(1,1);assert.equal(state.slots.length,1);
action(1,3);assert.equal(state.slots[2].code,"QUINTO");
const toggleWrites=writes.length;for(const [id,key]of [[10,'vibration'],[11,'hands']]){const before=state.camera[key];assert.equal(typeof before,'boolean');action(id);assert.equal(state.camera[key],!before);action(id);assert.equal(state.camera[key],before);}assert.equal(writes.length,toggleWrites);
assert(state.count>0&&Number.isFinite(state.aim.x)&&Number.isFinite(state.aim.y));
assert.deepEqual(state.aim.surfaces.map(s=>s.id),[1,2,3]);assert.deepEqual(state.aim.surfaces.map(s=>s.shape),[1,2,0]);
assert(state.studio.modeMesh.rows.length===19&&state.recording.fields.model_a);
action(90,1);assert(state.recording.polar.points.length===97);
editor._pulso_ui_piano();
assert.deepEqual(piano.filter(key=>!(key[5]&2)).map(key=>key[1]),[48,49,50,51,52,53,60,61,62,63,64,65,72,73,74,75,76,77]);
assert.deepEqual(piano.filter(key=>key[2]).map(key=>String.fromCharCode(key[2])),[...'QWERTYASDFGHZXCVBN']);
for(const n of [36,39,47,54,66,78,120])assert.equal(editor._pulso_ui_piano_select(n),0);
action(20,36);assert(!state.key);
action(1,2);action(20,48);assert(state.key.specs.length===35&&state.key.previews[0].points.length===121);
assert.deepEqual(state.key.position.surfaces.map(s=>s.shape),[1,2,0]);
action(24,10,83);action(21,1,state.key.profile);assert.equal(state.key.values[10],83);
action(37,0,0);assert(Math.hypot(...state.key.values.slice(0,2).map(v=>(v-64)/(v<64?64:63)))<=1);
const pending=writes.length;
// A real click on the selected instrument must send the current draft snapshot.
action(31,1);editor._pulso_ui_scene_mode(1);editor._pulso_ui_frame();
assert(editor._pulso_ui_scene_count()>0);
const view={x:editor._pulso_ui_scene_x(),y:editor._pulso_ui_scene_y(),w:editor._pulso_ui_scene_width(),h:editor._pulso_ui_scene_height()};
let hit;
for(let y=view.y+10;y<view.y+view.h&&!hit;y+=12)for(let x=view.x+10;x<view.x+view.w&&!hit;x+=12){
 editor._pulso_ui_mouse(x,y,1,1,0);editor._pulso_ui_mouse(x,y,1,0,0);
 if(auditions.length)hit={x,y};
}
assert(hit,'Scene-only renderer must provide a live selected-instrument depth guide');layout();
assert.equal(auditions.at(-1)[0],1);assert.equal(auditions.at(-1)[12],83);assert.deepEqual(auditions.at(-1).slice(2,2+state.key.values.length),state.key.values);
assert.equal(writes.length,pending,'3D draft audition must not write persistent parameters');
const recipe=[...state.key.values],played=auditions.length,camera={...state.camera};
for(const modifier of [0,1,2]){editor._pulso_ui_mouse(hit.x,hit.y,3,1,modifier);editor._pulso_ui_motion(hit.x+20,hit.y+15,modifier);editor._pulso_ui_mouse(hit.x+20,hit.y+15,3,0,modifier);editor._pulso_ui_frame();}
editor._pulso_ui_scroll(hit.x,hit.y,0,1,0);editor._pulso_ui_frame();layout();
assert.notEqual(state.camera.yaw,camera.yaw);assert.notEqual(state.camera.x,camera.x);assert.notEqual(state.camera.zoom,camera.zoom);
assert.equal(auditions.length,played);assert.deepEqual(state.key.values,recipe);assert.equal(writes.length,pending);
action(31,0);assert(!state.key.scene);assert.equal(state.key.values[10],83);
action(20,-1);action(90,2);assert(state.work.cells.length===state.count*32);
action(50,0);action(53,-6);assert.equal(state.work.cells[0].ms,-6);
editor._pulso_ui_destroy();console.log('Native schema, physical surfaces, 3D draft snapshot, camera isolation and score actions passed');
