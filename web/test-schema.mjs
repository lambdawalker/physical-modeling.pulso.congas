// SPDX-License-Identifier: MIT
// Test the real C++/JS presentation boundary without a browser or DSP instance.
import fs from 'node:fs';
import path from 'node:path';
import {pathToFileURL} from 'node:url';
import assert from 'node:assert/strict';
const root=path.resolve(process.argv[2]);
const {default:create}=await import(pathToFileURL(path.join(root,'editor.js')));
let state;const editor=await create({wasmBinary:fs.readFileSync(path.join(root,'editor.wasm')),onLayout:x=>state=x,onParameter(){},onPiano(){},onMidi(){},onState(){}});
editor._pulso_ui_init(1120,800,48000);editor._pulso_ui_layout(1);
assert(state.count>0&&Number.isFinite(state.aim.x)&&Number.isFinite(state.aim.y));
assert(state.studio.modeMesh.rows.length===19&&state.recording.fields.model_a);
editor._pulso_ui_action(90,1,0);editor._pulso_ui_layout(0);assert(state.recording.polar.points.length===97);
editor._pulso_ui_action(20,36,0);editor._pulso_ui_layout(0);assert(state.key.specs.length===35&&state.key.envelope.points.length===101);
editor._pulso_ui_action(24,10,83);editor._pulso_ui_action(21,1,state.key.profile);editor._pulso_ui_layout(0);assert.equal(state.key.values[10],83);
editor._pulso_ui_action(37,0,0);editor._pulso_ui_layout(0);assert(Math.hypot(...state.key.values.slice(0,2).map(v=>(v-64)/(v<64?64:63)))<=1);
editor._pulso_ui_action(20,-1,0);editor._pulso_ui_action(90,2,0);editor._pulso_ui_layout(0);assert(state.work.cells.length===state.count*32);
editor._pulso_ui_action(50,0,0);editor._pulso_ui_action(53,-6,0);editor._pulso_ui_layout(0);assert.equal(state.work.cells[0].ms,-6);
editor._pulso_ui_destroy();console.log('Native presentation schema, graph data, assignment, point projection and score actions passed');
