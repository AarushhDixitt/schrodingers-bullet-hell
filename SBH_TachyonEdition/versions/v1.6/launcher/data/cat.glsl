// The launcher's background: the neon cat, brought to life on the graphics card. The same shader as on Cloud Edition's page
// with all versions. The picture comes in two layers: a plate (grid, strands, floor, black hole's orbit) that moves freely, and a
// still layer (the box, the four cats, the face, the black hole) on top, so that nothing in it is smeared.
out vec4 colour;
// where the lines of the grid cross the edges of the picture
const float uTop[35] = float[](47., 95., 143., 191., 240., 288., 336., 384., 432., 481., 529., 577., 625., 673., 720., 768., 816., 864., 912., 960., 1008., 1056., 1104., 1152., 1200., 1247., 1291., 1335., 1382., 1429., 1477., 1524., 1572., 1620., 1668.);
const float uLeft[20] = float[](44., 91., 139., 186., 234., 281., 329., 376., 423., 470., 517., 563., 610., 656., 703., 748., 793., 838., 883., 928.);
const float uRight[21] = float[](44., 93., 143., 193., 243., 292., 338., 385., 433., 476., 519., 563., 605., 646., 689., 730., 769., 805., 844., 881., 917.);
uniform sampler2D uArt, uMask, uSpr; uniform vec4 uSB; uniform vec2 uRes, uOff; uniform float uSc, uT, uDpr, uBlink, uMk; uniform vec2 uMp; uniform vec3 uMc;
const vec2 IMG = vec2(1672., 941.); const vec3 BG = vec3(0.027, 0.004, 0.082);
float h21(vec2 p){ return fract(sin(dot(p, vec2(127.1, 311.7))) * 43758.5453); }
float vn(vec2 p){ vec2 i = floor(p), f = fract(p); f = f*f*(3.-2.*f); return mix(mix(h21(i), h21(i+vec2(1,0)), f.x), mix(h21(i+vec2(0,1)), h21(i+vec2(1,1)), f.x), f.y); }
vec3 art(vec2 p){ return texture(uArt, p / IMG).rgb; }
vec3 msk(vec2 p){ return texture(uMask, p / IMG).rgb; }
vec4 spr(vec2 p){ vec2 q = (p - uSB.xy) / (uSB.zw - uSB.xy); if (q.x < 0. || q.y < 0. || q.x > 1. || q.y > 1.) return vec4(0.); return texture(uSpr, q); }
// the floor's rings, measured off the picture (radius along the floor, ring by ring); they spread out as they go
float RR(int i){ return i==0?62.:i==1?89.:i==2?116.:i==3?152.:i==4?194.:i==5?244.:i==6?301.:i==7?364.:i==8?430.:i==9?500.:575. + float(i - 10) * 78.; }
float ringU(float r){ float u = 0.; for (int i = 0; i < 16; i++) { float a = RR(i), b = RR(i + 1); if (r >= a) u = float(i) + clamp((r - a) / (b - a), 0., 1.); } return r < 62. ? r / 62. - 1. : u; }
float ringR(float u){ if (u < 0.) return max(0., 62. * (u + 1.)); float r = RR(16); for (int i = 15; i >= 0; i--) { if (u < float(i + 1)) r = mix(RR(i), RR(i + 1), u - float(i)); } return r; }
// the grid carries on past the picture in every direction. Its lines were measured where they cross the picture's edges,
// so outside they continue exactly from where the picture's own lines end, then keep the same spacing.
float dTop(float x){ if (x < uTop[0]) { float m = mod(uTop[0] - x, 48.2); return min(m, 48.2 - m); }
  if (x > uTop[34]) { float m = mod(x - uTop[34], 48.); return min(m, 48. - m); }
  float d = 1e4; for (int i = 0; i < 35; i++) d = min(d, abs(x - uTop[i])); return d; }
float dLeft(float y){ if (y < uLeft[0]) { float m = mod(uLeft[0] - y, 47.5); return min(m, 47.5 - m); }
  if (y > uLeft[19]) { float m = mod(y - uLeft[19], 45.); return min(m, 45. - m); }
  float d = 1e4; for (int i = 0; i < 20; i++) d = min(d, abs(y - uLeft[i])); return d; }
float dRight(float y){ if (y < uRight[0]) { float m = mod(uRight[0] - y, 49.5); return min(m, 49.5 - m); }
  if (y > uRight[20]) { float m = mod(y - uRight[20], 38.); return min(m, 38. - m); }
  float d = 1e4; for (int i = 0; i < 21; i++) d = min(d, abs(y - uRight[i])); return d; }
