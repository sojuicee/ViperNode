const $ = id => document.getElementById(id);
let promptEvent;
const installed = () => window.matchMedia("(display-mode: standalone)").matches || navigator.standalone === true;
const instructions = () => /iPad|iPhone|iPod/.test(navigator.userAgent) || (navigator.platform === "MacIntel" && navigator.maxTouchPoints > 1) ? "In Safari, open Share → Add to Home Screen. Enable Open as Web App if offered." : "Use your browser’s Install app or Add to Home screen menu. On supported Mac Safari, use File → Add to Dock.";

function updateInstall() {
  $("install").disabled = installed();
  $("install").textContent = installed() ? "Already installed" : "Install ViperNode";
  $("install-status").textContent = installed() ? "Running as an installed web app." : promptEvent ? "Ready to install." : instructions();
}

window.addEventListener("beforeinstallprompt", event => {
  event.preventDefault();
  promptEvent = event;
  updateInstall();
});
window.addEventListener("appinstalled", () => {
  promptEvent = null;
  updateInstall();
});
$("install").onclick = async () => {
  if (!promptEvent) {
    $("install-status").textContent = instructions();
    return;
  }
  const event = promptEvent;
  promptEvent = null;
  try {
    await event.prompt();
    const choice = await event.userChoice;
    updateInstall();
    if (choice.outcome === "accepted")
      $("install-status").textContent = "Installation accepted by your browser.";
  } catch {
    updateInstall();
  }
};
updateInstall();
if ("serviceWorker" in navigator && window.isSecureContext) {
  navigator.serviceWorker.register("./sw.js").then(() => navigator.serviceWorker.ready).then(() => {
    $("offline-status").textContent = "Offline game files cached.";
  }).catch(() => {
    $("offline-status").textContent = "Offline setup unavailable.";
  });
} else
  $("offline-status").textContent = "Offline installation requires HTTPS or localhost.";
const allowed = { windows: "Windows x64 (.zip)", macos: "macOS universal (.zip)" };
(async () => {
  try {
    const response = await fetch("./downloads.json", { cache: "no-store" });
    if (!response.ok)
      throw new Error("Not available");
    const entries = await response.json();
    let count = 0;
    for (const key of Object.keys(allowed)) {
      const filename = entries[key];
      if (filename !== `ViperNode-v1.4.2-${key}.zip`)
        continue;
      const a = document.createElement("a");
      a.href = "./downloads/" + filename;
      a.download = filename;
      a.textContent = `Download ${allowed[key]}`;
      $("native-downloads").append(a);
      count++;
    }
    $("download-status").textContent = count === 2 ? "Prebuilt downloads included in this release." : count ? "Additional native builds are not available yet." : "Native downloads will appear when verified build archives are included.";
  } catch {
    $("download-status").textContent = "Native downloads are not available in this build.";
  }
})();
