#include "draw/post.h"

// The shaders are the web version's, line by line, so that both look alike.
static const char* VS = "out vec2 v;void main(){vec2 p=vec2(gl_VertexID==1?3.:-1.,gl_VertexID==2?3.:-1.);v=p*.5+.5;gl_Position=vec4(p,0.,1.);}";
static const char* DOWN = R"(in vec2 v;uniform sampler2D t;uniform vec2 tx;uniform float th;uniform float kn;out vec4 o;
void main(){vec3 c=texture(t,v+tx*vec2(-.5,-.5)).rgb+texture(t,v+tx*vec2(.5,-.5)).rgb+texture(t,v+tx*vec2(-.5,.5)).rgb+texture(t,v+tx*vec2(.5,.5)).rgb;c*=.25;
float br=max(c.r,max(c.g,c.b));float s=clamp(br-th+kn,0.,2.*kn);s=s*s/(4.*kn+1e-4);float k=max(s,br-th)/max(br,1e-4);o=vec4(c*k,1.);})";
static const char* BLUR = R"(in vec2 v;uniform sampler2D t;uniform vec2 d;out vec4 o;
void main(){vec3 c=texture(t,v).rgb*.2270270270;c+=texture(t,v+d*1.3846153846).rgb*.3162162162;c+=texture(t,v-d*1.3846153846).rgb*.3162162162;
c+=texture(t,v+d*3.2307692308).rgb*.0702702703;c+=texture(t,v-d*3.2307692308).rgb*.0702702703;o=vec4(c,1.);})";
static const char* COMP = R"(in vec2 v;out vec4 o;
uniform sampler2D sc,b1,b2;uniform vec2 res;uniform float asp,time,bloom,ca,glitch,pix,post,inv,vig,grain,scan,sat,rew,flashA;uniform vec3 flashC;
uniform vec4 lens[8];uniform float nl;uniform vec4 rip[4];
float h(vec2 p){return fract(sin(dot(p,vec2(12.9898,78.233)))*43758.5453);}
void main(){
 vec2 uv=v;
 // time running backwards: bands of the picture slide sideways
 if(rew>0.){float band=step(.965,fract(uv.y*2.3+time*1.7));uv.x+=(sin(uv.y*38.+time*31.)*.0035+band*.03*(h(vec2(floor(time*30.),floor(uv.y*90.)))-.5))*rew;uv.y+=sin(time*13.)*.002*rew;}
 if(glitch>0.){float sl=floor(uv.y*26.);float n=h(vec2(sl,floor(time*20.)));if(n<glitch*.55)uv.x+=(h(vec2(sl,floor(time*37.)))-.5)*.14*glitch;}
 if(pix>1.){vec2 b=pix/res;uv=(floor(uv/b)+.5)*b;}
 // lenses: light from behind a heavy thing arrives bent, so look up the picture a little to the side
 vec2 p=vec2(uv.x*asp,uv.y);float hole=0.;
 for(int i=0;i<8;i++){if(float(i)>=nl)break;vec4 L=lens[i];vec2 d=p-vec2(L.x*asp,L.y);float r2=dot(d,d)+1e-6;float f=1.;
  if(L.w>0.){if(r2<L.w*L.w)hole=1.;}else if(L.w<0.){float r=sqrt(r2)/-L.w;f=smoothstep(1.2,2.2,r)*(1.-smoothstep(2.6,6.,r));}
  p-=L.z*L.z*d/r2*f;}
 for(int i=0;i<4;i++){vec4 Q=rip[i];if(Q.w!=0.){vec2 c=vec2(Q.x*asp,Q.y);vec2 d=p-c;float r=length(d)+1e-5;float x=(r-Q.z)/.055;if(abs(x)<1.)p-=d/r*Q.w*sin(x*3.14159)*(1.-abs(x));}}
 vec2 du=vec2(p.x/asp,p.y);
 vec2 cd=du-.5;float cam=ca+glitch*.01;
 vec3 col;col.r=texture(sc,du+cd*cam).r;col.g=texture(sc,du).g;col.b=texture(sc,du-cd*cam).b;
 col+=(texture(b1,du).rgb*.85+texture(b2,du).rgb*1.15)*bloom;
 if(hole>.5)col=vec3(0.);
 float l=dot(col,vec3(.299,.587,.114));col=mix(vec3(l),col,sat);
 if(post>0.)col=floor(col*post+.15)/post;
 col=mix(col,vec3(1.)-col,inv);
 col+=flashC*flashA;
 vec2 q=v-.5;col*=1.-vig*dot(q,q)*1.5;
 col*=1.-scan*(.5+.5*sin(gl_FragCoord.y*3.14159));
 col+=(h(gl_FragCoord.xy+fract(time)*61.)-.5)*grain;
 o=vec4(col,1.);
})";

void Post::start() { for (gl::Target* t : {&scene, &half, &qa, &qb, &ea, &eb}) gl::forget(*t); down = gl::program(VS, DOWN); blur = gl::program(VS, BLUR); comp = gl::program(VS, COMP); gl::GenVertexArrays(1, &empty); }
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
  float L[32]{}, R[16]{};
  for (size_t i = 0; i < k.lenses.size() && i < 8; i++) { auto& q = k.lenses[i]; L[i * 4] = float(q.x / sw); L[i * 4 + 1] = float(1 - q.y / sh); L[i * 4 + 2] = float(q.strength / sh); L[i * 4 + 3] = float(q.body / sh); }
  for (size_t i = 0; i < k.ripples.size() && i < 4; i++) { auto& q = k.ripples[i]; R[i * 4] = float(q.x / sw); R[i * 4 + 1] = float(1 - q.y / sh); R[i * 4 + 2] = float(q.r / sh); R[i * 4 + 3] = float(q.a); }
  gl::Uniform4fv(c["lens"], 8, L); set("nl", double(std::min<size_t>(8, k.lenses.size()))); gl::Uniform4fv(c["rip"], 4, R);
  gl::DrawArrays(GL_TRIANGLES, 0, 3);
}