vec3 gridAt(vec2 g, float t){
  float dv = dTop(g.x), dh = g.x > IMG.x ? dRight(g.y) : dLeft(g.y), sg = max(.85, .6 / uSc);
  float L = max(exp(-dv * dv / (2. * sg * sg)), exp(-dh * dh / (2. * sg * sg)));
  vec2 o = max(max(-g, g - IMG), 0.); float far = mix(1., .55, smoothstep(250., 1400., length(o)));
  vec3 c = BG + vec3(.052, .021, .07) * L * far;
  // a few stars out there too, twinkling
  vec2 cell = floor(g / 74.); float h = h21(cell);
  if (h > .9) { vec2 sp = (cell + vec2(h21(cell + .31), h21(cell + 1.7))) * 74.; float d = length(g - sp), r = max(.9, .8 / uSc);
    c += vec3(.85, .82, 1.) * exp(-d * d / (2. * r * r)) * (.35 + .65 * max(0., sin(t * (1. + h * 2.) + h * 40.))) * (h - .9) * 10.; }
  return c;
}
float inImg(vec2 p){ return step(0., p.x) * step(0., p.y) * step(p.x, IMG.x) * step(p.y, IMG.y); }
// one laser: dashes streaming outward from x0 along y = slope*x + b
vec3 laser(vec2 p, float slope, float b, float x0, float period, float dash, float speed, vec3 c1, vec3 c2, float every){
  float k = sqrt(1. + slope*slope), d = abs(p.y - (slope*p.x + b)) / k, s = (p.x - x0) * k;
  if (s < 0.) return vec3(0.);
  float ph = (s - uT*speed) / period, f = fract(ph), idx = floor(ph);
  float on = smoothstep(0., .05, f) * smoothstep(dash, dash - .05, f) * smoothstep(0., 14., s);
  vec3 c = mod(idx, every) > every - 1.5 ? c2 : c1;
  float px = 1. / uSc;
  float core = exp(-d*d / max(1.6, 1.3*px*px)), glow = exp(-d*d / 30.) * .38;
  return c * (core*1.15 + glow) * on;
}
void main(){
  vec2 sp = vec2(gl_FragCoord.x, uRes.y - gl_FragCoord.y) / uDpr;
  vec2 p = (sp - uOff) / uSc;
  float t = uT;
  float body = msk(p).b;
  vec2 q = p * .0055 + vec2(0., -t * .22);
  vec2 disp = (vec2(vn(q), vn(q + 7.3)) - .5) * 9. + vec2(sin(p.y * .021 + t * 1.15) * 2.6, 0.);
  // the whole picture ripples gently, like space-time: a slow wave running out from the well above the box,
  // and a faint drifting wobble; the little cats, the face, the box and the black hole are kept still and sharp
  vec2 wc = p - vec2(1233., 690.); float wr = length(wc) + 1.;
  vec2 wob = wc / wr * sin(wr * .02 - t * 1.1) * 2.4 * exp(-wr / 900.) + (vec2(vn(p * .004 + t * .07), vn(p * .004 + 3.1 - t * .06)) - .5) * 3.2;
  // the four cats and the black hole stay in the picture and simply do not move: the motion fades out around them
  // over a wide, smooth falloff, so there is no hole and no edge
  vec2 sq = abs(p - vec2(1274., 342.)) - vec2(118., 92.), bh2 = abs(p - vec2(1180., 509.)) - vec2(92., 22.);
  float dsq = length(max(sq, 0.)) + min(max(sq.x, sq.y), 0.), dbh = length(max(bh2, 0.)) + min(max(bh2.x, bh2.y), 0.);
  float calm = 1. - min(smoothstep(-6., 46., dsq), smoothstep(-4., 40., dbh));
  vec2 p2 = p + (disp * body + wob) * (1. - calm);
  vec3 col = art(p2);
  float strand = msk(p2).r, grid = msk(p).g;
  float n = vn(p * .012 + t * .1);
  float climb = pow(.5 + .5 * sin(p.y * .028 + t * 2.3 + n * 5.), 10.);
  float climb2 = pow(.5 + .5 * sin(p.y * .017 - p.x * .006 + t * 1.5 + 2.), 14.);
  float shim = .5 + .5 * sin(t * 3.1 + p.x * .045 + p.y * .021 + n * 6.);
  strand *= 1. - calm;
  col *= 1. + strand * (climb * 1.5 + climb2 * 1.0 + shim * .28 + .12 * sin(t * .8));
  col += strand * (climb + climb2 * .6) * vec3(.10, .22, .32);
  vec2 fc = (p - vec2(1233., 856.)) * vec2(1., 1. / .19); float e = length(fc);
  // the box's own outline, softened, so ripples pass behind it (not a rectangle)
  float bx = abs(p.x - 1233.), btop = 790. + 15. * (1. - bx / 70.), bbot = 872. - 19. * bx / 70.;
  float boxIn = (1. - smoothstep(66., 72., bx)) * smoothstep(btop - 4., btop + 2., p.y) * (1. - smoothstep(bbot - 2., bbot + 4., p.y));
  float flaps = (1. - smoothstep(98., 104., bx)) * smoothstep(742., 748., p.y) * (1. - smoothstep(796., 802., p.y));
  float notBox = 1. - max(boxIn, flaps);
  // the floor's own rings drift outward: sample the picture one fraction of a ring further in, and cross-fade two
  // copies one ring apart so the loop never jumps
  float fw = smoothstep(0., 30., e) * (1. - smoothstep(700., 820., e)) * (1. - smoothstep(.12, .4, msk(p).r));
  if (fw > 0.) {
    float u = ringU(e), f = fract(t * .22);
    vec2 dir = fc / max(e, 1.);
    vec2 pa = vec2(1233., 856.) + dir * ringR(u - f) * vec2(1., .19), pb = vec2(1233., 856.) + dir * ringR(u - f + 1.) * vec2(1., .19);
    col = mix(col, mix(art(pa + wob), art(pb + wob), f), fw);
  }
  vec2 dm = (p - vec2(1233., 772.)) * vec2(1.6, 1.); float mouth = exp(-dot(dm, dm) / 700.) * step(p.y, 800.);
  col += mouth * vec3(.3, .5, .7) * (.3 + .2 * sin(t * 2.1));
  float lum = min(col.r, min(col.g, col.b));
  float star = smoothstep(.42, .75, lum) * (1. - smoothstep(.05, .2, strand)) * notBox;
  float hs = h21(floor(p / 7.)); col += col * star * (sin(t * (1.2 + hs * 2.) + hs * 6.28) * .9);
  // inside the box's opening it is dark: only the light pouring out of it shows
  { vec2 o = p;
    vec2 q1 = vec2(1163., 789.), q2 = vec2(1192., 779.), q3 = vec2(1276., 778.), q4 = vec2(1303., 789.), q5 = vec2(1233., 806.);
    float e1 = (q2.x-q1.x)*(o.y-q1.y)-(q2.y-q1.y)*(o.x-q1.x), e2 = (q3.x-q2.x)*(o.y-q2.y)-(q3.y-q2.y)*(o.x-q2.x), e3 = (q4.x-q3.x)*(o.y-q3.y)-(q4.y-q3.y)*(o.x-q3.x),
          e4 = (q5.x-q4.x)*(o.y-q4.y)-(q5.y-q4.y)*(o.x-q4.x), e5 = (q1.x-q5.x)*(o.y-q5.y)-(q1.y-q5.y)*(o.x-q5.x);
    float inside = step(0., e1) * step(0., e2) * step(0., e3) * step(0., e4) * step(0., e5);
    // only a narrow beam rising from the centre of the opening; the cardboard around it stays dark
    float cw = 5. + max(0., 806. - o.y) * .55, beam = exp(-pow((o.x - 1233.) / cw, 2.));
    col = mix(col, mix(vec3(.04, .015, .08), col, beam), inside); }
  // the still layer on top (it carries its own glow, so it sits on the moving plate without a seam)
  vec4 sp4 = spr(p); col = mix(col, sp4.rgb, sp4.a);
  if (uBlink > 0.) for (int i = 0; i < 2; i++) { vec2 ec = vec2(i == 0 ? 1290. : 1411., 148.), d = p - ec;
    if ((d.x*d.x)/196. + (d.y*d.y)/400. < 1.) col = mix(col, BG * 1.4, uBlink);
    float lid = abs(d.y - (2. + .028 * d.x * d.x)); col += vec3(.27, .94, 1.) * exp(-lid*lid / 2.2) * step(abs(d.x), 12.) * uBlink; }
  // the cat being measured: its outline flares bright, then settles (a quick rise, a slow fade)
  if (uMk < 1.) { vec2 d = p - uMp; float k = uMk < .12 ? uMk / .12 : 1. - (uMk - .12) / .88; k = k * k * (3. - 2. * k);
    float near = (1. - smoothstep(26., 40., abs(d.x))) * (1. - smoothstep(26., 40., abs(d.y)));
    col += col * near * k * 1.3 + uMc * exp(-dot(d, d) / 1400.) * k * .2; }
  vec2 bc = vec2(1183., 508.);
  if (abs(p.x - bc.x) < 110. && abs(p.y - bc.y) < 36.) for (int i = 0; i < 16; i++) {
    float a = t * .85 + float(i) * .3927, sa = sin(a); vec2 mp = bc + vec2(cos(a) * 77., sa * 10.5);
    float hide = (sa < 0. && abs(mp.x - bc.x) < 22.) ? 0. : 1.; vec2 dd = p - mp;
    col += vec3(1., .78, .35) * exp(-dot(dd, dd) / 7.) * hide * (sa > 0. ? 1. : .45); }
  // near its edges the picture hands over to the grid that runs on outside it (the lines line up, so there is no seam)
  float edge = min(min(p.x, p.y), min(IMG.x - p.x, (IMG.y - p.y) * .6));
  float keep = max(smoothstep(0., 80., edge), clamp(body * 2.5, 0., 1.)) * inImg(p);
  col = mix(gridAt(p + wob * (1. - calm), t), col, keep);
  col += laser(p, -.1956, 557.8, 1393., 66., .68, 46., vec3(1., .33, .82), vec3(1., .33, .82), 9.);
  col += laser(p, .1381, 209.3, 1393., 72., .62, 46., vec3(.27, .94, 1.), vec3(1., .33, .82), 3.);
  colour = vec4(col, 1.);
}