# MCX Playground

A page to learn Arduino in the browser: twelve small missions with a simulated FRDM-MCXA153, in English and Japanese.
GitHub Pages serves it from `main`: https://teddokano.github.io/mcx-arduino-core/play/ (`?lang=ja`, `?mission=blink`).

No libraries, no build and no server: open `index.html` to try it. How it reads a sketch, finds mistakes, judges a mission
and talks to a real board: [HOW_IT_WORKS.md](HOW_IT_WORKS.md) ([日本語](HOW_IT_WORKS.ja.md)).

| File | What it holds |
|---|---|
| `missions.js` | The missions: text in both languages, the sketch, what counts as done, and an answer. `REAL` has the pins to change for each real board |
| `sim.js` | The simulator: it reads and runs a subset of Arduino's C++, with a simulated clock |
| `play.js`, `play.css`, `index.html` | The page: editor, board, Serial Monitor, plotter and the jumping game |
| `bench.js` | The drawing, made by `fritzing/generate_tutorial_figures.py`, which is on the development branch: don't edit it by hand |

- After a change, open `index.html?selftest`. Every mission is tried twice: its sketch as given must not pass, and its
  answer must. The results are in `window.RESULT`.
- The simulator is for learning. `SPI`, `Serial1` and Ethernet run on a real board only, and the page says so.
- "Use my real board" reads the board's serial port with Web Serial (Chrome and Edge). The sketch itself is uploaded
  from the Arduino IDE.
- What a visitor writes and their progress stay in the browser (`localStorage`). Only the opening of the page is counted, with
  [GoatCounter](https://www.goatcounter.com/help/privacy) (`count()` in `play.js`): the address of a picture of one dot says the language and the
  site the visitor came from. No script, no cookie. A copy of the page elsewhere counts nothing. "Post on X" (at the foot, and under the board once all twelve are
  done) is a plain link: it opens X with a text, `#MCXPlayground` and `#McxArduinoCore` filled in, and the visitor decides there whether to post.
- MIT License, as the rest of this repository ([LICENSE](../../LICENSE)). The page uses no code, fonts or pictures from
  elsewhere.
