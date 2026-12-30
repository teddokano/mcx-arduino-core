# Videos

Five animated videos, each in Japanese and English, drawn by a program: change a sentence or a step, and render it again.

| Video | What it is | Length | Story |
|---|---|---|---|
| `start` | Getting started: from installing to a blinking LED | 6 min | `scenes.js` |
| `intro` | What this package is, for people who have not heard of it | 1 min | `intro.js` |
| `sketches` | Nine sketches of `docs/more_sketches.md`, one after another | 3 min | `sketches.js` |
| `short` | FRDM-MCX boards work with the Arduino IDE: upright (1080 x 1920), for YouTube Shorts and X | 42 s | `short.js` |
| `play` | MCX Playground (`docs/play/`), start with no board: upright too | 44 s | `play.js` |

The short moving pictures of the documents (`img/motion/*.gif`) are cut from `sketches`. They have no words of either
language but the sketch itself, so both languages use the same ones.

```bash
python3 make_boards.py                                # only after the drawings in fritzing/ change
python3 render.py ja out/getting_started_ja.mp4       # also writes the subtitles (.srt) and the description (.txt)
python3 render.py en out/getting_started_en.mp4
python3 render.py ja --at 12 60.5 /tmp                # single frames, for checking
python3 render.py intro ja out/intro_ja.mp4           # another video: its name comes first
python3 render.py sketches ja out/sketches_ja.mp4
python3 render.py short ja out/short_ja.mp4           # its words are in the picture: no subtitles
python3 render.py play ja out/play_ja.mp4
python3 render.py sketches en --loops ../img/motion   # the GIFs of the documents
```

On YouTube:

| Name | Japanese | English |
|---|---|---|
| `intro` | [xpF3iPea3Yk](https://youtu.be/xpF3iPea3Yk) | [8sRKxRNXJhk](https://youtu.be/8sRKxRNXJhk) |
| `start` | [ByjYE5n3A0k](https://youtu.be/ByjYE5n3A0k) | [LaySKRQh7mo](https://youtu.be/LaySKRQh7mo) |
| `sketches` | [opG_TXLK_rw](https://youtu.be/opG_TXLK_rw) | [AUmUq4kav94](https://youtu.be/AUmUq4kav94) |
| `short` | [WR0TjZF1TJ0](https://youtube.com/shorts/WR0TjZF1TJ0) | [UxmBoPe-udE](https://youtube.com/shorts/UxmBoPe-udE) |
| `play` | [A1_EqJxbdXE](https://youtube.com/shorts/A1_EqJxbdXE) | [90XsdXZISdI](https://youtube.com/shorts/90XsdXZISdI) |

YouTube makes no link of a Short clickable, neither in its description nor in the picture. So `short` and `play` end with a QR code, and in YouTube Studio each gets a "related video", which can be tapped: `intro`, whose description has the links.

README, TUTORIAL, more_sketches and docs/README link to the first three. A video can't be replaced on YouTube: a new version gets a
new address, so these links change with it.

It needs macOS with Google Chrome (`CHROME` in `render.py`), ffmpeg and Python 3; no Python packages.

| File | What it holds |
|---|---|
| `scenes.js`, `intro.js`, `sketches.js`, `short.js`, `play.js` | The stories: every sentence in both languages, and what happens during it |
| `tall.js` | What the two upright videos share: big words, parts on the beat, the music |
| `common.js`, `finish.js` | What every video is told with, and its end |
| `bench.js` | The board at work (LEDs, knob, buttons, Serial Monitor). The drawing is `docs/play/bench.js`, made by `fritzing/generate_tutorial_figures.py` |
| `ide.js` | The Arduino IDE's window, its menus, the pointer and the red marks |
| `engine.js` | The timeline: every property is a function of the time, so any frame can be drawn on its own |
| `boards.js` | The five boards (made by `make_boards.py`; the places of the RGB LEDs and of the small ones, power and MCU-Link, are in that file) |
| `qr.js` | QR codes of the addresses: the tutorial, the Playground |
| `description.*.txt` | The texts for the videos' descriptions: the URL and the sketches the video tells people to copy |

Open `index.html?lang=en` in a browser to watch it without rendering, `&v=intro` for another video, `&t=60&play` to start at 60 s.

- The steps and the sketches follow `TUTORIAL.md` and `docs/more_sketches.md`: change both together.
- `intro` and `short` show only what a released version has, so that they stay true on YouTube.
- The Boards Manager shows `●.●.●` for the version (`VERSION` in `ide.js`), so the video need not be made again for each release.
- `short` and `play` are cut to their music, 120 beats a minute: a part lasts a whole number of bars (2 s each). Apps draw their buttons over the right edge and
  the lowest quarter of the picture, so nothing to read goes there.
- `play` shows the real page of `docs/play/` in a frame, and runs its simulator step by step: when the page changes, render it again. A browser doesn't
  let a local file look into that frame: to watch it without rendering, run `python3 -m http.server` at the top of the repository and open
  `http://localhost:8000/video/index.html?v=play&lang=en`.
- The sounds are made in `render.py`. There is no narration: the license of macOS does not allow its system voices in published videos.
