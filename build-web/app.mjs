import { connectEngine } from "./engine-client.mjs";
import {
  themes,
  defaults,
  settingsKey,
  scoresKey,
  normalizeSettings,
  normalizeScores,
  readSaved,
  writeSaved
} from "./preferences.mjs";
import { createSound } from "./sound.mjs";
import "./install.mjs";
const $ = id => document.getElementById(id);
const canvas = $("board");
const context = canvas.getContext("2d");
const buttons = [...document.querySelectorAll("[data-dir]")];
let engine, state, started = false, saved = false, failed = false, nextTick = 0, rankKey = null;
const storage = () => window.localStorage;
const storedSettings = readSaved(storage, settingsKey, defaults);
let settings = normalizeSettings(storedSettings.value);
const storedScores = readSaved(storage, scoresKey, []);
let storageOk = storedSettings.ok && storedScores.ok;
const audio = createSound();
const motion = window.matchMedia("(prefers-reduced-motion: reduce)");
const animate = () => settings.animations && !motion.matches;

function applySettings() {
  document.documentElement.dataset.theme = settings.theme;
  document.documentElement.dataset.motion = animate() ? "on" : "off";
  for (const key of ["sound", "animations", "showPath"])
    $(key).checked = settings[key];
  $("theme").value = settings.theme;
  draw();
}

function storageMessage() {
  $("storage-status").textContent = storageOk ? "Settings and ranked scores saved on this device." : "Device storage unavailable. Changes may be lost on reload.";
}

function persistScores() {
  if (!writeSaved(storage, scoresKey, state.leaderboard))
    storageOk = false;
  storageMessage();
}

function beep(kind) {
  if (settings.sound)
    audio.play(kind);
}

const isOver = () => state?.status === "gameover" || state?.status === "won";
const playing = () => !failed && started && state?.status === "playing";
const seed = () => crypto.getRandomValues(new Uint32Array(1))[0];

function invoke(name, ...args) {
  return engine.invoke(name, ...args);
}

function refresh() {
  state = engine.readState();
  render();
}

function safe(action) {
  if (!engine || failed)
    return;
  try {
    action();
  } catch (error) {
    showError(error);
  }
}

function schedule() {
  nextTick = performance.now() + state.interval;
}

function start() {
  if (settings.sound)
    void audio.unlock();
  safe(() => {
    invoke("reset");
    started = true;
    saved = false;
    refresh();
    persistScores();
    schedule();
  });
}

function togglePause() {
  safe(() => {
    if (started && invoke("pause")) {
      refresh();
      schedule();
    }
  });
}

function undo() {
  safe(() => {
    if (started && !saved && invoke("undo")) {
      refresh();
      schedule();
      beep("undo");
    }
  });
}

function finish() {
  safe(() => {
    if (isOver() && !saved && invoke("finish")) {
      saved = true;
      state = engine.readState();
      persistScores();
      render();
    }
  });
}

function turn(direction) {
  safe(() => {
    if (playing() && !state.autopilot)
      invoke("turn", direction);
  });
}

function autopilot() {
  safe(() => {
    if (started && !isOver() && invoke("auto", state.autopilot ? 0 : 1)) {
      refresh();
      schedule();
      beep("click");
    }
  });
}

function showError(error) {
  failed = true;
  console.error(error);
  $("engine-status").textContent = "Engine unavailable";
  $("engine-dot").className = "dot error";
  setOverlay("ENGINE / ERROR", "Unable to load game", "Build the WebAssembly engine and serve the build-web folder over HTTP. See Docs/WEB.md.", "Reload", () => location.reload());
  for (const button of [
    $("pause"),
    $("undo"),
    $("restart"),
    $("finish"),
    $("auto"),
    $("clear-scores"),
    ...buttons
  ])
    button.disabled = true;
  $("announcement").textContent = "Game engine unavailable.";
}

function setOverlay(tag, title, text, label, action, secondary = null) {
  $("overlay").hidden = false;
  $("overlay-tag").textContent = tag;
  $("overlay-title").textContent = title;
  $("overlay-text").textContent = text;
  const primary = $("overlay-primary");
  primary.textContent = label;
  primary.disabled = false;
  primary.onclick = action;
  const second = $("overlay-secondary");
  second.hidden = !secondary;
  second.textContent = secondary?.label || "";
  second.onclick = secondary?.action || null;
}

