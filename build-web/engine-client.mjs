// Thin JS adapter. Gameplay rules remain entirely in the compiled C++ engine.
export function connectEngine(module) {
  for (const name of [
    "init",
    "reset",
    "turn",
    "step",
    "pause",
    "undo",
    "finish",
    "auto",
    "restore_score",
    "clear_scores",
    "state",
    "error"
  ]) {
    if (typeof module[`_vn_${name}`] !== "function")
      throw new Error(`Missing C++ export: vn_${name}`);
  }
  if (typeof module.UTF8ToString !== "function")
    throw new Error("Missing WebAssembly string reader");
  const error = () => new Error(module.UTF8ToString(module._vn_error()) || "C++ engine operation failed");
  return {
    invoke(name, ...args) {
      if (![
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
      ].includes(name))
        throw new Error("Unknown engine command");
      const result = module[`_vn_${name}`](...args);
      if (result !== 0 && result !== 1)
        throw error();
      return result === 1;
    },
    readState() {
      const pointer = module._vn_state();
      if (!pointer)
        throw error();
      const state = JSON.parse(module.UTF8ToString(pointer));
      if (!state || !["playing", "paused", "gameover", "won"].includes(state.status) ||
        !Number.isInteger(state.width) || state.width < 1 || !Number.isInteger(state.height) || state.height < 1 ||
        !Number.isInteger(state.interval) || state.interval < 1 || !Array.isArray(state.body) || !Array.isArray(state.leaderboard)) {
        throw new Error("Invalid game snapshot");
      }
      return state;
    }
  };
}
