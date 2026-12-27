import {createRainSound} from './rainfall.js';
import {footsteps,gunshots,movementClips} from './foley.js';
import {makeCampus,wayfinding} from './campus.js';
import {view} from './view.js';
import {training,stages,skies,tasks,metals,guns,timer,career} from './training.js';

const $=id=>document.getElementById(id);
const limit=(x,a,b)=>Math.min(b,Math.max(a,x));
const pad=n=>String(n).padStart(2,'0');
const canvas=$('field'), intro=$('intro'), hud=$('hud'), start=$('start');
const isTouch=()=>matchMedia('(pointer:coarse)').matches;
const clips={}, keys=new Set();
const impactClips=['Stone','Metal','Glass','Wood','Leaf','Earth','Rubber','Cloth','Water'].map(n=>'Impact'+n);
const activeImpacts=new Map();
const reloadClips=['Reload07','Reload09','Reload12'];
let handlingSound;
let audio,muted=false,ambience,voice,active=false,paused=false,raf=0;
const gait=footsteps(sound);
let speakingUntil=0,volume=-1,wet=false;
const lines=[
  'Acerte as seis placas laranja da vila.',
  'Acompanhe cada placa com a mira.',
  'Abra as portas e encontre duas placas em cada salão.',
  'Salte, escale e deslize sob a última estrutura.',
  'Confira o vento e a queda antes de disparar.',
  'Use as caixas para se proteger das rajadas.',
  'Escolha a arma, ajuste a mira e teste o silenciador.'
];
async function unlock(){
  if(muted||!window.AudioContext)return;
  if(audio){await audio.resume();return}
  audio=new AudioContext();
  ambience=createRainSound(audio,clips);
  await Promise.all([...gunshots,...movementClips,...reloadClips,...impactClips,'ArmorHit','KnifeSwing','Medkit','GrenadeThrow','GrenadeBlast','GrenadeBounce','TireLeak','GlassBreak','RainEaves','RainLeaves','ThreadOn','ThreadOff','Shot','Hit','Thunder','Clear','Final','Retry',...stages.slice(0,7).map((_,i)=>'Brief'+i)].map(async n=>{
    const response=await fetch('/Content/AudioPCM/'+n+'.wav');
    clips[n]=await audio.decodeAudioData(await response.arrayBuffer());
  }));
}
function sound(name,gain=.45,rate=1,pan=0,muffled=false,offset=0,delay=0,position){
  if(!audio||muted||!clips[name])return;
  const src=audio.createBufferSource();
  const vol=audio.createGain();vol.gain.value=gain;
  src.buffer=clips[name];src.playbackRate.value=rate;
  let output=src;
  if(muffled){
    const cut=audio.createBiquadFilter();
    cut.type='lowpass';cut.frequency.value=1750;cut.Q.value=-2;
    output.connect(cut);output=cut;
  }
  if((pan||position)&&audio.createStereoPanner){
    const stereo=audio.createStereoPanner();stereo.pan.value=pan;
    if(position){position.pan=stereo.pan;position.level=vol.gain}
    output.connect(stereo);output=stereo;
  }
  output.connect(vol);vol.connect(audio.destination);src.start(delay?audio.currentTime+delay:0,offset);return src;
}
function radio(name){
  if(voice)voice.stop();
  voice=sound(name,.84);
}
function stopImpacts(){
  for(const voice of activeImpacts.keys())voice.stop();
  activeImpacts.clear();
}
function trackDamage(x,y,yaw){
  for(const p of activeImpacts.values()){
    if(!p?.pan)continue;
    const dx=p.x-x,dy=p.y-y,d=Math.hypot(dx,dy);
    const bearing=(Math.cos(yaw)*dx-Math.sin(yaw)*dy)/Math.max(.4,d);
    p.pan.setTargetAtTime(.82*bearing,audio.currentTime,.045);
    p.level.setTargetAtTime(.78/(1+.085*d),audio.currentTime,.055);
  }
}
function impactSound(kind,hit,target,wet,damage){
  // Let the local report lead the sound returning from the struck surface.
  const name=damage==='tire'?'TireLeak':damage==='glass'?'GlassBreak':
    'Impact'+kind[0].toUpperCase()+kind.slice(1);
  const distance=hit.distance;
  const gain=(target>=0 ? .38 : damage ? .78 : .72)/(1+.085*distance);
  const rate=damage?1+(Math.random()-.5)*.04:(1+(Math.random()-.5)*.13)*(1-.055*wet);
  const delay=.034+distance/343;
  const position=damage?{x:hit.point.x,y:-hit.point.z}:null;
  const source=sound(name,gain,rate,0,distance>42,0,delay,position);
  if(source){
    activeImpacts.set(source,position);
    source.onended=()=>activeImpacts.delete(source);
  }
}
function stopHandling(){
  handlingSound?.stop();
  handlingSound=null;
}
function quiet(){
  stopImpacts();stopHandling();
  volume=0;
  ambience?.(0);
  if(voice)voice.stop();voice=null;
}
$('sound').onclick=()=>{
  muted=!muted;if(muted)quiet();
  $('sound').classList.toggle('muted',muted);
  $('sound').setAttribute('aria-label',muted?'Ativar som':'Desativar som');
};
$('full').onclick=()=>document.fullscreenElement?document.exitFullscreen():document.documentElement.requestFullscreen();
if(!document.fullscreenEnabled)$('full').hidden=true;
$('guide').onclick=()=>$('manual').showModal();
$('close').onclick=()=>$('manual').close();

