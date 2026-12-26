// Carries everything that is data from the web version (v6) over to this one: numbers, texts, looks, music.
//   node tools/export-v6.mjs            all of it
//   node tools/export-v6.mjs looks      only that part
import { DATA, V6, openPage } from './export/page.mjs';
import { looks } from './export/looks.mjs';
import { tables } from './export/tables.mjs';
import { music } from './export/music.mjs';
import { cursors } from './export/cursors.mjs';
import { pages } from './export/pages.mjs';
const PARTS = { tables, looks, music: p => music(p, V6, DATA), pages, cursors }, want = process.argv.slice(2), { b, p } = await openPage();
try { for (const [name, run] of Object.entries(PARTS)) if (!want.length || want.includes(name)) { const left = await run(p); if (left && want.includes('left')) console.log([...new Set(left)].join('\n')); } } finally { await b.close(); }
