import assert from "node:assert/strict";
import { normalizeSettings, normalizeScores, defaults, readSaved, writeSaved } from "../Web/preferences.mjs";
assert.deepEqual(normalizeSettings(null), defaults);
assert.deepEqual(normalizeSettings({ theme: "__proto__", sound: "true", animations: false, showPath: false }), { ...defaults, animations: false, showPath: false });
assert.equal(normalizeSettings({ theme: "rose" }).theme, "rose");
assert.deepEqual(normalizeScores([500, 50, 50, -50, 51, "100", Infinity, 47051, 47050]), [500, 50, 50, 47050]);
assert.equal(normalizeScores(Array(20).fill(50)).length, 10);
const data = new Map(), storage = () => ({
  getItem: key => data.get(key) ?? null, setItem: (key, value) => data.set(key, value)
});
assert.equal(writeSaved(storage, "scores", [500, 50]), true);
assert.deepEqual(readSaved(storage, "scores", []), { value: [500, 50], ok: true });
data.set("scores", "broken");
assert.deepEqual(readSaved(storage, "scores", []), { value: [], ok: false });
const blocked = () => {
  throw new Error("Denied");
};
assert.equal(writeSaved(blocked, "x", []), false);
assert.equal(readSaved(blocked, "x", []).ok, false);
console.log("Preferences, score validation, storage round trip and unavailable storage passed.");
