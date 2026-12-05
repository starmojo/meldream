// SPDX-License-Identifier: GPL-3.0-only
// node tests/web_scales_test.mjs
import assert from "node:assert/strict";
import { readFile } from "node:fs/promises";

const wasm = await readFile("build/emu/mel.wasm");
const fresh = async () => (await WebAssembly.instantiate(wasm, {})).instance.exports;
const ex = await fresh();
ex.web_boot();
const advance = ms => {
  const until = ex.web_now_ms() + ms;
  while (ex.web_now_ms() < until) ex.web_render(1024);
};
const button = (id, down) => { ex.web_button(id, down); advance(30); };
const tap = id => { button(id, 1); button(id, 0); };
const strip = () => new Uint16Array(ex.memory.buffer, ex.web_screen() + 148 * 240 * 2, 32 * 240).slice();
const idle = strip();
button(0, 1); button(1, 1); button(0, 0); button(1, 0);
ex.web_enc(2, 1); advance(100); // guide ON
assert.notDeepEqual(strip(), idle, "screen keys must show the scale while silent");
for (let key = 0; key < 27; key++) {
  const id = key + 14;
  assert.equal((ex.web_backlight(id >> 5) >>> (id & 31)) & 1,
    +[0, 2, 4, 5, 7, 9, 11].includes((53 + key) % 12), "C major guide must reach both LED halves");
  assert.equal((ex.web_leds(id >> 5) >>> (id & 31)) & 1, 0, "guide must not use full-brightness indicators");
}
assert.equal(ex.web_backlight_ns(), 0, "BRIGHT 0 must turn off physical guide lighting");
const guide = strip();
ex.web_midi(0x90, 63, 100); advance(300);
assert.ok(ex.web_leds(0) & (1 << 24), "out-of-scale D# must still light while sounding");
assert.notDeepEqual(strip(), guide, "out-of-scale playing must appear on the screen");
const audio = new Float32Array(ex.memory.buffer, ex.web_out_l(), 1024);
assert.ok(audio.some(x => Math.abs(x) > 0.00001), "guide must preserve audio output");
ex.web_midi(0x80, 63, 0); advance(3000);
assert.deepEqual(strip(), guide, "released out-of-scale note must leave the guide intact");
assert.equal(ex.web_settings_writes(), 0, "automatic save waits until leaving SCALE");
ex.web_enc(3, 9); ex.web_enc(4, 5); advance(100); // A minor pentatonic
tap(8); advance(3000); // HOME
const saved = new Uint8Array(ex.memory.buffer, ex.web_settings(), ex.web_settings_len()).slice();
const values = new DataView(saved.buffer);
assert.equal(values.getInt16(6, true), 0, "opening the chord must not change octave");
assert.deepEqual([100, 102, 104].map(offset => values.getInt16(offset, true)), [1, 9, 5]);
const restored = await fresh();
new Uint8Array(restored.memory.buffer, restored.web_settings(), saved.length).set(saved);
restored.web_settings_set_len(saved.length); restored.web_boot();
restored.web_render(1024);
assert.equal(restored.web_leds(0), ex.web_leds(0));
assert.equal(restored.web_leds(1), ex.web_leds(1));
assert.equal(restored.web_backlight(0), ex.web_backlight(0));
assert.equal(restored.web_backlight(1), ex.web_backlight(1));
for (const bright of [0, 50, 100]) {
  const player = await fresh(), prefs = saved.slice(), fields = new DataView(prefs.buffer);
  fields.setInt16(4 + 32 * 2, bright, true);
  fields.setInt16(4 + 33 * 2, 1, true); // AREA SETTINGS must still allow the independent scale guide
  new Uint8Array(player.memory.buffer, player.web_settings(), prefs.length).set(prefs);
  player.web_settings_set_len(prefs.length); player.web_boot(); player.web_render(1024);
  assert.equal(player.web_backlight_ns(), bright * 40, "guide must use exactly the LIGHTS brightness");
  for (let key = 0; key < 27; key++) {
    const id = key + 14;
    assert.equal((player.web_backlight(id >> 5) >>> (id & 31)) & 1,
      +[9, 0, 2, 4, 7].includes((53 + key) % 12), "restored A minor pentatonic must use background key lighting");
    assert.equal((player.web_leds(id >> 5) >>> (id & 31)) & 1, 0);
  }
}
console.log("FM-1 scale guide: LIGHTS brightness, screen, playing indicators, original audio, save and reload: OK");
