// The game's sounds: sounds/toggle.wav (a cell flips), sounds/unlock.wav (a lock opens) and sounds/complete.wav
// (the level is solved). Put another .wav under the same name to change a sound.
//   LOCK.sound.play('toggle' | 'unlock' | 'complete')
// A sound whose file is missing stays silent. A sound asked for again while it still plays starts over instead
// of being added on top of itself, so it does not get louder when the player taps quickly.
(function () {
  const NAMES = ['toggle', 'unlock', 'complete'], FADE = 0.01;   // a replaced sound dies away over 10 ms, so it does not click
  const Ctx = window.AudioContext || window.webkitAudioContext;
  const files = {}, ready = {}, buffers = {}, playing = {};
  let ctx = null;
  if (Ctx) for (const n of NAMES) files[n] = fetch('sounds/' + n + '.wav').then((r) => (r.ok ? r.arrayBuffer() : null)).catch(() => null);
  // the browser allows sound only after the player's first tap, so the context is made on the first play
  function start() {
    ctx = new Ctx();
    for (const n of NAMES) ready[n] = files[n].then((data) => data && ctx.decodeAudioData(data)).then((b) => { if (b) buffers[n] = b; }).catch(() => {});
  }
  function play(name) {
    if (!Ctx) return;
    if (!ctx) start();
    if (ctx.state !== 'running') ctx.resume().catch(() => {});   // 'suspended', or 'interrupted' on iOS after a call or a switch of app
    const buffer = buffers[name];
    if (!buffer) { if (ready[name]) { ready[name].then(() => buffers[name] && play(name)); ready[name] = null; } return; }   // the first sounds wait for their file
    const old = playing[name], now = ctx.currentTime;
    if (old) { old.gain.gain.setValueAtTime(1, now); old.gain.gain.linearRampToValueAtTime(0, now + FADE); old.source.stop(now + FADE); }
    const source = ctx.createBufferSource(), gain = ctx.createGain();
    source.buffer = buffer; source.connect(gain); gain.connect(ctx.destination);
    source.onended = () => { if (playing[name] && playing[name].source === source) playing[name] = null; };
    playing[name] = { source, gain };
    source.start();
  }
  LOCK.sound = { play };
})();
