// ---------- the cabinet's mouse cursors ----------
// name, cost in medals, at: the pixel that clicks (one number when x and y are the same), on: that pixel over a button, if it is
// another one, gap: that pixel is empty at rest, and desc: what the card says. The pictures are in cursorArt, below.
const CURSORS = {
  neon: { name: 'Neon sign', cost: 0, at: 3, desc: 'A bent glass tube in the game’s colours. Over a button it lights up in full.' },
  superposition: { name: 'Superposition', cost: 1, at: 3, desc: 'An arrow in several places at once, like the title. Over a button it is measured, and only one is left.' },
  tail: { name: 'Cat tail', cost: 1, at: 3, desc: 'An arrowhead with a cat’s tail. Over a button the tail flicks.' },
  laser: { name: 'Laser dot', cost: 1, at: 16, desc: 'A lecturer’s laser pointer. Over a button it locks on, and a paw goes for it.' },
  eyes: { name: 'Watching arrow', cost: 1, at: 3, desc: 'A normal arrow, but it looks at you. Over a button it is in love.' },
  pixel: { name: 'Arcade', cost: 1, at: 3, on: [9, 3], desc: 'The arrow of an old computer. Over a button it turns into the old hand.' },
  mouse: { name: 'Mouse', cost: 1, at: 3, desc: 'A mouse for your mouse. Over a button it has found the cheese.' },
  yarn: { name: 'Yarn', cost: 1, at: 3, desc: 'A ball of yarn on its needle. Over a button it turns out to be somebody.' },
  bulb: { name: 'Bright idea', cost: 1, at: 5, desc: 'A light bulb. Over a button you have the idea.' },
  paw: { name: 'Paw', cost: 2, at: 2, desc: 'A soft paw. Over a button the claws come out.' },
  ket: { name: 'Ket', cost: 2, at: 3, desc: 'The corner of a ket with ψ inside. Over a button ψ turns out to be a cat.' },
  pen: { name: 'Fountain pen', cost: 2, at: 3, on: [6, 3], desc: 'For signing the paper. Over a button it drips.' },
  die: { name: 'Dice', cost: 2, at: 4, desc: 'Some say nobody plays dice with the universe. Over a button it rolls a six.' },
  magnet: { name: 'Magnet', cost: 2, at: 9, gap: true, desc: 'A magnet, looking for something. Over a button it catches a nut.' },
  lens: { name: 'Magnifying glass', cost: 2, at: 13, desc: 'For small print. Over a button something looks back.' },
  flask: { name: 'Test tube', cost: 2, at: 6, desc: 'Probably safe. Over a button it foams over.' },
  flake: { name: 'Coolant', cost: 2, at: 3, desc: 'A snowflake, cold enough to stay coherent. Over a button it grows into a crystal.' },
  cat: { name: 'Box cat', cost: 2, at: 2, desc: 'The cat itself. The tip of its ear does the clicking. Over a button it is alive and dead.' },
  fish: { name: 'Fish', cost: 2, at: 3, desc: 'A neon fish. Over a button the cat has already been.' },
  spin: { name: 'Spin', cost: 2, at: 3, desc: 'A qubit’s arrow pointing out of its sphere. Over a button it is measured, and half the sphere fills.' },
  rocket: { name: 'Rocket', cost: 2, at: 3, desc: 'Ready to launch. Over a button the engine lights.' },
  atom: { name: 'Atom', cost: 2, at: 3, desc: 'Three electrons in their orbits. Over a button they change places and the nucleus lights up.' },
  box: { name: 'The box', cost: 2, at: 3, desc: 'A closed box, corner first. Over a button it opens, and guess who is inside.' },
  packet: { name: 'Wave packet', cost: 2, at: 3, on: 5, desc: 'A wave with its tip in front. Over a button it turns out to be a particle.' },
  ufo: { name: 'Visitors', cost: 2, at: 3, desc: 'They come in peace. Over a button they take the cat.' },
  hole: { name: 'Black hole', cost: 3, at: 3, desc: 'A small black hole that points with its jets. Over a button they flare up.' },
};
const CURSOR_COLS = ['#4cf2ff', '#ff3fb4', '#ffcf4a', '#7d5cff']; // the neon ones, for the default palette