function draw() {
  if (!context)
    return;
  const rect = canvas.getBoundingClientRect();
  const scale = Math.min(window.devicePixelRatio || 1, 2);
  const width = Math.max(1, Math.round(rect.width * scale));
  const height = Math.max(1, Math.round(rect.height * scale));
  if (canvas.width !== width || canvas.height !== height) {
    canvas.width = width;
    canvas.height = height;
  }
  const w = state?.width || 45, h = state?.height || 21;
  const cell = Math.min(width / w, height / h);
  const ox = (width - w * cell) / 2, oy = (height - h * cell) / 2;
  const colors = themes[settings.theme];
  context.fillStyle = colors.board;
  context.fillRect(0, 0, width, height);
  context.strokeStyle = colors.grid;
  context.lineWidth = Math.max(.5, scale * .55);
  context.beginPath();
  for (let x = 0; x <= w; x++) {
    context.moveTo(ox + x * cell, oy);
    context.lineTo(ox + x * cell, oy + h * cell);
  }
  for (let y = 0; y <= h; y++) {
    context.moveTo(ox, oy + y * cell);
    context.lineTo(ox + w * cell, oy + y * cell);
  }
  context.stroke();
  if (!state)
    return;
  const block = ([x, y], color, padding) => {
    context.fillStyle = color;
    const p = cell * padding;
    context.fillRect(ox + x * cell + p, oy + y * cell + p, cell - 2 * p, cell - 2 * p);
  };
  if (state.portalX >= 0) {
    context.fillStyle = colors.portal;
    const x = ox + state.portalX * cell;
    context.fillRect(x, oy, cell, Math.max(2, cell * .22));
    context.fillRect(x, oy + h * cell - Math.max(2, cell * .22), cell, Math.max(2, cell * .22));
  }
  if (settings.showPath && state.autopilot)
    for (const p of state.route || [])
      block(p, colors.route, .36);
  for (let i = state.body.length - 1; i >= 0; i--)
    block(state.body[i], i === 0 ? colors.head : colors.body, .085);
  if (state.food?.visible) {
    const [x, y] = state.food.position;
    context.fillStyle = colors.food;
    context.beginPath();
    context.arc(ox + (x + .5) * cell, oy + (y + .5) * cell, cell * (animate() && playing() ? .30 + .055 * Math.sin(performance.now() / 180) : .33), 0, Math.PI * 2);
    context.fill();
  }
}

function render() {
  $("score").textContent = state.score;
  $("best").textContent = Math.max(state.best, state.leaderboard[0] || 0);
  $("level").textContent = String(state.level).padStart(2, "0");
  $("length").textContent = state.body.length;
  $("undo-count").textContent = state.undoCount;
  $("speed").textContent = `${state.interval} ms / move`;
  $("mode").textContent = state.practice ? "Practice round" : "Ranked round";
  $("mode").classList.toggle("practice", state.practice);
  $("food-time").textContent = state.food ? `${Math.ceil(state.food.remainingMs / 1000)}s` : "—";
  $("food-progress").value = state.food?.remainingMs || 0;
  $("pause").disabled = !started || isOver();
  $("pause").firstChild.textContent = state.status === "paused" ? "Resume " : "Pause ";
  $("undo").disabled = !started || !state.undoCount || saved;
  $("restart").disabled = !started;
  $("finish").hidden = !started || !isOver() || saved;
  $("finish").disabled = false;
  $("finish").textContent = state.practice ? "Finish round" : "Save score";
  for (const button of buttons)
    button.disabled = !playing() || state.autopilot;
  $("auto").disabled = !started || isOver();
  $("auto").setAttribute("aria-pressed", String(state.autopilot));
  $("auto-state").textContent = state.autopilot ? "On" : "Off";
  $("path-status").hidden = !state.autopilot;
  $("path-status").textContent = state.autopilot ? (state.reachesFood ? `BFS route: ${state.route.length} moves · ${state.visited} visited cells` : "BFS: no static food route. Choosing reachable space.") : "";
  $("clear-scores").disabled = state.leaderboard.length === 0;
  const newRankKey = state.leaderboard.join(",");
  if (rankKey !== newRankKey) {
    const ranks = state.leaderboard.map((score, i) => {
      const li = document.createElement("li"), rank = document.createElement("span"), points = document.createElement("strong");
      rank.textContent = String(i + 1).padStart(2, "0");
      points.textContent = `${score} pts`;
      li.append(rank, points);
      return li;
    });
    $("leaderboard").replaceChildren(...ranks);
    $("empty-leaderboard").hidden = ranks.length > 0;
    rankKey = newRankKey;
  }
  if (!started)
    setOverlay("VIPERNODE / WEB", "Ready to play?", "Use the arrow keys, WASD or the touch controls.", "Start game", start);
  else if (state.status === "paused")
    setOverlay("ROUND / PAUSED", "Paused", state.practice ? "Practice mode. Resume when ready." : "Take a break. Resume when ready.", "Resume", togglePause, state.undoCount ? { label: "Undo", action: undo } : null);
  else if (isOver()) {
    const title = state.status === "won" ? "Board complete!" : "Game over";
    const message = `${state.score} points${state.status === "won" ? "." : state.collision === "wall" ? " · Wall collision." : " · Body collision."}`;
    setOverlay(saved ? "ROUND / COMPLETE" : "ROUND / ENDED", title, saved ? `${message} ${state.practice ? "Practice round complete." : storageOk ? "Score saved on this device." : "Score recorded for this session."}` : message, "Play again", start, !saved && state.undoCount ? { label: "Undo", action: undo } : null);
  } else
    $("overlay").hidden = true;
  const announcement = !started ? "Ready to play" : state.status === "paused" ? `Paused${state.practice ? ", practice mode" : ""}` : isOver() ? `${state.status === "won" ? "You won" : "Game over"}. Score ${state.score}.${saved ? " Round complete." : ""}` : "Playing";
  if ($("announcement").textContent !== announcement)
    $("announcement").textContent = announcement;
  canvas.setAttribute("aria-label", `Snake board, ${state.width} by ${state.height} cells, length ${state.body.length}, score ${state.score}`);
  draw();
}

