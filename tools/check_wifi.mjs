import assert from 'node:assert/strict';
import {readFileSync} from 'node:fs';
import {test} from 'node:test';
import panel from '../web/wifi.js';

test('password modes and UTF-8 lengths survive the USB and AP transports', () => {
  const name='테스트 Wi-Fi';
  assert.equal(panel.text(panel.hex(name)),name);
  assert.equal(panel.command(7,2,name,5,'','keep',false),'put 7 2 5 '+panel.hex(name)+' keep');
  assert.equal(panel.command(2,1,'a',1,'','open',true),'try 2 1 1 61 open');
  assert.ok(panel.command(7,2,name,3,' 8bytes ','new',true).endsWith('2038627974657320'));
  for (const id of ['', 'x'.repeat(33), '한'.repeat(11),'a\nb']) {
    assert.throws(()=>panel.command(1,0,id,1,'','open',false));
  }
  for (const key of ['short','a'.repeat(65),'!'.repeat(64)]) {
    assert.throws(()=>panel.command(1,0,name,1,key,'new',true));
  }
});

test('job completion is bound to the submitted request', async () => {
  const replies=[{task:1,ticket:3,state:1},{task:1,ticket:3,state:1},{task:0,ticket:3,state:2}];
  const commands=[];
  const result=await panel.execute(async command=>{commands.push(command);return replies.shift();},'scan',async()=>{});
  assert.equal(result.state,2);
  assert.deepEqual(commands,['scan','list','list']);
  let id=0;
  await assert.rejects(panel.execute(async()=>({task:2,state:1,ticket:++id}),'test 1 0',async()=>{}));
});

test('USB and phone editors use the same renderer and show untrusted SSIDs as text', async () => {
  const source=readFileSync(new URL('../web/wifi.js',import.meta.url),'utf8');
  assert.ok(readFileSync(new URL('../net_page.h',import.meta.url),'utf8').includes(source));
  const index=readFileSync(new URL('../web/index.html',import.meta.url),'utf8');
  for(const script of index.matchAll(/<script>([\s\S]*?)<\/script>/g))new Function(script[1]);
  assert.equal(source.includes('innerHTML'),false);
  class Element {
    children=[];
    append(child){child.parentElement=this;this.children.push(child);}
    replaceChildren(...children){this.children=children;}
    setAttribute(){} removeAttribute(){} scrollIntoView(){}
    all(){return [this,...this.children.flatMap(c=>c.all())];}
  }
  globalThis.document={createElement:()=>new Element()};
  Object.defineProperty(globalThis,'navigator',{value:{language:'en'},configurable:true});
  const root=new Element(), sent=[];
  const profile='<img onerror=bad>';
  panel.mount(root,async cmd=>{
    sent.push(cmd);
    return {revision:2,state:2,profiles:[[panel.hex(profile),1,0,1,0]],scan:[]};
  });
  const click=async title=>{await root.all().find(el=>el.textContent===title).onclick();};
  await click('Load networks');
  assert.ok(root.all().some(el=>el.textContent==='1. '+profile));
  await click('Edit');
  assert.equal(root.all().find(el=>el.type==='password').value,'');
  assert.deepEqual(sent,['list']);
  const phone = new Element(), commands=[];
  panel.mount(phone,async cmd=>{
    commands.push(cmd);
    return {revision:1,state:cmd.startsWith('try ')?13:0,profiles:[],scan:[[panel.hex('Cafe'),-60,0]]};
  },true);
  const tick=()=>new Promise(resolve=>setImmediate(resolve));
  await tick();
  phone.all().find(el=>el.textContent?.startsWith('Cafe')).onclick();
  assert.ok(!phone.all().some(el=>el.textContent==='Save offline'));
  phone.all().find(el=>el.onchange).value="new";
  const password=phone.all().find(el=>el.type==='password');
  password.value='test-only';
  phone.all().find(el=>el.textContent==='Test & save').onclick();
  await tick();
  assert.deepEqual(commands,['list','try 1 0 1 43616665 '+panel.hex('test-only'),'close']);
  assert.equal(password.value,'');
  assert.equal(phone.children.length,1);

  navigator.language='ja-JP';
  const japanese = new Element();
  panel.mount(japanese,async()=>({revision:1,state:0,profiles:[],scan:[]}),true);
  await tick();
  for (const text of ['設定を終了','周辺を検索','準備完了','＋ ネットワークを追加'])
    assert.ok(japanese.all().some(el=>el.textContent===text),text);

});
