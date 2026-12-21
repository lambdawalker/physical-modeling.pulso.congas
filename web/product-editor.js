// SPDX-License-Identifier: MIT
import {mountInstrument} from './instrument-editor.js';
import {mountExecutionEditor} from './execution-editor.js';
import {mountWorkbench} from './product-workbench.js';
export default function mountCuero(plugin,root,options={}){
 return mountInstrument(plugin,root,options,{
  product:'Cuero',noun:'drum',plural:'drums',storageKey:'cuero',
  tabs:['All','Play','Body','Mix','Studio','Player','Microphones','Recording','FX','Room','Environment','Outputs','Inspect','Groove','Steps','Library','MIDI'],
  surfaces:layout=>layout?.aim?.surfaces||[],workPages:['Library','Steps','MIDI'],
  defaultNote:layout=>36+12*(layout?.slot||0),mountExecution:mountExecutionEditor,mountWorkbench,
  studio:{contactTitle:'Hand contact',contactText:'Contact, motion and damping belong to each key’s execution profile. Head and shell construction remain shared drum settings.'}
 });
}
