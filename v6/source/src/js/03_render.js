// ---------- renderer: 2D scene canvas → WebGL post (bloom, lensing, glitch) ----------
const R = {
  view: null, hud: null, scene: null, ctx: null, hctx: null, post: null,
  cssW: 1, cssH: 1, dpr: 1, sw: 1, sh: 1, hw: 1, hh: 1, rs: 1, hs: 1,
  quality: 'auto', dyn: 1, insets: { t: 0, r: 0, b: 0, l: 0 },
  frameMs: 16, slowFrames: 0, fastFrames: 0,
};
const QUALITY_PX = { high: 3.4e6, medium: 1.9e6, low: 0.95e6, auto: 3.4e6 };

const VS = 'attribute vec2 p;varying vec2 v;void main(){v=p*0.5+0.5;gl_Position=vec4(p,0.,1.);}';
const FS_DOWN = `precision mediump float;varying vec2 v;uniform sampler2D t;uniform vec2 tx;uniform float th;uniform float kn;
void main(){vec3 c=texture2D(t,v+tx*vec2(-.5,-.5)).rgb+texture2D(t,v+tx*vec2(.5,-.5)).rgb+texture2D(t,v+tx*vec2(-.5,.5)).rgb+texture2D(t,v+tx*vec2(.5,.5)).rgb;c*=.25;
float br=max(c.r,max(c.g,c.b));float s=clamp(br-th+kn,0.,2.*kn);s=s*s/(4.*kn+1e-4);float k=max(s,br-th)/max(br,1e-4);gl_FragColor=vec4(c*k,1.);}`;
const FS_BLUR = `precision mediump float;varying vec2 v;uniform sampler2D t;uniform vec2 d;
void main(){vec3 c=texture2D(t,v).rgb*.2270270270;c+=texture2D(t,v+d*1.3846153846).rgb*.3162162162;c+=texture2D(t,v-d*1.3846153846).rgb*.3162162162;
c+=texture2D(t,v+d*3.2307692308).rgb*.0702702703;c+=texture2D(t,v-d*3.2307692308).rgb*.0702702703;gl_FragColor=vec4(c,1.);}`;
// lens = (x, y, strength, body), a point mass as Einstein worked it out: what you see at θ is at θ − strength²/θ.
// body < 0 is a solid body, which is not bent itself and stops bending things a few radii out
const LENSES = 8, HOLES = 6;
// ----- a black hole, from the equations -----
// Lengths are in Schwarzschild radii. Light follows u'' = −u + 3/2·u² around a hole (u = 1/r, by the angle ψ round it): Einstein's
// equation for a light ray. A ray that passes at b (its distance, had it gone straight) is caught when b < √27/2: that is the shadow.
// disc(): the disc round the hole, seen from 30° beside straight above. Each pixel's ray is followed backwards from the eye until it
// crosses the disc's plane, and on to the second crossing, which shows the underside as a thin ring round the shadow.
//   Heat: F ∝ r⁻³·(1 − √(3/r)), a thin disc that ends at r = 3, the last stable orbit (Shakura and Sunyaev).
//   Light: g = √(1 − 3/2r) / (1 + Ω·λ), gravity's redshift and the Doppler shift of gas on Kepler's orbits, Ω = √(1/2r³). The side
//   that comes toward you is brighter (g to a power; 4 would be the whole effect, less keeps the far side visible). λ is the ray's sideways distance.
//   Arms: a wave with two crests, wound as a spiral. The wave turns as one piece, trailing, while the gas threads run through it at their
//   own speed. The crests have the colours of heat, white inside, then orange, then red; the gaps are pink and violet, the game's own.
//   A tiny hot hole has blues instead.
// turn(): how far a ray that gets away is bent, 2·∫du/√(1/b² − u² + u³) − π, as a formula that is within 0.4% everywhere (x = √27/2 / b)
const FS_HOLE = `
uniform vec4 bh[${HOLES}],bt[${HOLES}];uniform vec2 bw[${HOLES}];uniform float nh;
float turn(float x){return -log(max(1.-x,1e-5))+x*(-.22975+x*(-.09055+x*(.1076-x*.17603)));}
float cell(vec2 p,float n){return h(vec2(p.x,mod(p.y,n)));}
float gas(float r,float a,float n){vec2 p=vec2(r,(a/6.2831853+.5)*n),i=floor(p),f=fract(p);f*=f*(3.-2.*f);return mix(mix(cell(i,n),cell(i+vec2(1.,0.),n),f.x),mix(cell(i+vec2(0.,1.),n),cell(i+1.,n),f.x),f.y);}
vec4 ringAt(float u,float psi,vec2 e,float b,vec4 T){
 if(u<=0.||u>=.3334)return vec4(0.);
 float r=1./u,ci=.86,si=.5103;if(r>8.2)return vec4(0.);
 vec2 q=r*vec2(sin(psi)*e.x,sin(psi)*e.y*ci-cos(psi)*si);
 float F=pow(3./r,3.)*(1.-sqrt(3./r))*17.5,om=sqrt(.5/(r*r*r)),g=sqrt(1.-1.5/r)/(1.+om*b*si*e.x);
 float a=atan(q.y,q.x),k=T.y*pow(3./r,1.5),t1=mod(time,6.),t2=mod(time+3.,6.),w=abs(t1/3.-1.);
 float n=mix(gas(r*4.,mod(a+k*t1+3.14159,6.2831853)-3.14159,14.)*.65+gas(r*9.+7.,mod(a+k*t1+3.14159,6.2831853)-3.14159,30.)*.35,gas(r*4.+31.,mod(a+k*t2+3.14159,6.2831853)-3.14159,14.)*.65+gas(r*9.+50.,mod(a+k*t2+3.14159,6.2831853)-3.14159,30.)*.35,w);
 float aw=.5+.5*cos(2.*(a+mod(T.y*.3*time,6.2831853))-7.5*log(r)),t=clamp((r-3.)/4.4,0.,1.)-.14*(clamp((g-.52)/.62,0.,1.)-.5),fine=n*n*n;
 float A=.16+1.5*aw*aw*aw*(.4+.8*n)+1.1*fine*(1.2-aw),l=1.-exp(-3.1*F*pow(g,1.9)*A*smoothstep(8.2,4.4,r)),k0=smoothstep(0.,.2,t),k1=smoothstep(.18,.45,t),k2=smoothstep(.5,.9,t),k3=smoothstep(.3,.75,t);
 vec3 arm=mix(mix(vec3(.82,.91,1.),vec3(1.,.93,.74),k0),mix(vec3(1.,.58,.2),vec3(.96,.18,.13),k2),k1),gap=mix(vec3(1.,.28,.6),vec3(.52,.22,1.),k3);
 arm=mix(arm,mix(vec3(.88,.95,1.),mix(vec3(.4,.74,1.),vec3(.2,.32,1.),k2),k1),T.z);gap=mix(gap,mix(vec3(.3,.6,1.),vec3(.3,.25,1.),k3),T.z);
 return vec4(mix(mix(gap,arm,smoothstep(.12,.6,aw)),vec3(1.),.3*smoothstep(.85,1.,l))*l*1.2,min(.78,l))*T.w;}
vec4 disc(vec2 q,vec4 T){
 float c=cos(T.x),s=sin(T.x);q=vec2(q.x*c-q.y*s,q.x*s+q.y*c);float b=length(q);vec2 e=q/b;b*=2.598076;
 if(b>9.6)return vec4(0.); // too far out to meet the disc at all
 float p0=atan(.86,-.5103*e.y),u=0.,v=1./b,hh=p0/14.,a0=0.,u1=0.;
 for(int i=0;i<14;i++){v+=.5*hh*a0;u+=hh*v;a0=u*(1.5*u-1.);v+=.5*hh*a0;}
 vec4 near=u<1.?ringAt(u,p0,e,b,T):vec4(0.);
 if(b>4.2)return near;
 hh=3.14159265/22.;bool lost=u>=1.;
 for(int i=0;i<22;i++){if(lost)break;v+=.5*hh*a0;u+=hh*v;a0=u*(1.5*u-1.);v+=.5*hh*a0;if(u<=0.||u>=1.)lost=true;}
 if(!lost)near+=(1.-near.a)*ringAt(u,p0+3.14159265,e,b,T);
 return near;}
`;
const FS_COMP = `precision highp float;varying vec2 v;
uniform sampler2D sc,b1,b2;uniform vec2 res;uniform float asp,time,bloom,ca,glitch,pix,post,inv,vig,grain,scan,sat,rew,flashA;uniform vec3 flashC;
uniform vec4 lens[${LENSES}];uniform float nl;uniform vec4 rip[4];
float h(vec2 p){return fract(sin(dot(p,vec2(12.9898,78.233)))*43758.5453);}
${FS_HOLE}void main(){
 vec2 uv=v;
 if(rew>0.){float band=step(.965,fract(uv.y*2.3+time*1.7));uv.x+=(sin(uv.y*38.+time*31.)*.0035+band*.03*(h(vec2(floor(time*30.),floor(uv.y*90.)))-.5))*rew;uv.y+=sin(time*13.)*.002*rew;}
 if(glitch>0.){float sl=floor(uv.y*26.);float n=h(vec2(sl,floor(time*20.)));if(n<glitch*.55)uv.x+=(h(vec2(sl,floor(time*37.)))-.5)*.14*glitch;}
 if(pix>1.){vec2 b=pix/res;uv=(floor(uv/b)+.5)*b;}
 vec2 p=vec2(uv.x*asp,uv.y);float dark=1.;vec4 fire=vec4(0.);
 for(int i=0;i<${HOLES};i++){if(float(i)>=nh)break;vec4 B=bh[i];vec2 d=p-vec2(B.x*asp,B.y);float r=length(d)+1e-5,b=r/B.z;
  float w=1.+(bw[i].x*(d.x*d.x-d.y*d.y)+bw[i].y*2.*d.x*d.y)/(r*r);b/=w; // a new hole swings between long and wide until it is round
  if(b<3.7)fire+=(1.-fire.a)*disc(d/B.z/w,bt[i]);
  fire.rgb+=(1.-fire.a)*bt[i].w*(mix(vec3(.5,.34,1.),vec3(.3,.6,1.),bt[i].z)*.2*exp(-2.6*abs(b-1.45))+vec3(.75,.7,1.)*(.75*exp(-pow((b-1.03)/.018,2.))+.16*exp(-pow((b-1.03)/.08,2.)))); // a glow, and the ring of light that went round the hole
  if(b<=1.001){dark=0.;break;}
  dark*=smoothstep(1.06,1.62,b);p-=d/r*B.z*.9*turn(1./b);}
 for(int i=0;i<${LENSES};i++){if(float(i)>=nl)break;vec4 L=lens[i];vec2 d=p-vec2(L.x*asp,L.y);float r2=dot(d,d)+1e-6;float f=1.;
  if(L.w<0.){float r=sqrt(r2)/-L.w;f=smoothstep(1.2,2.2,r)*(1.-smoothstep(2.6,6.,r));}
  p-=L.z*L.z*d/r2*f;}
 for(int i=0;i<4;i++){vec4 Q=rip[i];if(Q.w!=0.){vec2 c=vec2(Q.x*asp,Q.y);vec2 d=p-c;float r=length(d)+1e-5;float x=(r-Q.z)/max(.055,4.5*abs(Q.w));if(abs(x)<1.)p-=d/r*Q.w*sin(x*3.14159)*(1.-abs(x));}}
 vec2 du=vec2(p.x/asp,p.y);
 vec2 cd=du-.5;float cam=ca+glitch*.01;
 vec3 col;col.r=texture2D(sc,du+cd*cam).r;col.g=texture2D(sc,du).g;col.b=texture2D(sc,du-cd*cam).b;
 vec3 g1=texture2D(b1,du).rgb; // bullets and cats stay readable in front of the disc: it makes way for them, and a little around them for their glow
 fire*=1.-dark*max(.9*smoothstep(.4,.75,max(col.r-col.b,col.g-col.r)),.7*step(.001,bloom)*smoothstep(.05,.22,max(g1.r-g1.b,g1.g-g1.r)));
 col+=(g1*.85+texture2D(b2,du).rgb*1.15)*bloom;
 col=col*dark*(1.-fire.a)+fire.rgb;
 float l=dot(col,vec3(.299,.587,.114));col=mix(vec3(l),col,sat);
 if(post>0.)col=floor(col*post+.15)/post;
 col=mix(col,vec3(1.)-col,inv);
 col+=flashC*flashA;
 vec2 q=v-.5;col*=1.-vig*dot(q,q)*1.5;
 col*=1.-scan*(.5+.5*sin(gl_FragCoord.y*3.14159));
 col+=(h(gl_FragCoord.xy+fract(time)*61.)-.5)*grain;
 gl_FragColor=vec4(col,1.);
}`;