// Every cursor as the inside of a 32 x 32 SVG: [at rest, over a button], drawn with four colours. Over a button the thing itself
// changes, not only its colour, and nothing is drawn around it: no motion lines, sparks or squiggles. K is the dark edge that keeps a
// cursor readable on a light page, W the white, and dk(c) a dark fill that goes with c.
function cursorArt([C, P, G, V]) {
  const W = '#ece7ff', K = '#0c0a18', dk = (c, f = 0.15) => { const a = hex3(K); return hexStr(hex3(c).map((v, i) => a[i] + (v - a[i]) * f)); };
  // small bright parts and dark fills have to stay so in every palette: hi lightens c until it is at least l bright, lo darkens it to at most l
  const lum = c => { const [r, g, b] = hex3(c); return (r * 0.3 + g * 0.59 + b * 0.11) / 255; }, hi = (c, l = 0.72) => { const v = lum(c), f = v < l ? (l - v) / (1 - v) : 0; return hexStr(hex3(c).map(q => q + (255 - q) * f)); }, lo = (c, l = 0.24) => dk(c, Math.min(0.8, l / lum(c)));
  const S = (d, c, w = 1.9, x = '') => `<path d="${d}" fill="none" stroke="${c}" stroke-width="${w}" stroke-linejoin="round" stroke-linecap="round" ${x}/>`; // a line
  const L = (d, c, w = 1.9, x = '') => S(d, K, w + 3) + S(d, c, w, x); // a line with a dark edge
  const F = (d, c, f = dk(c), w = 1.9, e = 4.4) => `<path d="${d}" fill="${K}" stroke="${K}" stroke-width="${e}" stroke-linejoin="round"/><path d="${d}" fill="${f}" stroke="${c}" stroke-width="${w}" stroke-linejoin="round"/>`; // a shape with a dark edge
  const D = (x, y, r, c, e = 1.3) => (e ? `<circle cx="${x}" cy="${y}" r="${r + e}" fill="${K}"/>` : '') + `<circle cx="${x}" cy="${y}" r="${r}" fill="${c}"/>`; // a dot
  const grad = (a, b, c) => `<defs><linearGradient id="g" x1="0" y1="0" x2="1" y2="1"><stop offset="0" stop-color="${a}"/><stop offset=".5" stop-color="${b}"/><stop offset="1" stop-color="${c}"/></linearGradient></defs>`;
  const glow = c => `<defs><radialGradient id="g"><stop offset="0" stop-color="${c}" stop-opacity=".75"/><stop offset=".45" stop-color="${c}" stop-opacity=".28"/><stop offset="1" stop-color="${c}" stop-opacity="0"/></radialGradient></defs>`;
  const turned = (s, x = 3, y = 3, q = -45) => `<g transform="translate(${x} ${y}) rotate(${q})">${s}</g>`; // drawn pointing up from 0 0, then turned to the corner

  // the arrows
  const arrow = 'M3 3V23.4L8.4 18.6L12 26.8L15.8 25.1L12.2 17.1H19.6Z';
  const A = (f, s, x = 0, y = 0, w = 1.7, o = '') => `<path d="${arrow}" transform="translate(${x} ${y})" fill="${f}" stroke="${s}" stroke-width="${w}" stroke-linejoin="round" ${o}/>`;
  const neon = on => grad(C, V, P) + `<path d="${arrow}" fill="none" stroke="${V}" stroke-width="7" stroke-linejoin="round" opacity=".28"/>` + A(K, K, 0, 0, 4.6) + A(on ? 'url(#g)' : K, on ? '#fff' : 'url(#g)', 0, 0, on ? 1.2 : 2.3);
  const fat = 'M3 3L3.6 25.4L10.6 20.2L15.4 28.2L20.2 25.2L15.8 17.8L24.4 15.4Z'; // a wide arrow with room for a face
  const px = (rows, m, X = 0, Y = 0) => rows.map((r, y) => [...r].map((ch, x) => m[ch] ? `<rect x="${2 + (x + X) * 2}" y="${2 + (y + Y) * 2}" width="2.04" height="2.04" fill="${m[ch]}"/>` : '').join('')).join('');
  const PA = ['k', 'kk', 'kwk', 'kwck', 'kwcck', 'kwccck', 'kwcccck', 'kwccccck', 'kwcccccck', 'kwccckkkkk', 'kwckcdk', 'kwk kcdk', 'kk  kcdk', 'k    kcdk', '     kkk'];
  const PH = ['    kk', '   kwck', '   kwck', '   kwck', '   kwckkk', '   kwckckkk', 'kkkkwckckckk', 'kwckwcccccck', 'kcwcccccccck', ' kwcccccccdk', '  kwccccccdk', '   kwccccdk', '   kpppppk', '   kkkkkkk'];
  const tri = 'M3 3L4.4 19.6L9.4 14.4L16.6 13.4Z';
  const tail = (d, a, b, c) => S(d, K, 6.4) + S(tri, K, 4.4) + S(d, a, 3.1) + S(d, c, 3.1, 'pathLength="100" stroke-dasharray="0 44 60 0"') + S(d, b, 3.1, 'pathLength="100" stroke-dasharray="0 74 60 0"') + `<path d="${tri}" fill="${a}" stroke="${a}" stroke-width="1.4" stroke-linejoin="round"/>`;

  // the cats
  const eye = (x, y, r = 2.7, p = 1.15, c = W) => `<ellipse cx="${x}" cy="${y}" rx="${r}" ry="${r * 1.12}" fill="${c}"/><circle cx="${x}" cy="${y}" r="${p}" fill="${K}"/>`;
  const head = 'M2.6 2.6L10.6 7.6Q15.5 6.4 20.4 7.6L27.6 3.6L27.8 18.4Q27.6 27.8 18.6 27.8H13Q4.6 27.8 4.2 18.4Z';
  const gone = 'M2.6 2.6L10.6 7.6Q15.5 6.4 20 7.5L24.6 9.4Q29.4 9.6 30.2 15.6L27.6 14.4L27.8 18.4Q27.6 27.8 18.6 27.8H13Q4.6 27.8 4.2 18.4Z'; // its right ear has gone limp
  const cat = (c, f, l, r, h = head) => F(h, c, f) + S('M14.6 20.4l1.4 1.3l1.4-1.3M16 21.7v1.2', W, 1.3) + S('M7 20.6l-5.4-.6M7 23l-5 1.4', l, 1, 'opacity=".85"') + S('M25 20.6l5.4-.6M25 23l5 1.4', r, 1, 'opacity=".85"');
  const halves = (id, a, b) => `<linearGradient id="${id}" gradientUnits="userSpaceOnUse" x1="0" y1="0" x2="32" y2="0"><stop offset=".5" stop-color="${a}"/><stop offset=".5" stop-color="${b}"/></linearGradient>`;
  const pawP = 'M28.6 24.6L19.6 15.4Q21.2 9.6 16.4 8.2Q13.6 4.6 9.8 7.2Q5.4 6.8 6.6 11.2Q4.6 15.2 8.8 16.8Q10.6 21.4 15.8 19.8L24.6 28.6';
  const claw = d => `<path d="${d}" fill="${W}" stroke="${K}" stroke-width="1"/>`;
  const paw = (c, b, claws) => S(pawP, K, 5) + claws + `<path d="${pawP}" fill="${dk(c)}"/>` + S('M22.6 20.4L20.6 22.4M25.8 23.6L23.8 25.6', V, 2) + S(pawP, c) + D(9.7, 13.3, 1.35, b, 0) + D(10.9, 10, 1.35, b, 0) + D(14.4, 10.4, 1.35, b, 0) + `<ellipse cx="14.6" cy="15" rx="2.7" ry="2.2" transform="rotate(45 14.6 15)" fill="${b}"/>`;

  // the physics
  const ket = (c, b) => L('M3 19.6V3H19.6', c, 3) + L('M29 15.4L15.4 29', b, 2.4);
  const laser = r => glow(P) + `<circle cx="16" cy="16" r="15" fill="url(#g)"/>` + D(16, 16, r, P) + D(16, 16, r * 0.52, '#fff', 0);
  const wave = a => { let d = ''; for (let i = 0; i <= 60; i++) { const t = i / 60, s = 6 + t * 31, y = Math.sin(t * PI) * a * Math.sin(t * 22); d += (i ? 'L' : 'M') + ((s + y) * Math.SQRT1_2 + 1).toFixed(1) + ' ' + ((s - y) * Math.SQRT1_2 + 1).toFixed(1); } return d; };
  const tip = c => F('M3 3L10 5.2L5.2 10Z', c, c, 1);
  const ball = (c, v, on) => `<circle cx="18" cy="18" r="13.7" fill="${K}"/><circle cx="18" cy="18" r="11" fill="${dk(c)}"/>` + (on ? `<path d="M10.2 25.8A11 11 0 0 1 25.8 10.2Q22 20 10.2 25.8Z" fill="${lo(V, 0.34)}"/>` : '') + `<circle cx="18" cy="18" r="11" fill="none" stroke="${c}" stroke-width="1.8"/><ellipse cx="18" cy="18" rx="11" ry="3.8" transform="rotate(-45 18 18)" fill="none" stroke="${c}" stroke-width="${on ? 1.8 : 1.2}" ${on ? '' : 'stroke-dasharray="2.4 2" opacity=".8"'}/>` + L('M18 18L6 6', v, on ? 3.6 : 2.8) + F(on ? 'M3 3L14 6.4L6.4 14Z' : 'M3 3L11.6 5.6L5.6 11.6Z', v, v, 1, 2.6) + D(18, 18, on ? 3.2 : 2.4, W, 0);
  // the black hole points with its jet, and its disc lies across it
  const disc = (c, w) => `<ellipse cx="17.4" cy="17.4" rx="12.6" ry="3.4" transform="rotate(-45 17.4 17.4)" fill="none" stroke="${c}" stroke-width="${w}"/>`, front = 'M8.49 26.31A12.6 3.4 -45 0 0 26.31 8.49';
  const pale = hexStr(hex3(C).map(v => v + (255 - v) * 0.55)), jet = (d, o) => `<path d="${d}" fill="${K}" stroke="${K}" stroke-width="3.4" stroke-linejoin="round" opacity=".6"/><path d="${d}" fill="${pale}" stroke="${pale}" stroke-width=".8" stroke-linejoin="round" opacity="${o}"/>`;
  const hole = (a, b, jets) => `<defs><linearGradient id="g"><stop offset="0" stop-color="${b}"/><stop offset=".3" stop-color="${a}"/><stop offset=".5" stop-color="#fff6d8"/><stop offset=".7" stop-color="${a}"/><stop offset="1" stop-color="${b}"/></linearGradient></defs>`
    + jets + disc(K, 6) + D(17.4, 17.4, 8.4, K, 0) + disc('url(#g)', 2.8) + `<circle cx="17.4" cy="17.4" r="6.4" fill="#000" stroke="${a}" stroke-width="2"/><circle cx="17.4" cy="17.4" r="4.7" fill="#000" stroke="${b}" stroke-width=".8"/>` + S(front, K, 5.4, 'style="stroke-linecap:butt"') + S(front, 'url(#g)', 3, 'style="stroke-linecap:butt"');
  const orbits = c => S('M3 3L10 5.2L5.2 10Z', K, 3.4) + [K, c].map((k, i) => [[17, 45, 15.6], [19.4, 105, 11], [19.4, 165, 11]].map(([m, q, r]) => `<ellipse cx="${m}" cy="${m}" rx="${r}" ry="${q === 45 ? 4.6 : 4}" transform="rotate(${q} ${m} ${m})" fill="none" stroke="${k}" stroke-width="${i ? 1.5 : 4.2}"/>`).join('')).join('') + `<path d="M3 3L10 5.2L5.2 10Z" fill="${C}" stroke="${C}" stroke-linejoin="round"/>`;
  const crystal = (c, on) => { const six = f => [0, 60, 120, 180, 240, 300].map(q => `<g transform="translate(18.6 18.6) rotate(${q - 45})">${f}</g>`).join(''), a = on ? 'M0 0V-11.4M-2.9 -10.6L0 -7.8L2.9 -10.6' : 'M0 0V-11.2M-3.1 -9.8L0 -6.8L3.1 -9.8M-2 -5.8L0 -3.8L2 -5.8', plate = 'M0 0L-3.8 -6.6L0 -8.8L3.8 -6.6Z', lead = 'M7 7L18 18';
    return tip(on ? W : c) + S(lead, K, 4.4) + six(S(a, K, 4.6)) + (on ? six(`<path d="${plate}" fill="${dk(c, 0.45)}" stroke="${K}" stroke-width="3"/>`) + six(`<path d="${plate}" fill="${lo(V, 0.34)}" stroke="${c}" stroke-width="1.4" stroke-linejoin="round"/>`) : '') + S(lead, on ? W : c, 1.7) + six(S(a, on ? W : c, 1.6)) + (on ? '' : six(S('M-3.1 -9.8L0 -6.8L3.1 -9.8', V, 1.8))) + D(18.6, 18.6, on ? 2.2 : 1.6, on ? '#fff' : W, 0) + `<path d="M3 3L10 5.2L5.2 10Z" fill="${on ? W : c}"/>`; };

  // the things
  const boxF = 'M3 16L16 20.4L29 16V25L16 30L3 25Z';
  const fishB = 'M3 3Q15.6 3.4 20 13.4L28.6 12.6Q25.8 17 27 20.4Q27.6 24 28.2 28.2Q24 27.6 20.4 27Q17 25.8 12.6 28.6L13.4 20Q3.4 15.6 3 3Z';
  const nib = 'M3 3L16.4 8.6L20.6 14.2L14.2 20.6L8.6 16.4Z';
  const pen = b => L('M18.6 18.6L27.2 27.2', b, 7.4) + S('M20.6 17.6L28.2 25.2', W, 1.2, 'opacity=".7"') + L('M21.6 16.6L16.6 21.6', C, 2) + F(nib, '#fff6d8', G, 1.1) + S('M4.6 4.6L11.6 11.6', K, 1.3) + D(12.4, 12.4, 1.6, K, 0);
  const mouse = (eye, tail, x = '') => turned(x + L(tail, V, 2.2) + F('M8 4V6.2M20.6 4V6.2', C, C, 2, 5) + F('M0 0Q4.6 -5.4 10 -6.6Q19 -10.4 24.6 -5Q28 -0.6 25 4.4H6.4Q2 3.8 0 0Z', C) + F('M7 -7.4a3.7 3.7 0 1 0 7.4 0a3.7 3.7 0 1 0 -7.4 0Z', C, P, 1.6, 4) + eye + D(0.8, 0, 1.5, P, 0), 3.4, 3.4, 45);
  const yarn = (r, q, c, d) => `<g transform="rotate(${q} 14 14) translate(14 14) scale(${r / 10})"><circle r="10" fill="${dk(c, 0.3)}" stroke="${K}" stroke-width="4.6"/><circle r="10" fill="${dk(c, 0.34)}"/>` + S('M-9.4 -3Q-3 -8.6 3.4 -9.4M-9.8 1.6Q-2 -6.4 7.4 -6.6M-8.4 5.6Q0 -3.4 9.6 -2.4', c, 1.7) + S('M-5 8.6Q-3.6 3.4 1 0M-0.6 9.8Q0 4.6 5 0.6M4.4 8.8Q4.6 5 9 2', d, 1.9) + `<circle r="10" fill="none" stroke="${c}" stroke-width="2"/></g>`;
  const lens = (c, h, inside) => L('M20.6 20.6L28 28', h, 4) + `<circle cx="13" cy="13" r="9.4" fill="${dk(C, 0.4)}" fill-opacity=".45" stroke="${K}" stroke-width="5.4"/>${inside}<circle cx="13" cy="13" r="9.4" fill="none" stroke="${c}" stroke-width="2.4"/>`;
  const rocket = fire => turned(fire + F('M4.6 11L9 19.4L4.4 17.6ZM-4.6 11L-9 19.4L-4.4 17.6Z', P, P, 1) + F('M0 0C4.8 4.8 5.6 11 5 18H-5C-5.6 11 -4.8 4.8 0 0Z', C) + S('M-3.4 5.4H3.4', P, 1.6) + D(0, 10.6, 2.2, G, 0));
  const die = (pips, c, v) => F('M23.6 4L28.6 9V28.6H9L4 23.6Z', v, dk(v, 0.6)) + `<path d="M4.4 3H22.6Q24 3 24 4.4V22.6Q24 24 22.6 24H4.4Q3 24 3 22.6V4.4Q3 3 4.4 3Z" fill="${dk(c)}" stroke="${c}" stroke-width="1.9"/>` + S('M24 24L28.6 28.6', v) + pips.map(([x, y]) => D(x, y, 2.1, hi(G), 0)).join('');
  const nut = (x, y, k) => `<g transform="translate(${x} ${y}) scale(${k})">` + F('M0 -4L3.5 -2V2L0 4L-3.5 2V-2Z', G, dk(G, 0.45), 1.6, 4) + D(0, 0, 1.2, W, 0) + '</g>';
  const poles = x => turned(L('M-6.6 1.4V11A6.6 6.6 0 0 0 6.6 11V1.4', P, 4.6) + S('M0 17.6A6.6 6.6 0 0 0 6.6 11V1.4', C, 4.6, 'style="stroke-linecap:butt"') + S('M-6.6 1.4V4M6.6 1.4V4', W, 4.6) + x, 8.4, 8.4);
  const bulb = (c, f, x) => x + turned(L('M-2.4 11H2.4M-2 14.4H2', C, 2.2) + F('M-3.2 8.4Q-3.4 6.6 -5.2 4.6A7.2 7.2 0 1 1 5.2 4.6Q3.4 6.6 3.2 8.4Z', c, f) + S('M-2.6 1L-1 -1.6L1 1.2L2.6 -1.4', f === c ? K : W, 1.4), 9.6, 9.6);
  const tube = (c, x, foam) => turned(F('M-4.4 1.6V21A4.4 4.4 0 0 0 4.4 21V1.6Z', W, dk(V)) + `<path d="M-3.4 ${foam ? 3 : 10}V21A3.4 3.4 0 0 0 3.4 21V${foam ? 3 : 10}Z" fill="${c}"/>` + L('M-6 0.6H6', C, 2.4) + x, 6.4, 6.4);
  const saucer = turned(L('M0 1V6', W, 1.7) + F('M-5.8 10.2Q-5.6 4.4 0 4.4T5.8 10.2Z', C, dk(C, 0.3)) + F('M-12 12.2Q-7.6 8.8 0 8.8T12 12.2Q7.6 16.2 0 16.2T-12 12.2Z', P) + D(-7, 12.4, 1.2, G, 0) + D(0, 12.4, 1.2, G, 0) + D(7, 12.4, 1.2, G, 0) + D(0, 0.6, 1.7, G));

  return {
    neon: [neon(0), neon(1)],
    superposition: ['<g transform="translate(.6 .6) scale(.82)">' + A(K, K, 8.6, 1.6, 5) + A(K, K, 2, 8.6, 5) + A(dk(P, 0.2), P, 8.6, 1.6, 1.9) + A(dk(C), C, 2, 8.6, 1.9) + A(K, K, 0, 0, 5.4) + A(W, W, 0, 0, 1) + '</g>', A(K, K, 0, 0, 5) + A(G, '#fff6d8', 0, 0, 1.4)],
    tail: [tail('M10 11Q17 16 14.4 21.6Q12.6 27 18.4 28.2Q24.6 28.8 25 22.6', C, P, V), tail('M10 11Q16.6 18.6 22.4 16.6Q29 13.6 26.4 5', P, G, V)],
    cat: [cat(C, dk(C), C, C) + `<path d="M5.4 6.6L9.4 9.2L5.9 13ZM25 7L21.6 9.2L25.2 13Z" fill="${P}"/>` + eye(11.4, 15.4, 2.9, 1.3, hi(G)) + eye(20.6, 15.4, 2.9, 1.3, hi(G)),
      `<defs>${halves('g', C, P)}${halves('h', dk(C, 0.3), dk(P, 0.1))}</defs>` + cat('url(#g)', 'url(#h)', C, P, gone) + `<ellipse cx="24" cy="3.8" rx="4.8" ry="1.9" fill="none" stroke="${K}" stroke-width="4.4"/><ellipse cx="24" cy="3.8" rx="4.8" ry="1.9" fill="none" stroke="${G}" stroke-width="1.7"/>` + eye(10.8, 15, 3.1, 1.6) + S('M19.4 13.2l4.2 4.2M23.6 13.2l-4.2 4.2', W) + `<path d="M17.2 22.9h3.6v2.2q-1.8 2.4-3.6 0Z" fill="${P}"/>`],
    paw: [`<g transform="translate(-5.2 -5.2) scale(1.16)">${paw(C, P, '')}</g>`, paw(P, G, claw('M2 2Q7.6 3 10.6 7.2L7.2 10.6Q3 7.6 2 2Z') + claw('M1.4 10.6Q5 9.6 8 11.4L7 15.4Q3 14 1.4 10.6Z') + claw('M10.6 1.4Q9.6 5 11.4 8L15.4 7Q14 3 10.6 1.4Z'))],
    ket: [ket(C, P) + L('M9.4 9.6v3.2q0 4.6 4.3 4.6t4.3-4.6V9.6M13.7 8.6v12.2', G, 2), ket(G, C) + F('M8.6 8.2L11.6 10.6H16.4L19.4 8.2V15.6Q19 19 14 19T8.6 15.6Z', P, dk(P, 0.25), 1.6) + D(11.9, 14.2, 1.15, W, 0) + D(16.1, 14.2, 1.15, W, 0)],
    laser: [laser(3.4), laser(4) + `<circle cx="16" cy="16" r="9.4" fill="none" stroke="${K}" stroke-width="4"/><circle cx="16" cy="16" r="9.4" fill="none" stroke="${G}" stroke-width="1.7"/>` + F('M32 27L28.6 23.6Q28.8 19.4 25 20.2Q21.6 18.8 20.8 21.8Q18.6 23.2 20.6 25.4Q20.4 28.6 23.8 28.6L27 32', C, dk(C, 0.3), 1.7) + D(23.2, 23, 0.9, W, 0) + D(25.8, 25.6, 1.4, W, 0)],
    eyes: [F(fat, C, lo(V), 2) + eye(7.9, 15.4, 2.3, 1.05) + eye(14.3, 15.4, 2.3, 1.05), F(fat, P, lo(V), 2) + S('M5.7 14.8L7.7 12.6L9.7 14.8M12.5 14.8L14.5 12.6L16.5 14.8M9.7 16.6Q11.1 18.2 12.5 16.6', W, 1.7) + F('M24.6 11.4L19.9 6.6Q18.4 3.4 21.6 2.4Q23.8 2 24.6 4.2Q25.4 2 27.6 2.4Q30.8 3.4 29.3 6.6Z', G, G, 0.6, 3)],
    pixel: [px(PA, { k: K, c: C, w: '#fff', d: V }), px(PH, { k: K, c: G, w: '#fff6d8', d: dk(G, 0.62), p: P }, -1, 0)],
    box: [F('M3 4.4L15.4 1.8L29 4.4V21.8L16 28L3 21.8Z', K, K, 0.1, 4.6) + `<path d="M3 4.4L16 9.8V28L3 21.8Z" fill="${dk(G)}"/><path d="M29 4.4L16 9.8V28L29 21.8Z" fill="${dk(G, 0.22)}"/><path d="M3 4.4L15.4 1.8L29 4.4L16 9.8Z" fill="${dk(G, 0.4)}"/>` + S('M3 4.4L16 9.8V28L3 21.8ZM29 4.4L16 9.8V28L29 21.8ZM3 4.4L15.4 1.8L29 4.4', G) + S('M22.4 3.2L9.4 7.2V12.4', P, 2.4) + S('M19.8 14.6v2.2q0 2.5 2.5 1.4t2.5-3.4v-2.2M22.3 12.4v9', C, 1.5),
      L('M3 16V3L6.6 6.4M29 16V3L25.4 6.4', G) + F('M8.6 20V3.6L12.6 7.2H19.4L23.4 3.6V20Z', C) + eye(12.8, 12, 1.9, 0.9) + eye(19.2, 12, 1.9, 0.9) + S('M15 15.4l1 .8l1-.8', P, 1.5) + F(boxF, G) + S('M16 20.4V29.6', G, 1.6) + F('M8.4 16.6Q8.4 14.6 10.2 14.8T12 17V18.8L8.4 17.8ZM23.6 16.6Q23.6 14.6 21.8 14.8T20 17V18.8L23.6 17.8Z', C, dk(C, 0.4), 1.3, 2.2)],
    fish: [F(fishB, C) + D(9.6, 9.4, 1.7, W, 0) + S('M13 12.4Q12.6 14.4 11.8 14.8M16.4 15Q16.6 17 15 18.4M20 18.4L23.4 21.8M22.4 17.4L24.6 19.4M17.6 22L19.8 24.4', P, 1.5),
      S('M3 3L6 12.6L12.6 6ZM10 10L24 24', K, 6) + L('M10 10L24 24M16 10.4L10.4 16M20 14L14 20M22.6 18.6L18.6 22.6M24 24L29 20.4M24 24L20.4 29', G, 2) + F('M3 3L6 12.6L12.6 6Z', G, K, 1.9, 4) + S('M6.3 6.3L8.3 8.3M8.3 6.3L6.3 8.3', W, 1.1)],
    packet: [grad(C, V, P) + S(wave(4.2), K, 5.4) + S(wave(4.2), 'url(#g)', 2.3) + tip(C), grad(G, P, V) + `<path d="M4.4 13.6L29 29L13.6 4.4Z" fill="${K}" stroke="${K}" stroke-width="4" stroke-linejoin="round"/>` + D(9.4, 9.4, 6.4, K, 2) + `<path d="M4.4 13.6L29 29L13.6 4.4Z" fill="url(#g)"/>` + D(9.4, 9.4, 6.4, G, 0) + D(9.4, 9.4, 3.6, '#fff6d8', 0)],
    spin: [ball(V, C, 0), ball(P, G, 1)],
    hole: [hole(G, P, turned(jet('M0 0L1.9 10V30L0 40L-1.9 30V10Z', 0.76))), hole(G, P, turned(jet('M0 0L4 11L2.6 20L4.4 30L0 40L-4.4 30L-2.6 20L-4 11Z', 0.95) + S('M0 5V35', '#fff', 1.6)))],
    pen: [pen(V), `<g transform="translate(3 .2) scale(.92)">${pen(V)}</g>` + F('M5.2 5.4Q8 9.8 8 11.8A2.9 2.9 0 0 1 2.2 11.8Q2.2 9.8 5.2 5.4Z', P, P, 0.4, 3) + S('M4 12Q4.2 13 5 13.2', W, 1, 'opacity=".8"')],
    mouse: [mouse(D(5.8, -1.6, 1.3, W, 0), 'M25 2Q30 5 32 0.6T37 -2'), mouse(S('M4.2 -0.8L5.8 -2.6L7.4 -0.8', W, 1.4), 'M25 2Q30 1.4 29.4 -3T31.4 -7.4', F('M7 9H20.6V16.6Z', G, G, 1, 3.6) + D(16.4, 11.4, 1.1, dk(G, 0.55), 0) + D(19, 13.9, 0.8, dk(G, 0.55), 0))],
    yarn: [L('M3 3L16 16', G, 2.6) + L('M24.6 25Q24.4 29.6 28.6 29', C, 1.8) + `<g transform="translate(5 5)">${yarn(8.6, 0, P, C)}</g>`, L('M3 3L16 16', G, 2.6) + L('M24.6 25Q24.4 29.6 28.6 29', C, 1.8) + F('M11.8 18L11 9.4L17 12.6ZM26.2 18L27 9.4L21 12.6Z', P, dk(P, 0.5)) + `<g transform="translate(5 6)">${yarn(8.6, 0, P, C)}</g>` + eye(15.8, 20, 2.5, 1.25) + eye(22.4, 20, 2.5, 1.25)],
    lens: [lens(W, V, S('M8 13.4Q8 8.4 12.6 7.8', W, 1.7, 'opacity=".9"') + D(13, 13, 1.3, P, 0)), lens(G, P, `<path d="M4.4 13Q13 3.4 21.6 13Q13 22.6 4.4 13Z" fill="${C}"/><ellipse cx="13" cy="13" rx="2.1" ry="4.7" fill="${K}"/>` + D(14.6, 10.6, 1.1, '#fff', 0))],
    rocket: [rocket(L('M-2.6 20.4H2.6', W, 2)), rocket(F('M-3.8 18.6Q-6 25 -2.6 27.4L-1.6 25.4L0 33L1.6 25.4L2.6 27.4Q6 25 3.8 18.6Z', G, G, 0.8, 3.4) + S('M0 20.4V25.6', '#fff', 2.6))],
    die: [die([[13.5, 13.5]], C, V), `<g transform="translate(.6 0) rotate(11 3 3) scale(.86)">${die([[8.6, 8], [8.6, 13.5], [8.6, 19], [18.4, 8], [18.4, 13.5], [18.4, 19]], P, V)}</g>`],
    magnet: [poles(''), poles('') + nut(9, 9, 1.02)],
    bulb: [bulb(V, dk(V), ''), glow(G) + `<circle cx="10" cy="10" r="10" fill="url(#g)"/>` + bulb(G, G, '')],
    flask: [tube(P, D(-1, 13.6, 1, G, 0) + D(1.2, 17.4, 1.4, G, 0) + D(-1, 21, 1, G, 0), 0), tube(G, D(-3.4, -0.6, 2.6, P) + D(3.6, -0.4, 2.8, P) + D(0, -0.6, 3, P, 0) + D(0.8, -1.4, 0.9, '#fff', 0) + D(-1, 9, 1.1, W, 0) + D(1.4, 14, 1.4, W, 0) + D(-1, 19.4, 1, W, 0), 1)],
    atom: [orbits(V) + D(19.4, 19.4, 2.8, P) + D(16.6, 30, 1.6, C) + D(30, 16.6, 1.6, C), orbits(V) + D(19.4, 19.4, 4.8, G) + D(18, 18, 1.4, '#fff', 0) + D(22.2, 8.8, 1.9, C) + D(8.8, 22.2, 1.9, C)],
    flake: [crystal(C, 0), crystal(C, 1)],
    ufo: [saucer, turned(`<path d="M-6.4 13L-10.4 29Q0 33.4 10.4 29L6.4 13Z" fill="${K}" opacity=".7"/><path d="M-5.6 13L-9.4 28.4Q0 32.4 9.4 28.4L5.6 13Z" fill="${G}" opacity=".5"/>`) + '<g transform="translate(7.5 2.2) scale(.8)">' + F('M11.4 17.4L14 19.6H18L20.6 17.4V23.6Q20.2 26.6 16 26.6T11.4 23.6Z', C, dk(C, 0.2), 1.6, 3.4) + D(14.2, 22.6, 1, W, 0) + D(17.8, 22.6, 1, W, 0) + '</g>' + saucer],
  };
}

