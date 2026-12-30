// Do both editions read and write the same lab codes?  build/test-labcode > codes.txt; node tools/compare/labcodes.js <Cloud's labcode.js> codes.txt
const fs=require('fs'),{writeLab,readLab}=require(process.argv[2]);const L=JSON.parse(fs.readFileSync('data/text/lab.json'));
const f=s=>s.laws.join()+'|'+s.boss+'|'+s.cats+'|'+s.cheats.join()+'|'+s.things.map(([a,n])=>a+'*'+n+',').join('');let ok=0,n=0;
for(const l of fs.readFileSync(process.argv[3],'utf8').split('\n'))if(l.startsWith('CODE ')){n++;const [,c,...r]=l.split(' ');const s=readLab(L,c);if(s&&f(s)===r.join(' ')&&writeLab(L,s)===c)ok++;else console.log(c,s&&f(s),r)}console.log('js agrees',ok,'of',n);
