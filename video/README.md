# Getting-started video

The animated getting-started guide, in Japanese and English, drawn by a program: change a sentence or a step, and render it again.

```bash
python3 make_boards.py                                # only after the drawings in fritzing/ change
python3 render.py ja out/getting_started_ja.mp4       # also writes the subtitles (.srt) and the description (.txt)
python3 render.py en out/getting_started_en.mp4
python3 render.py ja --at 12 60.5 /tmp                # single frames, for checking
```

On YouTube: [Japanese](https://youtu.be/ByjYE5n3A0k), [English](https://youtu.be/LaySKRQh7mo).

It needs macOS with Google Chrome (`CHROME` in `render.py`), ffmpeg and Python 3; no Python packages.

| File | What it holds |
|---|---|
| `scenes.js` | The story: every sentence in both languages, and what happens during it |
| `ide.js` | The Arduino IDE's window, its menus, the pointer and the red marks |
| `engine.js` | The timeline: every property is a function of the time, so any frame can be drawn on its own |
| `boards.js` | The five boards (made by `make_boards.py`; the places of the RGB LEDs and of the small ones, power and MCU-Link, are in that file) |
| `qr.js` | QR codes of the tutorial's address |
| `description.*.txt` | The text for the video's description: the URL and the sketches the video tells people to copy |

Open `index.html?lang=en` in a browser to watch it without rendering, `&t=60&play` to start at 60 s.

- The steps and the sketches follow `TUTORIAL.md`: change both together.
- The Boards Manager shows `●.●.●` for the version (`VERSION` in `ide.js`), so the video need not be made again for each release.
- The sounds are made in `render.py`. There is no narration: the license of macOS does not allow its system voices in published videos.
