import {origins,guns,stages,metals} from './training.js';

const $=id=>document.getElementById(id);
const names=stages.map(([name])=>name);
const entrances=[1,2,6,0,3,4];
const reach=[34,2.5,13.6,26,2.5,32,8,-6];
const mapHeights=[228,48,129,184,48,146,84,84];
const mapBase=[263,263,263,263,263,172,263,347];
const mapX=x=>(510+6*x)/9;
const mapY=(i,y)=>{
  const start=i===5?0:i===7?-20:-6;
  const fraction=Math.max(0,Math.min(1,(y-start)/(reach[i]-start)));
  return (mapBase[i]-mapHeights[i]*fraction)/3.8;
};

export function makeCampus(go,choose,toggle,portraits,records){
  const gear=[
    ['Vest','Colete','50 pts','Absorve até 50 pontos de dano antes de perder vida.'],
    ['Knife','Faca','Q  ·  2,1 m','Ataque de perto, sem gastar munição.'],
    ['Medkit','Kit médico','X  ·  +40 HP','Recupere até 40 pontos de vida uma vez por tentativa na arena.'],
    ['Grenade','Granada','T  ·  4 m','Uma por tentativa na arena. Arremesse com T. A explosão também pode atingir você.']
  ];
  const toggles=gear.map(([id,name,info,detail],index)=>['kit','rackKit'].map(group=>{
    const b=document.createElement('button');
    b.title=detail;
    b.setAttribute('aria-label',name+'. '+detail);
    b.innerHTML='<img alt=""><b>'+name+'</b><small>'+info+'</small><i></i>';
    if(portraits?.[id])b.querySelector('img').src=portraits[id];
    b.onclick=()=>toggle(1<<index);
    $(group).append(b);
    return b;
  }));
  const pins=names.map((name,i)=>{
    const b=document.createElement('button');
    b.innerHTML='<small>'+'0'+(i+1)+'</small>'+name;
    b.style.left=(i===7?50:mapX(origins[i][0]))+'%';
    b.style.top=[39,50,51,43,50,22,55,83][i]+'%';
    b.onclick=()=>go(i);
    $('destinations').append(b);
    return b;
  });
  const cards=['07','09','12'].map((code,i)=>{
    const button=document.createElement('button');
    button.innerHTML='<img alt="" src="/Field/Textures/HF'+code+'.png">'+
      '<strong>HF-'+code+'</strong><span>'+guns[i].split('•')[1].trim()+'</span>'+
      '<em>'+[12,24,6][i]+' tiros</em>';
    const mini=document.createElement('button');
    mini.title=guns[i];
    mini.innerHTML=button.querySelector('img').outerHTML+'HF-'+code;
    button.onclick=mini.onclick=()=>choose(i);
    $('options').append(button);
    $('loadout').append(mini);
    return [button,mini];
  });
  function update(p,yaw){
    let count=0;
    const locked=!!(p.attach||p.reload||p.slash||p.heal||p.toss);
    for(const [i,pair] of toggles.entries()){
      const equipped=!!(p.kit&(1<<i));
      if(equipped)count++;
      for(const b of pair){
        b.disabled=locked;
        b.setAttribute('aria-pressed',String(equipped));
      }
    }
    $('kitCount').textContent=count+' / '+gear.length;
    $('weaponName').textContent=guns[p.gun].split('•')[1].trim();
    for(const [i,set] of cards.entries())for(const button of set){
      button.disabled=locked;
      button.setAttribute('aria-pressed',String(i===p.gun));
    }
    pins.forEach((button,i)=>{
      button.setAttribute('aria-current',String(i===p.stage));
      const best=records[i];
      button.title=stages[i][1]+(best?' • '+metals[best.medal]+' • '+best.score+' pts':'');
      if(best)button.dataset.medal='★'.repeat(best.medal);
    });
    const pin=$('playerPin');
    pin.style.left=mapX(p.x+origins[p.stage][0])+'%';
    const top=mapY(p.stage,p.y);
    pin.style.top=top+'%';
    pin.style.setProperty('--pin-top',top*.41*Math.min(innerWidth*.92,900)/100+'px');
    pin.style.transform='translate(-50%,-50%) rotate('+yaw+'rad)';
    $('here').textContent='Você está aqui  /  '+names[p.stage];
  }
  return {update};
}

export function wayfinding(p,yaw){
  let closest,distance=Infinity;
  for(const i of entrances){
    const d=Math.abs(origins[i][0]-p.x);
    if(d<distance){closest=i;distance=d}
  }
  const dx=origins[closest][0]-p.x,dy=-5.8-p.y;
  const index=Math.round((Math.atan2(dx,dy)-yaw)*4/Math.PI);
  const arrow='↑↗→↘↓↙←↖'[(index%8+8)%8];
  return arrow+'  '+names[closest].toUpperCase()+'   '+Math.ceil(Math.hypot(dx,dy))+' m';
}