let lastDraw = 0;

function frame(now) {
  if (playing() && now >= nextTick && !document.hidden)
    safe(() => {
      const before = state.score;
      invoke("step");
      refresh();
      nextTick = now + state.interval;
      if (state.score > before) {
        beep("eat");
        if (animate() && $("score").animate)
          $("score").animate([{ transform: "scale(1.18)" }, { transform: "scale(1)" }], { duration: 180 });
      }
      if (isOver())
        beep(state.status === "won" ? "win" : "collision");
    });
  if (playing() && animate() && !document.hidden && now - lastDraw >= 33) {
    draw();
    lastDraw = now;
  }
  requestAnimationFrame(frame);
}

const directions = { arrowup: 0, w: 0, arrowdown: 1, s: 1, arrowleft: 2, a: 2, arrowright: 3, d: 3 };
window.addEventListener("keydown", event => {
  if (!engine || failed || event.ctrlKey || event.metaKey || event.altKey)
    return;
  const key = event.key.toLowerCase();
  if (event.target instanceof HTMLElement && (event.target.matches("input,textarea,select") || event.target.isContentEditable))
    return;
  if (Object.hasOwn(directions, key) && playing()) {
    event.preventDefault();
    if (!event.repeat)
      turn(directions[key]);
  } else if (started && (key === "p" || key === " ")) {
    if (key === " " && event.target instanceof HTMLElement && event.target.closest("button,a"))
      return;
    event.preventDefault();
    if (!event.repeat)
      togglePause();
  } else if (started && key === "u") {
    event.preventDefault();
    if (!event.repeat)
      undo();
  } else if (started && key === "r") {
    event.preventDefault();
    if (!event.repeat)
      start();
  }
});
for (const button of buttons)
  button.addEventListener("click", () => turn(Number(button.dataset.dir)));
$("auto").onclick = autopilot;
$("clear-scores").onclick = () => safe(() => {
  if (window.confirm("Clear the saved ranked scores on this device?")) {
    invoke("clear_scores");
    refresh();
    persistScores();
  }
});
for (const key of ["theme", "sound", "animations", "showPath"])
  $(key).addEventListener("change", () => {
    settings = normalizeSettings({ ...settings, [key]: key === "theme" ? $(key).value : $(key).checked });
    if (settings.sound)
      void audio.unlock();
    if (!writeSaved(storage, settingsKey, settings))
      storageOk = false;
    applySettings();
    storageMessage();
  });
let swipe = null;
canvas.addEventListener("pointerdown", event => {
  if (event.pointerType === "mouse" || !playing() || state.autopilot)
    return;
  swipe = { id: event.pointerId, x: event.clientX, y: event.clientY };
  canvas.setPointerCapture(event.pointerId);
});
canvas.addEventListener("pointerup", event => {
  if (!swipe || event.pointerId !== swipe.id)
    return;
  const dx = event.clientX - swipe.x, dy = event.clientY - swipe.y;
  swipe = null;
  if (Math.max(Math.abs(dx), Math.abs(dy)) >= 16)
    turn(Math.abs(dx) > Math.abs(dy) ? (dx > 0 ? 3 : 2) : (dy > 0 ? 1 : 0));
});
canvas.addEventListener("pointercancel", () => {
  swipe = null;
});
if (motion.addEventListener)
  motion.addEventListener("change", applySettings);
else if (motion.addListener)
  motion.addListener(applySettings);
$("pause").onclick = togglePause;
$("undo").onclick = undo;
$("restart").onclick = start;
$("finish").onclick = finish;
document.addEventListener("visibilitychange", () => {
  if (document.hidden && playing())
    togglePause();
});
if (typeof ResizeObserver !== "undefined")
  new ResizeObserver(draw).observe(canvas);
else
  window.addEventListener("resize", draw);
applySettings();
storageMessage();
(async () => {
  try {
    const { default: createEngine } = await import("./engine.mjs");
    engine = connectEngine(await createEngine());
    invoke("init", seed());
    for (const score of normalizeScores(storedScores.value))
      invoke("restore_score", score);
    refresh();
    $("engine-dot").className = "dot ready";
    $("engine-status").textContent = "C++ / WebAssembly ready";
    requestAnimationFrame(frame);
  } catch (error) {
    showError(error);
  }
})();
