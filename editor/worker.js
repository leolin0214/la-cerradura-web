// Runs the solver and the generator off the page, so the editor stays responsive.
//   { job: 'verify', n, lv }            -> { n, problems, a, score, cells, matters }
//   { job: 'search', recipe, seconds, seed } -> { progress } ... then { found: best or null }
self.LOCK_BASE = '../js/';
importScripts('../js/load.js');
onmessage = (e) => {
  const m = e.data;
  if (m.job === 'verify') {
    const v = LOCK.verify(m.lv, undefined, { shortestOnly: !m.matters });
    if (v.a && m.matters) v.matters = LOCK.matters(m.lv, v.a);
    postMessage({ n: m.n, ...v });
  } else if (m.job === 'search') {
    const found = LOCK.search(LOCK.fitRecipe(m.recipe), { seconds: m.seconds, seed: m.seed, progress: (p) => postMessage({ progress: { tried: p.tried, valid: p.valid, score: p.best && p.best.score } }) });
    postMessage({ found });
  }
};
