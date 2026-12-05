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
  const lfo = board ? 7 : 5, fx = board ? 14 : 2, knob = board ? 4 : 2;
  const enable = (ex, on) => ex.web_enc(knob, on ? 1 : -1);
  const load = async (effect, glide = 0) => {
    const ex = await instantiate(), settings = seed.slice(), values = new DataView(settings.buffer);
    // Isolate performance processing from tape modulation and downstream pedal trails.
    for (const pid of [10, 11, 12, 13, 14, 15, 16, 17, 21, 25, 29, 30]) values.setInt16(4 + pid * 2, 0, true);
    values.setInt16(4 + 35 * 2, effect, true);
    values.setInt16(4 + 51 * 2, glide, true);
    new Uint8Array(ex.memory.buffer, ex.web_settings(), settings.length).set(settings);
    ex.web_settings_set_len(settings.length); ex.web_boot();
    for (let i = 0; i < 4 + effect; i++) {
      ex.web_button(fx, 1); advance(ex, 30);
      ex.web_button(fx, 0); advance(ex, 30);
    }
    return ex;
  };
  for (const active of [false, true]) {
    const ex = await load(3);
    ex.web_enc(board ? 1 : 0, 1); advance(ex, 30);
    enable(ex, active); advance(ex, 30);
    ex.web_button(lfo, 1); advance(ex, 650);
    ex.web_button(lfo, 0); advance(ex, 30);
    advance(ex, 3000);
    assert.equal(ex.web_leds(0) & (1 << lfo), 0, "LFO must remain unassigned with no active indicator");
    if (active) assert.equal(ex.web_settings_writes(), 0, "LFO hold must not disable the active effect");
    else assert.ok(ex.web_settings_writes() > 0, "LFO hold must not activate an effect");
    enable(ex, false); advance(ex, 3000);
    const saved = new DataView(ex.memory.buffer, ex.web_settings(), ex.web_settings_len());
    assert.equal(saved.getInt16(4 + 35 * 2, true), 3, "dedicated FX page must retain its selected effect");
  }
  for (let effect = 0; effect < 4; effect++) {
    const ex = await load(effect), baseline = await load(effect);
    ex.web_midi(0x90, 60, 100); baseline.web_midi(0x90, 60, 100);
    for (let i = 0; i < 15; i++) assert.deepEqual(render(ex), render(baseline));
    enable(ex, true);
    let different = 0;
    for (let i = 0; i < 15; i++) {
      const wet = render(ex), dry = render(baseline);
      assert.ok(wet.every(Number.isFinite));
      different += wet.filter((value, k) => value !== dry[k]).length;
    }
    assert.ok(different > 1000, "each latched effect must audibly change the output");
    assert.equal(ex.web_leds(0) & (1 << lfo), 0);
    enable(ex, false);
    for (let i = 0; i < 3; i++) { render(ex); render(baseline); }
    if (effect) assert.deepEqual(render(ex), render(baseline), "ENABLE OFF must restore live audio");
    else {
      // Changing playback direction restarts the held sample; it cannot match the old forward position.
      const restored = render(ex);
      assert.ok(restored.every(Number.isFinite) && restored.some(x => x !== 0));
    }
    assert.equal(ex.web_leds(0) & (1 << lfo), 0);
    ex.web_enc(board ? 1 : 0, 1); advance(ex, 30);
    enable(ex, true); advance(ex, 30);
    ex.web_midi(0x80, 60, 0); advance(ex, 5000);
    assert.equal(ex.web_settings_writes(), 0, "latched effects must defer automatic flash saves");
    enable(ex, false); advance(ex, 3000);
    assert.ok(ex.web_settings_writes() > 0);
  }
  {
    const ex = await load(0);
    enable(ex, true); advance(ex, 200);
    ex.web_midi(0x90, 76, 100); advance(ex, 300);
    assert.ok(render(ex).some(x => Math.abs(x) > 0.0001), "reverse enabled before playing must accept new notes");
    advance(ex, 3000);
    assert.ok(render(ex).every(x => Math.abs(x) < 0.0001), "reverse must stop after the full sample instead of looping");
    ex.web_midi(0x90, 64, 100); advance(ex, 300);
    assert.ok(render(ex).some(x => Math.abs(x) > 0.0001), "a later note must start its own reversed sample");
  }
  for (const ms of [0, 1000]) {
    const ex = await load(4, ms), baseline = await load(4, ms);
    enable(ex, true); render(ex); render(baseline);
    ex.web_midi(0x90, 60, 100); baseline.web_midi(0x90, 60, 100);
    for (let i = 0; i < 10; i++) assert.deepEqual(render(ex), render(baseline), "first GLIDE note must keep its pitch");
    ex.web_midi(0x90, 72, 100); baseline.web_midi(0x90, 72, 100);
    let different = 0;
    for (let i = 0; i < 15; i++) {
      const wet = render(ex), dry = render(baseline);
      assert.ok(wet.every(Number.isFinite));
      if (!ms) assert.deepEqual(wet, dry, "GLIDE 0 must preserve audio exactly");
      different += wet.filter((x, index) => x !== dry[index]).length;
    }
    if (ms) assert.ok(different > 1000, "GLIDE time must change the transition to the second note");
    assert.equal(ex.web_leds(0) & (1 << lfo), 0);
  }
  console.log(`${path}: dedicated FX pages, idle LFO, complete reverse, GLIDE zero/audio and deferred saves: OK`);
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
  console.log(`${path}: focus loss releases held buttons: OK`);
}
