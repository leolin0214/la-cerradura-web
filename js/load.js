// Loads the rules, every block, the solver and the generator, in this order.
// To add a block, write js/blocks/<name>.js and add its name to BLOCKS.
// The game page asks for the rules only (<script src="js/load.js" data-only="rules">), so the published game
// does not need solve.js and gen.js.
(function (g) {
  const BLOCKS = ['wall', 'pin', 'count', 'bridge', 'crack', 'twin', 'double', 'blast', 'tunnel', 'shade'];
  const rules = ['lock.js', ...BLOCKS.map((b) => 'blocks/' + b + '.js')], files = [...rules, 'solve.js', 'gen.js'];
  if (typeof module !== 'undefined') {
    for (const f of files) require('./' + f);
    module.exports = g.LOCK;
    module.exports.FILES = { rules, all: files };
  } else if (typeof document === 'undefined') importScripts(...files.map((f) => (g.LOCK_BASE || '') + f));
  else {
    const me = document.currentScript, here = me.src.replace(/[^/]*$/, '');
    for (const f of me.dataset.only === 'rules' ? rules : files) document.write('<script src="' + here + f + '"></' + 'script>');
  }
})(typeof globalThis !== 'undefined' ? globalThis : this);
