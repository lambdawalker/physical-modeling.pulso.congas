// SPDX-License-Identifier: MIT
// Exercise the real native and HTML editors, Wasm DSP and browser audio.
const {chromium}=require('playwright');
const http=require('node:http'),fs=require('node:fs'),path=require('node:path'),assert=require('node:assert/strict');
const root=path.resolve(process.argv[2]);
const server=http.createServer((req,res)=>{
 const file=path.resolve(root,'.'+decodeURIComponent(req.url.split('?')[0]));
 if(!file.startsWith(root+path.sep)){res.writeHead(403).end();return;}
 fs.readFile(file,(error,bytes)=>{if(error){res.writeHead(404).end();return;}
 res.setHeader('Content-Type',file.endsWith('.css')?'text/css':file.endsWith('.js')?'text/javascript':file.endsWith('.wasm')?'application/wasm':file.endsWith('.html')?'text/html':'application/json');res.end(bytes);});
});
(async()=>{
 await new Promise(resolve=>server.listen(0,'127.0.0.1',resolve));
 const browser=await chromium.launch({executablePath:process.env.CHROME_PATH||undefined,args:['--no-sandbox','--autoplay-policy=no-user-gesture-required','--use-gl=angle','--use-angle=swiftshader','--enable-unsafe-swiftshader']});
 let page;
 try{
  page=await browser.newPage({viewport:{width:1280,height:1100}});const errors=[];
  page.on('pageerror',error=>errors.push(error.message));
  await page.addInitScript(({webgl1})=>{
   if(webgl1){const get=HTMLCanvasElement.prototype.getContext;HTMLCanvasElement.prototype.getContext=function(type,...args){return type==='webgl2'?null:get.call(this,type,...args);};}
   window.audioProbe={peak:0,frames:0,finite:true,script:0,worklet:0};
   const original=AudioContext.prototype.createScriptProcessor;
   AudioContext.prototype.createScriptProcessor=function(...args){window.audioProbe.script++;return original.apply(this,args);};
   const Node=AudioWorkletNode;
   window.AudioWorkletNode=class extends Node{constructor(...args){super(...args);window.testNode=this;window.audioProbe.worklet++;const meter=args[0].createAnalyser();this.connect(meter);const samples=new Float32Array(meter.fftSize);setInterval(()=>{meter.getFloatTimeDomainData(samples);window.audioProbe.frames+=samples.length;for(const value of samples){window.audioProbe.finite&&=Number.isFinite(value);window.audioProbe.peak=Math.max(window.audioProbe.peak,Math.abs(value));}},10);}};
  },{webgl1:!!process.env.WEBGL1});
  await page.goto(`http://127.0.0.1:${server.address().port}/index.html`);
  await page.locator('#start').click();
  await page.waitForFunction(()=>document.querySelector('#status').textContent==='Ready',null,{timeout:60000});

  await page.selectOption('#view','html');
  await page.locator('.knob input').first().waitFor();
  const card=n=>page.locator(`.slot-strip .slot-card[data-slot="${n}"]`);
  assert.deepEqual(await page.locator('.piano button:not(.unused)').evaluateAll(buttons=>buttons.map(b=>Number(b.dataset.midi))),[48,49,50,51,52,53,60,61,62,63,64,65,72,73,74,75,76,77]);
  const tip=page.locator('.pulso-icon-tip');
  const checkHint=async(button,label)=>{
    await button.hover();
    await tip.waitFor({state:'visible',timeout:3500});
    assert.equal(await tip.textContent(),label);
    const box=await tip.boundingBox(),size=page.viewportSize();
    assert(box.x>=0&&box.y>=0&&box.x+box.width<=size.width&&box.y+box.height<=size.height);
  };
  await checkHint(page.locator('.add-drum'),'Add drum');
  await checkHint(page.locator('.aim-panel .surface-audition'),'Play selected point (Space)');
  await page.locator('.piano').hover();
  assert.equal(await tip.count(),0);
  const checkVariation=async panel=>{
    await panel.locator('.surface-settings').click();
    const dialog=panel.locator('.surface-popover'),close=dialog.locator('.surface-close');
    const button=await close.boundingBox(),controls=await dialog.locator('.surface-knobs').boundingBox();
    assert(button.y+button.height+8<=controls.y,'Strike variation close button needs clearance above the controls');
    await close.click();
    assert(await dialog.isHidden());
  };
  await checkVariation(page.locator('.aim-panel'));
  // Check actual key routing and animation targets, even on slow GPU runners.
  await page.evaluate(()=>{
    const animate=Element.prototype.animate;
    window.panelPulses=[];
    Element.prototype.animate=function(...args){
      if(this.classList.contains('panel-feedback'))window.panelPulses.push(this.className);
      return animate.apply(this,args);
    };
  });
  await page.locator('.controls-panel').hover();
  assert(await page.locator('.controls-panel.panel-hover').count());
  await page.keyboard.press('d');
  await page.waitForFunction(()=>window.panelPulses.some(c=>c.includes('controls-panel')));
  assert.equal(await page.locator('input[type=search]').inputValue(),'d');
  assert.equal(await page.locator('.piano .lit').count(),0);
  await page.keyboard.press('Escape');
  await page.locator('.piano').hover();
  assert.equal(await page.locator('.controls-panel.panel-hover').count(),0);
  assert(await page.locator('.piano-dock.panel-hover').count());
  for(const [shortcut,note] of [['q',48],['w',49],['a',60],['z',72]]){
    // Capture the short highlight even between two software-rendered frames.
    await page.evaluate(()=>{
      window.litNotes=null;
      const observer=new MutationObserver(()=>{
        const notes=[...document.querySelectorAll('.piano .lit:not(.unused)')];
        if(notes.length){window.litNotes=notes.map(b=>Number(b.dataset.midi));observer.disconnect();}
      });
      observer.observe(document.querySelector('.piano'),{attributes:true,subtree:true,attributeFilter:['class']});
    });
    await page.keyboard.press(shortcut);
    await page.waitForFunction(()=>window.litNotes!==null);
    assert.deepEqual(await page.evaluate(()=>window.litNotes),[note]);
    await page.waitForFunction(()=>!document.querySelector('.piano .lit'));
  }
  assert.equal(await page.evaluate(()=>window.panelPulses.filter(c=>c.includes('piano-dock')).length),4);
  await page.keyboard.press('u');
  assert.equal(await page.locator('.piano .lit').count(),0);

  assert.equal(await card(0).locator('.slot-name').textContent(),'TUMBA');
  assert.equal(await page.getByLabel('Drum preset',{exact:true}).isVisible(),false);
  await page.getByRole('button',{name:'Add drum',exact:true}).click();
  const fourth=page.locator('.piano button[data-midi="84"]');
  await page.waitForFunction(()=>!document.querySelector('.piano button[data-midi="84"]').classList.contains('unused'));
  // Check the added key before randomization can refresh the piano.
  // Subscribe before keydown so a short native highlight is never missed
  // between Playwright round trips on software-rendered CI browsers.
  await fourth.hover();
  await fourth.evaluate(button=>{
   window.fourthLit=false;
   const observer=new MutationObserver(()=>{
    if(button.classList.contains('lit')){
     window.fourthLit=true;
     observer.disconnect();
    }
   });
   observer.observe(button,{attributes:true,attributeFilter:['class']});
  });
  await page.keyboard.down('u');
  await page.waitForFunction(()=>window.fourthLit);
  await page.keyboard.up('u');
  await page.getByRole('button',{name:'Randomize drum',exact:true}).click();
  await page.getByRole('button',{name:'Randomize all drums (±20%)',exact:true}).click();
  const dice=await page.locator('.drum-dice-buttons').boundingBox(),knobs=await page.locator('.controls-panel').boundingBox();
  assert(Math.abs(dice.x+dice.width-knobs.x-knobs.width)<1);
  await page.getByRole('button',{name:'Remove last drum',exact:true}).click();
  await page.waitForFunction(()=>document.querySelector('.piano button[data-midi="84"]').classList.contains('unused'));
  await card(1).locator('.slot-name').waitFor();
  assert.equal(await card(1).locator('.slot-name').textContent(),'CONGA');
  await card(0).click();
  await page.waitForFunction(()=>document.querySelector('.current-slot')?.textContent==='DRUM 1');
  for(const command of ['vibration','hands']){const button=page.locator(`.stage-modes [data-command="${command}"]`),before=await button.getAttribute('aria-pressed');await button.click();await page.waitForFunction(({command,before})=>document.querySelector(`.stage-modes [data-command="${command}"]`).getAttribute('aria-pressed')!==before,{command,before});await button.click();}
  const shots=process.env.SCREENSHOT_DIR;if(shots){fs.mkdirSync(shots,{recursive:true});await page.screenshot({path:pathModule(shots,'Cuero-main-desktop.png'),fullPage:true});}
  // Every real native workflow is accessible through a structured HTML panel.
  const tab=name=>page.locator('.instrument-tabs').getByRole('button',{name,exact:true});
  await tab('Library').click();
  assert.equal(await page.getByRole('button',{name:/^(Conga Set [1-5]|Classic kit|Studio trio|Stand trio|Five drums)$/}).count(),0);
  assert(await page.getByRole('button',{name:'Load kit',exact:true}).isVisible());
  const sets=page.getByRole('combobox',{name:'Conga set',exact:true});
  assert.equal(await sets.inputValue(),'0');
  await sets.selectOption('2');
  await tab('Steps').click();await tab('Library').click();
  assert.equal(await sets.inputValue(),'2');
  await sets.selectOption('0');
  await tab('Studio').click();await page.getByRole('tab',{name:'Bodies',exact:true}).waitFor();
  await page.getByRole('tab',{name:'Contact',exact:true}).click();assert(await page.getByRole('button',{name:'Edit execution profile',exact:true}).isVisible());
  await tab('Player').click();assert(await page.getByLabel('Player style',{exact:true}).isVisible());
  await tab('Inspect').click();await page.waitForFunction(()=>document.querySelectorAll('.mode-lines path').length>0);
  const spectrum=page.getByRole('button',{name:'Spectrum',exact:true});if(await spectrum.getAttribute('aria-pressed')!=='true')await spectrum.click();await page.evaluate(()=>window.testNode.scheduleEvents({type:'wam-midi',data:{bytes:[144,48,120]}}));await page.waitForFunction(()=>Number(document.querySelector('.studio-spectrum').dataset.level)>0);
  const mode=page.locator('.studio-modes svg');const initialMode=await mode.getAttribute('data-signature');await page.getByRole('button',{name:'Next mode',exact:true}).click();await page.waitForFunction(initial=>document.querySelector('.studio-modes svg').dataset.signature!==initial,initialMode);
  if(shots)await page.screenshot({path:pathModule(shots,'Cuero-inspect.png')});
  await tab('Microphones').click();
  const micPanel=page.locator('.recording-panel'),micValue=name=>micPanel.getByRole('spinbutton',{name:(name==='Elevation'?'Pickup 1 Elevation':'Drum 1 Mic distance')+' value',exact:true});
  assert.equal(await micValue('Elevation').inputValue(),'65','New Cuero instances place the physical primary mic above the head');
  const distance=micValue('Distance'),initialDistance=await distance.inputValue();await distance.fill('42');await distance.press('Enter');assert.equal(await distance.inputValue(),'42');
  const elevation=micValue('Elevation');await elevation.fill('0');await elevation.press('Enter');assert.equal(await elevation.inputValue(),'0','Explicit side placement stays editable');
  await page.evaluate(async()=>{const state=await window.testNode.getState();await window.testNode.setState(state);});assert.equal(await elevation.inputValue(),'0','Authored zero elevation survives state recall');
  await elevation.fill('65');await elevation.press('Enter');await distance.fill(initialDistance);await distance.press('Enter');
  await page.getByRole('button',{name:'Mic B',exact:true}).click();await page.getByLabel('Mic B model',{exact:true}).selectOption('1');await page.getByLabel('Mic B pattern',{exact:true}).selectOption('1');await page.waitForFunction(()=>document.querySelector('.recording-polar')?.dataset.enabled==='true');assert((await page.locator('.polar-positive').getAttribute('d')).length>100);
  if(shots)await page.screenshot({path:pathModule(shots,'Cuero-microphones.png')});
  await page.getByRole('tab',{name:'Compare',exact:true}).click();assert(await page.getByRole('button',{name:'Save recording preset',exact:true}).isVisible());
  await tab('Library').click();await page.getByRole('button',{name:'Save kit',exact:true}).click();await page.waitForFunction(()=>document.querySelector('.work-status').textContent==='Kit saved');
  await tab('Steps').click();await page.getByRole('button',{name:'Drum 1, step 1',exact:true}).click();await page.getByLabel('Timing (ms)',{exact:true}).fill('-6');await page.getByLabel('Timing (ms)',{exact:true}).press('Enter');assert.equal(await page.getByLabel('Timing (ms)',{exact:true}).inputValue(),'-6');
  await tab('MIDI').click();assert(await page.getByRole('button',{name:'Learn controller',exact:true}).isVisible());
  await tab('All').click();const search=page.getByRole('searchbox');await search.fill('FX');assert(await page.locator('.knobs .knob').count()>0);await search.press('Escape');assert.equal(await search.inputValue(),'');
  await search.fill('distance');await page.locator('.search-scope').click();assert(await page.locator('.knob-slot').count()>1);await page.locator('.clear-search').click();
  assert.equal(await page.locator('.paging').count(),0,'All controls scroll without pagination');
  // The main audition pad and editor share the same physical surface charts.
  const mainPad=page.locator('.aim-panel');
  assert.deepEqual(await mainPad.locator('[data-surface]').allTextContents(),['S1','S2','S3']);
  const strikeMap=mainPad.locator('.surface-map');
  const marker=kind=>mainPad.locator('.surface-'+kind).evaluate(el=>['cx','cy'].map(k=>el.getAttribute(k)));
  const originalPoint=await marker('point');
  await strikeMap.scrollIntoViewIfNeeded();
  const strikeBounds=await strikeMap.boundingBox();
  await page.mouse.move(strikeBounds.x+.74*strikeBounds.width,strikeBounds.y+.3*strikeBounds.height);
  assert.equal(await mainPad.locator('.surface-preview').getAttribute('visibility'),'visible');
  const dot=await marker('preview');
  assert.deepEqual(await marker('point'),originalPoint);
  await page.evaluate(()=>{
    const request=window.testNode.editorRequest.bind(window.testNode);
    window.padHits=0;
    window.testNode.editorRequest=(type,payload,...args)=>{
      if(type==='state'&&payload?.key==='handContact')window.padHits++;
      return request(type,payload,...args);
    };
  });
  await search.focus();await page.keyboard.press("Space");
  assert.equal(await page.evaluate(()=>window.padHits),0,"A focused text field keeps Space");
  await search.fill("");await search.blur();
  await page.keyboard.down('Space');await page.keyboard.down('Space');await page.keyboard.up('Space');
  assert.equal(await page.evaluate(()=>window.padHits),1);
  assert.deepEqual(await marker('point'),dot);
  await page.mouse.move(strikeBounds.x+.04*strikeBounds.width,strikeBounds.y+.04*strikeBounds.height);
  assert.equal(await mainPad.locator('.surface-preview').getAttribute('visibility'),'hidden');
  assert.equal(await mainPad.locator('.surface-point.surface-ready').count(),1);
  await page.keyboard.press('Space');
  assert.equal(await page.evaluate(()=>window.padHits),2);
  assert.deepEqual(await marker('point'),dot);
  await page.locator('.stage-canvas canvas').hover();
  await page.keyboard.press('q');
  await page.waitForFunction(()=>Number(document.querySelector('.aim-panel .surface-y').value)<35);
  await page.locator('.piano button[data-midi="50"]').click();
  await page.waitForFunction(()=>Number(document.querySelector('.aim-panel .surface-y').value)>40);
  const pointBefore=[await mainPad.locator('.surface-x').inputValue(),await mainPad.locator('.surface-y').inputValue()];
  const headPath=await mainPad.locator('.surface-outline').getAttribute('d');
  await mainPad.locator('.surface-physical').click();assert.notEqual(await mainPad.locator('.surface-outline').getAttribute('d'),headPath);
  assert.deepEqual([await mainPad.locator('.surface-x').inputValue(),await mainPad.locator('.surface-y').inputValue()],pointBefore);
  await mainPad.locator('.surface-physical').click();await mainPad.locator('[data-surface="2"]').click();const rimPath=await mainPad.locator('.surface-outline').getAttribute('d');assert.notEqual(rimPath,headPath);
  await mainPad.locator('[data-surface="3"]').click();assert.notEqual(await mainPad.locator('.surface-outline').getAttribute('d'),rimPath);await mainPad.locator('[data-surface="1"]').click();
  const modal=page.locator('.execution-editor');
  const open=async note=>{await page.locator(`.piano button[data-midi="${note}"]`).click({modifiers:['Control']});await modal.waitFor({state:'visible'});};
  const field=name=>modal.getByRole('spinbutton',{name:name+' value',exact:true});
  const change=async(name,value)=>{const f=field(name);await f.fill(String(value));await f.press('Enter');};
  const saved=()=>page.evaluate(async()=>{const metadata=await window.testNode.editorRequest('presentation'),values=await window.testNode.getParameterValues(false);return Object.fromEntries(Object.entries(values).filter(([id])=>metadata[id]?.symbol.startsWith('execution_')));});
  const before=await saved();
  await open(48);assert.equal(await field('Palm contact').inputValue(),'20');
  await checkHint(modal.locator('header .cancel'),'Close profile editor');
  await checkVariation(modal);
  await page.mouse.move(0,0);
  await modal.locator('.audition').evaluate(b=>{window.spaceHits=0;b.addEventListener('click',()=>window.spaceHits++);});
  await page.keyboard.down('Space');await page.keyboard.down('Space');await page.keyboard.up('Space');
  assert.equal(await page.evaluate(()=>window.spaceHits),1);
  assert.deepEqual(await saved(),before);
  const velocityFace=await modal.locator('.dial-inner[aria-label="Velocity"]').boundingBox(),palmFace=await modal.locator('.dial-inner[aria-label="Palm contact"]').boundingBox();assert(Math.abs(velocityFace.y-palmFace.y)<1,'Velocity source dropdown reserves the same detail row as adjacent profile controls');
  assert.match(await modal.locator('.affected-count').textContent(),/assignments share/);
  await change('Palm contact',80);await modal.locator('.part').selectOption('1');assert.equal(await field('Palm contact').inputValue(),'80');await modal.locator('.part').selectOption('0');assert.deepEqual(await saved(),before,'Draft editing must not mutate stored parameters');
  await page.evaluate(()=>window.audioProbe.peak=0);await modal.locator('.audition').click();
  await page.waitForFunction(()=>window.audioProbe.peak>1e-6);assert.deepEqual(await saved(),before,'Audition must not write the bank');
  await modal.locator('footer .cancel').click();await open(48);assert.equal(await field('Palm contact').inputValue(),'20');
  await change('Palm contact',65);await modal.locator('.save').click();await modal.waitFor({state:'hidden'});
  await open(48);assert.equal(await field('Palm contact').inputValue(),'65');await modal.locator('footer .cancel').click();
  await open(48);await modal.locator('.profile-mode').click();await modal.locator('.name').fill('Focused palm');
  await modal.locator('.layout-mode').click();await modal.locator('.layout-name').fill('Practice');await change('Palm contact',30);
  await change('Grip amount',80);await modal.getByRole('checkbox',{name:'Close hand',exact:true}).check();await change('Closing time',100);await change('Release time',100);
  await modal.getByRole('slider',{name:'Release curve',exact:true}).press('Home');const linear=await modal.locator('.envelope-line').getAttribute('d');await modal.getByRole('slider',{name:'Release curve',exact:true}).press('End');assert.notEqual(await modal.locator('.envelope-line').getAttribute('d'),linear);
  const graphPath=await modal.locator('.envelope-line').getAttribute('d');assert(graphPath.length>1000&&!graphPath.includes('NaN'));
  assert.deepEqual(await modal.locator('[data-surface]').allTextContents(),['S1','S2','S3']);
  const draftBeforeScene=await saved();
  await page.evaluate(()=>{window.sceneAuditions=[];const request=window.testNode.editorRequest.bind(window.testNode);window.testNode.editorRequest=(kind,data)=>{if(kind==='state'&&data?.key==='executionPreview')window.sceneAuditions.push(data.value.split(' ').map(Number));return request(kind,data);};});
  await modal.locator('.scene').click();await modal.waitFor({state:'hidden'});await page.waitForTimeout(150);await page.evaluate(()=>window.audioProbe.peak=0);
  const sceneCanvas=page.locator('.stage-canvas canvas');await sceneCanvas.scrollIntoViewIfNeeded();const sceneBox=await sceneCanvas.boundingBox(),stageBox=await page.locator('.stage-canvas').boundingBox();let sceneHit;
  for(const v of [.2,.3,.4,.5,.6,.7,.8]){for(const u of [.2,.3,.4,.5,.6,.7,.8]){const x=sceneBox.x+sceneBox.width*u,y=sceneBox.y+sceneBox.height*v;if(x<stageBox.x+2||x>stageBox.x+stageBox.width-2)continue;await page.mouse.click(x,y);await page.waitForTimeout(35);if(await page.evaluate(()=>window.sceneAuditions.length)){sceneHit={x,y};break;}}if(sceneHit)break;}
  assert(sceneHit,'A visible selected drum region must audition the current draft');
  const playedDraft=await page.evaluate(()=>window.sceneAuditions.at(-1));assert.equal(playedDraft[0],0);assert.equal(playedDraft[12],30,'Scene audition preserves edited palm contact');
  await page.waitForFunction(()=>window.audioProbe.peak>1e-6);assert.deepEqual(await saved(),draftBeforeScene);
  const count=await page.evaluate(()=>window.sceneAuditions.length);await page.mouse.move(sceneHit.x,sceneHit.y);await page.mouse.down({button:'middle'});await page.mouse.move(sceneHit.x+20,sceneHit.y+12);await page.mouse.up({button:'middle'});await page.keyboard.down('Shift');await page.mouse.down({button:'middle'});await page.mouse.move(sceneHit.x+30,sceneHit.y+20);await page.mouse.up({button:'middle'});await page.keyboard.up('Shift');await page.mouse.wheel(0,-100);
  assert.equal(await page.evaluate(()=>window.sceneAuditions.length),count);assert.deepEqual(await saved(),draftBeforeScene);
  await page.getByRole('button',{name:'Reset camera',exact:true}).click();await page.locator('.execution-scene-bar button').click();await modal.waitFor({state:'visible'});assert.equal(await field('Palm contact').inputValue(),'30');
  await modal.locator('[data-surface="0"]').click(); // A scene click can legitimately choose rim or shell.
  const initialPosition=[await field('X').inputValue(),await field('Y').inputValue()];
  await modal.locator('.surface-map').scrollIntoViewIfNeeded();const map=await modal.locator('.surface-map').boundingBox();await page.keyboard.down('Shift');await page.mouse.move(map.x+map.width*.5,map.y+map.height*.5);await page.mouse.down();await page.mouse.move(map.x+map.width*.6,map.y+map.height*.4,{steps:4});await page.mouse.up();await page.keyboard.up('Shift');
  assert.deepEqual([await field('X').inputValue(),await field('Y').inputValue()],initialPosition);
  assert(Number(await field('X variation').inputValue())>8);
  await modal.locator('.control-mode').selectOption('2');
  await modal.locator('.execution-scroll').evaluate(el=>el.scrollTop=0);if(shots)await page.screenshot({path:pathModule(shots,'Cuero-execution-desktop.png')});
  await modal.locator('.save').click();await modal.waitFor({state:'hidden'});
  await open(48);assert.equal(await modal.locator('.profile option:checked').textContent(),'Focused palm');assert.equal(await modal.locator('.layout option:checked').textContent(),'Practice');assert.equal(await field('Palm contact').inputValue(),'30');assert.equal(await modal.locator('.control-mode').inputValue(),'2');
  // A rejected copy is atomic and leaves the draft open for correction.
  const copied=await saved();await modal.locator('.profile-mode').click();await modal.locator('.name').fill('Focused palm');await modal.locator('.save').click();assert.match(await modal.locator('.error').textContent(),/already exists/);assert.deepEqual(await saved(),copied);
  await modal.locator('footer .cancel').click();await open(48);assert.equal(await field('Palm contact').inputValue(),'30');await modal.locator('footer .cancel').click();
  await open(51);assert.equal(await field('Palm contact').inputValue(),'70');await modal.locator('footer .cancel').click();
  const recalled=await saved();await page.evaluate(async()=>{const s=await window.testNode.getState();await window.testNode.setState(s);});assert.deepEqual(await saved(),recalled);
  for(const query of ['Finger snap','Slap delay','Execution data','Hand gesture','Room send']){await page.locator('input[type=search]').fill(query);assert.equal(await page.locator('.controls-panel .knob').count(),0,query+' should not be exposed');}
  await open(48);await page.setViewportSize({width:390,height:844});await page.waitForTimeout(100);
  const bounds=await modal.boundingBox();assert(bounds.width<=390&&bounds.x>=0);
  assert(await page.evaluate(()=>document.documentElement.scrollWidth<=innerWidth+1));
  if(shots)await page.screenshot({path:pathModule(shots,'Cuero-execution-phone.png')});
  await modal.locator('footer .cancel').click();
  // Touch hold opens the draft without leaving a pressed key behind.
  await page.evaluate(()=>document.activeElement?.blur());const button=page.locator('.piano button[data-midi="48"]');await button.scrollIntoViewIfNeeded();const touch=await button.boundingBox(),cdp=await page.context().newCDPSession(page);await cdp.send('Input.dispatchTouchEvent',{type:'touchStart',touchPoints:[{x:touch.x+touch.width/2,y:touch.y+touch.height*.8}]});await page.waitForTimeout(600);await modal.waitFor({state:'visible'});await cdp.send('Input.dispatchTouchEvent',{type:'touchEnd',touchPoints:[]});await modal.locator('footer .cancel').click();assert.equal(await page.locator('.piano .held').count(),0);
  // Renderer changes retain the node and the same serialized bank.
  await page.evaluate(()=>window.originalNode=window.testNode);await page.selectOption('#view','native');await page.waitForFunction(()=>document.querySelector('#status').textContent==='Ready');assert(await page.evaluate(()=>window.originalNode===window.testNode));assert.deepEqual(await saved(),recalled);
  await page.setViewportSize({width:1280,height:1100});const nativeCanvas=page.locator('canvas');await nativeCanvas.scrollIntoViewIfNeeded();const nativeBox=await nativeCanvas.boundingBox();
  // C3 center at the native rack's default MIDI-30 scroll offset.
  await page.keyboard.down('Control');await page.mouse.click(nativeBox.x+nativeBox.width*579/1120,nativeBox.y+nativeBox.height*734/800);await page.keyboard.up('Control');await page.waitForTimeout(100);
  if(shots)await page.screenshot({path:pathModule(shots,'Cuero-execution-native.png')});
  await page.keyboard.press('Escape');
  assert.deepEqual(errors,[]);console.log('Cuero browser: draft isolation, audition, shared/copy saves, layout copy, validation, graph, variation, recall, hidden search, phone layout and touch hold passed');
 }catch(error){if(page&&process.env.SCREENSHOT_DIR)await page.screenshot({path:pathModule(process.env.SCREENSHOT_DIR,'Cuero-failure.png'),fullPage:true}).catch(()=>{});throw error;}finally{await browser.close();server.close();}
})().catch(error=>{console.error(error);process.exitCode=1;server.close();});
function pathModule(dir,file){return require('node:path').join(dir,file);}
