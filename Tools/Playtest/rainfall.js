// Independent canopy, scattered drops and local impacts on the truck hood.
// At 24 kHz the buffers use under 5 MB, with no timers or per-frame synthesis.
const rate = 24000;

function canopy(context) {
  const buffer = context.createBuffer(2, 162031, rate);
  const left = buffer.getChannelData(0), right = buffer.getChannelData(1);
  const noise = () => Math.random() * 2 - 1;
  let air = 0, low = 0, l = 0, r = 0;
  for (let i = 0; i < left.length; i++) {
    // The diffuse low band is shared, higher leaf rustle has independent sides.
    air += .22 * (noise() - air);
    low += .026 * (air - low);
    l += .56 * (noise() - l);
    r += .56 * (noise() - r);
    const t = 2 * Math.PI * i / left.length;
    const swell = 1 + .075 * Math.sin(t) + .048 * Math.sin(t * 3 + 1);
    const distant = (air - low) * .045;
    left[i] = swell * (distant + .022 * l);
    right[i] = swell * (distant + .022 * r);
  }
  return buffer;
}

function drops(context) {
  const buffer = context.createBuffer(2, 302813, rate);
  const left = buffer.getChannelData(0), right = buffer.getChannelData(1);
  const random = Math.random;
  for (let i = 0; i < 3100; i++) {
    const start = Math.floor(random() * left.length);
    const pan = random() * .92 + .04;
    const l = Math.sqrt(1 - pan), r = Math.sqrt(pan);
    const size = random() ** 3;
    const falloff = Math.exp(-1 / (rate * (.0018 + .006 * size)));
    const brightness = .83 - .51 * size;
    let ring = 0, body = 0, amplitude = .018 + .065 * size;
    for (let j = 0; amplitude > .00008; j++) {
      // Short, irregular impacts on leaves and wet stone, without tonal notes.
      ring += brightness * (2 * random() - 1 - ring);
      body += .16 * (ring - body);
      const v = (ring - body) * amplitude * Math.min(j / 7, 1);
      const k = (start + j) % left.length;
      left[k] += v * l;
      right[k] += v * r;
      amplitude *= falloff;
    }
  }
  return buffer;
}

function hoodDrops(context) {
  const buffer = context.createBuffer(1, 181627, rate);
  const samples = buffer.getChannelData(0);
  // A sharp wet impact excites two brief, inharmonic panel resonances.
  // Vary the response with the impact point and size of each drop.
  for (let i = 0; i < 149; i++) {
    const start = Math.floor(Math.random() * samples.length);
    const size = Math.random() ** 2;
    const body = (345 + Math.random() * 89) * 2 * Math.PI / rate;
    const edge = (1270 + Math.random() * 740) * 2 * Math.PI / rate;
    const bodyDecay = Math.exp(-1 / (rate * (.011 + .014 * size)));
    const edgeDecay = Math.exp(-1 / (rate * (.004 + .003 * size)));
    let low = .013 + .044 * size, high = .026 + .017 * size;
    for (let j = 0; low > .00008; j++) {
      const click = j < 35 ? (Math.random() * 2 - 1) * (1 - j / 35) : 0;
      samples[(start + j) % samples.length] += low * Math.sin(body * j)
        + high * (Math.sin(edge * j) + 1.4 * click);
      low *= bodyDecay;
      high *= edgeDecay;
    }
  }
  return buffer;
}

