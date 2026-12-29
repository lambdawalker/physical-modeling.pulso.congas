// SPDX-License-Identifier: MIT
import {mountInstrument} from './instrument-editor.js';
import {mountExecutionEditor} from './product-execution.js';
import {mountWorkbench} from './product-workbench.js';
export default function mountCuero(plugin,root,options={}){
 return mountInstrument(plugin,root,options,{
  product:'Cuero',panelFocus:true,iconTooltips:true,spaceStrike:true,noun:'drum',plural:'drums',storageKey:'cuero',styles:['product-editor.css'],
  tabs:['All','Play','Body','Mix','Studio','Player','Microphones','Recording','FX','Room','Environment','Outputs','Inspect','Groove','Steps','Library','MIDI'],
  surfaces:layout=>layout?.aim?.surfaces||[],workPages:['Library','Steps','MIDI'],
  defaultNote:layout=>layout?.defaultNote??48,mountExecution(root,view,release){
   const editor=mountExecutionEditor(root,view,release);
   function diceButton(label,action,faces){
    const button=document.createElement('button');
    button.type='button';
    button.title=label;
    button.setAttribute('aria-label',label);
    button.className='drum-dice-button';
    button.textContent=faces;
    button.onclick=()=>{
     view.editor._pulso_ui_action(action,0,0);
     view.editor._pulso_ui_layout(0);
    };
    return button;
   }
   const randomize=diceButton('Randomize drum',72,'⚂');
   const randomizeAll=diceButton('Randomize all drums (±20%)',73,'⚃⚂');
   const diceButtons=document.createElement('div');
   diceButtons.className='drum-dice-buttons';
   diceButtons.append(randomize,randomizeAll);
   root.querySelector('.instrument-header').append(diceButtons);
   root.querySelector('.piano-bar > span').textContent='Ctrl-click to edit · Lowercase labels use Shift';
   return {...editor,dispose(){diceButtons.remove();editor.dispose();}};
  },mountWorkbench,
  studio:{contactTitle:'Hand contact',contactText:'Contact, motion and damping belong to each key’s execution profile. Head and shell construction remain shared drum settings.'}
 });
}
