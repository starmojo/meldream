// SPDX-License-Identifier: GPL-3.0-only
import assert from "node:assert/strict";
import { readFile } from "node:fs/promises";
import vm from "node:vm";

const source = await readFile("web/install/fm1ota.js", "utf8");
const { parseIdentity, pack7, Updater } = await import(
  "data:text/javascript;base64," + Buffer.from(source + "\nexport { parseIdentity };\n").toString("base64")
);
function packet(text) {
  const data = new Uint8Array(34);
  data.set([0, 0x59, 0x11]);
  data.set(Buffer.from(text), 6);
  return [0xf0, ...pack7(data), 0xf7];
}
for (const model of ["FM-1", "SMK-37 Pro", "SMK-37 Elite", "MKE-P37"]) {
  const text = `${model}_735001`;
  assert.deepEqual(parseIdentity(packet(text)), { text, model, version: 735001 });
}
assert.equal(parseIdentity(packet("FM-1_015\0xyz")).text, "FM-1_015");
assert.equal(parseIdentity(packet("not-an-identity")), null);
assert.equal(parseIdentity([0xf0, 1, 0xf7]), null);

// Test page classification without opening MIDI or loading a package.
const page = await readFile("web/install/install.js", "utf8");
const start = page.indexOf("const isFm1 =");
const end = page.indexOf("// ---- the package:", start);
assert.ok(start > 0 && end > start);
for (const board of ["fm1", "smk37"]) {
  const context = vm.createContext({ board, sameKeyboard: (a, b) => a === b,
    MODELS: { pro: "SMK-37 Pro" } });
  vm.runInContext(page.slice(start, end) + "\nthis.classify = { isMel, onBoard, isOurLoader };", context);
  const good = parseIdentity(packet(`${board === "fm1" ? "FM-1" : "SMK-37 Pro"}_735001`));
  assert.ok(context.classify.isMel(good) && context.classify.onBoard(good));
  const old = parseIdentity(packet(board === "fm1" ? "FM-1_950" : "SMK-37 Pro_450"));
  assert.equal(context.classify.isMel(old), false);
  assert.ok(context.classify.isOurLoader({ text: "ota-FM-1_900" }));
  assert.equal(context.classify.isOurLoader({ text: "ota-FM-1_015" }), false);
}

// Probe the actual Web MIDI path using in-memory ports named after this firmware.
const input = { name: "Meldream", state: "connected", async open() {}, close() {} };
const output = { ...input, send() {
  queueMicrotask(() => input.onmidimessage({ data: packet("FM-1_735001") }));
} };
const updater = new Updater({ inputs: new Map([[0, input]]), outputs: new Map([[0, output]]) });
const device = await updater.find();
assert.equal(device.id.text, "FM-1_735001");
device.link.close();
console.log("Browser installer: NUL parsing, identities, port discovery and loader guards: OK");
