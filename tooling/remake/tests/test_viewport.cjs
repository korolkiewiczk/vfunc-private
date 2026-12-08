// Fast presentation regression: real adapters against a small DOM fixture.
const fs = require('node:fs');
const path = require('node:path');
const vm = require('node:vm');
const assert = require('node:assert/strict');
const root = path.resolve(__dirname, '../../..');
const built = process.argv.includes('--built');
const source = fs.readFileSync(path.join(root, 'tooling/remake/site/viewport.js'), 'utf8');
const pure = vm.createContext({});
vm.runInContext(source, pure);
assert.equal(pure.gameViewport(320,200,1536,960,false).scale,4);
assert.equal(pure.gameViewport(320,200,3072,1728,false).scale,8);
assert.equal(pure.gameViewport(320,200,1920,1200,true).scale,6);
assert.equal(pure.gameViewport(320,200,2560,1440,true).scale,7.2);
assert.equal(pure.gameViewport(800,600,1920,1200,true).width,1600);
assert.equal(pure.gameViewport(320,200,240,500,false).height,150);

(async () => {
for (const project of ['dash','maniac2','mazewars','sticksoldiers']) {
  const listeners = new Map(), sizes = [];
  const element = id => ({id, style:{setProperty(k,v){this[k]=v;}},clientWidth:1920,clientHeight:1200,
    width:640,height:480,disabled:true,hidden:false,textContent:'',
    getBoundingClientRect(){return {top:190,left:0,width:1920,height:1200};},
    getContext(){return {};},focus(){},addEventListener(key,fn){listeners.set(id+key,fn);},
    async requestFullscreen(){document.fullscreenElement=this;}});
  const elements = Object.fromEntries(['canvas','player','stage','start','status','fullscreen-status','main'].map(id=>[id,element(id)]));
  const document = {fullscreenElement:null,body:{classList:{add(){},remove(){}}},
    getElementById(id){assert.ok(elements[id],`Removed element accessed: ${id}`);return elements[id];},
    querySelector(selector){return this.getElementById(selector.replace('#',''));},
    addEventListener(key,fn){listeners.set('document'+key,fn);},
    async exitFullscreen(){this.fullscreenElement=null;}};
  const context = vm.createContext({document,innerWidth:1920,innerHeight:1200,scrollY:0,devicePixelRatio:1,
    console, getComputedStyle:()=>({paddingLeft:'16',paddingRight:'16'}),
    setTimeout:fn=>fn(),localStorage:{getItem:()=>null},
    addEventListener:(key,fn)=>listeners.set('window'+key,fn)});
  context.window=context;
  let adapter=fs.readFileSync(path.join(root,project+'-sdl3/web/game-adapter.js'),'utf8');
  if (built) {
    const html=fs.readFileSync(path.join(root,project+'-sdl3/build/web-release/index.html'),'utf8');
    adapter=[...html.matchAll(/<script>([\s\S]*?)<\/script>/g)].map(match=>match[1]).join('\n');
    assert.ok(adapter.includes('fitGameCanvas'),project+': built presentation helper');
  }
  adapter=adapter.replace(/\/\/ #if GAME_DIAGNOSTICS\s*\n([\s\S]*?)\/\/ #endif[^\n]*/g,
    (_,body)=>body.split('// #else')[1]||'');
  vm.runInContext((built?'':source)+'\n'+adapter,context);
  context.Module.callMain=()=>{};
  context.Module._mw_resize_output=(w,h,native)=>sizes.push([w,h,native]);
  context.Module._ss_display=(scale,w,h)=>sizes.push([scale,w,h]);
  context.Module._ss_set_display_mode=()=>{};
  context.Module.onRuntimeInitialized();
  const start = elements.start.onclick || listeners.get('startclick');
  start();
  assert.equal(document.fullscreenElement,null,project+': starts windowed');
  const windowSize=[elements.canvas.style.width,elements.canvas.style.height];
  if(project==='dash'||project==='maniac2') assert.deepEqual(windowSize,['1280px','800px']);
  if(project==='mazewars') assert.deepEqual(sizes.at(-1),[640,480,0]);
  if(project==='sticksoldiers') assert.deepEqual(windowSize,['800px','600px']);
  document.fullscreenElement=elements.player;
  listeners.get('documentfullscreenchange')();
  if(project==='mazewars') assert.deepEqual(sizes.at(-1),[640,480,0]);
  else assert.deepEqual([elements.canvas.style.width,elements.canvas.style.height],
    project==='sticksoldiers'?['1600px','1200px']:['1920px','1200px']);
  document.fullscreenElement=null;
  listeners.get('documentfullscreenchange')();
  assert.deepEqual([elements.canvas.style.width,elements.canvas.style.height],windowSize);
  if(project==='mazewars') {
    let preset=[640,480];
    let desktop=false;
    context.Module._mw_desktop_resolution=()=>Number(desktop);
    context.Module._mw_native_width=()=>preset[0];
    context.Module._mw_native_height=()=>preset[1];
    await context.fullscreen(false);
    assert.deepEqual(sizes.at(-1),[640,480,0]);
    assert.deepEqual([elements.canvas.style.width,elements.canvas.style.height],['1600px','1200px']);
    context.devicePixelRatio=2;
    listeners.get('windowresize')();
    assert.deepEqual(sizes.at(-1),[640,480,0]);
    context.devicePixelRatio=1;
    preset=[320,200];
    listeners.get('windowresize')();
    assert.deepEqual(sizes.at(-1),[320,200,0]);
    assert.deepEqual([elements.canvas.style.width,elements.canvas.style.height],['1920px','1200px']);
    await context.fullscreen();
    assert.equal(document.fullscreenElement,null);
    assert.deepEqual(sizes.at(-1),[320,200,0]);
    desktop=true;
    context.mwResolutionChanged();
    assert.deepEqual(sizes.at(-1),[320,200,0], 'Desktop preserves the windowed preset');
    elements.player.clientHeight=1080;
    context.devicePixelRatio=2;
    await context.fullscreen();
    assert.deepEqual(sizes.at(-1),[3840,2160,1], 'Desktop uses full physical resolution');
    assert.deepEqual([elements.canvas.style.width,elements.canvas.style.height],['1920px','1080px']);
    desktop=false;
    context.mwResolutionChanged();
    assert.equal(document.fullscreenElement,elements.player);
    assert.deepEqual(sizes.at(-1),[320,200,0], 'Preset selection restores a fixed buffer in fullscreen');
    desktop=true;
    context.mwResolutionChanged();
    assert.deepEqual(sizes.at(-1),[3840,2160,1], 'Desktop selection applies without toggling fullscreen');
    document.fullscreenElement=null;
    listeners.get('documentfullscreenchange')();
    assert.deepEqual(sizes.at(-1),[320,200,0], 'Browser Escape restores the windowed preset');
    context.devicePixelRatio=1;
    await context.fullscreen();
    assert.deepEqual(sizes.at(-1),[1920,1080,1], 'Desktop preference survives Escape and DPI changes');
    await context.fullscreen();
    desktop=false;
    context.mwResolutionChanged();
    elements.player.clientHeight=1200;
    await context.fullscreen();
    assert.equal(document.fullscreenElement,elements.player);
    assert.deepEqual(sizes.at(-1),[320,200,0]);
    await context.fullscreen();
    assert.equal(document.fullscreenElement,null);
    assert.deepEqual(sizes.at(-1),[320,200,0]);
  }
  if(project==='sticksoldiers') {
    await context.fullscreen();
    assert.deepEqual(sizes.at(-1),[2,1920,1200]);
    assert.equal(elements.canvas.style.imageRendering,'auto');
    await context.fullscreen();
    assert.deepEqual(sizes.at(-1),[1,1920,1200]);
    await context.fullscreen();
    assert.equal(document.fullscreenElement,null);
    assert.deepEqual([elements.canvas.style.width,elements.canvas.style.height],windowSize);
  }
  context.innerWidth=900;context.innerHeight=700;
  listeners.get('windowresize')();
  if(project==='dash'||project==='maniac2') assert.equal(elements.canvas.style.width,'640px');
  if(project==='mazewars') {
    context.devicePixelRatio=2;
    listeners.get('windowresize')();
    assert.deepEqual(sizes.at(-1),[320,200,0]);
  }
  context.Module.onExit(0);
  console.log(project+': window, fullscreen, restore, resize and exit PASS');
}
})().catch(error=>{console.error(error);process.exitCode=1;});
