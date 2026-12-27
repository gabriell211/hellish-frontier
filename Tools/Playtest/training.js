// See Tests/bridge.cpp for the shared native simulation's snapshot format.
export async function training(){
  const {instance}=await WebAssembly.instantiateStreaming(fetch('drill.wasm',{cache:'no-cache'}));
  const core=instance.exports;
  const fields='stage gun optic quiet hits goal shots rounds health wave prompt status x y z eye seconds reload hit recoil damage wind doorA doorB slide accuracy score medal capacity zoom count tour kit armor meds slash heal strike grenades toss fuse gx gy gz blast bounce'.split(' ');
  const events=fields.length+6*10;
  const data=new Float32Array(core.memory.buffer,core.snapshot(),events+1+12*10);
  function read(){
    core.snapshot();
    const state={marks:[],incoming:[],attach:core.attachmentLeft()};
    fields.forEach((name,i)=>state[name]=data[i]);
    for(let i=0;i<state.count;i++){
      const p=fields.length+10*i;
      state.marks.push({x:data[p],y:data[p+1],z:data[p+2],scale:data[p+3],flash:data[p+4],alive:data[p+5],
        gun:data[p+6],ammo:data[p+7],muzzle:data[p+8],reload:data[p+9]});
    }
    for(let i=0;i<data[events];i++){
      const p=events+1+10*i;
      state.incoming.push({bot:data[p],gun:data[p+1],loss:data[p+2],x:data[p+3],y:data[p+4],z:data[p+5],
        aimX:data[p+6],aimY:data[p+7],aimZ:data[p+8],onTarget:!!data[p+9]});
    }
    return state;
  }
  return {core,read};
}

// Sector-local metres plus this offset give the shared campus coordinates.
export const origins=[[0,0],[-74,0],[-44,0],[24,0],[54,0],[-20,8],[-20,0],[0,0]];
export const stages=[
  ['Vila','Fundamentos','Acerte as seis placas laranja entre a entrada e a igreja.'],
  ['Estande','Alvos móveis','Acompanhe as quatro placas nos trilhos de 9 a 27 metros.'],
  ['Casario','Incursão urbana','Abra as duas portas com E e acerte as duas placas em cada salão.'],
  ['Pista','Obstáculos','Salte a barreira, escale o muro e deslize sob a grade até a chegada.'],
  ['Mirante','Precisão','Alvos a 40, 70 e 100 m. Compense a queda e o vento com a mira.'],
  ['Arena','Combate com robôs','Enfrente três ondas de robôs. Use as coberturas e avance enquanto eles recarregam.'],
  ['Arsenal','Oficina de armas','Escolha sua arma e equipamento. Siga em frente até a arena ou saia pelos fundos para explorar a vila.'],
  ['Praça','Campo de treinamento','Atravesse um dos portões para iniciar uma prova ou vá ao arsenal para enfrentar os robôs.']
];
export const guns=['HF-07  •  Carabina','HF-09  •  Submetralhadora','HF-12  •  Fuzil de precisão'];
export const metals=['','Bronze','Prata','Ouro'];
export const skies=['Nublado','Entardecer','Noite','Neblina','Tempestade','Ciclo automático'];
export const tasks=['','E   Abrir porta','E   Fechar porta','Espaço   Saltar','E   Escalar','Ctrl   Deslizar','E   Armas e equipamento'];
export const timer=t=>[Math.floor(t/60),Math.floor(t%60)].map(n=>String(n).padStart(2,'0')).join(':')+'.'+String(Math.floor(t*100)%100).padStart(2,'0');
export function career(storage){
  const key='serra.provas.v1';
  const validKit=value=>Number.isInteger(value)&&value>=0&&value<=15;
  let book={records:Array(6).fill(null),gear:[0,0,0],kit:15,kitVersion:2};
  try{
    const saved=JSON.parse(storage?.getItem(key));
    if(Array.isArray(saved?.records)&&saved.records.length===6&&Array.isArray(saved.gear)&&saved.gear.length===3){
      const mask=validKit(saved.kit)?saved.kit:15;
      // Old saves predate the grenade toggle. Respect all explicit choices
      // once the player has used this version of the armory.
      book={records:saved.records,gear:saved.gear,kit:saved.kitVersion>=2?mask:mask|8,kitVersion:2};
    }
  }catch{}
  const save=()=>{try{storage?.setItem(key,JSON.stringify(book))}catch{}};
  return {
    get records(){return book.records},
    get gear(){return book.gear},
    get kit(){return book.kit},
    setKit(mask){if(validKit(mask)){book.kit=mask;save()}},
    get complete(){return book.records.filter(Boolean).length},
    equip(...gear){book.gear=gear;save()},
    finish(p){
      if(p.status!==1 || p.stage>=6 || p.tour)return false;
      const old=book.records[p.stage];
      book.records[p.stage]={score:Math.max(old?.score||0,p.score),medal:Math.max(old?.medal||0,p.medal),
        seconds:Math.min(old?.seconds??Infinity,p.seconds),accuracy:Math.max(old?.accuracy||0,p.accuracy)};
      save();
      return !old || p.score>old.score;
    }
  };
}
