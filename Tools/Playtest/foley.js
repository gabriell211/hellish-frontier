// Gait follows distance travelled by the collision controller, never key presses.
export const gunshots=['Shot07','Shot09','Shot12'];
export const movementClips=['Slide',...['Stone','Wood','Dirt','Wet'].flatMap(s=>[1,2].map(i=>'Step'+s+i))];
export function surface(p,wet){
  if(p.stage===2&&p.y>6)return 'Wood';
  if(p.stage===6)return 'Stone';
  if(p.stage===1||p.stage===4)return p.y>1?'Dirt':'Stone';
  return wet?'Wet':'Stone';
}
export function footsteps(play){
  let phase=0,side=0,sliding;
  function reset(){
    if(sliding)sliding.stop();
    sliding=null;phase=.63;side=0;
  }
  reset();
  function advance(prev,p,sprint,wet,aiming=false){
    const travel=Math.hypot(p.x-prev.x,p.y-prev.y);
    if(sliding&&(!p.slide||travel<.0001)){sliding.stop();sliding=null}
    if(p.slide>0){
      if(!sliding&&travel>.0001)sliding=play('Slide',.36,.99);
      phase=.3;
      return;
    }
    if(p.z>.001)return;
    const landing=prev.z>.001;
    if(!landing&&travel<.0001)return;
    phase+=travel/(sprint?1.72:aiming?.98:1.41);
    if(!landing&&phase<1)return;
    phase=landing?0:phase-1;
    side=1-side;
    const rate=(landing?.84:sprint?1.07:1)+.07*(Math.random()-.5);
    play('Step'+surface(p,wet)+(1+side),landing?.48:sprint?.32:aiming?.16:.25,rate,side?.115:-.115);
  }
  return {reset,advance,get angle(){return (phase+side)*Math.PI}};
}