class PostFX {
  constructor(canvas) {
    const gl = canvas.getContext('webgl', { alpha: false, antialias: false, depth: false, stencil: false, premultipliedAlpha: false, preserveDrawingBuffer: !!window.__QCAT_PRESERVE, powerPreference: 'high-performance' });
    if (!gl) throw new Error('no webgl');
    this.gl = gl;
    const sh = (type, src) => { const s = gl.createShader(type); gl.shaderSource(s, src); gl.compileShader(s); if (!gl.getShaderParameter(s, gl.COMPILE_STATUS)) throw new Error(gl.getShaderInfoLog(s)); return s; };
    const prog = fs => {
      const p = gl.createProgram(); gl.attachShader(p, sh(gl.VERTEX_SHADER, VS)); gl.attachShader(p, sh(gl.FRAGMENT_SHADER, fs));
      gl.bindAttribLocation(p, 0, 'p'); gl.linkProgram(p);
      if (!gl.getProgramParameter(p, gl.LINK_STATUS)) throw new Error(gl.getProgramInfoLog(p));
      const u = {}; const n = gl.getProgramParameter(p, gl.ACTIVE_UNIFORMS);
      for (let i = 0; i < n; i++) { const info = gl.getActiveUniform(p, i); const name = info.name.replace(/\[0\]$/, ''); u[name] = gl.getUniformLocation(p, info.name); }
      return { p, u };
    };
    this.down = prog(FS_DOWN); this.blur = prog(FS_BLUR); this.comp = prog(FS_COMP);
    const buf = gl.createBuffer(); gl.bindBuffer(gl.ARRAY_BUFFER, buf);
    gl.bufferData(gl.ARRAY_BUFFER, new Float32Array([-1, -1, 3, -1, -1, 3]), gl.STATIC_DRAW);
    gl.enableVertexAttribArray(0); gl.vertexAttribPointer(0, 2, gl.FLOAT, false, 0, 0);
    this.sceneTex = this.tex();
    this.t = {};
    this.lensArr = new Float32Array(LENSES * 4); this.holeArr = new Float32Array(HOLES * 4); this.holeArr2 = new Float32Array(HOLES * 4); this.holeArr3 = new Float32Array(HOLES * 2); this.ripArr = new Float32Array(16);
    this.w = 0; this.h = 0;
    canvas.addEventListener('webglcontextlost', e => { e.preventDefault(); this.lost = true; }, false);
  }
  tex() {
    const gl = this.gl, t = gl.createTexture();
    gl.bindTexture(gl.TEXTURE_2D, t);
    gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_MIN_FILTER, gl.LINEAR); gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_MAG_FILTER, gl.LINEAR);
    gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_WRAP_S, gl.CLAMP_TO_EDGE); gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_WRAP_T, gl.CLAMP_TO_EDGE);
    return t;
  }
  target(w, h) {
    const gl = this.gl; const tex = this.tex();
    gl.texImage2D(gl.TEXTURE_2D, 0, gl.RGBA, w, h, 0, gl.RGBA, gl.UNSIGNED_BYTE, null);
    const fb = gl.createFramebuffer(); gl.bindFramebuffer(gl.FRAMEBUFFER, fb);
    gl.framebufferTexture2D(gl.FRAMEBUFFER, gl.COLOR_ATTACHMENT0, gl.TEXTURE_2D, tex, 0);
    gl.bindFramebuffer(gl.FRAMEBUFFER, null);
    return { tex, fb, w, h };
  }
  resize(w, h) {
    if (w === this.w && h === this.h) return;
    const gl = this.gl;
    for (const k in this.t) { gl.deleteTexture(this.t[k].tex); gl.deleteFramebuffer(this.t[k].fb); }
    this.w = w; this.h = h;
    const q = (n) => [Math.max(1, Math.ceil(w / n)), Math.max(1, Math.ceil(h / n))];
    this.t.half = this.target(...q(2));
    this.t.qa = this.target(...q(4)); this.t.qb = this.target(...q(4));
    this.t.ea = this.target(...q(8)); this.t.eb = this.target(...q(8));
  }
  pass(prog, src, dst, setU) {
    const gl = this.gl;
    gl.useProgram(prog.p);
    gl.bindFramebuffer(gl.FRAMEBUFFER, dst ? dst.fb : null);
    gl.viewport(0, 0, dst ? dst.w : gl.drawingBufferWidth, dst ? dst.h : gl.drawingBufferHeight);
    gl.activeTexture(gl.TEXTURE0); gl.bindTexture(gl.TEXTURE_2D, src);
    if (prog.u.t) gl.uniform1i(prog.u.t, 0);
    setU && setU(gl, prog.u);
    gl.drawArrays(gl.TRIANGLES, 0, 3);
  }
  render(src, P) {
    if (this.lost) return;
    const gl = this.gl;
    const sw = src.width, sh = src.height;
    this.resize(sw, sh);
    gl.bindTexture(gl.TEXTURE_2D, this.sceneTex);
    gl.pixelStorei(gl.UNPACK_FLIP_Y_WEBGL, true);
    gl.texImage2D(gl.TEXTURE_2D, 0, gl.RGBA, gl.RGBA, gl.UNSIGNED_BYTE, src);
    gl.pixelStorei(gl.UNPACK_FLIP_Y_WEBGL, false);
    // bloom: threshold to ½, then two blurred mips (¼ and ⅛) that the composite adds back
    const T = this.t, down = (src, dst, w, h, th) => this.pass(this.down, src, dst, (gl, u) => { gl.uniform2f(u.tx, 1 / w, 1 / h); gl.uniform1f(u.th, th); gl.uniform1f(u.kn, th ? 0.25 : 0.0001); });
    const blur = (a, b, k) => { this.pass(this.blur, a.tex, b, (gl, u) => gl.uniform2f(u.d, k / a.w, 0)); this.pass(this.blur, b.tex, a, (gl, u) => gl.uniform2f(u.d, 0, k / a.h)); };
    down(this.sceneTex, T.half, sw, sh, P.thresh); down(T.half.tex, T.qa, T.half.w, T.half.h, 0); blur(T.qa, T.qb, 1);
    down(T.qa.tex, T.ea, T.qa.w, T.qa.h, 0); blur(T.ea, T.eb, 1.5);
    // composite
    const pack = (arr, list, f) => { arr.fill(0); list.slice(0, arr.length / 4).forEach((o, i) => arr.set(f(o), i * 4)); return arr; };
    const L = pack(this.lensArr, P.lenses, l => [l.x / sw, 1 - l.y / sh, l.e / sh, l.hz / sh]), Q = pack(this.ripArr, P.ripples, r => [r.x / sw, 1 - r.y / sh, r.r / sh, r.a]);
    const c = this.comp;
    gl.useProgram(c.p);
    gl.bindFramebuffer(gl.FRAMEBUFFER, null);
    gl.viewport(0, 0, gl.drawingBufferWidth, gl.drawingBufferHeight);
    gl.activeTexture(gl.TEXTURE0); gl.bindTexture(gl.TEXTURE_2D, this.sceneTex); gl.uniform1i(c.u.sc, 0);
    gl.activeTexture(gl.TEXTURE1); gl.bindTexture(gl.TEXTURE_2D, T.qa.tex); gl.uniform1i(c.u.b1, 1);
    gl.activeTexture(gl.TEXTURE2); gl.bindTexture(gl.TEXTURE_2D, T.ea.tex); gl.uniform1i(c.u.b2, 2);
    gl.activeTexture(gl.TEXTURE0);
    gl.uniform2f(c.u.res, gl.drawingBufferWidth, gl.drawingBufferHeight);
    gl.uniform1f(c.u.asp, sw / sh);
    gl.uniform1f(c.u.time, P.time % 1000);
    for (const k of ['bloom', 'ca', 'glitch', 'invert:inv', 'vignette:vig', 'grain', 'scan', 'sat', 'rewind:rew']) { const [a, b = a] = k.split(':'); gl.uniform1f(c.u[b], P[a]); }
    gl.uniform1f(c.u.pix, P.pixel * (gl.drawingBufferWidth / sw)); gl.uniform1f(c.u.post, P.posterize);
    gl.uniform1f(c.u.flashA, P.flash[3]); gl.uniform3f(c.u.flashC, P.flash[0], P.flash[1], P.flash[2]);
    gl.uniform4fv(c.u.lens, L); gl.uniform1f(c.u.nl, P.lenses.length); gl.uniform4fv(c.u.rip, Q);
    gl.uniform4fv(c.u.bh, pack(this.holeArr, P.holes, o => [o.x / sw, 1 - o.y / sh, o.r / sh, 0])); gl.uniform4fv(c.u.bt, pack(this.holeArr2, P.holes, o => [o.roll, o.spin, o.hot, o.light])); P.holes.slice(0, HOLES).forEach((o, i) => { this.holeArr3[2 * i] = o.wx; this.holeArr3[2 * i + 1] = -o.wy; }); gl.uniform2fv(c.u.bw, this.holeArr3); gl.uniform1f(c.u.nh, P.holes.length);
    gl.drawArrays(gl.TRIANGLES, 0, 3);
  }
}

