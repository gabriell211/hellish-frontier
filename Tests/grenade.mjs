// Exercise the actual browser bridge against saved kits and variable frame intervals.
import {readFileSync} from 'node:fs';
import assert from 'node:assert/strict';
import {training,career} from '../Tools/Playtest/training.js';
globalThis.fetch=async file=>new Response(readFileSync(new URL('../Tools/Playtest/'+file,import.meta.url)),{headers:{'content-type':'application/wasm'}});
const {core:c,read}=await training();
const old={records:[{medal:1,score:548},null,null,null,null,null],gear:[2,1,0]};
let stored;
const storage={getItem(){return stored},setItem(key,value){assert.equal(key,'serra.provas.v1');stored=value}};
assert.equal(career(storage).kit,15);
for(let kit=0;kit<8;++kit){
  stored=JSON.stringify({...old,kit});
  const book=career(storage);
  assert.equal(book.kit,kit|8);
  for(let mask=15;mask>=0;--mask){
    book.setKit(mask);
    const saved=career(storage);
    assert.equal(JSON.parse(stored).kitVersion,2);assert.equal(saved.kit,mask);
    assert.deepEqual(saved.records,old.records);assert.deepEqual(saved.gear,old.gear);
  }
}
const move=dt=>{c.move(dt,0,0,0,0);return read()};
for (const stage of [0,1,2,3,4,6,7]){
  c.begin(stage,0);assert.ok(c.kit(15));assert.equal(c.toss(0,0),0);
}
c.begin(5,0);c.kit(7);assert.equal(c.toss(0,0),0);
for(const frame of [.005,.01,.016,1/60,.024,1/30,.10,.34,.65]){
  c.begin(5,0);assert.ok(c.kit(15));
  assert.equal(c.toss(0,0),1);assert.equal(c.shoot(),0);assert.equal(c.knife(),0);assert.equal(c.toss(0,0),0);
  assert.equal(read().grenades,0);
  let bounces=0,maxZ=0;
  for(let remaining=1.97;remaining>.00001;remaining-=frame){
    const p=move(Math.min(remaining,frame));bounces+=p.bounce; maxZ=Math.max(maxZ,p.gz);
    assert.ok(p.gx>=0&&p.gx<=.11);assert.ok(p.gz>=0);
  }
  const p=read();assert.equal(p.fuse,0);assert.equal(p.hits,1);assert.equal(p.marks[0].alive,0);assert.equal(p.marks[1].alive,1);
  assert.ok(p.gy>11.8&&p.gy<12);assert.ok(p.blast>1.14);
  assert.equal(p.shots,0);assert.equal(p.accuracy,0);assert.equal(p.rounds,12);
  assert.ok(bounces>=1&&bounces<=2);assert.ok(maxZ>2);
  move(.6);move(.6);assert.equal(read().blast,0);assert.equal(read().hits,1);
}
c.begin(5,0);assert.equal(c.toss(0,0),1);
assert.equal(move(.31).fuse,0);assert.ok(move(.01).fuse>1.649);
assert.ok(move(.38).toss===0);assert.equal(c.shoot(),1);c.contact(0);move(.15);assert.equal(c.shoot(),1);c.contact(1);
assert.equal(read().wave,2);
move(.6);move(.6);assert.equal(read().hits,2);assert.equal(read().marks[0].alive,1);assert.equal(read().accuracy,100);
c.begin(5,0);
for (const bot of [0,1,0,1,2,1,1,2,2]){assert.equal(c.shoot(),1);c.contact(bot);move(.15);}
assert.equal(read().wave,3);assert.equal(c.toss(0,0),1);move(.6);move(.6);move(.6);move(.17);
assert.equal(read().status,0);assert.equal(read().hits,8);assert.ok(read().blast>1.14);
assert.equal(c.shoot(),0);move(.6);move(.26);assert.equal(read().status,1);
for (const pitch of [0,-1.5]){
 c.begin(5,0);assert.equal(c.toss(0,pitch),1);move(.5);c.move(.1,0,-1,0,0);
 const p=read();assert.equal(p.stage,6);assert.equal(p.fuse+p.blast+p.toss,0);assert.equal(p.grenades,1);
}
c.begin(5,0);assert.ok(c.toss(.42,-.45));const p=move(.4);assert.ok(p.gx>0&&p.gy>0&&p.gz<1.54);
c.begin(5,0);assert.ok(c.toss(0,-1.5));move(.5);move(.5);move(.5);move(.47);assert.ok(read().armor>0&&read().armor<50);assert.equal(read().health,100);
console.log('OK: WASM all 16 save masks, migration from 8 legacy kits, throw lockout, 9 frame rates, bounce, blast, armor, sector cancellation, wave isolation, victory');
