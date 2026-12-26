// Sound: the effects, the orchestra and the scores of v6, one file per song, in v6's own notation (src/sound/score.cpp reads it).
import { save } from './page.mjs';
import { cpSync, mkdirSync, readdirSync } from 'fs';

const rows = (o, pad) => Object.entries(o).map(([k, v]) => `${pad}${JSON.stringify(k)}: ${JSON.stringify(v)}`).join(',\n');
export async function music(p, v6, data) {
  const { sfx, clips, seats, instruments, songs, scores, tune } = await p.evaluate(() => {
    const only = o => Object.fromEntries(Object.entries(o).filter(([, v]) => typeof v !== 'function'));
    return { sfx: only(SFX), clips: SFX_CLIPS, seats: SEATS, instruments: ORCH, songs: SONGS, tune: TRACKS.menu.mel,
      scores: Object.fromEntries(Object.entries(SCORES).map(([k, { ready, insts, ...s }]) => [k, JSON.parse(JSON.stringify({ ...s, sec: Object.fromEntries(Object.entries(s.sec).map(([n, { ch, p }]) => [n, { ch, p }])) }))])) };
  });
  save('sound/sfx.json', `{\n "effects": {\n${rows(sfx, '  ')}\n },\n "recordings": {\n${rows(clips, '  ')}\n }\n}\n`);
  save('sound/orchestra.json', `{\n "seats": {\n${rows(seats, '  ')}\n },\n "instruments": {\n${rows(instruments, '  ')}\n },\n "tune": ${JSON.stringify(tune)}\n}\n`);
  save('sound/songs.json', `{\n${rows(songs, ' ')}\n}\n`);
  for (const [id, { sec, name, ...s }] of Object.entries(scores)) {
    const part = q => '    ' + JSON.stringify(q), section = ([n, { ch, p }]) => `  ${JSON.stringify(n)}: { "ch": ${JSON.stringify(ch)}, "p": [\n${p.map(part).join(',\n')} ] }`;
    save(`sound/scores/${id.replace(':', '-')}.json`, `{\n${rows(s, ' ')},\n "sec": {\n${Object.entries(sec).map(section).join(',\n')}\n }\n}\n`);
  }
  for (const [from, to] of [['orchestra', 'orchestra'], ['sounds', 'clips']]) { mkdirSync(`${data}/sound/${to}`, { recursive: true }); for (const f of readdirSync(`${v6}/${from}`)) if (/\.mp3$|LICENSE|README/.test(f)) cpSync(`${v6}/${from}/${f}`, `${data}/sound/${to}/${f}`); }
}
