import assert from 'node:assert/strict';
import {existsSync, readFileSync} from 'node:fs';
import vm from 'node:vm';

const read = name => readFileSync(new URL('../web/'+name, import.meta.url),'utf8');
const site = 'https://ho0-kim.github.io/TamaPoke_Ultimate/';
const repo = 'https://github.com/ho0-kim/TamaPoke_Ultimate/';
const windowsLinks = [repo+'releases', repo+'actions/workflows/windows.yml'];
assert(existsSync(new URL('../.github/workflows/windows.yml', import.meta.url)));
for (const file of ['index.html', 'guide/index.html']) assert(read(file).includes('site.js'), file);
const scripts = ['game.js','site.js','guide/reference.js','guide/dex.js','guide/book.js','status.js'];
const source = scripts.map(name=>read(name)).join('\n');
for (const lang of ['en','es','fr','de','it','pt','zh','ko','ja']) {
  const context = vm.createContext({
    URL, location:{href:site+'guide/?lang='+lang},navigator:{language:'en'},
    document:{body:{id:'guide'}, documentElement:{}}
  });
  const api = vm.runInContext(source+'\n;({chapters,reference,game,condition,speciesName,localStatus})',context);
  const {chapters,reference,game,condition,speciesName} = api;
  assert.equal(chapters.length, new Set(chapters.map(c=>c.id)).size);
  const shots = new Set();
  for (const c of chapters) {
    assert(c.title && c.description,lang+'/'+c.id);
    assert(!/undefined|%u|@[A-Z]/.test(JSON.stringify(c)),lang+'/'+c.id);
    shots.add(c.shot);
    for (const p of c.parts) if(p.shot)shots.add(p.shot);
  }
  for (const shot of shots) {
    const path = new URL('../web/screens/'+lang+'/'+shot+'.png',import.meta.url);
    assert(existsSync(path),path.pathname);
    const png = readFileSync(path);
    assert.equal(png.readUInt32BE(16),466);
    assert.equal(png.readUInt32BE(20),466);
  }
  const readme = read('../README'+(lang==='en'?'':lang==='zh'?'.zh-CN':'.'+lang)+'.md');
  assert(readme.includes('0b189ad') && readme.includes('9424e31'));
  const guide = site+'guide/?lang='+lang;
  for (const [button, target] of [['install', site+'?lang='+lang], ['guide', guide]]) {
    const path = 'docs/buttons/'+button+'-'+lang+'.svg';
    assert(readme.includes(']('+path+')]('+target+')'), 'Check README button link for '+path);
    const icon = read('../'+path).match(/<path\b[^>]*>/)?.[0];
    assert.match(icon ?? '', /\bstroke-width="2"/, 'Restore the 2px icon stroke in '+path);
  }
  const required = new Set([...windowsLinks, site+'?lang='+lang, guide, ...['evolution','dex','moves'].map(id=>guide+'#'+id)]);
  for(const link of readme.matchAll(/(?:src="|\]\()([^")]+)[")]/g)){
    if(windowsLinks.includes(link[1])) {
      required.delete(link[1]);
    } else if(link[1].startsWith(site)) {
      const url = new URL(link[1]);
      required.delete(url.href);
      assert.equal(url.searchParams.get('lang'),lang);
      if(url.hash)assert(chapters.some(c=>'#'+c.id===url.hash));
    } else assert(existsSync(new URL('../'+link[1],import.meta.url)), link[1]);
  }
  assert.deepEqual([...required], [], 'Missing README links for '+lang);
  assert.equal(reference.species.length,1026);
  assert.equal(reference.species[133][4].length,8);
  assert.equal(game.games.flatMap(g=>g[1]).length,36);
  assert.equal(game.moves.length,101);
  let branches=0;
  for(let i=1;i<reference.species.length;i++){
    assert(speciesName(i));
    const [,kinds,stats,learn,rules]=reference.species[i];
    assert(kinds.length && stats.length===6);
    for(const [id] of learn)assert(game.moves[id-1]);
    for(const r of rules){
      assert(speciesName(r[0]));
      const text=condition(r);
      assert(text && !/undefined|%u|@[A-Z]/.test(text),lang+'/'+i);
      branches++;
    }
  }
  assert.equal(branches,485);
  if(lang==='ja'){
    assert.equal(speciesName(25),'ピカチュウ');
    assert.equal(speciesName(1025),'モモワロウ');
    assert.match(api.localStatus('Connected. Choose a sprite pack.'),/接続/);
  }
  if(lang==='ko'){
    assert.equal(speciesName(133),'이브이');
    assert.match(condition(reference.species[57][4][0]),/분노의주먹 × 20/);
    assert.match(api.localStatus('Connected. Choose a sprite pack.'),/연결/);
  }
}
console.log('9 languages · 1,025 species · 485 branches · 101 moves · 36 games');