function setupRenderer() {
  R.view = $('view'); R.hud = $('hud');
  R.hctx = R.hud.getContext('2d');
  try {
    R.post = new PostFX(R.view);
    R.scene = makeCanvas(2, 2);
  } catch (e) {
    console.warn('WebGL post-processing unavailable, using plain canvas.', e && e.message);
    R.post = null;
    R.scene = R.view;
  }
  R.ctx = R.scene.getContext('2d', { alpha: false });
  const q = store('quality'); if (q && QUALITY_PX[q]) R.quality = q;
  resizeRenderer();
}

function readInsets() {
  const p = $('probe'); if (!p) return;
  const cs = getComputedStyle(p);
  R.insets = { t: parseFloat(cs.paddingTop) || 0, r: parseFloat(cs.paddingRight) || 0, b: parseFloat(cs.paddingBottom) || 0, l: parseFloat(cs.paddingLeft) || 0 };
}

function resizeRenderer() {
  const stage = $('stage');
  R.cssW = Math.max(1, stage.clientWidth || window.innerWidth);
  R.cssH = Math.max(1, stage.clientHeight || window.innerHeight);
  R.dpr = Math.min(window.devicePixelRatio || 1, 3);
  const maxPx = QUALITY_PX[R.quality] || QUALITY_PX.auto;
  let rs = Math.min(R.dpr, 2) * (R.quality === 'auto' ? R.dyn : 1);
  if (R.cssW * R.cssH * rs * rs > maxPx) rs = Math.sqrt(maxPx / (R.cssW * R.cssH));
  rs = Math.max(0.4, rs);
  R.rs = rs;
  R.sw = Math.round(R.cssW * rs); R.sh = Math.round(R.cssH * rs);
  if (R.scene.width !== R.sw || R.scene.height !== R.sh) { R.scene.width = R.sw; R.scene.height = R.sh; }
  if (R.post) {
    const vw = Math.round(R.cssW * Math.min(R.dpr, 2) * Math.min(1, Math.sqrt(4.2e6 / (R.cssW * R.cssH * Math.min(R.dpr, 2) ** 2))));
    const vh = Math.round(vw * R.cssH / R.cssW);
    if (R.view.width !== vw || R.view.height !== vh) { R.view.width = vw; R.view.height = vh; }
  }
  R.hs = Math.min(R.dpr, 2);
  const hw = Math.round(R.cssW * R.hs), hh = Math.round(R.cssH * R.hs);
  if (R.hud.width !== hw || R.hud.height !== hh) { R.hud.width = hw; R.hud.height = hh; }
  R.hw = hw; R.hh = hh;
  readInsets();
  cam.baseZoom = computeBaseZoom();
}

