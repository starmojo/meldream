// SPDX-License-Identifier: GPL-3.0-only
// node tests/web_fx_icons_test.mjs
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
  const icons = ex => {
    const fb = new Uint16Array(ex.memory.buffer, ex.web_screen(), 240 * 240);
    return [60, 82, 104].map(y => fb.slice(240 * (24 + y), 240 * (24 + y + 18))
      .filter((_, index) => index % 240 >= 210 && index % 240 < 237));
  };
  const brightness = pixels => pixels.reduce((sum, c) => sum + (c >> 11) + ((c >> 6) & 31) + (c & 31), 0);
  async function load(mixes) {
    const { instance: { exports: ex } } = await WebAssembly.instantiate(wasm, {});
    const settings = seed.slice(), values = new DataView(settings.buffer);
    [29, 25, 21].forEach((pid, index) => values.setInt16(4 + pid * 2, mixes[index], true));
    new Uint8Array(ex.memory.buffer, ex.web_settings(), settings.length).set(settings);
    ex.web_settings_set_len(settings.length); ex.web_boot(); advance(ex, 300);
    return ex;
  }
  const zero = icons(await load([0, 0, 0]));
  const middle = icons(await load([50, 50, 50]));
  const full = await load([100, 100, 100]), fullIcons = icons(full);
  for (let effect = 0; effect < 3; effect++) {
    assert.ok(new Set(zero[effect]).size > 1, "zero MIX must retain a faint visible icon");
    assert.ok(brightness(zero[effect]) < brightness(middle[effect]), "50% MIX must be more visible than zero");
    assert.ok(brightness(middle[effect]) < brightness(fullIcons[effect]), "100% MIX must be more visible than 50%");
    const mixes = [0, 0, 0]; mixes[effect] = 100;
    const isolated = icons(await load(mixes));
    for (let index = 0; index < 3; index++) {
      assert.deepEqual(isolated[index], index === effect ? fullIcons[index] : zero[index],
        "each MIX must affect only its own icon");
    }
  }
  const fx = board ? 14 : 2;
  full.web_button(fx, 1); advance(full, 650);
  full.web_button(fx, 0); advance(full, 100);
  assert.deepEqual(icons(full), zero, "FX bypass must dim all icons");
  full.web_button(fx, 1); advance(full, 650);
  full.web_button(fx, 0); advance(full, 100);
  assert.deepEqual(icons(full), fullIcons, "restoring FX must restore icon visibility");
  const layer = board ? 8 : 3;
  full.web_button(layer, 1); advance(full, 30);
  full.web_button(layer, 0); advance(full, 100);
  assert.deepEqual(icons(full), fullIcons, "LAYER must retain the same FX indicators");
  if (board) {
    full.web_fader(2, 64); advance(full, 100);
    icons(full).forEach((icon, index) => assert.ok(brightness(icon) < brightness(fullIcons[index]),
      "SMK-37 FX fader must reduce indicator visibility"));
    full.web_fader(2, 0); advance(full, 100);
    assert.deepEqual(icons(full), zero, "zero FX fader must dim all icons");
  }
  console.log(`${path}: FX icon visibility, independent MIX controls, bypass, LAYER and fader: OK`);
}
