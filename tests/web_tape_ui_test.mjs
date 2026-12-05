// SPDX-License-Identifier: GPL-3.0-only
// node tests/web_tape_ui_test.mjs
import assert from "node:assert/strict";
import { readFile } from "node:fs/promises";

for (const [board, path] of ["build/emu/mel.wasm", "build/emu/mel-smk37.wasm"].entries()) {
  const wasm = await readFile(path);
  const advance = (ex, ms) => {
    const until = ex.web_now_ms() + ms;
    while (ex.web_now_ms() < until) ex.web_render(1024);
  };
  const { instance: { exports: initial } } = await WebAssembly.instantiate(wasm, {});
  initial.web_boot(); initial.web_enc(board ? 1 : 0, 1); advance(initial, 3000);
  const seed = new Uint8Array(initial.memory.buffer, initial.web_settings(), initial.web_settings_len()).slice();
  const skirt = ((48 >> 3) << 11) | ((40 >> 2) << 5) | (65 >> 3);
  for (const length of [0, 1]) {
    const { instance: { exports: ex } } = await WebAssembly.instantiate(wasm, {});
    const settings = seed.slice(), values = new DataView(settings.buffer);
    values.setInt16(4, 0, true); // FLUTE
    values.setInt16(4 + 6 * 2, 0, true); // no layer
    values.setInt16(4 + 36 * 2, length, true); // LENGTH
    new Uint8Array(ex.memory.buffer, ex.web_settings(), settings.length).set(settings);
    ex.web_settings_set_len(settings.length); ex.web_boot(); advance(ex, 200);
    const screen = () => new Uint16Array(ex.memory.buffer, ex.web_screen(), 240 * 240);
    const lampt = screen()[48 * 240 + 5]; // active instrument marker uses the selected COLOUR
    const reel = () => screen().slice(240 * 3, 240 * 22).filter((_, i) => i % 240 >= 3 && i % 240 < 22);
    const bar = () => screen().slice(240 * 58 + 17, 240 * 58 + 57);
    const remaining = () => bar().filter(c => c === lampt).length;
    const idle = reel(); advance(ex, 400);
    assert.deepEqual(reel(), idle, "reel must remain still in silence");
    ex.web_midi(0x90, 59, 100); advance(ex, 500); // recorded tape root, close to eight real seconds
    const early = remaining(), playing = reel();
    advance(ex, 400);
    assert.notDeepEqual(reel(), playing, "reel must rotate while audio sounds");
    advance(ex, 3000);
    if (length) {
      assert.ok(early > 30, "the tape indicator must begin nearly full");
      assert.ok(remaining() > 0 && remaining() < early, "remaining tape must decrease while held");
      const middle = remaining();
      ex.web_midi(0x90, 71, 100); advance(ex, 200);
      assert.ok(remaining() <= middle, "adding a fresh tape to a chord must not refill the older tape's indicator");
      ex.web_midi(0x80, 71, 0); advance(ex, 200);
      advance(ex, 6500);
      assert.equal(remaining(), 0, "an exhausted tape must leave no remaining segment");
      assert.ok(bar().every(c => c === skirt), "an exhausted held tape must retain the empty track");
      const exhausted = reel(); advance(ex, 400);
      assert.deepEqual(reel(), exhausted, "reel must stop when the held tape runs out");
    } else {
      assert.equal(early, 0, "AS HELD must not show a remaining-tape segment");
      assert.equal(remaining(), 0, "AS HELD must keep the indicator hidden while playing");
    }
    ex.web_midi(0x80, 59, 0); advance(ex, 2500);
    const stopped = reel(); advance(ex, 400);
    assert.deepEqual(reel(), stopped, "reel must stop after the release tail");
    assert.ok(!bar().every(c => c === skirt), "the indicator must hide after notes release");
    if (length) {
      ex.web_midi(0x90, 59, 100); advance(ex, 400);
      assert.ok(remaining() > 30, "a rewound tape must restart with a full indicator");
    }
  }
  console.log(`${path}: reel motion, idle stop, tape depletion, exhaustion, rewind and AS HELD: OK`);
}
