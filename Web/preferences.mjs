export const themes = {
  forest: {
    board: "#101a14",
    grid: "#26392b",
    head: "#d5ffad",
    body: "#7db64e",
    food: "#ffd074",
    portal: "#80b9ff",
    route: "#79d8ff"
  },
  midnight: {
    board: "#111827",
    grid: "#263449",
    head: "#c7d2fe",
    body: "#818cf8",
    food: "#fbbf24",
    portal: "#67e8f9",
    route: "#67e8f9"
  },
  rose: {
    board: "#251620",
    grid: "#492c3d",
    head: "#ffc5dc",
    body: "#eb79a9",
    food: "#f9d982",
    portal: "#c4b5fd",
    route: "#f9a8d4"
  },
  classic: {
    board: "#e4ecd7",
    grid: "#cad8b8",
    head: "#264a32",
    body: "#527344",
    food: "#b94726",
    portal: "#245bc0",
    route: "#245bc0"
  }
};
export const defaults = { theme: "forest", sound: false, animations: true, showPath: true };
export const settingsKey = "vipernode.settings.v1";
export const scoresKey = "vipernode.scores.v1";

export function normalizeSettings(value) {
  const v = value && typeof value === "object" ? value : {};
  return {
    theme: Object.hasOwn(themes, v.theme) ? v.theme : defaults.theme,
    sound: typeof v.sound === "boolean" ? v.sound : defaults.sound,
    animations: typeof v.animations === "boolean" ? v.animations : defaults.animations,
    showPath: typeof v.showPath === "boolean" ? v.showPath : defaults.showPath
  };
}

export function normalizeScores(value) {
  // C++ owns ranking. Only validate imported records here, preserving order and ties.
  return Array.isArray(value) ? value.filter(v => Number.isInteger(v) && v >= 0 && v <= 47050 && v % 50 === 0).slice(0, 10) : [];
}

export function readSaved(storage, key, fallback) {
  try {
    const raw = storage().getItem(key);
    return { value: raw === null ? fallback : JSON.parse(raw), ok: true };
  } catch {
    return { value: fallback, ok: false };
  }
}

export function writeSaved(storage, key, value) {
  try {
    storage().setItem(key, JSON.stringify(value));
    return true;
  } catch {
    return false;
  }
}
