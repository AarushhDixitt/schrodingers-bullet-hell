#include "draw/post.h"

// The shaders are the web version's, line by line, so that both look alike.
static const char* VS = "out vec2 v;void main(){vec2 p=vec2(gl_VertexID==1?3.:-1.,gl_VertexID==2?3.:-1.);v=p*.5+.5;gl_Position=vec4(p,0.,1.);}";
static const char* DOWN = R"(in vec2 v;uniform sampler2D t;uniform vec2 tx;uniform float th;uniform float kn;out vec4 o;
void main(){vec3 c=texture(t,v+tx*vec2(-.5,-.5)).rgb+texture(t,v+tx*vec2(.5,-.5)).rgb+texture(t,v+tx*vec2(-.5,.5)).rgb+texture(t,v+tx*vec2(.5,.5)).rgb;c*=.25;
float br=max(c.r,max(c.g,c.b));float s=clamp(br-th+kn,0.,2.*kn);s=s*s/(4.*kn+1e-4);float k=max(s,br-th)/max(br,1e-4);o=vec4(c*k,1.);})";
static const char* BLUR = R"(in vec2 v;uniform sampler2D t;uniform vec2 d;out vec4 o;
void main(){vec3 c=texture(t,v).rgb*.2270270270;c+=texture(t,v+d*1.3846153846).rgb*.3162162162;c+=texture(t,v-d*1.3846153846).rgb*.3162162162;
c+=texture(t,v+d*3.2307692308).rgb*.0702702703;c+=texture(t,v-d*3.2307692308).rgb*.0702702703;o=vec4(c,1.);})";
// A black hole, from the equations. Lengths are in Schwarzschild radii. Light follows u'' = -u + 3/2 u² around a hole (u = 1/r, by
// the angle round it): Einstein's equation for a ray of light. A ray that would pass closer than √27/2 is caught: that is the shadow.
// disc(): the disc round the hole, seen from above, a little tilted. Each pixel's ray is followed backwards from the eye until it crosses the
// disc's plane, and on to the second crossing, which shows the underside as a thin ring round the shadow.
//   Heat: r^-3 (1 - √(3/r)), a thin disc that ends at r = 3, the last stable orbit (Shakura and Sunyaev).
//   Light: g = √(1 - 3/2r) / (1 + Ωλ), gravity's redshift and the Doppler shift of gas on Kepler's orbits, Ω = √(1/2r³). The side
//   that comes toward you is brighter. λ is how far to the side the ray passes. The colours, and the two arms, are how we like it.
// turn(): how far a ray that gets away is bent, as a formula that is within 0.4% everywhere (x = √27/2 / distance)
static const char* HOLE = R"(uniform vec4 bh[6],bt[6];uniform vec4 bw[6];uniform float nh;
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
 return near;})";
