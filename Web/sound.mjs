export function createSound() {
  let context;
  return {
    async unlock() {
      try {
        const Audio = window.AudioContext || window.webkitAudioContext;
        if (!Audio)
          return;
        context ||= new Audio();
        if (context.state === "suspended")
          await context.resume();
      } catch { /* Audio is optional. */
      }
    },
    play(kind) {
      if (!context || context.state !== "running")
        return;
      const notes = {
        eat: [520, 780],
        collision: [190, 95],
        win: [440, 660, 880],
        undo: [440, 330],
        click: [380]
      };
      (notes[kind] || []).forEach((frequency, i) => {
        const start = context.currentTime + i * .07, oscillator = context.createOscillator(), gain = context.createGain();
        oscillator.type = "triangle";
        oscillator.frequency.value = frequency;
        gain.gain.setValueAtTime(.045, start);
        gain.gain.exponentialRampToValueAtTime(.001, start + .10);
        oscillator.connect(gain);
        gain.connect(context.destination);
        oscillator.start(start);
        oscillator.stop(start + .11);
        oscillator.onended = () => {
          oscillator.disconnect();
          gain.disconnect();
        };
      });
    }
  };
}
