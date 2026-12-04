// SPDX-License-Identifier: GPL-3.0-only
// node tests/web_tunnel_test.mjs
import assert from "node:assert/strict";
import { readFile } from "node:fs/promises";

for (const [board, path] of ["build/emu/mel.wasm", "build/emu/mel-smk37.wasm"].entries()) {
  const { instance: { exports: ex } } = await WebAssembly.instantiate(await readFile(path), {});
  ex.web_boot();
  const advance = ms => {
    const until = ex.web_now_ms() + ms;
    while (ex.web_now_ms() < until) ex.web_render(1024);
  };
  const press = id => {
    ex.web_button(id, 1); advance(30);
    ex.web_button(id, 0); advance(30);
  };
  const art = () => {
    const fb = new Uint16Array(ex.memory.buffer, ex.web_screen(), 240 * 240);
    return fb.slice(240 * 50, 240 * 140); // exclude labels and controls
  };
  const screenPixel = (x, y) => new Uint16Array(ex.memory.buffer, ex.web_screen(), 240 * 240)[y * 240 + x];
  const rgb565 = (r, g, b) => ((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3);
  const quietHeader = () => {
    const header = new Uint16Array(ex.memory.buffer, ex.web_screen(), 240 * 23);
    assert.ok(!header.includes(rgb565(220, 44, 34)), "instrument and variant selection must not show red header notifications");
  };
  const navigationSelection = selected => {
    for (let family = 0; family < 7; family++) {
      assert.equal(screenPixel(5, 24 + 24 + family * 8), family === selected
        ? rgb565(171, 137, 204) : rgb565(48, 40, 65), "the instrument index must follow PRESETS/HOME");
    }
  };
  advance(200);
  const still = art();
  advance(1200);
  ex.web_enc(board ? 2 : 1, 1); advance(100); // FLUTE has only one variant
  quietHeader();
  assert.notDeepEqual(art(), still, "tunnel must keep moving without held notes");
  const fb = new Uint16Array(ex.memory.buffer, ex.web_screen(), 240 * 240);
  for (const pixel of [fb[23 * 240 + 239], fb[239 * 240]]) {
    assert.ok((pixel >> 11) < 8 && ((pixel >> 5) & 63) < 16 && (pixel & 31) < 8,
      "header and parameter panel must share the tunnel's dark theme");
  }
  const signatures = new Set();
  for (let family = 0; family < 7; family++) {
    advance(1800);
    navigationSelection(family);
    const pixels = art();
    const colourful = pixels.filter(c => Math.max(c >> 11, (c >> 6) & 31, c & 31) > 10);
    assert.ok(colourful.length > pixels.length / 100, "every instrument needs visible tunnel outlines");
    signatures.add(Array.from(pixels).reduce((sum, c) => sum + c, 0));
    if ([3, 4, 6].includes(family)) {
      const subtitle = () => {
        const fb = new Uint16Array(ex.memory.buffer, ex.web_screen(), 240 * 240);
        return fb.slice(240 * (24 + 104), 240 * (24 + 120))
          .filter((_, index) => index % 240 >= 72 && index % 240 < 168);
      };
      const labels = new Set();
      for (let variant = 0; variant < 2; variant++) {
        if (variant) { ex.web_enc(board ? 2 : 1, 1); advance(100); quietHeader(); advance(900); }
        navigationSelection(family);
        for (let index = 0; index < 2; index++) {
          assert.equal(screenPixel(115 + index * 7, 24 + 122), index === variant
            ? rgb565(171, 137, 204) : rgb565(48, 40, 65), "variant markers must follow ALGORITHM");
        }
        labels.add(Array.from(subtitle()).join(","));
      }
      assert.equal(labels.size, 2, "both variants must show a different subtitle");
    }
    press(board ? 12 : 8);
    quietHeader();
  }
  assert.equal(signatures.size, 7, "instrument appearances must differ");
  if (!board) {
    ex.web_enc(6, 1); advance(100); navigationSelection(1); quietHeader();
    ex.web_enc(6, -1); advance(100); navigationSelection(0);
  }
  press(board ? 8 : 3); // LAYER
  ex.web_enc(board ? 4 : 2, 2); advance(300);
  ex.web_enc(board ? 5 : 3, 100); advance(1000);
  const layerB = art();
  ex.web_enc(board ? 5 : 3, -100); advance(1000);
  assert.notDeepEqual(art(), layerB, "layer mix must change the tunnel palette");
  navigationSelection(0);
  ex.web_midi(0x90, 60, 100); advance(100);
  const audio = new Float32Array(ex.memory.buffer, ex.web_out_l(), 1024);
  assert.ok(audio.every(Number.isFinite) && audio.some(v => Math.abs(v) > 0.0001), "audio must still play");

  async function motion(note, release = false) {
    const { instance: { exports: player } } = await WebAssembly.instantiate(await readFile(path), {});
    player.web_boot();
    if (note !== null) player.web_midi(0x90, note, 100);
    const until = time => { while (player.web_now_ms() < time) player.web_render(128); };
    until(600);
    if (release) { player.web_midi(0x80, note, 0); until(3000); }
    const start = player.web_now_ms();
    let previous, movement = 0;
    for (let frame = 0; frame < 32; frame++) {
      until(start + frame * 50);
      const pixels = new Uint16Array(player.memory.buffer, player.web_screen() + 240 * 50 * 2, 240 * 90).slice();
      if (previous) for (let i = 0; i < pixels.length; i++) {
        movement += Math.abs((pixels[i] >> 11) - (previous[i] >> 11))
          + Math.abs(((pixels[i] >> 6) & 31) - ((previous[i] >> 6) & 31))
          + Math.abs((pixels[i] & 31) - (previous[i] & 31));
      }
      previous = pixels;
    }
    return movement;
  }
  const idle = await motion(null), c3 = await motion(48), c4 = await motion(60), c5 = await motion(72);
  assert.ok(c3 > idle * 1.5, "a low held note must accelerate beyond idle drift");
  assert.ok(c4 > c3 * 1.15, "C4 must travel visibly faster than C3");
  assert.ok(c5 > c4 * 1.15, "C5 must travel visibly faster than C4");
  assert.ok(await motion(60, true) < c4 / 2, "releasing notes must return to slow drift");

  ex.web_midi(0x80, 60, 0); advance(4000);
  assert.ok(ex.web_settings_len() > 0, "settings seed must be saved after notes release");
  const outlines = new Set();
  for (const bank of [0, 1, 2, 3, 5, 7, 8]) {
    const { instance: { exports: preview } } = await WebAssembly.instantiate(await readFile(path), {});
    const settings = new Uint8Array(ex.memory.buffer, ex.web_settings(), ex.web_settings_len()).slice();
    const values = new DataView(settings.buffer);
    values.setInt16(4, bank, true); // SOUND
    values.setInt16(4 + 6 * 2, 0, true); // LAYER off
    new Uint8Array(preview.memory.buffer, preview.web_settings(), settings.length).set(settings);
    preview.web_settings_set_len(settings.length);
    preview.web_boot();
    while (preview.web_now_ms() < 2000) preview.web_render(1024);
    const pixels = new Uint16Array(preview.memory.buffer, preview.web_screen() + 240 * 50 * 2, 240 * 74)
      .filter((_, index) => index % 240 >= 100); // exclude navigation labels and subtitle
    outlines.add(Array.from(pixels, c => c === 0x0822 ? "0" : "1").join(""));
    assert.ok(pixels.every(c => (c >> 11) < 25 && ((c >> 5) & 63) < 50 && (c & 31) < 25),
      "tunnel artwork must stay below bright white regardless of instrument");
  }
  assert.equal(outlines.size, 7, "all seven instruments need different geometry at the same moment, independent of colour");
  console.log(`${path}: instrument index, variant subtitles, seven contours, muted colours, pitch-driven travel, layer mix and audio: OK`);
}