// The four colours of the palette in use, or the neon ones. The first and third are opposites in every palette, so the second is
// whichever of the other two stands out more next to both. A dark one is lifted, because a cursor has to be found at once
const colourGap = (a, b) => { const m = (a[0] + b[0]) / 2, [r, g, l] = a.map((v, i) => (v - b[i]) ** 2); return Math.sqrt((2 + m / 256) * r + 4 * g + (2 + (255 - m) / 256) * l); };
function cursorCols() {
  const cb = Settings.cb && Settings.cb !== 'off', S = cb ? CB_MODES[Settings.cb] && CB_MODES[Settings.cb].phase : (PALETTES[Save.d && Save.d.cos.pal] || {}).stops; if (!S) return CURSOR_COLS;
  const [C, a, G, b] = CURSOR_COLS.map((_, i) => { const c = S[Math.floor(i * S.length / 4)], l = (c[0] * 0.3 + c[1] * 0.59 + c[2] * 0.11) / 255, f = l < 0.42 ? (0.42 - l) / (1 - l) : 0; return c.map(v => v + (255 - v) * f); });
  const gap = c => Math.min(colourGap(c, C), colourGap(c, G));
  return (gap(b) > gap(a) ? [C, b, G, a] : [C, a, G, b]).map(hexStr);
}
const cursorSvg = (body, px) => 'data:image/svg+xml,' + encodeURIComponent(`<svg xmlns="http://www.w3.org/2000/svg" width="${px}" height="${px}" viewBox="0 0 32 32">${body}</svg>`);
const cursorPic = (body, px) => new Promise((ok, no) => { const i = new Image(); i.onload = () => { const c = makeCanvas(px, px); c.getContext('2d').drawImage(i, 0, 0, px, px); ok(c); }; i.onerror = no; i.src = cursorSvg(body, px); });
// puts a cursor on a part of the page: --cur at rest and --cur-on over a button. The style sheet falls back to the system's own without them
const CURSOR_SET = ['image-set', '-webkit-image-set'].find(f => window.CSS && CSS.supports('cursor', f + '(url("a.png") 1x,url("b.png") 2x) 3 3,auto')); // sharp on a dense screen, where the browser can
async function wearCursor(node, id, cols) {
  const art = cursorArt(cols)[id], hot = on => { const h = [(on && CURSORS[id].on) || CURSORS[id].at].flat(); return `${h[0]} ${h[h.length - 1]}`; }, want = node.dataset.cur = id + cols.join(); // a later choice wins
  try {
    const set = await Promise.all(art.map(async (body, on) => { const [a, b] = (await Promise.all([32, 64].map(px => cursorPic(body, px)))).map(c => `url("${c.toDataURL()}")`); return `${CURSOR_SET ? `${CURSOR_SET}(${a} 1x,${b} 2x)` : a} ${hot(on)},${on ? 'pointer' : 'auto'}`; }));
    if (node.dataset.cur === want) { node.style.setProperty('--cur', set[0]); node.style.setProperty('--cur-on', set[1]); }
  } catch (e) { node.style.removeProperty('--cur'); node.style.removeProperty('--cur-on'); }
}
function applyCursor() {
  const id = Save.d && CURSORS[Save.d.cos.cursor] ? Save.d.cos.cursor : 'neon', cols = cursorCols(), root = document.documentElement;
  if (root.dataset.cur !== id + cols.join()) wearCursor(root, id, cols);
}
// a card in the cabinet: the cursor at rest, and next to it over a button
function cursorCard(c, id) { cursorArt(cursorCols())[id].forEach((body, on) => cursorPic(body, 124).then(p => c.drawImage(p, on ? 138 : 2, 4), () => {})); }
