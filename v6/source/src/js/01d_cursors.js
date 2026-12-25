// ---------- the cabinet's mouse cursors ----------
// name, cost in medals, the pixel that clicks (at), and what the card says (desc). The pictures are in cursorArt, below.
const CURSORS = {
  neon: { name: 'Neon sign', cost: 0, at: 3, desc: 'A bent glass tube in the game’s colours. It lights up full over a button.' },
  superposition: { name: 'Superposition', cost: 2, at: 3, desc: 'An arrow in two places at once, like the title. Over a button it is measured: one bright arrow.' },
  tail: { name: 'Cat tail', cost: 3, at: 3, desc: 'A neon arrowhead with a cat’s tail. The tail flicks over a button.' },
  laser: { name: 'Laser dot', cost: 3, at: 16, desc: 'A lecturer’s laser pointer, the one thing no cat can ignore. It locks on over a button.' },
  eyes: { name: 'Watching arrow', cost: 3, at: 3, desc: 'A normal arrow, but it looks at you. It smiles over a button.' },
  pixel: { name: 'Arcade', cost: 3, at: 3, desc: 'Chunky pixels from an old machine. It flashes over a button.' },
  paw: { name: 'Paw', cost: 4, at: 2, desc: 'A paw reaching in with one claw out. The beans light up over a button.' },
  ket: { name: 'Ket', cost: 4, at: 3, desc: 'The corner of a ket with ψ inside. Over a button it closes on an answer.' },
  pen: { name: 'Fountain pen', cost: 4, at: 3, desc: 'For signing the paper. The barrel changes ink over a button.' },
  cat: { name: 'Box cat', cost: 5, at: 2, desc: 'The cat itself. The tip of its ear does the clicking. Over a button it is alive and dead.' },
  fish: { name: 'Fish', cost: 5, at: 3, desc: 'A neon fish. Over a button the cat has already been.' },
  spin: { name: 'Spin', cost: 5, at: 3, desc: 'A qubit’s arrow pointing out of its sphere. It flips colour over a button.' },
  box: { name: 'The box', cost: 6, at: 3, desc: 'A closed box, corner first. Over a button it opens, and guess who is inside.' },
  packet: { name: 'Wave packet', cost: 6, at: 3, desc: 'A particle with its wave trailing behind. The wave grows over a button.' },
  hole: { name: 'Black hole', cost: 7, at: 16, desc: 'A small black hole with a glowing ring. The middle is what clicks.' },
};
const CURSOR_COLS = ['#4cf2ff', '#ff3fb4', '#ffcf4a', '#7d5cff']; // the neon ones, for the default palette

