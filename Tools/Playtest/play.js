import {createRainSound} from './rainfall.js';
import {view} from './view.js';

const $=id=>document.getElementById(id);
const limit=(n,a,b)=>Math.min(b,Math.max(a,n));
const pad=n=>String(n).padStart(2,'0');
const canvas=$('field'), intro=$('intro'), hud=$('hud'), start=$('start');
const isTouch=()=>matchMedia('(pointer:coarse)').matches;
const sounds={};
let audio,muted=false,ambience,raining=false,active=false;
function rainSound(){ambience?.(!muted&&raining&&active ? .87 : 0)}
function play(name){
  if(muted || !audio || !sounds[name])return;
  const src=audio.createBufferSource();
  const vol=audio.createGain();vol.gain.value=.44;
  src.buffer=sounds[name];src.connect(vol);vol.connect(audio.destination);src.start();
}
async function unlockSound(){
  if(!globalThis.AudioContext||muted)return;
  if(audio){await audio.resume();return}
  audio=new AudioContext();
  ambience=createRainSound(audio);
  await Promise.all(['Shot','Hit','Reload'].map(async n=>{
    const r=await fetch('/Content/AudioPCM/'+n+'.wav');
    sounds[n]=await audio.decodeAudioData(await r.arrayBuffer());
  }));
}
$('sound').onclick=()=>{
  muted=!muted;rainSound();$('sound').classList.toggle('muted',muted);
  $('sound').setAttribute('aria-label',muted?'Ativar som':'Desativar som');
};
$('full').onclick=()=>document.fullscreenElement?document.exitFullscreen():document.documentElement.requestFullscreen();
if(!document.fullscreenEnabled)$('full').hidden=true;

