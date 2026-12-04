// SPDX-License-Identifier: GPL-3.0-only
// node tests/web_performance_test.mjs
import assert from "node:assert/strict";
import { readFile } from "node:fs/promises";
import vm from "node:vm";

for (const [board, path] of ["build/emu/mel.wasm", "build/emu/mel-smk37.wasm"].entries()) {
  const wasm = await readFile(path);
  const instantiate = async () => (await WebAssembly.instantiate(wasm, {})).instance.exports;
  const render = ex => {
    ex.web_render(1024);
    return new Float32Array(ex.memory.buffer, ex.web_out_l(), 1024).slice();
  };
  const advance = (ex, ms) => {
    const until = ex.web_now_ms() + ms;
    while (ex.web_now_ms() < until) render(ex);
  };
  const initial = await instantiate();
  initial.web_boot(); initial.web_enc(board ? 1 : 0, 1); advance(initial, 3000);
  const seed = new Uint8Array(initial.memory.buffer, initial.web_settings(), initial.web_settings_len()).slice();
  const lfo = board ? 7 : 5, edit = board ? 13 : 6, knob = board ? 4 : 2;
  const load = async effect => {
    const ex = await instantiate(), settings = seed.slice(), values = new DataView(settings.buffer);
    // Isolate performance processing from tape modulation and downstream pedal trails.
    for (const pid of [10, 11, 12, 13, 14, 15, 16, 17, 21, 25, 29, 30]) values.setInt16(4 + pid * 2, 0, true);
    values.setInt16(4 + 35 * 2, effect, true);
    new Uint8Array(ex.memory.buffer, ex.web_settings(), settings.length).set(settings);
    ex.web_settings_set_len(settings.length); ex.web_boot();
    return ex;
  };
  for (const first of [lfo, edit]) {
    for (const release of [lfo, edit]) {
      const ex = await load(0), second = first === lfo ? edit : lfo;
      ex.web_button(first, 1); advance(ex, 30);
      ex.web_button(second, 1); advance(ex, 30);
      ex.web_enc(knob, 3); advance(ex, 30);
      ex.web_button(release, 0); advance(ex, 30);
      ex.web_button(release === lfo ? edit : lfo, 0); advance(ex, 3000);
      const saved = new DataView(ex.memory.buffer, ex.web_settings(), ex.web_settings_len());
      assert.equal(saved.getInt16(4 + 35 * 2, true), 3, "chord must open the selector in either order");
      ex.web_button(lfo, 1); advance(ex, 30);
      assert.ok(ex.web_leds(0) & (1 << lfo));
      ex.web_button(lfo, 0); advance(ex, 30);
    }
  }
  for (let effect = 0; effect < 4; effect++) {
    const ex = await load(effect), baseline = await load(effect);
    ex.web_midi(0x90, 60, 100); baseline.web_midi(0x90, 60, 100);
    for (let i = 0; i < 15; i++) assert.deepEqual(render(ex), render(baseline));
    ex.web_button(lfo, 1);
    let different = 0;
    for (let i = 0; i < 15; i++) {
      const wet = render(ex), dry = render(baseline);
      assert.ok(wet.every(Number.isFinite));
      different += wet.filter((value, k) => value !== dry[k]).length;
    }
    assert.ok(different > 1000, "each held effect must audibly change the output");
    assert.ok(ex.web_leds(0) & (1 << lfo));
    ex.web_button(lfo, 0);
    for (let i = 0; i < 3; i++) { render(ex); render(baseline); }
    assert.deepEqual(render(ex), render(baseline), "release must restore unprocessed live audio");
    assert.equal(ex.web_leds(0) & (1 << lfo), 0);
    ex.web_enc(board ? 1 : 0, 1); advance(ex, 30);
    ex.web_button(lfo, 1); advance(ex, 30);
    ex.web_midi(0x80, 60, 0); advance(ex, 5000);
    assert.equal(ex.web_settings_writes(), 0, "holding a frozen effect must defer automatic flash saves");
    ex.web_button(lfo, 0); advance(ex, 3000);
    assert.ok(ex.web_settings_writes() > 0);
  }
  console.log(`${path}: chord selection, audio changes, release, LEDs and deferred saves: OK`);
}

for (const path of ["web/emu/index.html", "web/emu/smk37.html"]) {
  const html = await readFile(path, "utf8"), messages = [], handlers = {};
  const buttons = Object.fromEntries(["LFO", "EDIT", "NOTE REPEAT", "PARA"].map(name =>
    [name, { id: name, g: { classList: { toggle() {} } } }]));
  const context = vm.createContext({ buttons, send: message => messages.push(message),
    keySources: new Map(), window: { addEventListener(name, fn) { handlers[name] = fn; } } });
  vm.runInContext(html.match(/function buttonSet\(name, down\) \{[\s\S]*?\n\}/)[0], context);
  vm.runInContext(html.match(/window\.addEventListener\("blur",[\s\S]*?\n\}\);/)[0], context);
  context.buttonSet(path.includes("smk37") ? "NOTE REPEAT" : "LFO", true);
  handlers.blur();
  assert.equal(messages.length, 2);
  assert.equal(messages[1].down, false, "focus loss must release held buttons");
  assert.ok(html.includes('addEventListener("lostpointercapture", up)'));
  console.log(`${path}: focus loss releases momentary controls: OK`);
}