// Every cursor as the inside of a 32 x 32 SVG: [at rest, over a button], drawn with four colours. K is the dark edge that keeps it
// readable on a light page, W the white, and dk(c) a dark fill that goes with c.
function cursorArt([C, P, G, V]) {
  const W = '#ece7ff', K = '#0c0a18', dk = (c, f = 0.15) => { const a = hex3(K); return hexStr(hex3(c).map((v, i) => a[i] + (v - a[i]) * f)); };
  const arrow='M3 3V23.4L8.4 18.6L12 26.8L15.8 25.1L12.2 17.1H19.6Z';
  const A=(f,s,x=0,y=0,w=1.7,o=1)=>`<path d="${arrow}" transform="translate(${x} ${y})" fill="${f}" stroke="${s}" stroke-width="${w}" stroke-linejoin="round" opacity="${o}"/>`;
  const halo=(d,w=5)=>`<path d="${d}" fill="${K}" stroke="${K}" stroke-width="${w}" stroke-linejoin="round" stroke-linecap="round"/>`;
  const head='M2.6 2.6L10.6 7.6Q15.5 6.4 20.4 7.6L27.6 3.6L27.8 18.4Q27.6 27.8 18.6 27.8H13Q4.6 27.8 4.2 18.4Z';
  const cat=(c,eyes)=>halo(head,4.4)+`<path d="${head}" fill="${dk(c)}" stroke="${c}" stroke-width="1.9" stroke-linejoin="round"/>${eyes}<path d="M14.6 20.4l1.4 1.3l1.4-1.3M16 21.7v1.2" fill="none" stroke="${c}" stroke-width="1.3" stroke-linecap="round" stroke-linejoin="round"/><path d="M7 20.6l-5.4-.6M7 23l-5 1.4M25 20.6l5.4-.6M25 23l5 1.4" stroke="${c}" stroke-width="1" stroke-linecap="round" opacity=".85"/>`;
  const eye=(x,r=2.7,p=1.15)=>`<ellipse cx="${x}" cy="15.4" rx="${r}" ry="${r*1.12}" fill="${W}"/><circle cx="${x}" cy="15.4" r="${p}" fill="${K}"/>`;
  const tri='M3 3L4.4 19.6L9.4 14.4L16.6 13.4Z';
  const tail=(d,a,b)=>`<path d="${d}" fill="none" stroke="${K}" stroke-width="6.4" stroke-linecap="round"/>`+halo(tri,4.4)+`<path d="${d}" fill="none" stroke="${a}" stroke-width="3.1" stroke-linecap="round"/><path d="${d}" fill="none" stroke="${b}" stroke-width="3.1" stroke-linecap="round" pathLength="100" stroke-dasharray="0 72 60 0"/><path d="${tri}" fill="${a}" stroke="${a}" stroke-width="1.4" stroke-linejoin="round"/>`;
  const pawP='M28.6 24.6L19.6 15.4Q21.2 9.6 16.4 8.2Q13.6 4.6 9.8 7.2Q5.4 6.8 6.6 11.2Q4.6 15.2 8.8 16.8Q10.6 21.4 15.8 19.8L24.6 28.6';
  const paw=(c,b,claw)=>`<path d="${pawP}" fill="${K}" stroke="${K}" stroke-width="5" stroke-linejoin="round" stroke-linecap="round"/><path d="M2.4 2.4L10.2 6.6L6.6 10.2Z" fill="${claw}" stroke="${K}" stroke-width="1"/><path d="${pawP}" fill="${dk(c)}" stroke="${c}" stroke-width="1.9" stroke-linejoin="round" stroke-linecap="round"/><g fill="${b}"><circle cx="9.7" cy="13.3" r="1.35"/><circle cx="10.9" cy="10" r="1.35"/><circle cx="14.4" cy="10.4" r="1.35"/><ellipse cx="14.6" cy="15" rx="2.7" ry="2.2" transform="rotate(45 14.6 15)"/></g>`;
  const ket=(c,b,t)=>`<path d="M3 19.6V3H19.6" fill="none" stroke="${K}" stroke-width="6.4" stroke-linejoin="round" stroke-linecap="round"/><path d="M29 15.4L15.4 29" stroke="${K}" stroke-width="6" stroke-linecap="round"/><path d="M3 19.6V3H19.6" fill="none" stroke="${c}" stroke-width="3" stroke-linejoin="miter" stroke-linecap="round"/><path d="M29 15.4L15.4 29" stroke="${b}" stroke-width="2.4" stroke-linecap="round"/><g fill="none" stroke-linecap="round" stroke="${K}" stroke-width="5">${t}</g><g fill="none" stroke-linecap="round" stroke="${W}" stroke-width="2">${t}</g>`;
  const psi='<path d="M9.4 9.6v3.2q0 4.6 4.3 4.6t4.3-4.6V9.6M13.7 8.6v12.2"/>';
  const las=(r,o)=>`<defs><radialGradient id="g"><stop offset="0" stop-color="${P}" stop-opacity=".75"/><stop offset=".45" stop-color="${P}" stop-opacity=".28"/><stop offset="1" stop-color="${P}" stop-opacity="0"/></radialGradient></defs><circle cx="16" cy="16" r="15" fill="url(#g)"/><circle cx="16" cy="16" r="${r+1.6}" fill="none" stroke="${K}" stroke-width="1.4" opacity=".7"/><circle cx="16" cy="16" r="${r}" fill="${P}"/><circle cx="16" cy="16" r="${r*.52}" fill="#fff"/>${o}`;
  const S=(d,c,w=1.9,x='')=>`<path d="${d}" fill="none" stroke="${c}" stroke-width="${w}" stroke-linejoin="round" stroke-linecap="round" ${x}/>`;
  const grad=(id,a,b,c)=>`<defs><linearGradient id="${id}" x1="0" y1="0" x2="1" y2="1"><stop offset="0" stop-color="${a}"/><stop offset=".5" stop-color="${b}"/><stop offset="1" stop-color="${c}"/></linearGradient></defs>`;
  const neon=(f,a,b,c)=>grad('g',a,b,c)+`<path d="${arrow}" fill="none" stroke="${b}" stroke-width="7" stroke-linejoin="round" opacity=".28"/>`+A(K,K,0,0,4.6)+`<path d="${arrow}" fill="${f?'url(#g)':K}" stroke="${f?'#fff':'url(#g)'}" stroke-width="${f?1.2:2.3}" stroke-linejoin="round"/>`;
  // a wide arrow with room for a face
  const fat='M3 3L3.6 25.4L10.6 20.2L15.4 28.2L20.2 25.2L15.8 17.8L24.4 15.4Z';
  const eyed=(c,e)=>halo(fat,4.8)+`<path d="${fat}" fill="${dk(c)}" stroke="${c}" stroke-width="2" stroke-linejoin="round"/>${e}`;
  const px=(rows,m)=>rows.map((r,y)=>[...r].map((ch,x)=>m[ch]?`<rect x="${2+x*2}" y="${2+y*2}" width="2.04" height="2.04" fill="${m[ch]}"/>`:'').join('')).join('');
  const PA=['k','kk','kck','kwck','kwcck','kwccck','kwcccck','kwccccck','kwccckkkk','kcckppk','kck kppk','kk   kppk','      kk'];
  const boxF='M3 11.4L16 16.2L29 11.4V23.4L16 29L3 23.4Z';
  const box=(open)=>halo(open?'M3 3L3 11.4M29 11.4L29 3.6'+boxF:'M3 4.4L15.4 1.8L29 4.4V21.8L16 28L3 21.8Z',4.6)+(open?
    S('M8.4 15V6.4L11.8 9.2H20.2L23.6 6.4V15',P,1.9).replace('fill="none"',`fill="${dk(P)}"`)+`<ellipse cx="13" cy="12.4" rx="1.5" ry="1.7" fill="${W}"/><ellipse cx="19" cy="12.4" rx="1.5" ry="1.7" fill="${W}"/>`+`<path d="${boxF}" fill="${dk(G)}" stroke="${G}" stroke-width="1.9" stroke-linejoin="round"/>`+S('M16 16.4V28.6',G,1.6)+S('M3 11.4L3 3L7.4 6.2',G)+S('M29 11.4L29 4L24.8 7',G)
    :`<path d="M3 4.4L16 9.8V28L3 21.8Z" fill="${dk(G)}"/><path d="M29 4.4L16 9.8V28L29 21.8Z" fill="${dk(G, 0.22)}"/><path d="M3 4.4L15.4 1.8L29 4.4L16 9.8Z" fill="${dk(G, 0.4)}"/>`+S('M3 4.4L16 9.8V28L3 21.8ZM29 4.4L16 9.8V28L29 21.8ZM3 4.4L15.4 1.8L29 4.4',G)+S('M22.4 3.2L9.4 7.2V12.4',P,2.4)+S('M19.8 14.6v2.2q0 2.5 2.5 1.4t2.5-3.4v-2.2M22.3 12.4v9',W,1.4));
  const fishB='M3 3Q15.6 3.4 20 13.4L28.6 12.6Q25.8 17 27 20.4Q27.6 24 28.2 28.2Q24 27.6 20.4 27Q17 25.8 12.6 28.6L13.4 20Q3.4 15.6 3 3Z';
  const fish=halo(fishB,4.4)+`<path d="${fishB}" fill="${dk(C)}" stroke="${C}" stroke-width="1.9" stroke-linejoin="round"/><circle cx="9.6" cy="9.4" r="1.7" fill="${W}"/>`+S('M13 12.4Q12.6 14.4 11.8 14.8M16.4 15Q16.6 17 15 18.4M20 18.4L23.4 21.8M22.4 17.4L24.6 19.4M17.6 22L19.8 24.4',P,1.5);
  const boneD='M3 3L6 12.6L12.6 6ZM10 10L24 24M16 10.4L10.4 16M20 14L14 20M22.6 18.6L18.6 22.6M24 24L29 20.4M24 24L20.4 29';
  const bones=S(boneD,K,6)+`<path d="M3 3L6 12.6L12.6 6Z" fill="${K}" stroke="${G}" stroke-width="1.9" stroke-linejoin="round"/>`+S('M10 10L24 24M16 10.4L10.4 16M20 14L14 20M22.6 18.6L18.6 22.6M24 24L29 20.4M24 24L20.4 29',G,2)+S('M6.3 6.3L8.3 8.3M8.3 6.3L6.3 8.3',W,1.1);
  const waveD=a=>{let d='';for(let i=0;i<=60;i++){const t=i/60,s=6+t*31,y=Math.sin(t*Math.PI)*a*Math.sin(t*22),q=Math.SQRT1_2;d+=(i?'L':'M')+(s*q+y*q+1).toFixed(1)+' '+(s*q-y*q+1).toFixed(1)}return d};
  const packet=(a,c1,c2,c3)=>grad('g',c1,c2,c3)+S(waveD(a),K,5.4)+S(waveD(a),'url(#g)',2.3)+`<path d="M2 2L11.6 4.6L4.6 11.6Z" fill="${c1}" stroke="${K}" stroke-width="1.6" stroke-linejoin="round"/><path d="M3.4 3.4L9.6 5L5 9.6Z" fill="${c1}"/>`;
  const bloch=(c,v,up)=>`<circle cx="18" cy="18" r="11" fill="${K}" stroke="${K}" stroke-width="5.4"/><circle cx="18" cy="18" r="11" fill="${dk(c)}" stroke="${c}" stroke-width="1.8"/><ellipse cx="18" cy="18" rx="11" ry="3.8" transform="rotate(-45 18 18)" fill="none" stroke="${c}" stroke-width="1.2" stroke-dasharray="2.4 2" opacity=".8"/>`+S('M18 18L6 6',K,6)+S('M18 18L6 6',v,2.8)+`<path d="M2.4 2.4L12.4 5.4L5.4 12.4Z" fill="${v}" stroke="${K}" stroke-width="1.2" stroke-linejoin="round"/><circle cx="18" cy="18" r="2.4" fill="${W}"/>${up}`;
  const hole=(r,a,b)=>grad('g',a,b,a)+`<circle cx="16" cy="16" r="${r+2.4}" fill="${b}" opacity=".22"/><ellipse cx="16" cy="16" rx="14.4" ry="4.4" transform="rotate(-24 16 16)" fill="none" stroke="${K}" stroke-width="5"/><ellipse cx="16" cy="16" rx="14.4" ry="4.4" transform="rotate(-24 16 16)" fill="none" stroke="url(#g)" stroke-width="2.4"/><circle cx="16" cy="16" r="${r}" fill="#000" stroke="${a}" stroke-width="1.8"/><path d="M2.85 21.85A14.4 4.4 -24 0 0 29.15 10.15" fill="none" stroke="url(#g)" stroke-width="2.6"/><circle cx="16" cy="16" r="1.5" fill="#fff"/>`;
  const nibD='M3 3L15.6 9.4Q19.4 13.4 18.6 18.6L13.4 18.4L9.4 15.6Z',nibO='M3 3L16.4 8.6L20.6 14.2L14.2 20.6L8.6 16.4Z';
  const pen=(c,b,x='')=>S('M17.6 17.6L27.4 27.4',K,11)+halo(nibO,4.6)+S('M18.6 18.6L27.2 27.2',b,7.4)+S('M20.6 17.6L28.2 25.2',W,1.2,'opacity=".7"')+`<path d="${nibO}" fill="${c}" stroke="#fff6d8" stroke-width="1.1" stroke-linejoin="round"/>`+S('M4.6 4.6L11.6 11.6',K,1.3)+`<circle cx="12.4" cy="12.4" r="1.6" fill="${K}"/>${x}`;
  return {
    superposition: [`<g transform="translate(.6 .6) scale(.82)">`+A(K,K,8.6,1.6,5)+A(K,K,2,8.6,5)+A(dk(P, 0.2),P,8.6,1.6,1.9)+A(dk(C, 0.15),C,2,8.6,1.9)+A(K,K,0,0,5.4)+A(W,W,0,0,1)+'</g>',A(K,K,0,0,5)+A(G,'#fff6d8',0,0,1.4)],
    tail: [tail('M10 11Q17 16 14.4 21.6Q12.6 27 18.4 28.2Q24.6 28.8 25 22.6',C,P),tail('M10 11Q19 13.6 18.6 19.6Q18.4 26 24 25.4Q29.4 24.4 27.6 17.6',P,G)],
    cat: [cat(C,eye(11.4)+eye(20.6)),cat(P,eye(11.4,3.1,1.7)+`<path d="M18.4 13.2l4.4 4.4M22.8 13.2l-4.4 4.4" stroke="${W}" stroke-width="1.9" stroke-linecap="round"/>`)],
    paw: [paw(C,P,W),paw(P,G,G)],
    ket: [ket(C,P,psi),ket(G,G,'<path d="M9.2 14.4l3.4 3.8l6.2-7.8"/>')],
    laser: [las(3.4,''),las(4,`<g fill="none" stroke="${K}" stroke-width="4"><path d="M16 3.4v4M16 24.6v4M3.4 16h4M24.6 16h4"/></g><circle cx="16" cy="16" r="9.4" fill="none" stroke="${G}" stroke-width="1.7"/><g fill="none" stroke="${G}" stroke-width="1.9" stroke-linecap="round"><path d="M16 3.6v3.6M16 24.8v3.6M3.6 16h3.6M24.8 16h3.6"/></g>`)],
    neon: [neon(0,C,V,P),neon(1,C,V,P)],
    eyes: [eyed(C,eye(7.9,2.3,1.05)+eye(14.3,2.3,1.05)),eyed(P,S('M5.9 15.6L7.9 13.4L9.9 15.6M12.3 15.6L14.3 13.4L16.3 15.6',W,1.8))],
    pixel: [px(PA,{k:K,c:C,w:'#fff',p:P}),px(PA,{k:K,c:G,w:'#fff',p:P})],
    box: [box(0),box(1)],
    fish: [fish,bones],
    packet: [packet(4.2,C,V,P),packet(6.6,G,P,V)],
    spin: [bloch(V,C,''),bloch(P,G,'')],
    hole: [hole(6.4,G,P),hole(8,C,V)],
    pen: [pen(G,V),pen(G,P)],
  };
}