async function setup(){
  const [{instance},world]=await Promise.all([
    WebAssembly.instantiateStreaming(fetch('drill.wasm')),
    view(canvas,f=>$('progress').style.width=f*230+'px')
  ]);
  const game=instance.exports;
  const {plates,boxes,bags}=world.board;
  const keys=new Set();
  const neutral={x:0,y:0,z:0,yaw:0,pitch:0,aim:0,step:0,bob:0,reload:0,recoil:0};
  const hero={...neutral};
  const lobby={...neutral,yaw:-.103,pitch:.082};
  let exploring=false,entered=false,fire=false,scope=false,paused=false,up=0;
  let stickX=0,stickY=0,last=0,raf=0;
  const label=start.querySelector('span');
  const obstacles=[
    [-3.34,10.8,1.12,2.38,2],
    ...boxes.map(([x,y,h])=>[x,y,.45,.425,.735*h]),
    ...bags.map(([x,y])=>[x,y,1.19,.26,.83]),

    [4.76,5.9,.71,1.65,1.2],[-4.65,11.3,.17,.17,8],[4.75,22.3,.14,.14,8],
    [-4.68,24.47,.19,.28,8],[4.34,-5.04,.19,.27,8]
  ];
  function blocked(x,y,z){
    if(!exploring && plates.some(([a,b,c])=>z<c&&Math.abs(a-x)<.43&&Math.abs(b-y)<.43))return true;
    return obstacles.some(([a,b,w,d,h])=>z<h&&Math.abs(a-x)<w+.34&&Math.abs(b-y)<d+.34);
  }
  function display(){
    $('count').textContent=pad(game.hits())+' / '+pad(plates.length);
    $('bars').querySelectorAll('i').forEach((el,i)=>el.classList.toggle('done',i<game.hits()));
    $('timer').textContent=formatTime(game.seconds());
    $('pct').textContent=game.accuracy()+'%';
    $('ammo').querySelector('strong').textContent=pad(game.rounds());
    $('cross').classList.toggle('hit',game.hitLeft()>0);
    $('cross').classList.toggle('aim',hero.aim>.7);
    $('feedback').textContent=game.reloadLeft()>0?'RECARREGANDO':game.rounds()?'':'[R]  RECARREGAR';
  }
  function formatTime(t){return pad(Math.floor(t/60))+':'+pad(Math.floor(t%60))+'.'+pad(Math.floor(t*100)%100)}
  function reset(){
    game.reset(plates.length);
    world.training(!exploring);
    world.showWeapon(!exploring);
    hud.classList.toggle("tour",exploring);
    Object.assign(hero,neutral);
    fire=scope=false;
    stickX=stickY=up=0;
    keys.clear();
    display();
  }
  function action(){
    if(exploring||!active||!game.tryFire())return;
    play('Shot');
    hero.recoil=1;
    if(world.shoot()){game.hit();play('Hit')}
    display();
    if(game.finished())menu(true);
  }
  function reload(){if(active&&game.reload()){fire=false;play('Reload');display()}}
  function look(dx,dy){
    const scale=.0022*(1-hero.aim*.48);
    hero.yaw+=dx*scale;
    hero.pitch=limit(hero.pitch-dy*scale,-1.49,1.49);
  }
  function step(dt){
    game.advance(dt);
    hero.recoil*=Math.exp(-dt*17);
    if(fire)action();
    if(!active)return;
    hero.reload=game.reloadLeft();
    hero.aim+=((scope&&!hero.reload?1:0)-hero.aim)*(1-Math.exp(-dt*18));
    const a=(keys.has('KeyD')?1:0)-(keys.has('KeyA')?1:0)+stickX;
    const b=(keys.has('KeyW')?1:0)-(keys.has('KeyS')?1:0)+stickY;
    const length=Math.hypot(a,b);
    if(length>0){
      if(!exploring)game.start();
      const speed=scope?2.15:keys.has('ShiftLeft')&&!fire&&!hero.reload?6.35:3.95;
      const dist=speed*dt/Math.max(1,length);
      const c=Math.cos(hero.yaw),s=Math.sin(hero.yaw);
      const x=limit(hero.x+dist*(a*c+b*s),-4.56,4.56);
      const y=limit(hero.y+dist*(b*c-a*s),-5.25,33.82);
      if(!blocked(x,hero.y,hero.z))hero.x=x;
      if(!blocked(hero.x,y,hero.z))hero.y=y;
      hero.step+=dist*length*2.9;
    }
    hero.bob=length>0&&!hero.z?1-hero.aim:0;
    up-=9.81*dt;
    hero.z=Math.max(0,hero.z+up*dt);
    if(!hero.z)up=0;
  }
  function tick(t){
    if(!active)return;
    const elapsed=limit((t-last)*.001,0,.65);last=t;
    let dt=elapsed;
    while(dt>0&&active){
      const part=Math.min(.022,dt);
      step(part);
      dt-=part;
    }
    if(active){
      if(raining&&!muted)ambience?.setListener(hero.x,hero.y,hero.yaw);
      display();world.frame(hero,elapsed);raf=requestAnimationFrame(tick);
    }
  }
  function menu(win=false){
    if(!active)return;
    active=false;rainSound();cancelAnimationFrame(raf);
    fire=scope=false;
    keys.clear();stickX=stickY=0;
    $('joy').firstElementChild.style.transform='';
    if(document.pointerLockElement)document.exitPointerLock();
    intro.hidden=false;hud.hidden=true;
    paused=!win;
    $('tour').textContent=exploring?'INICIAR TREINO  »':'EXPLORAR A VILA  ↗';
    label.textContent=win?'JOGAR DE NOVO':'CONTINUAR';
    $('brief').textContent=win?
      'Treino concluído em '+formatTime(game.seconds())+' com '+game.accuracy()+'% de precisão.':
      'Treino pausado. Restam '+(plates.length-game.hits())+' de '+plates.length+' alvos.';
    if(exploring)$('brief').textContent='Exploração pausada. Use a mira para ver detalhes de perto.';
    world.resize();
    world.frame(win?lobby:hero);
  }
  function launch(){
    if(start.disabled||active)return;
    if(!paused){reset();hero.pitch=.059;hero.yaw=-.048;}
    active=entered=true;
    intro.hidden=true;hud.hidden=false;
    world.resize();world.frame(hero);
    unlockSound().then(rainSound).catch(console.warn);
    if(!isTouch()){
      canvas.requestPointerLock?.()?.catch(()=>{$('caption').textContent='MOUSE  MIRAR   •   ESC  PAUSAR'});
    }
    last=performance.now();raf=requestAnimationFrame(tick);
  }
  start.onclick=launch;
  function weatherIcon(){
    $('rain').setAttribute('aria-pressed',String(raining));
    $('rain').title=(raining?'Parar chuva':'Chuva')+' (C)';
    rainSound();
  }
  $('rain').onclick=()=>{
    raining=!raining;
    world.setRain(raining,!active);
    $('light').style.color='';
    weatherIcon();
    world.frame(active||paused?hero:lobby);
  };
  $('light').onclick=()=>{
    raining=false;
    weatherIcon();
    $('light').style.color=world.lighting()?'#ffbd37':'';
    world.frame(active||paused?hero:lobby);
  };
  $('tour').onclick=()=>{paused=false;exploring=!exploring;launch()};
  document.addEventListener('pointerlockchange',()=>{
    if(!document.pointerLockElement&&active)menu();
  });
  window.addEventListener('blur',()=>menu());
  document.addEventListener('visibilitychange',()=>{if(document.hidden)menu()});
  document.addEventListener('keydown',e=>{
    if(e.repeat)return;
    if(e.code==='KeyC')$('rain').click();
    if(e.code==='KeyL')$('light').click();
    if(!active){
      if((e.code==='Enter'||(e.code==='KeyF'&&entered))&&!start.disabled){
        e.preventDefault();if(e.code==='KeyF'){paused=false;exploring=false;}launch();
      }return;
    }
    keys.add(e.code);
    if(e.code==='Escape')menu();
    if(e.code==='Space'&&hero.z===0){if(!exploring)game.start();up=3.75}
    if(e.code==='KeyR')reload();
    if(e.code==='KeyF'){exploring=false;reset();world.frame(hero)}
    if(e.code==='KeyH'){
      exploring=!exploring;
      fire=scope=false;
      game.reset(plates.length);
      world.training(!exploring);
      world.showWeapon(!exploring);
      hud.classList.toggle('tour',exploring);
    }
  });
  document.addEventListener('keyup',e=>keys.delete(e.code));
  document.addEventListener('contextmenu',e=>e.preventDefault());
  document.addEventListener('mousemove',e=>{if(active&&!isTouch())look(e.movementX,e.movementY)});
  canvas.addEventListener('mousedown',e=>{
    if(!active||isTouch())return;
    if(e.button===0){fire=true;action()}
    if(e.button===2)scope=true;
  });
  window.addEventListener('mouseup',e=>{if(!e.button)fire=false;if(e.button===2)scope=false});
  let finger=null;
  canvas.onpointerdown=e=>{
    if(e.pointerType!=='touch'||!active)return;
    finger=[e.clientX,e.clientY];canvas.setPointerCapture(e.pointerId);
  };
  canvas.onpointermove=e=>{
    if(!finger||!active||e.pointerType!=='touch')return;
    look((e.clientX-finger[0])*2,(e.clientY-finger[1])*2);
    finger=[e.clientX,e.clientY];
  };
  canvas.onpointerup=canvas.onpointercancel=()=>finger=null;
  $('mag').onclick=reload;$('pause').onclick=()=>menu();
  $('fire').onpointerdown=e=>{e.currentTarget.setPointerCapture(e.pointerId);fire=true;action()};
  $('fire').onpointerup=$('fire').onpointercancel=()=>fire=false;
  $('zoom').onclick=()=>scope=!scope;
  const joy=$('joy');
  joy.onpointerdown=e=>{joy.setPointerCapture(e.pointerId);joy.onpointermove(e)};
  joy.onpointermove=e=>{
    if(!joy.hasPointerCapture(e.pointerId))return;
    const rect=joy.getBoundingClientRect();
    const x=e.clientX-rect.left-rect.width/2,y=e.clientY-rect.top-rect.height/2;
    const mag=Math.max(31,Math.hypot(x,y));
    stickX=x/mag;stickY=-y/mag;
    joy.firstElementChild.style.transform='translate('+31*stickX+'px,'+(-31*stickY)+'px)';
  };
  joy.onpointerup=joy.onpointercancel=()=>{stickX=stickY=0;joy.firstElementChild.style.transform=''};
  window.onresize=()=>{world.resize();world.frame(active||paused?hero:lobby)};
  $('bars').innerHTML='<i></i>'.repeat(plates.length);
  $('ammo').innerHTML='<strong>12</strong> / 12';
  world.training(false);
  world.frame(lobby);
  $('tour').hidden=false;
  $('progress').hidden=true;
  label.textContent='INICIAR TREINO';
  $('rain').disabled=false;
  start.disabled=false;
}
setup().catch(err=>{
  console.error(err);
  $('brief').textContent='Não foi possível abrir a cena. Use um navegador atualizado com WebGL 2.';
  $('start').disabled=false;$('start').textContent='TENTAR DE NOVO';$('start').onclick=()=>location.reload();
});
