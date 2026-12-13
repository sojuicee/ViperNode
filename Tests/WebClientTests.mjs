import assert from "node:assert/strict";
import { connectEngine } from "../Web/engine-client.mjs";
const snapshot = {
  status: "playing",
  width: 45,
  height: 21,
  interval: 260,
  body: [[22, 10]],
  leaderboard: []
};
let result = 1, raw = JSON.stringify(snapshot), calls = [];
const fixture = {
  UTF8ToString: value => value, _vn_state: () => raw, _vn_error: () => "Test error"
};
for (const command of [
  "init",
  "reset",
  "turn",
  "step",
  "pause",
  "undo",
  "finish",
  "auto",
  "restore_score",
  "clear_scores"
])
  fixture["_vn_" + command] = (...args) => {
    calls.push([command, ...args]);
    return result;
  };
assert.throws(() => connectEngine({}), /Missing C\+\+ export/);
const client = connectEngine(fixture);
assert.equal(client.invoke("init", 42), true);
assert.deepEqual(calls[0], ["init", 42]);
assert.deepEqual(client.readState(), snapshot);
result = 0;
assert.equal(client.invoke("turn", 2), false);
result = -1;
assert.throws(() => client.invoke("step"), /Test error/);
assert.throws(() => client.invoke("not-a-command"), /Unknown engine command/);
raw = null;
assert.throws(() => client.readState(), /Test error/);
raw = "{}";
assert.throws(() => client.readState(), /Invalid game snapshot/);
raw = JSON.stringify({ ...snapshot, interval: 0 });
assert.throws(() => client.readState(), /Invalid game snapshot/);
raw = "bad json";
assert.throws(() => client.readState(), SyntaxError);
console.log("JavaScript bridge client: exports, commands, rejected operations, errors and snapshots passed.");