export function createRainSound(context, clips={}) {
  let streams={}, lastCheck=-1, previousSites;
  let buffers, bus, voices, start = 0, end = 0, from = 0, target = 0;
  let hoodBuffer, hood, panner, lastGain, lastPan;

  function update(level) {
    const next = Number.isFinite(level) ? Math.max(0, Math.min(1, level)) : 0;
    if (next === target || context.state === 'closed') return;
    buffers ??= [canopy(context), drops(context)];
    const now = context.currentTime;
    if (!bus) {
      bus = context.createGain();
      bus.gain.value = 0;
      bus.connect(context.destination);
      voices = buffers.map(buffer => {
        const source = context.createBufferSource();
        source.buffer = buffer;
        source.loop = true;
        source.connect(bus);
        source.start(now, Math.random() * buffer.duration);
        return source;
      });
      from = 0;
    } else {
      // Resume from the exact point on an interrupted ramp, even in browsers
      // without AudioParam.cancelAndHoldAtTime.
      from += (target - from) * Math.min(1, (now - start) / (end - start));
    }
    target = next;
    start = now;
    end = now + (target === 0 ? .034 : .32);
    bus.gain.cancelScheduledValues(now);
    bus.gain.setValueAtTime(from, now);
    bus.gain.linearRampToValueAtTime(target, end);
    if (target === 0) {
      // Stop native loop playback after the fade. A quick resume creates a new
      // bus, so even an in-flight stop cannot cut off the new ambience.
      for (const voice of voices) voice.stop(end + .005);
      bus = voices = hood = panner = undefined;
      streams={};previousSites=undefined;lastCheck=-1;
    }
  }

  // Two phase-independent loops. The strongest nearby drop and the
  // weighted centre of the local splashes control loudness and bearing.
  function dripField(sites,x,y,yaw){
    const now=context.currentTime;
    if(sites===previousSites&&now-lastCheck<.065)return;
    lastCheck=now;previousSites=sites;
    for(const [type,file,reach,volume] of [['roof','RainEaves',5.8,.41],['leaf','RainLeaves',3.6,.43]]){
      if(!clips[file])continue;
      let weight=0,bearing=0,loudness=0;
      const c=Math.cos(yaw),s=Math.sin(yaw);
      if(sites)for(const site of sites){
        if(site[2]!==type)continue;
        const dx=site[0]-x,dy=site[1]-y,d2=dx*dx+dy*dy;
        if(d2>=reach*reach)continue;
        const d=Math.sqrt(d2),level=(1-d/reach)**2;
        loudness=Math.max(loudness,level);
        weight+=level;
        bearing+=level*(c*dx-s*dy)/Math.max(.7,d);
      }
      if(!streams[type]){
        if(!weight)continue;
        const loop=context.createBufferSource(),local=context.createGain();
        const stereo=context.createStereoPanner?.();
        loop.buffer=clips[file];loop.loop=true;loop.connect(local);
        local.gain.value=0;
        if(stereo){local.connect(stereo);stereo.connect(bus)}else local.connect(bus);
        loop.start(now,Math.random()*loop.buffer.duration);
        voices.push(loop);
        streams[type]={stereo,local};
      }
      const {local,stereo}=streams[type];
      local.gain.setTargetAtTime(loudness*volume,now,.095);
      stereo?.pan.setTargetAtTime(weight?.75*bearing/weight:0,now,.065);
    }
  }

  // Optional, in world metres. A renderer that supplies only update(level)
  // keeps the original stereo ambience without allocating the local layer.
  update.setListener = (x, y, yaw, sites, village=true) => {
    if (!bus || !Number.isFinite(x + y + yaw)) return;
    dripField(sites,x,y,yaw);
    const dx = village ? -3.34-x : 50, dy = 9.4-y;
    const d2 = dx * dx + dy * dy;
    const cutoff = 5.4;
    if (d2 >= cutoff * cutoff && (!hood || lastGain === 0)) return;
    if (!hood) {
      hoodBuffer ??= hoodDrops(context);
      hood = context.createGain();
      hood.gain.value = lastGain = lastPan = 0;
      panner = context.createStereoPanner?.();
      if (panner) {
        hood.connect(panner);
        panner.connect(bus);
      } else hood.connect(bus);
      const source = context.createBufferSource();
      source.buffer = hoodBuffer;
      source.loop = true;
      source.connect(hood);
      source.start(context.currentTime, Math.random() * hoodBuffer.duration);
      voices.push(source);
    }
    const distance = Math.sqrt(d2);
    const t = Math.max(0, Math.min(1, (cutoff - distance) / 4.2));
    const gain = t * t * (3 - 2 * t);
    const now = context.currentTime;
    if (Math.abs(gain - lastGain) > .002 || (gain === 0 && lastGain !== 0)) {
      hood.gain.setTargetAtTime(gain, now, .033);
      lastGain = gain;
    }
    // Right vector in the game's XY frame, where yaw zero looks along +Y.
    if (panner && gain > 0) {
      const pan = .53 * (dx * Math.cos(yaw) - dy * Math.sin(yaw)) / Math.max(.8, distance);
      if (Math.abs(pan - lastPan) > .004) {
        panner.pan.setTargetAtTime(pan, now, .025);
        lastPan = pan;
      }
    }
  };
  return update;
}