static const char* COMP_TOP = R"(in vec2 v;out vec4 o;
uniform sampler2D sc,b1,b2;uniform vec2 res;uniform float asp,time,bloom,ca,glitch,pix,post,inv,vig,grain,scan,sat,rew,flashA;uniform vec3 flashC;
uniform vec4 lens[8];uniform float nl;uniform vec4 rip[4];
float h(vec2 p){return fract(sin(dot(p,vec2(12.9898,78.233)))*43758.5453);})";
static const char* COMP = R"(void main(){
 vec2 uv=v;
 // time running backwards: bands of the picture slide sideways
 if(rew>0.){float band=step(.965,fract(uv.y*2.3+time*1.7));uv.x+=(sin(uv.y*38.+time*31.)*.0035+band*.03*(h(vec2(floor(time*30.),floor(uv.y*90.)))-.5))*rew;uv.y+=sin(time*13.)*.002*rew;}
 if(glitch>0.){float sl=floor(uv.y*26.);float n=h(vec2(sl,floor(time*20.)));if(n<glitch*.55)uv.x+=(h(vec2(sl,floor(time*37.)))-.5)*.14*glitch;}
 if(pix>1.){vec2 b=pix/res;uv=(floor(uv/b)+.5)*b;}
 // lenses: light from behind a heavy thing arrives bent, so look up the picture a little to the side
 vec2 p=vec2(uv.x*asp,uv.y);float dark=1.;vec4 fire=vec4(0.);
 for(int i=0;i<6;i++){if(float(i)>=nh)break;vec4 B=bh[i];vec2 d=p-vec2(B.x*asp,B.y);float r=length(d)+1e-5,b=r/B.z;
  float w=1.+(bw[i].x*(d.x*d.x-d.y*d.y)+bw[i].y*2.*d.x*d.y)/(r*r);b/=w; // a new hole swings between long and wide until it is round
  if(b<3.7)fire+=(1.-fire.a)*disc(d/B.z/w,bt[i]);
  fire.rgb+=(1.-fire.a)*bt[i].w*mix(vec3(.5,.34,1.),vec3(.3,.6,1.),bt[i].z)*.2*exp(-2.6*abs(b-1.45));
  if(b<=1.001){dark=0.;break;}
  dark*=smoothstep(1.06,1.62,b);fire.rgb+=(1.-fire.a)*vec3(.75,.7,1.)*(.75*exp(-pow((b-1.03)/.018,2.))+.16*exp(-pow((b-1.03)/.08,2.)))*bt[i].w;p-=d/r*B.z*.9*turn(1./b);}
 for(int i=0;i<8;i++){if(float(i)>=nl)break;vec4 L=lens[i];vec2 d=p-vec2(L.x*asp,L.y);float r2=dot(d,d)+1e-6;float f=1.;
  if(L.w<0.){float r=sqrt(r2)/-L.w;f=smoothstep(1.2,2.2,r)*(1.-smoothstep(2.6,6.,r));}
  p-=L.z*L.z*d/r2*f;}
 for(int i=0;i<4;i++){vec4 Q=rip[i];if(Q.w!=0.){vec2 c=vec2(Q.x*asp,Q.y);vec2 d=p-c;float r=length(d)+1e-5;float x=(r-Q.z)/max(.055,4.5*abs(Q.w));if(abs(x)<1.)p-=d/r*Q.w*sin(x*3.14159)*(1.-abs(x));}}
 vec2 du=vec2(p.x/asp,p.y);
 vec2 cd=du-.5;float cam=ca+glitch*.01;
 vec3 col;col.r=texture(sc,du+cd*cam).r;col.g=texture(sc,du).g;col.b=texture(sc,du-cd*cam).b;
 vec3 g1=texture(b1,du).rgb; // bullets and cats stay readable in front of the disc: it makes way for them, and a little around them for their glow
 fire*=1.-dark*max(.9*smoothstep(.4,.75,max(col.r-col.b,col.g-col.r)),.7*step(.001,bloom)*smoothstep(.05,.22,max(g1.r-g1.b,g1.g-g1.r)));
 col+=(g1*.85+texture(b2,du).rgb*1.15)*bloom;
 col=col*dark*(1.-fire.a)+fire.rgb;
 float l=dot(col,vec3(.299,.587,.114));col=mix(vec3(l),col,sat);
 if(post>0.)col=floor(col*post+.15)/post;
 col=mix(col,vec3(1.)-col,inv);
 col+=flashC*flashA;
 vec2 q=v-.5;col*=1.-vig*dot(q,q)*1.5;
 col*=1.-scan*(.5+.5*sin(gl_FragCoord.y*3.14159));
 col+=(h(gl_FragCoord.xy+fract(time)*61.)-.5)*grain;
 o=vec4(col,1.);
})";

