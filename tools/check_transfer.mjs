// Exercise the installer's real click handlers with a simulated serial peer.
import assert from 'node:assert/strict';
import { webcrypto } from 'node:crypto';
import { readFileSync } from 'node:fs';
import { test } from 'node:test';
import vm from 'node:vm';

const page = readFileSync(new URL('../web/index.html', import.meta.url), 'utf8');
const wifi = new vm.Script(readFileSync(new URL('../web/wifi.js', import.meta.url), 'utf8'));
const script = new vm.Script(page.match(/<script>([\s\S]*?)<\/script>/)[1], { filename: 'index.html' });
const normal = 'mons/p001.bin', shiny = 'mons/ps001.bin';

function pack(names = [normal, shiny], pixels = [1, 2]) {
  const bytes = [84, 80, 65, 75, names.length, 0];
  for (const name of names) bytes.push(name.length, ...Buffer.from(name), 1, 0, 0, 0);
  return Uint8Array.from([...bytes, ...pixels]).buffer;
}

function installer() {
  const storage = new Map(), elements = new Map();
  const element = id => {
    if (!elements.has(id)) elements.set(id, {
      textContent: '', append() {}, disabled: false, addEventListener() {}, style: {}, firstElementChild: {style: {}}
    });
    return elements.get(id);
  };
  const buttons = ['kanto', 'johto', 'missing'].map(region => ({ dataset: {region}, disabled: region === 'missing' }));
  const state = {
    data: pack(), calls: [], send: async () => true,
    write(name, data) {
      this.calls.push([name, data[0]]);
      return this.send(name);
    }
  };
  const context = vm.createContext({
    state, navigator: {serial: {},language:'en'}, crypto: webcrypto, TextEncoder, TextDecoder,
    localStorage: { getItem: k => storage.get(k), setItem: (k, v) => storage.set(k, v) },
    document: { createElement: () => ({append(){},setAttribute(){}}), getElementById: element, querySelectorAll: s => s === '[data-region]' ? buttons : [] },
    fetch: async () => ({ok: true, json: async () => ({}), arrayBuffer: async () => state.data})
  });
  wifi.runInContext(context);
  script.runInContext(context);
  vm.runInContext(`writer = {};
    sendOne = (name, data) => state.write(name, data);`, context);
  return { buttons, state, element, parse: context.parsePak, log: () => element('log').textContent };
}

test('reject malformed indexes, paths, duplicates and payload sizes before PUT', () => {
  const {parse} = installer();
  assert.equal(parse(pack()).length, 2);
  for (const bytes of [pack([], []), pack([normal, normal]), pack(['mons/../x.bin'], [1]),
      pack(['mons/x\n.bin'], [1]), pack().slice(0, 8), pack().slice(0, -1), pack(undefined, [1,2,3])]) {
    assert.throws(() => parse(bytes));
  }
});

test('a failed file leaves retry enabled and reports no success', async () => {
  const {buttons, state, log} = installer();
  state.send = async name => name !== shiny;
  await buttons[0].onclick();
  assert.doesNotMatch(log(), /done/i);
  assert.equal(buttons[0].disabled, false);
  state.send = async () => true;
  await buttons[0].onclick();
  assert.deepEqual(state.calls, [[normal,1], [shiny,2], [shiny,2]]);
  assert.match(log(), /done/i);
});

test('a disconnect preserves progress but same-length replacement data is resent', async () => {
  const {buttons, state, log} = installer();
  state.send = async name => { if (name === shiny) throw Error('unplugged'); return true; };
  await buttons[0].onclick();
  assert.match(log(), /unplugged/);
  state.send = async () => true;
  state.data = pack(undefined, [3, 2]);
  await buttons[0].onclick();
  assert.deepEqual(state.calls, [[normal,1], [shiny,2], [normal,3], [shiny,2]]);
});

test('only one transfer owns the port, and missing packs stay disabled', async () => {
  const {buttons, state, element} = installer();
  const transfer = buttons[0].onclick();
  const locked = buttons.every(b => b.disabled) && element('files').disabled;
  await Promise.all([transfer, buttons[1].onclick()]);
  assert.equal(locked, true);
  assert.equal(state.calls.length, 2);
  assert.deepEqual(buttons.map(b => b.disabled), [false, false, true]);
  assert.equal(element('files').disabled, false);
});

test('invalid manual input cancels the whole selection before the first write', async () => {
  const {state, element} = installer();
  const target = element('files');
  target.files = [normal.slice(5), 'bad\nname.bin'].map(name => ({
    name, size: 1, arrayBuffer: async () => Uint8Array.of(1).buffer
  }));
  await target.onchange({target});
  assert.equal(state.calls.length, 0);
});
