import {origins,guns,stages} from './training.js';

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

export function makeCampus(go,choose){
  const pins=names.map((name,i)=>{
    const b=document.createElement('button');
    b.title=stages[i][1];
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
    for(const [i,set] of cards.entries())for(const button of set){
      button.disabled=!!(p.attach||p.reload);
      button.setAttribute('aria-pressed',String(i===p.gun));
    }
    pins.forEach((button,i)=>button.setAttribute('aria-current',String(i===p.stage)));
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
