# La Cerradura

A grid puzzle in 90 levels. Start it with `node tools/server.js` (see Run below).

## Rules

- Make every cell white. Tap a cell to flip it between black and white. There is no move limit.
- A lock holds its group: every cell of its own color that is joined to it. Held cells cannot be flipped.
- Double-tap a lock to open it: its whole group flips color and the lock is gone for good.
- A cell that joins a group is held too, so groups only grow.

## Blocks

Nine chapters of ten levels. Each chapter introduces a block or mixes earlier ones.

| Chapter | Levels | New block |
|---|---|---|
| A. Locks and pins | A01–A10 | Pinned cell: never flips by hand, only when a lock opens |
| B. Counting locks | B01–B10 | Lock with a number: opens only when its group has exactly that many cells |
| C. Bridges | C01–C10 | Bridge: joins the cells around it into one group whatever their color |
| E. Twins | E01–E10 | Two cells with the same shape: flipping one flips the other; if either is held, neither flips |
| F. Double locks | F01–F10 | Lock marked ×2: must be opened twice, and stays in place after the first time |
| G. Blast locks | G01–G10 | Lock with a spark in its body: opening it also flips every cell touching its group |
| H. Tunnels | H01–H10 | Two cells with the same round hole count as neighbours |
| I. Shade locks | I01–I10 | Lock with a dot: opens only while its own cell has the dot's color |
| J. Finale | J01–J10 | Mixes of all of the above |

## Run

The game and the editor are two apps. Players get the game only; the editor runs on an administrator's machine.

| For | Command | Opens |
|---|---|---|
| Playing locally | `node tools/server.js` | http://localhost:8080/ (game only) |
| Editing levels | `node tools/server.js --admin` | the game, plus the editor at http://localhost:8080/editor/ |
| Publishing | `node tools/publish.js` | writes `dist/`: the game files to put on any static web host |

Node is the only thing to install; there are no packages. With `--admin` the server answers this machine only, and
without it the editor and every request that changes a level file do not exist. `dist/` holds no editor, solver,
generator or spare levels. The game reads the level files, so opening `index.html` straight from a folder does not
work.

The game is online at https://leolin0214.github.io/la-cerradura-web/. Every push to `main` runs
`.github/workflows/pages.yml`, which verifies the levels, builds `dist/` and deploys it to GitHub Pages. To change
the levels players see: edit with `--admin`, commit the level files, push to `main`.

## Levels

- `levels/<id>.json` – one level per file, named by its id (six letters and digits). Fields: `grid`, `mark`,
  `extra` (only if needed) and `best`, the fewest moves found by the solver. If the search hits its limit,
  `sol` holds a verified demonstration as `["flip", cell]` or `["open", cell]` moves using zero-based cell
  indices in row order. In that case, `best` is the demonstrated move count, not a proven minimum.
- `levels/index.json` – `chapters` (letter → name) and `levels` (place → id, e.g. `"A01": "5ijv97"`).

To reorder levels, edit the places in `index.json`; the level files and ids stay as they are. A level file with no
place is a spare: kept, checked by the verifier, not in the game. Saved progress is kept by id.

In the data `b` and `B` are drawn white, and `w` and `W` black; a solved level has only white colored cells.

## Editor

- **Paint:** pick a tool under the board and click cells. Every block brings its own tools.
- **Solver:** after each change the panel shows whether the board is solvable, the fewest moves, the number of
  positions, the share still solvable, the share of losing moves, and which blocks the level could do without.
- **Play:** switch to Play to try the board, or let it play the solver's answer.
- **Search limit:** solve the board yourself in Play mode to record a solution. You can then replay or save
  the demonstration. Changing the board clears the recording.
- **Generator:** start from the recipe of any place, change sizes and block amounts, and it loads the best board found.
- **Save:** writes `levels/<id>.json` and, if a place is given, points that place at it. The level that had the place
  becomes a spare. The server refuses a level that is not solvable.
- **Verify all:** solves every level file.

## Blocks are modules

Each special block is one file in `js/blocks/` holding everything about it: its characters in the level format, its
rule, its checks, its sentence in the rules box, how it is drawn (SVG and CSS), its editor tools, and how the
generator places it and tests that it matters. To add a block, write `js/blocks/<name>.js` and add the name to the
list in `js/load.js`; the game, solver, verifier, generator and editor pick it up.

## Files

- `js/lock.js` – the core rules: cells, locks, groups, and the hooks blocks plug into
- `js/blocks/*.js` – wall, pin, count, bridge, twin, double, blast, tunnel, shade
- `js/load.js` – loads the above in order (page, worker and node)
- `js/solve.js` – explores every position of a level; `LOCK.verify` is the one check used everywhere
- `js/gen.js` – the generator and the built-in level recipes
- `js/view.js` – draws and plays a level (used by the game and the editor)
- `js/app.js`, `index.html`, `style.css` – the game
- `editor/` – the level editor (`index.html`, `editor.js`, `editor.css`, `worker.js`); not part of the published game
- `tools/server.js` – local server (`--admin` adds the editor); `tools/store.js` – reads and writes the level files
- `tools/publish.js` – copies the game files into `dist/`
- `tools/verify.js` – `node tools/verify.js` checks all level files and the index
- `tools/gen.js` – `node tools/gen.js <place> [seconds] [seed] [--assign]` (see chapter table)
- `tools/e2e.py` – plays every level and exercises the editor in a real browser

## How levels are chosen

The generator makes random boards, then small changes to the most promising ones, and the solver explores every
reachable position of each. A board is kept only if its shortest solution opens every lock (a double lock twice) and
each special block is needed: without it the board cannot be solved (a shade lock must start in the wrong color, or make the level longer). In levels with
four or more kinds of block, three of them must pass that test. Among the boards kept, it prefers ones where at most
40% of reachable positions can still be solved, then the longest shortest solution and the largest share of lost
positions. Inside a chapter the levels are sorted by that score; the first level of each chapter is a gentle opener.

These figures are a stand-in for difficulty. No level has been timed with human players.
