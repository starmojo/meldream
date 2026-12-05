// SPDX-License-Identifier: GPL-3.0-only
// node tests/web_settings_test.mjs [FM1.wasm SMK37.wasm]
import assert from "node:assert/strict";
import { readFile } from "node:fs/promises";
import vm from "node:vm";

let Processor;
vm.runInNewContext(await readFile("web/emu/worklet.js", "utf8"), {
  WebAssembly,
  Uint8Array,
  sampleRate: 44100,
  AudioWorkletProcessor: class { port = { postMessage() {} }; },
  registerProcessor(name, cls) { Processor = cls; },
});

const paths = process.argv.slice(2);
if (!paths.length) paths.push("build/emu/mel.wasm", "build/emu/mel-smk37.wasm");
for (const [board, path] of paths.entries()) {
  const wasm = await readFile(path);
  const worklet = new Processor();
  await worklet.onMessage({ type: "load", wasm, settings: Array(513).fill(255) });
  const ex = worklet.ex;
  assert.ok(ex, "oversized stored settings must not prevent boot");
  assert.equal(ex.web_settings_len(), -1, "oversized settings are ignored before copying");
  const render = () => ex.web_render(1024);
  for (let i = 0; i < 3; i++) {
    ex.web_button(board ? 12 : 8, 1); render();
    ex.web_button(board ? 12 : 8, 0); render();
  }
  ex.web_enc(board ? 2 : 1, 1); render(); // each new instrument has a single variant
  while (ex.web_now_ms() < 3000) render();
  const n = ex.web_settings_len();
  assert.equal(n, 244, "the glide, scale and eight-bank settings must save");
  assert.ok(n <= ex.web_settings_capacity());
  const saved = new Uint8Array(ex.memory.buffer, ex.web_settings(), n).slice();
  assert.equal(new DataView(saved.buffer).getInt16(4, true), 3);
  for (const size of [236, 252, 262]) {
    const legacy = new Uint8Array(size);
    legacy.set(saved.subarray(0, Math.min(size, saved.length)));
    legacy[0] = 17;
    legacy[2] = 1; // HALF SPEED
    legacy[108] = 60; // a pattern cell
    const reset = new Processor();
    await reset.onMessage({ type: "load", wasm, settings: legacy });
    reset.ex.web_enc(board ? 1 : 0, 1);
    while (reset.ex.web_now_ms() < 3000) reset.ex.web_render(1024);
    const fresh = new Uint8Array(reset.ex.memory.buffer, reset.ex.web_settings(), 244);
    assert.equal(fresh[0], 20);
    assert.equal(fresh[2], 0, "legacy half speed must reset");
    assert.equal(fresh[108], 0, "legacy pattern must reset");
    assert.equal(new DataView(fresh.buffer, fresh.byteOffset).getInt16(4, true), 0);
  }
  const restored = new Processor();
  await restored.onMessage({ type: "load", wasm, settings: saved });
  const rx = restored.ex;
  assert.equal(rx.web_settings_len(), n);
  assert.deepEqual(new Uint8Array(rx.memory.buffer, rx.web_settings(), n), saved);
  const v18 = new Uint8Array(236);
  v18.set(saved.subarray(0, 100));
  v18.set(saved.subarray(108), 100);
  v18[0] = 18; v18[1] = 48; v18[2] = 1;
  v18[100] = 60; v18[130] = 76;
  const migrated = new Processor();
  await migrated.onMessage({ type: "load", wasm, settings: v18 });
  while (migrated.ex.web_now_ms() < 3000) migrated.ex.web_render(1024);
  const current = new Uint8Array(migrated.ex.memory.buffer, migrated.ex.web_settings(), n).slice();
  assert.equal(current[0], 20);
  assert.equal(current[2], 1, "format-18 half speed must survive migration");
  assert.deepEqual(current.subarray(108), v18.subarray(100), "pattern and per-bank controls must survive migration");
  assert.deepEqual(current.subarray(100, 108), new Uint8Array(8), "scale and glide defaults must be OFF, C, MAJOR, 0 ms");
  const v19 = new Uint8Array(242);
  v19.set(saved.subarray(0, 106)); v19.set(saved.subarray(108), 106);
  v19[0] = 19; v19[1] = 51; v19[2] = 1; v19[106] = 64;
  new DataView(v19.buffer).setInt16(4 + 49 * 2, 9, true);
  const migrated19 = new Processor();
  await migrated19.onMessage({ type: "load", wasm, settings: v19 });
  while (migrated19.ex.web_now_ms() < 3000) migrated19.ex.web_render(1024);
  const now = new Uint8Array(migrated19.ex.memory.buffer, migrated19.ex.web_settings(), n);
  assert.equal(now[0], 20); assert.equal(now[2], 1);
  assert.deepEqual(now.subarray(108), v19.subarray(106), "format-19 pattern and per-bank controls must survive");
  assert.equal(new DataView(now.buffer, now.byteOffset).getInt16(4 + 49 * 2, true), 9, "scale root must survive");
  assert.equal(new DataView(now.buffer, now.byteOffset).getInt16(106, true), 0, "new GLIDE must default to zero");
  rx.web_enc(board ? 1 : 0, 1); // SELECT changes tempo, forcing a fresh save after restoring
  while (rx.web_now_ms() < 3000) rx.web_render(1024);
  assert.ok(rx.web_settings_writes() > 0);
  assert.equal(new DataView(rx.memory.buffer).getInt16(rx.web_settings() + 4, true), 3);
  const lighting = saved.slice();
  const prefs = new DataView(lighting.buffer);
  prefs.setInt16(4 + 32 * 2, 50, true); // BRIGHT, in the old reserved EQ slot
  prefs.setInt16(4 + 33 * 2, 2, true); // KEYS
  const backlit = new Processor();
  await backlit.onMessage({ type: "load", wasm, settings: lighting });
  const bx = backlit.ex;
  assert.equal(bx.web_backlight_ns(), 2000);
  assert.equal(bx.web_backlight(0) >>> 0, board ? 0 : 0xffffc000);
  assert.equal(bx.web_backlight(1), board ? 0 : 0x1ff);
  for (let i = 0; i < 3; i++) {
    bx.web_button(board ? 10 : 7, 1); bx.web_render(1024);
    bx.web_button(board ? 10 : 7, 0); bx.web_render(1024);
  }
  bx.web_enc(board ? 5 : 3, 1); bx.web_render(1024); // LIGHTS: AREA -> SYSTEM
  assert.equal(bx.web_backlight_ns(), 2000);
  assert.ok(bx.web_backlight(0) & (1 << (board ? 16 : 12))); // PLAY
  assert.equal(bx.web_backlight(0) & (1 << (board ? 14 : 2)), 0); // FX
  assert.equal(bx.web_backlight(1), 0);
  backlit.publish();
  console.log(`${path}: browser settings save, reload and bounds: OK`);
}