void Post::start() { for (gl::Target* t : {&scene, &half, &qa, &qb, &ea, &eb}) gl::forget(*t); down = gl::program(VS, DOWN); blur = gl::program(VS, BLUR); comp = gl::program(VS, (string(COMP_TOP) + HOLE + COMP).c_str()); gl::GenVertexArrays(1, &empty); }
void Post::begin(int w, int h) {
  gl::Clock clock;
  gl::resize(scene, w, h, true); auto part = [&](int n) { return std::pair{(w + n - 1) / n, (h + n - 1) / n}; };
  auto [w2, h2] = part(2); gl::resize(half, w2, h2, false); auto [w4, h4] = part(4); gl::resize(qa, w4, h4, false); gl::resize(qb, w4, h4, false); auto [w8, h8] = part(8); gl::resize(ea, w8, h8, false); gl::resize(eb, w8, h8, false);
  gl::into(&scene); gl::Disable(GL_SCISSOR_TEST);
}
void Post::finish(const Looks& k, int w, int h, const gl::Target* to) {
  gl::Clock clock;
  gl::Disable(GL_BLEND); gl::Disable(GL_SCISSOR_TEST); gl::Disable(GL_STENCIL_TEST); gl::BindVertexArray(empty); gl::ActiveTexture(GL_TEXTURE0);
  auto pass = [&](const gl::Program& p, const gl::Target& from, const gl::Target& into) { gl::UseProgram(p.id); gl::into(&into); gl::BindTexture(GL_TEXTURE_2D, from.tex); gl::Uniform1i(p["t"], 0); };
  auto shrink = [&](const gl::Target& a, const gl::Target& b, double th) { pass(down, a, b); gl::Uniform2f(down["tx"], 1.f / a.w, 1.f / a.h); gl::Uniform1f(down["th"], float(th)); gl::Uniform1f(down["kn"], th ? 0.25f : 0.0001f); gl::DrawArrays(GL_TRIANGLES, 0, 3); };
  auto soften = [&](const gl::Target& a, const gl::Target& b, float r) { pass(blur, a, b); gl::Uniform2f(blur["d"], r / a.w, 0); gl::DrawArrays(GL_TRIANGLES, 0, 3); pass(blur, b, a); gl::Uniform2f(blur["d"], 0, r / a.h); gl::DrawArrays(GL_TRIANGLES, 0, 3); };
  // the glow: only what is bright, made small, blurred, made smaller, blurred again
  if (k.bloom > 0) { shrink(scene, half, k.thresh); shrink(half, qa, 0); soften(qa, qb, 1); shrink(qa, ea, 0); soften(ea, eb, 1.5f); }
  auto& c = comp; gl::UseProgram(c.id); gl::into(to, w, h); int n = 0;
  for (auto [name, tex] : {std::pair{"sc", scene.tex}, {"b1", qa.tex}, {"b2", ea.tex}}) { gl::ActiveTexture(GL_TEXTURE0 + n); gl::BindTexture(GL_TEXTURE_2D, tex); gl::Uniform1i(c[name], n++); }
  gl::ActiveTexture(GL_TEXTURE0);
  double sw = scene.w, sh = scene.h; auto set = [&](const char* name, double v) { gl::Uniform1f(c[name], float(v)); };
  gl::Uniform2f(c["res"], float(w), float(h)); set("asp", sw / sh); set("time", std::fmod(k.time, 1000)); set("bloom", k.bloom); set("ca", k.ca); set("glitch", k.glitch); set("inv", k.invert); set("vig", k.vignette); set("grain", k.grain); set("scan", k.scan); set("sat", k.sat); set("rew", k.rewind);
  set("pix", k.pixel * w / sw); set("post", k.posterize); set("flashA", k.flash[3]); gl::Uniform3f(c["flashC"], float(k.flash[0]), float(k.flash[1]), float(k.flash[2]));
  float L[32]{}, R[16]{}, B[24]{}, T[24]{}, Q[24]{};
  for (size_t i = 0; i < k.lenses.size() && i < 8; i++) { auto& q = k.lenses[i]; L[i * 4] = float(q.x / sw); L[i * 4 + 1] = float(1 - q.y / sh); L[i * 4 + 2] = float(q.strength / sh); L[i * 4 + 3] = float(q.body / sh); }
  for (size_t i = 0; i < k.ripples.size() && i < 4; i++) { auto& q = k.ripples[i]; R[i * 4] = float(q.x / sw); R[i * 4 + 1] = float(1 - q.y / sh); R[i * 4 + 2] = float(q.r / sh); R[i * 4 + 3] = float(q.a); }
  for (size_t i = 0; i < k.holes.size() && i < 6; i++) { auto& q = k.holes[i]; B[i * 4] = float(q.x / sw); B[i * 4 + 1] = float(1 - q.y / sh); B[i * 4 + 2] = float(q.shadow / sh); double t[] = {q.roll, q.spin, q.blue, q.light}; std::copy(t, t + 4, T + i * 4); Q[i * 4] = float(q.wobX); Q[i * 4 + 1] = float(-q.wobY); }
  gl::Uniform4fv(c["bh"], 6, B); gl::Uniform4fv(c["bt"], 6, T); gl::Uniform4fv(c["bw"], 6, Q); set("nh", double(std::min<size_t>(6, k.holes.size()))); gl::Uniform4fv(c["lens"], 8, L); set("nl", double(std::min<size_t>(8, k.lenses.size()))); gl::Uniform4fv(c["rip"], 4, R);
  gl::DrawArrays(GL_TRIANGLES, 0, 3);
}