// the four colours of the palette in use, or the neon ones. A dark one is lifted, because a cursor has to be found at once
function cursorCols() {
  const cb = Settings.cb && Settings.cb !== 'off', S = cb ? CB_MODES[Settings.cb] && CB_MODES[Settings.cb].phase : (PALETTES[Save.d && Save.d.cos.pal] || {}).stops; if (!S) return CURSOR_COLS;
  return CURSOR_COLS.map((_, i) => { const c = S[Math.floor(i * S.length / 4)], l = (c[0] * 0.3 + c[1] * 0.59 + c[2] * 0.11) / 255, f = l < 0.42 ? (0.42 - l) / (1 - l) : 0; return hexStr(c.map(v => v + (255 - v) * f)); });
}
const cursorSvg = (body, px) => 'data:image/svg+xml,' + encodeURIComponent(`<svg xmlns="http://www.w3.org/2000/svg" width="${px}" height="${px}" viewBox="0 0 32 32">${body}</svg>`);
const cursorPic = (body, px) => new Promise((ok, no) => { const i = new Image(); i.onload = () => { const c = makeCanvas(px, px); c.getContext('2d').drawImage(i, 0, 0, px, px); ok(c); }; i.onerror = no; i.src = cursorSvg(body, px); });
// puts a cursor on a part of the page: --cur at rest and --cur-on over a button. The style sheet falls back to the system's own without them
const CURSOR_SET = ['image-set', '-webkit-image-set'].find(f => window.CSS && CSS.supports('cursor', f + '(url("a.png") 1x,url("b.png") 2x) 3 3,auto')); // sharp on a dense screen, where the browser can
async function wearCursor(node, id, cols) {
  const art = cursorArt(cols)[id], at = CURSORS[id].at, want = node.dataset.cur = id + cols.join(); // a later choice wins
  try {
    const set = await Promise.all(art.map(async (body, on) => { const [a, b] = (await Promise.all([32, 64].map(px => cursorPic(body, px)))).map(c => `url("${c.toDataURL()}")`); return `${CURSOR_SET ? `${CURSOR_SET}(${a} 1x,${b} 2x)` : a} ${at} ${at},${on ? 'pointer' : 'auto'}`; }));
    if (node.dataset.cur === want) { node.style.setProperty('--cur', set[0]); node.style.setProperty('--cur-on', set[1]); }
  } catch (e) { node.style.removeProperty('--cur'); node.style.removeProperty('--cur-on'); }
}
function applyCursor() {
  const id = Save.d && CURSORS[Save.d.cos.cursor] ? Save.d.cos.cursor : 'neon', cols = cursorCols(), root = document.documentElement;
  if (root.dataset.cur !== id + cols.join()) wearCursor(root, id, cols);
}
// a card in the cabinet: the cursor, and a smaller one as it looks over a button
function cursorCard(c, id) { const art = cursorArt(cursorCols())[id]; [[104, 4, 4], [76, 114, 114]].forEach(([px, x, y], on) => cursorPic(art[on], px).then(p => c.drawImage(p, x, y), () => {})); }