// adaptive resolution in 'auto' quality
function adaptQuality(frameMs) {
  if (R.quality !== 'auto') return;
  R.frameMs = R.frameMs * 0.95 + frameMs * 0.05;
  if (R.frameMs > 24) { R.slowFrames++; R.fastFrames = 0; } else if (R.frameMs < 13) { R.fastFrames++; R.slowFrames = 0; } else { R.slowFrames = 0; R.fastFrames = 0; }
  if (R.slowFrames > 150 && R.dyn > 0.7) { R.dyn = Math.max(0.7, R.dyn * 0.9); R.slowFrames = 0; resizeRenderer(); }
  else if (R.fastFrames > 240 && R.dyn < 1) { R.dyn = Math.min(1, R.dyn * 1.1); R.fastFrames = 0; resizeRenderer(); }
  FX.q = R.quality === 'low' ? 0.5 : R.quality === 'medium' ? 0.75 : clamp(0.35 + R.dyn * 0.65, 0.5, 1);
}

// ---------- camera ----------
const cam = { x: W / 2, y: H / 2, zoom: 1, baseZoom: 1, zoomMul: 1, rot: 0, trauma: 0, shakeX: 0, shakeY: 0, punch: 0, t: 0, free: false };
function computeBaseZoom() {
  const landscape = R.sw >= R.sh;
  const z = landscape ? Math.min(R.sw / 1300, R.sh / 820) : Math.min(R.sw / 680, R.sh / 1150);
  // phones: never let things get smaller than ~2/3 of a CSS pixel per world unit
  const small = Math.min(R.cssW, R.cssH) < 600;
  return small ? Math.max(z, 0.66 * R.rs) : z;
}
function camApply(ctx) {
  ctx.setTransform(1, 0, 0, 1, 0, 0);
  ctx.translate(R.sw / 2 + cam.shakeX, R.sh / 2 + cam.shakeY);
  if (cam.rot) ctx.rotate(cam.rot);
  ctx.scale(cam.zoom, cam.zoom);
  ctx.translate(-cam.x, -cam.y);
}
function worldToScene(wx, wy) {
  let dx = (wx - cam.x) * cam.zoom, dy = (wy - cam.y) * cam.zoom;
  if (cam.rot) { const c = Math.cos(cam.rot), s = Math.sin(cam.rot); const x = dx * c - dy * s; dy = dx * s + dy * c; dx = x; }
  return [dx + R.sw / 2 + cam.shakeX, dy + R.sh / 2 + cam.shakeY];
}
function worldToCss(wx, wy) { const [x, y] = worldToScene(wx, wy); return [x / R.rs, y / R.rs]; }
function cssToWorld(cx, cy) {
  let dx = cx * R.rs - R.sw / 2 - cam.shakeX, dy = cy * R.rs - R.sh / 2 - cam.shakeY;
  if (cam.rot) { const c = Math.cos(-cam.rot), s = Math.sin(-cam.rot); const x = dx * c - dy * s; dy = dx * s + dy * c; dx = x; }
  return [dx / cam.zoom + cam.x, dy / cam.zoom + cam.y];
}
// screen direction → world direction (undo camera rotation)
function screenDirToWorld(x, y) {
  if (!cam.rot) return [x, y];
  const c = Math.cos(-cam.rot), s = Math.sin(-cam.rot);
  return [x * c - y * s, x * s + y * c];
}
function viewRect(pad = 0) { // world AABB of the visible area
  let hx = R.sw / 2 / cam.zoom, hy = R.sh / 2 / cam.zoom;
  if (cam.rot) { const c = Math.abs(Math.cos(cam.rot)), s = Math.abs(Math.sin(cam.rot)); const a = hx * c + hy * s, b = hx * s + hy * c; hx = a; hy = b; }
  return { x0: cam.x - hx - pad, y0: cam.y - hy - pad, x1: cam.x + hx + pad, y1: cam.y + hy + pad };
}
function addTrauma(t) { cam.trauma = Math.min(1, cam.trauma + t * (Settings.shake ? (Settings.shakeAmt ?? 1) : 0)); }