async function setup(){
  const [{core,read},world]=await Promise.all([
    training(),view(canvas,f=>$('progress').style.width=f*230+'px')
  ]);
  let storage;
  try{storage=localStorage}catch{}
  const book=career(storage);
  let selected=6,climate=0,raining=false,ended=false,fire=false,scope=false;
  let yaw=0,pitch=0,aim=0,step=0,bob=0,stickX=0,stickY=0,last=0;
  let p,session=0,zoom=1,wheel=0,lastWheel=0,previewFrame=0;
  let resumePanel=false,hitAngle=0;
  let notice='',noticeUntil=0,armorFlash=0;
  const campus=makeCampus(travel,choose,toggleKit,world.portraits);
  const zoomLabel=()=>String(Math.round(p.zoom*100)/100).replace('.',',')+'×';
  const label=start.querySelector('span');
  const titles=[['HELLISH','FRONTIER'],['ALVOS','MÓVEIS'],['INCURSÃO','URBANA'],['PISTA DE','OBSTÁCULOS'],['TIRO DE','PRECISÃO'],['ARENA DE','COMBATE'],['HELLISH','FRONTIER'],['PRAÇA','CENTRAL']];
  const say=(a,b)=>$('headline').innerHTML=a+'<br><span>'+b+'</span>';
  const buttons=stages.slice(0,7).map(([name],i)=>{
    const btn=document.createElement('button');
    btn.innerHTML='<small>'+pad(i+1)+'</small><strong>'+name+'</strong><span></span>';
    btn.style.setProperty('--photo','url("/Field/Textures/Preview'+i+'.png?map=4")');
    btn.onclick=()=>select(i);
    $('stages').append(btn);
    return btn;
  });
  function deck(){
    $('passed').textContent=book.complete+' / 6';
    $('graduation').textContent=book.complete===6?'CIRCUITO CONCLUÍDO':'CIRCUITO DE TREINO';
    for(const [i,b] of buttons.entries()){
      b.setAttribute('aria-current',i===selected?'true':'false');
      const best=book.records[i];
      b.querySelector('span').textContent=best?'★'.repeat(best.medal):'';
      b.title=stages[i][1]+(best?' • '+metals[best.medal]+' • '+best.score+' pts':'');
    }
    const best=book.records[selected];
    $('best').textContent=best?'★ '+metals[best.medal].toUpperCase()+'   /   '+best.score+' PTS   /   '+timer(best.seconds):'';
    $('settings').hidden=selected!==6&&!paused;
    for(const button of $('settings').querySelectorAll('button'))button.disabled=paused&&busy();
    $('settings').classList.toggle('complete',selected===6);
    for(const id of ['loadout','kit','kitTitle','weaponTitle'])$(id).hidden=selected!==6;
    campus.update(p,yaw);
    $('gun').textContent='G   '+(selected===6?guns[p.gun].split('•')[0]:guns[p.gun]);
    $('gun').title='Trocar arma (G)';
    $('scope').textContent='V   '+(p.optic?'Óptica avançada':'Óptica padrão')+' • '+zoomLabel();
    $('suppress').textContent='B   Silenciador '+(p.quiet?'ligado':'desligado');
  }
  function clearInput(){
    fire=scope=false;wheel=0;keys.clear();stickX=stickY=0;
    $('joy').firstElementChild.style.transform='';
  }
  function render(dt=0){
    world.frame({...p,yaw,pitch,aim,bob,step,zoom},dt);
    if(activeImpacts.size)trackDamage(p.x,p.y,yaw);
    const mix=world.climateState();
    wet=mix.rain>.2;
    const level=active&&!muted?Math.round(10*mix.rain)*.087:0;
    if(ambience&&level!==volume){ambience(level);volume=level}
    if(level)ambience?.setListener(p.x,p.y,yaw,mix.drips,p.stage===0);
    if(active&&mix.thunder)sound('Thunder',.96);
  }
  function sector(){
    selected=p.stage;
    hud.classList.toggle('tour',!!p.tour);hud.classList.toggle('track',selected===3);
    hud.classList.toggle('plaza',selected===7);
    $('bars').innerHTML='<i></i>'.repeat(p.goal);
    $('tour').textContent=p.tour?'VOLTAR AO TREINO  »':'EXPLORAR A VILA  ↗';
  }
  function reset(i,tour=false){
    ++session;cancelAnimationFrame(previewFrame);stopImpacts();stopHandling();clearInput();gait.reset();
    $('continue').hidden=true;
    selected=i;core.begin(i,+tour);core.equip(...book.gear);core.kit(book.kit);
    noticeUntil=armorFlash=0;
    p=read();zoom=p.zoom;ended=paused=false;
    yaw=0;pitch=0;bob=step=aim=0;
    sector();
    world.location(i);
    display();
  }
  function select(i){
    quiet();reset(i);deck();
    say(...titles[i]);
    $('location').textContent='SERRA DO SINO  //  '+(i===6?'ARSENAL':i===7?'PRAÇA CENTRAL':pad(i+1)+'  '+stages[i][0].toUpperCase());
    $('brief').textContent=stages[i][2];
    label.textContent=i===0?'INICIAR TREINO':i===6?'ENTRAR NO ARSENAL':i===7?'ENTRAR NA PRAÇA':'INICIAR PROVA';
    yaw=i===0?-.096:i===2?-.08:0;
    pitch=i===0?.065:i===6?-.1:0;
    buttons[i]?.scrollIntoView({block:'nearest',inline:'nearest'});
    render();
  }
  function instruct(){
    const id=session;
    if(voice)voice.stop();
    unlock().then(()=>{
      if(id===session&&active&&!p.tour&&p.stage<7)radio('Brief'+p.stage);
    }).catch(console.warn);
    speakingUntil=p.stage<7?performance.now()+5500:0;
  }
  function begin(i,tour=false){
    reset(i,tour);
    if(i===0){yaw=-.048;pitch=.059}
    instruct();
  }
  function launch(i=selected,tour=false,resume=false){
    if(start.disabled||active)return;
    cancelAnimationFrame(previewFrame);
    active=true;intro.hidden=true;hud.hidden=false;
    if(!resume)begin(i,tour);else{paused=false;unlock().catch(console.warn)}
    world.resize();display();render();
    if(!isTouch())canvas.requestPointerLock?.()?.catch(()=>{$('caption').textContent='ARRASTE PARA MIRAR   •   ESC  PAUSAR'});
    last=performance.now();raf=requestAnimationFrame(tick);
  }
  function stop(done=false){
    if(!active)return;
    active=false;ended=done;paused=!done;quiet();cancelAnimationFrame(raf);clearInput();
    if(document.pointerLockElement)document.exitPointerLock();
    intro.hidden=false;hud.hidden=true;
    const won=p.status===1,already=book.complete===6;
    $('continue').hidden=!won;
    const record=won&&book.finish(p);
    const graduation=won&&!already&&book.complete===6;
    if(done){
      const title=graduation?['TREINO','CONCLUÍDO']:won?['MEDALHA DE',metals[p.medal].toUpperCase()]:['TENTE','DE NOVO'];
      say(...title);
      $('location').textContent=stages[p.stage][1].toUpperCase()+'  //  '+(record?'NOVO RECORDE':won?'CONCLUÍDA':'SIMULAÇÃO ENCERRADA');
      $('brief').textContent=p.score+' pontos   •   '+timer(p.seconds)+(p.stage===3?'':'   •   '+p.accuracy+'% de precisão')+(graduation?'   •   6 de 6 provas concluídas!':'');
      label.textContent=won?(p.stage===5?'IR AO ARSENAL':'PRÓXIMA PROVA'):'TENTAR DE NOVO';
      $('tour').textContent='REPETIR PROVA  ↻';
      radio(graduation?'Final':won?'Clear':'Retry');
    }else{
      say(...titles[p.stage]);
      $('location').textContent='SERRA DO SINO  //  PAUSA';
      $('brief').textContent=p.tour?'Exploração pausada.':stages[p.stage][2];
      label.textContent='CONTINUAR';
    }
    deck();world.resize();render();
  }
  function continueRoute(){
    if(!ended||p.status!==1)return;
    core.resume();p=read();ended=false;launch(selected,false,true);
  }
  $('continue').onclick=continueRoute;
  function openPanel(id){
    if(resumePanel||$('manual').open||$('atlas').open||$('rack').open)return;
    resumePanel=active;
    if(active)stop();
    campus.update(p,yaw);
    $(id).showModal();
  }
  function closePanel(){
    $('atlas').close();$('rack').close();
    if(resumePanel)launch(selected,false,true);
    resumePanel=false;
  }
  for(const panel of [$('atlas'),$('rack')]){
    panel.querySelector('header button').onclick=closePanel;
    panel.oncancel=e=>{e.preventDefault();closePanel()};
    panel.onclick=e=>{
      if(e.target!==panel)return;
      const r=panel.getBoundingClientRect();
      if(e.clientX<r.left||e.clientX>r.right||e.clientY<r.top||e.clientY>r.bottom)closePanel();
    };
  }
  function travel(i){
    const playing=resumePanel;
    resumePanel=false;
    closePanel();
    if(playing&&i===selected)launch(selected,false,true);
    else if(playing)launch(i);
    else select(i);
  }
  function choose(gun){
    if(busy())return;
    if(p.gun!==gun)equipment(0,gun);
  }
  $('ready').onclick=closePanel;
  function toggleKit(bit){
    if(selected!==6||busy())return;
    core.kit(p.kit^bit);
    p=read();
    book.setKit(p.kit);
    noticeUntil=0;
    deck();display();
  }
  function useTool(heal){
    if(!active||busy()||p.tour||p.stage===3)return;
    const equipped=p.kit&(heal?4:2);
    if(!equipped||!(heal?core.heal():core.knife())){
      notice=!equipped?(heal?'Kit médico fora da mochila':'Faca fora da mochila'):
        !heal?'Aguarde um instante':p.stage!==5?'Use o kit na arena':
        !p.meds?'Kit já usado':p.health>=100?'Vida cheia':'Aguarde um instante';
      noticeUntil=performance.now()+1400;
      return;
    }
    fire=scope=false;wheel=0;noticeUntil=0;
    p=read();syncHandlingSound();display();
  }
  function throwGrenade(){
    if(!active||busy()||p.tour||p.stage===3)return;
    if(!core.toss(yaw,pitch)){
      notice=!(p.kit&8)?'Equipe a granada no arsenal':p.stage!==5?'Granada disponível na arena':
        !p.grenades?'Granada já usada':'Aguarde um instante';
      noticeUntil=performance.now()+1400;
      return;
    }
    fire=scope=false;wheel=0;noticeUntil=0;
    p=read();syncHandlingSound();display();
  }
  $('toss').onclick=throwGrenade;
  $('slash').onclick=()=>useTool(false);
  $('heal').onclick=()=>useTool(true);
  $('map').onclick=$('fieldMap').onclick=()=>openPanel('atlas');
  const busy=()=>!!(p.reload||p.attach||p.slash||p.heal||p.toss);
  const variable=()=>scope&&!p.tour&&p.stage!==3&&p.gun!==1&&!busy();
  function adjustZoom(delta){
    if(!active||!variable())return;
    core.adjustZoom(delta);
    p=read();display();
  }
  function syncHandlingSound(){
    if(!busy()){stopHandling();return}
    if(handlingSound||!active)return;
    const clip=p.toss?'GrenadeThrow':p.slash?'KnifeSwing':p.heal?'Medkit':p.reload?reloadClips[p.gun]:p.quiet?'ThreadOff':'ThreadOn';
    // Start on the matching frame, including when resuming after a pause.
    if(!clips[clip])return;
    const elapsed=p.toss ? .70-p.toss : p.slash ? .55-p.slash : p.heal ? 1.2-p.heal : clips[clip].duration-(p.reload||p.attach);
    const offset=Math.max(0,elapsed);
    handlingSound=sound(clip,p.reload?.62:.5,1,-.08,false,offset);
  }
  function handlePart(thread){
    if(!active||busy()||p.tour||p.stage===3)return;
    if(thread)core.toggleSuppressor();else core.mag();
    p=read();
    if(!busy())return;
    fire=false;wheel=0;
    syncHandlingSound();display();
  }
  // Menu selections are saved immediately. Preview the same animation
  // without advancing a paused match or starting a round.
  function previewThread(){
    const begin=performance.now();
    function draw(t){
      const attach=Math.max(0,1.15-(t-begin)*.001);
      world.frame({...p,attach,quiet:attach?+!p.quiet:p.quiet,yaw,pitch,aim:0,bob:0,step},0);
      if(attach)previewFrame=requestAnimationFrame(draw);
    }
    draw(begin);
  }
  function equipment(type,choice){
    if((active||paused)&&busy())return;
    if(active&&type===2){handlePart(true);return}
    const gear=[p.gun,p.optic,p.quiet];
    gear[type]=choice??(gear[type]+1)%(type===0?3:2);
    book.equip(...gear);core.equip(...gear);p=read();zoom=p.zoom;wheel=0;
    cancelAnimationFrame(previewFrame);
    if(!active)deck();
    display();
    if(!active&&type===2&&!busy()&&!p.tour&&p.stage!==3)previewThread();
    else render();
  }
  function action(){
    if(!active||!core.shoot())return;
    const gain=[.53,.44,.62][p.gun]*(p.quiet?.25:1);
    sound(gunshots[p.gun],gain,(p.quiet?.91:1)+.04*(Math.random()-.5),0,!!p.quiet);
    const index=world.shoot(core,impactSound);
    if(index>=0){core.contact(index);sound('Hit',.54)}
    p=read();display();
    if(p.status)stop(true);
  }
  function reload(){handlePart(false)}
  function display(){
    const course=p.stage===3, bots=p.stage===5, arsenal=p.stage===6, plaza=p.stage===7;
    $('bearing').hidden=!bots||p.damage<=0;
    if(bots&&p.damage>0)$('bearing').style.transform='translate(-50%,-50%) rotate('+(hitAngle-yaw)+'rad)';
    const status=p.attach?(p.quiet?'detach':'attach'):p.reload?'reload':p.heal?'heal':p.slash?'slash':p.toss?'toss':'';
    const now=performance.now();
    $('quickKit').hidden=course||!!p.tour||!p.kit;
    $('armorRow').hidden=!(p.kit&1);
    $('armorRow').classList.toggle('struck',now<armorFlash);
    $('armorRow').classList.toggle('spent',p.armor===0);
    $('armorRow').style.setProperty('--protection',p.armor*2+'%');
    $('armorValue').textContent=pad(p.armor);
    $('slash').hidden=!(p.kit&2);
    $('heal').hidden=!(p.kit&4);
    $('medCount').textContent=p.meds;
    $('heal').classList.toggle('spent',!p.meds);
    const nearby=p.fuse>0&&p.fuse<1.15&&Math.hypot(p.gx-p.x,p.gy-p.y,p.gz-p.z-.95)<4;
    $('toss').hidden=!(p.kit&8);
    $('nadeCount').textContent=p.grenades;
    $('toss').classList.toggle('spent',!p.grenades&&!p.fuse&&!p.toss);
    $('toss').classList.toggle('live',p.fuse>0);
    $('toss').style.setProperty('--fuse',100*p.fuse/1.65+'%');
    $('utility').classList.toggle('hazard',nearby);
    $('utility').hidden=!p.heal&&noticeUntil<=now&&!nearby;
    if(!$('utility').hidden){
      $('utility').firstElementChild.textContent=nearby?'GRANADA PERTO':p.heal?'USANDO KIT MÉDICO':notice;
      $('utility').lastElementChild.hidden=!p.heal||nearby;
      $('utility').style.setProperty('--progress',(1-p.heal/1.2)*100+'%');
    }
    if(hud.dataset.action!==status)hud.dataset.action=status;
    $('closer').hidden=$('farther').hidden=!variable();
    $('objective').textContent=bots?'ROBÔS':course?'PISTA':arsenal?'ACERTOS':'ALVOS';
    $('count').textContent=arsenal?pad(p.hits):pad(p.hits)+' / '+pad(p.goal);
    $('bars').hidden=arsenal;
    Array.from($('bars').children).forEach((el,i)=>el.classList.toggle('done',i<p.hits));
    $('timer').textContent=timer(p.seconds);
    $('pct').textContent=course?Math.round(p.hits*25)+'%':p.accuracy+'%';
    $('metric').textContent=course?'PROGRESSO':'PRECISÃO';
    $('ammo').querySelector('strong').textContent=pad(p.rounds);
    $('reserve').textContent=pad(p.capacity);
    $('gear').textContent=guns[p.gun].slice(0,5)+'  /  '+zoomLabel()+(p.quiet?'  /  SIL':'');
    $('cross').classList.toggle('hit',p.hit>0);
    $('cross').classList.toggle('aim',aim>.7);
    $('scopeglass').classList.toggle('focused',aim>.88&&p.gun!==1&&!p.tour&&p.stage!==3);
    $('scopeglass').classList.toggle('zoom',aim>.88&&p.optic&&!p.tour&&p.stage!==3);
    $('hurt').style.opacity=p.damage*2.5;
    $('mission').textContent=arsenal?'Arsenal  ·  Zona segura':stages[p.stage][1];
    const facing=t=>Math.cos(Math.atan2(t.x-p.x,t.y-p.y)-yaw);
    const near=p.marks.filter(t=>t.alive).sort((a,b)=>facing(b)-facing(a))[0];
    let tip='';
    if(p.stage===4&&near){
      const d=Math.hypot(near.x-p.x,near.y-p.y);
      tip=Math.round(d)+' m  •  Vento → '+p.wind.toFixed(1)+' m/s\nCompense ← '+core.drift(d).toFixed(2)+' m   ↑ '+core.drop(d).toFixed(2)+' m';
    }
    if(course)tip=['Salte a barreira','Escale o muro','Deslize sob a grade','Cruze a linha de chegada','Chegada'][p.hits];
    if(bots)tip='ONDA '+p.wave+'/3   •   INTEGRIDADE '+p.health+'%';
    if(bots&&core.threat()>=0)tip+=isTouch()?'\nDesvie ou deslize!':'\nNa mira do robô! Desvie ou deslize.';
    $('sectorInfo').classList.toggle('warning',bots&&core.threat()>=0);
    if(plaza)tip=wayfinding(p,yaw);
    if(arsenal)tip=(isTouch()?'G  ·  Trocar arma':'[I] Equipamento  ·  [G] Trocar arma')+'\n'+
      (Math.cos(yaw)>.25?'↑  Arena de combate  ·  '+Math.ceil(8-p.y)+' m':Math.cos(yaw)<-.25?'↑  Praça central  ·  '+Math.ceil(p.y+6)+' m':'Bancada à esquerda da entrada');
    if(bots&&p.hits>=p.goal)tip='Arena concluída   ·   Volte pelo arsenal';
    $('sectorInfo').textContent=tip;
    $('radio').innerHTML=!p.tour&&performance.now()<speakingUntil?'<b>INSTRUTOR</b>'+lines[p.stage]:'';
    $('handling').textContent=p.reload?'RECARREGANDO':p.attach?(p.quiet?'RETIRANDO SILENCIADOR':'ENROSCANDO SILENCIADOR'):'';
    $('feedback').textContent=busy()||noticeUntil>now?'':!p.rounds?'[R] RECARREGAR':tasks[p.prompt];
    $('interact').textContent=bots?'DESLIZAR':['PULAR','ABRIR','FECHAR','PULAR','ESCALAR','DESLIZAR','ARMAS'][p.prompt];
  }
  function look(dx,dy){
    const scale=.0022/(1+(zoom-1)*aim);
    yaw+=dx*scale;pitch=limit(pitch-dy*scale,-1.49,1.49);
  }
  function tick(t){
    if(!active)return;
    const dt=limit((t-last)*.001,0,.16);last=t;
    const lateral=keys.has('KeyD')-keys.has('KeyA')+stickX;
    const forward=keys.has('KeyW')-keys.has('KeyS')+stickY;
    const sprint=keys.has('ShiftLeft')||keys.has('ShiftRight')||Math.hypot(stickX,stickY)>.93;
    const speed=scope?.54:1;
    core.move(dt,lateral*speed,forward*speed,yaw,+(sprint&&!scope));
    let next=read();
    const crossing=p.stage!==next.stage;
    const moving=crossing||Math.hypot(next.x-p.x,next.y-p.y)>.0001;
    if(!crossing)gait.advance(p,next,sprint&&!scope,wet,scope);
    if(p.attach&&!next.attach)book.equip(next.gun,next.optic,next.quiet);
    if(next.stage===5){
      const detonation=next.blast>0&&!p.blast;
      if(detonation||next.bounce){
        const dx=next.gx-next.x,dy=next.gy-next.y;
        const distance=Math.hypot(dx,dy,next.gz-next.z-next.eye);
        const bearing=Math.atan2(dx,dy);
        const source=sound(detonation?'GrenadeBlast':'GrenadeBounce',
          (detonation?1.06:.64)/(1+.055*distance),detonation?1:.96+Math.random()*.09,
          .82*Math.sin(bearing-yaw),distance>22,0,distance/343);
        if(source){
          activeImpacts.set(source,null);
          source.onended=()=>activeImpacts.delete(source);
        }
        if(detonation){
          if(next.health<p.health||next.armor<p.armor)hitAngle=bearing;
          if(next.hits>p.hits)sound('Hit',.48,1,0,false,0,.095);
        }
      }
      const report=(shot,contact)=>{
        const dx=shot.x-next.x,dy=shot.y-next.y;
        const distance=Math.hypot(dx,dy),bearing=Math.atan2(dx,dy);
        const source=sound(gunshots[shot.gun],.63/(1+.072*distance),.97+Math.random()*.06,
          Math.sin(bearing-yaw)*.86,false,0,distance/343);
        if(source){
          activeImpacts.set(source,null);
          source.onended=()=>activeImpacts.delete(source);
        }
        if(contact)hitAngle=bearing;
      };
      if(next.incoming.length){
        world.resolveShots(core,next,report,impactSound);
        next=read();
      }
      next.marks.forEach((m,i)=>{
        if(m.reload&&!p.marks[i]?.reload){
          const dx=m.x-next.x,dy=m.y-next.y;
          sound(reloadClips[m.gun],.32/(1+.1*Math.hypot(dx,dy)),1,Math.sin(Math.atan2(dx,dy)-yaw));
        }
      });
    }
    if(next.strike&&!next.status){
      const {index,distance}=world.strike(next,yaw,pitch);
      if(core.stab(index,distance)){
        sound('ImpactMetal',.6);sound('Hit',.45);
      }
      next=read();
    }
    if(!crossing&&next.armor<p.armor){armorFlash=t+330;sound('ArmorHit',.67)}
    p=next;
    if(crossing){
      noticeUntil=armorFlash=0;
      ++session;
      sector();
      stopImpacts();
      instruct();
    }
    syncHandlingSound();
    if(p.status){display();stop(true);return}
    aim+=((scope&&!busy()?1:0)-aim)*(1-Math.exp(-dt*(busy()?36:18)));
    zoom+=(p.zoom-zoom)*(1-Math.exp(-dt*22));
    if(Math.abs(p.zoom-zoom)<.001)zoom=p.zoom;
    bob=moving&&!p.z&&!p.slide?1-aim:0;
    if(bob)step=gait.angle;
    display();render(dt);
    if(fire)action();
    if(active)raf=requestAnimationFrame(tick);
  }
  function toggleSky(next){
    climate=next;raining=next===4;
    world.sky(climate,!active);
    weatherButtons();
  }
  function weatherButtons(){
    $('rain').setAttribute('aria-pressed',String(raining));
    $('rain').title=(raining?'Parar chuva':'Chuva')+' (C)';
    $('conditions').textContent=raining&&climate!==4?'Chuva':skies[climate];
    $('light').style.color=climate?'#ffbc35':'';
    render();
  }
  $('rain').onclick=()=>{raining=!raining;climate=0;world.setRain(raining,!active);weatherButtons()};
  $('light').onclick=$('conditions').onclick=()=>toggleSky((climate+1)%skies.length);
  start.onclick=()=>launch(ended&&p.status===1?selected+1:selected,false,paused);
  $('tour').onclick=()=>ended?launch(selected):launch(0,!p.tour);
  ['gun','scope','suppress'].forEach((id,i)=>$(id).onclick=()=>equipment(i));
  ['swap','optic','muffle'].forEach((id,i)=>$(id).onclick=()=>equipment(i));
  const use=()=>p.prompt===6&&!busy()?openPanel('rack'):core.use();
  const interact=()=>p.prompt===6?use():p.stage===5||p.prompt===5?core.slide():[1,2,4].includes(p.prompt)?core.use():core.jump();
  $('interact').onclick=interact;
  document.addEventListener('pointerlockchange',()=>{if(!document.pointerLockElement&&active)stop()});
  window.addEventListener('blur',()=>stop());
  document.addEventListener('visibilitychange',()=>{if(document.hidden)stop()});
  document.addEventListener('keydown',e=>{
    if(e.repeat||$('manual').open||e.altKey||e.metaKey)return;
    const key=e.code;
    const slot=['KeyZ','KeyN','KeyJ','KeyK'].indexOf(key);
    if(slot!==-1&&selected===6&&!$('atlas').open){
      toggleKit(1<<slot);return;
    }
    if($('atlas').open||$('rack').open){
      if(key==='KeyM'||key==='Escape'||($('rack').open&&(key==='KeyI'||key==='KeyE'))){e.preventDefault();closePanel()}
      return;
    }
    if(key==='KeyM'){e.preventDefault();openPanel('atlas');return}
    if(key==='KeyI'&&selected===6&&!busy()){openPanel('rack');return}
    if(key==='Tab'){e.preventDefault();stop();$('manual').showModal();return}
    if(key==='KeyC')$('rain').click();
    if(key==='KeyL')$('light').click();
    if(/^Digit[1-8]$/.test(key)){
      const i=Number(key.slice(-1))-1;
      if(active){begin(i);render()}else select(i);
      return;
    }
    const gear=['KeyG','KeyV','KeyB'].indexOf(key);
    if(gear>=0){equipment(gear);return}
    if(key==='KeyF'){if(active){begin(selected);render()}else launch(selected);return}
    if(!active){
      if(key==='Enter'){e.preventDefault();start.click()}
      return;
    }
    keys.add(key);
    if(key==='Escape')stop();
    if(key==='Space'){e.preventDefault();core.jump()}
    if(key==='KeyE')use();
    if(key==='ControlLeft'||key==='ControlRight')core.slide();
    if(key==='KeyR')reload();
    if(key==='KeyQ')useTool(false);
    if(key==='KeyX')useTool(true);
    if(key==='KeyT')throwGrenade();
    if(key==='KeyH'){begin(0,!p.tour);render()}
  });
  document.addEventListener('keyup',e=>keys.delete(e.code));
  document.addEventListener('contextmenu',e=>e.preventDefault());
  document.addEventListener('mousemove',e=>{if(active&&!isTouch())look(e.movementX,e.movementY)});
  canvas.addEventListener('mousedown',e=>{
    if(!active||isTouch())return;
    if(e.button===0&&!busy()){fire=true;action()}
    if(e.button===2)scope=true;
  });
  window.addEventListener('mouseup',e=>{if(!e.button)fire=false;if(e.button===2){scope=false;wheel=0}});
  document.addEventListener('wheel',e=>{
    if(!active||!variable()||!e.deltaY||e.ctrlKey||e.metaKey)return;
    e.preventDefault();
    // One notch per mouse event, accumulate smaller trackpad deltas.
    const first=!lastWheel||e.timeStamp-lastWheel>160;
    if(first||wheel*e.deltaY<0)wheel=0;
    lastWheel=e.timeStamp;
    wheel+=e.deltaY;
    if(first||e.deltaMode!==0||Math.abs(wheel)>=20){
      adjustZoom(-Math.sign(wheel));wheel=0;
    }
  },{passive:false});
  $('closer').onclick=()=>adjustZoom(1);
  $('farther').onclick=()=>adjustZoom(-1);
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
  $('mag').onclick=reload;$('pause').onclick=()=>stop();
  $('fire').onpointerdown=e=>{if(busy())return;e.currentTarget.setPointerCapture(e.pointerId);fire=true;action()};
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
  window.onresize=()=>{if($('atlas').open)campus.update(p,yaw);world.resize();render()};
  select(6);
  $('map').disabled=false;
  document.body.classList.remove('loading');
  $('tour').hidden=false;
  $('progress').hidden=true;
  $('rain').disabled=$('light').disabled=start.disabled=false;
}
setup().catch(err=>{
  console.error(err);
  $('brief').textContent='Não foi possível abrir a cena. Confira a conexão e o suporte a WebGL 2.';
  start.disabled=false;start.textContent='TENTAR DE NOVO';start.onclick=()=>location.reload();
});
