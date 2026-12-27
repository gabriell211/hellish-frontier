import * as T from '/node_modules/three/build/three.module.js';

// Render a planar reflection of the same street into the water layer. The
// reprojection is world-space, so it stays aligned while looking around.
export function wetRoad(renderer,scene,mat,weapon,weather){
  const target=new T.WebGLRenderTarget(832,480,{type:T.HalfFloatType,depthBuffer:true});
  const mirror=new T.PerspectiveCamera(86,832/480,.03,320);
  const last=new T.Vector3(1000,0,0), heading=new T.Vector3(), facing=new T.Vector3();
  const projection=new T.Matrix4();
  const shader=mat.onBeforeCompile;
  mat.customProgramCacheKey=()=> 'wet-road';
  mat.onBeforeCompile=s=>{
    shader(s);
    const {rain,time,cover}=weather;
    Object.assign(s.uniforms,{rain,time,cover});
    s.uniforms.waterImage={value:target.texture};
    s.uniforms.waterMatrix={value:projection};
    s.vertexShader='uniform mat4 waterMatrix; varying vec4 river;\n'+s.vertexShader.replace(
      '#include <project_vertex>', '#include <project_vertex>\n river=waterMatrix*modelMatrix*vec4(transformed,1.);');
    // Spread the puddles and courses over slowly varying bands of subsoil.
    // The same warped coordinates drive albedo, normal and roughness.
    s.fragmentShader=s.fragmentShader.replace('#include <map_fragment>',`
      vec2 t=vMapUv;
      vec2 pavers=t+vec2(.057*sin(t.y*2.04)+.016*cos(t.x*3.75+t.y),
                        .031*cos(t.x*2.61+t.y*.77)+.014*sin(t.y*3.29));
      vec4 sampledDiffuseColor=texture2D(map,pavers);
      float soak=.45+.31*sin(t.x*3.78+t.y*1.71)+.17*cos(t.y*2.41-t.x*2.19);
      sampledDiffuseColor.rgb*=vec3(1.-soak*.25,1.-soak*.23,1.-soak*.27);
      sampledDiffuseColor.a=clamp(sampledDiffuseColor.a+max(.0,soak-.56)*.32,.059,.92);
      diffuseColor*=sampledDiffuseColor;
    `).replace('#include <normal_fragment_maps>',
      T.ShaderChunk.normal_fragment_maps.replaceAll('vNormalMapUv','pavers'));
    s.fragmentShader=`
    uniform sampler2D waterImage;
    uniform sampler2D cover;
    uniform float time, rain;
    varying vec4 river;
    // A temporally staggered impact per patch. Its wave decays to zero before
    // reaching the perimeter so the grid leaves no seams between impacts.
    ${weather.paths}
    vec3 impact(vec2 metres, float scale, float offset){
      Drop drop=dropAt(floor(metres*scale+offset),scale,offset,0.);
      if(drop.floorZ>.01 || drop.age>.55)return vec3(0.);
      float age=drop.age/.55;
      vec2 delta=(metres-drop.base)*scale;
      float d=length(delta);
      float wave=(d-age*(.28+.115*drop.seed.x))*(70.+22.*drop.seed.y);
      float fade=(1.-smoothstep(.0,.25,d))*smoothstep(.0,.057,age)*(1.-age);
      float height=cos(wave)*exp(-.022*wave*wave)*fade;
      return vec3(height*delta/max(.01,d),abs(height));
    }
    `+s.fragmentShader.replace(
      '#include <opaque_fragment>',`
        vec2 coords=.5+.5*river.xy/max(.01,river.w);
        float edge=1.-smoothstep(.39,.50,max(abs(coords.x-.5),abs(coords.y-.5)));
        float water=(1.-smoothstep(.08,.23,roughnessFactor))*edge;
        vec3 worldN=inverseTransformDirection(normal,viewMatrix);
        float fr=.13+.69*pow(1.-max(0.,dot(normal,normalize(vViewPosition))),3.5);
        vec2 samplePt=coords+.023*worldN.xz;
        vec3 rings=vec3(0.);
        if(rain>0. && vViewPosition.z<14.){
          vec2 metres=t*vec2(3.3,-3.3);
          float sheltered=texture2D(cover,(metres+vec2(8.,7.))/vec2(16.,44.)).r;
          float openSky=1.-smoothstep(.01,.09,sheltered);
          float puddle=1.-smoothstep(.12,.46,roughnessFactor);
          water=mix(water,puddle*edge,rain*.65*openSky);
          rings=(${weather.waves})*
            rain*openSky*(1.-smoothstep(6.,14.,length(vViewPosition)));
          samplePt+=rings.xy*.028;
          outgoingLight.rgb*=1.-.23*openSky*rain;
        }
        vec2 d=(1.+roughnessFactor*5.)*vec2(.00074,.00128);
        vec3 bounce=texture2D(waterImage,samplePt).rgb*.36;
        bounce+=.16*(texture2D(waterImage,samplePt+d).rgb+texture2D(waterImage,samplePt-d).rgb
                    +texture2D(waterImage,samplePt+d*vec2(-1.,1.)).rgb
                    +texture2D(waterImage,samplePt+d*vec2(1.,-1.)).rgb);
        outgoingLight=mix(outgoingLight,bounce,fr*water);
        outgoingLight+=rings.z*vec3(.18,.2,.244)*(.024+water*.79);
        #include <opaque_fragment>
      `);
  };
  const update=camera=>{
    camera.getWorldDirection(facing);
    if(camera.position.distanceToSquared(last)<.19 && facing.dot(heading)>.86)return;
    last.copy(camera.position); heading.copy(facing);
    mirror.position.copy(last);mirror.position.y*=-1;
    mirror.up.set(0,-1,0);
    mirror.lookAt(mirror.position.clone().add(new T.Vector3(facing.x,-facing.y,facing.z)));
    mirror.updateMatrixWorld(true);
    projection.multiplyMatrices(mirror.projectionMatrix,mirror.matrixWorldInverse);
    const restoreWeapon=weapon.visible;
    mat.visible=false;weapon.visible=false;
    renderer.setRenderTarget(target);
    renderer.render(scene,mirror);
    renderer.setRenderTarget(null);
    weapon.visible=restoreWeapon;mat.visible=true;
  };
  update.reset=()=>{last.x=1000};
  return update;
}

// The antireflective coating becomes clear as the eye reaches the optical axis.
export function coatedGlass(weapon,sky){
  const uniforms={cloudy:{value:1},distant:{value:sky},heading:{value:0},tilt:{value:0},opacity:{value:1}};
  const lens=new T.Mesh(new T.CircleGeometry(.0242,72),new T.ShaderMaterial({
    transparent:true,depthWrite:false,uniforms,
    vertexShader:`varying vec2 disc; void main(){disc=uv*2.-1.;
      gl_Position=projectionMatrix*modelViewMatrix*vec4(position,1.);}`,
    fragmentShader:`uniform sampler2D distant;
      varying vec2 disc;uniform float opacity,heading,tilt,cloudy;
      void main(){
        float r=length(disc);
        vec2 lens=disc*(1.-.19*r*r);
        vec2 p=vec2(.49+.25*heading,.501-.23*tilt)-lens*vec2(.272,.36);
        vec3 terrain=texture2D(distant,vec2(1.-abs(mod(p.x,2.)-1.),p.y)).rgb;
        vec3 glass=vec3(.018,.042,.04)+terrain*vec3(.56,.53,.18);
        glass+=vec3(1.,.86,.44)*.38*exp(-16.*distance(disc,vec2(.42,.31)));
        glass+=vec3(.08,.27,.32)*.26*(1.-smoothstep(-.85,-.1,disc.y));
        vec3 glint=vec3(.009,.016,.013)+vec3(dot(terrain,vec3(.31,.56,.13)))*vec3(.18,.21,.24);
        glint+=vec3(.21,.23,.26)*exp(-11.*length(disc-vec2(-.32,.22)));
        glass=mix(glass*.63,glint,cloudy);
        glass*=1.-.82*smoothstep(.40,.98,r);
        gl_FragColor=vec4(glass,opacity);
        #include <tonemapping_fragment>
        #include <colorspace_fragment>
      }`
  }));
  lens.position.set(0,0,-.221);
  weapon.add(lens);
  return (p,sunny)=>{
    uniforms.cloudy.value=sunny?0:1;
    uniforms.heading.value=p.yaw;uniforms.tilt.value=p.pitch;
    uniforms.opacity.value=.99*(1.-p.aim);
    lens.visible=p.aim<.995 && p.gun!==1;
  };
}

// Warm forward scattering and soft atmospheric perspective, in scene-linear colour.
export function haze(material, direction, canopy){
  const base=material.onBeforeCompile, key=material.customProgramCacheKey();
  material.customProgramCacheKey=()=>key+(canopy?'Leaf':'Dry');
  material.onBeforeCompile=s=>{
    base(s);
    s.uniforms.hSun={value:direction};
    s.fragmentShader='uniform vec3 hSun;\n'+s.fragmentShader.replace('#include <opaque_fragment>',`
      vec3 sight=-inverseTransformDirection(normalize(vViewPosition),viewMatrix);
      float depthM=length(vViewPosition);
      float lookSun=max(0.,dot(hSun,sight));
      float scattering=1.-exp(-depthM*.047);
      float disc=pow(lookSun,105.);
      outgoingLight+=scattering*vec3(1.,.54,.165)*(.031*length(hSun)+.186*pow(lookSun,12.)+.78*disc);
      outgoingLight+=vec3(1.,.68,.29)*(.14*disc+.47*pow(lookSun,810.));
      ${canopy?'outgoingLight+=diffuseColor.rgb*vec3(1.19,1.12,.5)*(.085+.88*pow(lookSun,24.));':''}
      #include <opaque_fragment>
    `);
  };
}
