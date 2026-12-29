#!/usr/bin/env python3
"""Draw index.html frame by frame with Chrome and make the video with ffmpeg.

Usage: render.py [VIDEO] ja|en OUT.mp4            the whole video, with OUT.srt (subtitles) and OUT.txt (the description)
       render.py [VIDEO] ja|en --at 3 12.5 DIR    single frames, for checking
       render.py [VIDEO] ja|en --loops DIR        the short moving pictures of the documents (GIF)
VIDEO is start (the default: getting started), intro, sketches, or the upright ones for a phone: short and play.
Needs Google Chrome and ffmpeg; nothing else.
"""
import base64, fcntl, json, math, os, random, struct, subprocess, sys, tempfile, threading, time, wave, shutil

HERE = os.path.dirname(os.path.abspath(__file__))
CHROME = "/Applications/Google Chrome.app/Contents/MacOS/Google Chrome"
FPS, RATE, JOBS = 30, 44100, 5
VIDEOS = ("start", "intro", "sketches", "short", "play")
VIDEO = sys.argv.pop(1) if len(sys.argv) > 1 and sys.argv[1] in VIDEOS else "start"
SIZE = (1080, 1920) if VIDEO in ("short", "play") else (1920, 1080)


class Page:
    """Chrome driven through its debugging pipe."""

    lock = threading.Lock()

    def __init__(self, lang):
        with Page.lock:  # one at a time: the pipes of one must not reach another
            for again in range(3):  # sometimes Chrome dies while it starts
                try:
                    return self.start(lang)
                except (RuntimeError, OSError) as e:
                    print("Chrome did not start: %r" % e, flush=True)
                    self.p.kill(); self.p.wait(); shutil.rmtree(self.dir, ignore_errors=True); time.sleep(1)
            raise RuntimeError("Chrome does not start")

    def start(self, lang):
        self.dir = tempfile.mkdtemp(prefix="render-")
        r1, w1 = os.pipe(); r2, w2 = os.pipe()

        def fds():
            a, b = fcntl.fcntl(r1, fcntl.F_DUPFD, 100), fcntl.fcntl(w2, fcntl.F_DUPFD, 100)  # clear of 3 and 4
            os.dup2(a, 3); os.dup2(b, 4)
        self.p = subprocess.Popen([CHROME, "--headless=new", "--remote-debugging-pipe", "--user-data-dir=" + self.dir, "--hide-scrollbars",
                                   "--force-device-scale-factor=1", "--window-size=%d,%d" % SIZE, "--no-first-run", "--allow-file-access-from-files", "--force-color-profile=srgb"],
                                  preexec_fn=fds, pass_fds=(3, 4), stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
        os.close(r1); os.close(w2)
        self.w, self.r, self.n, self.buf, self.s = w1, r2, 0, b"", None
        t = self.call("Target.createTarget", {"url": "about:blank"})["targetId"]
        self.s = self.call("Target.attachToTarget", {"targetId": t, "flatten": True})["sessionId"]
        self.call("Emulation.setDeviceMetricsOverride", {"width": SIZE[0], "height": SIZE[1], "deviceScaleFactor": 1, "mobile": False})
        self.call("Page.navigate", {"url": "file://%s/index.html?render&v=%s&lang=%s" % (HERE, VIDEO, lang)})
        end = time.time() + 15
        while self.js("document.readyState + (window.INFO && !window.WAIT ? '' : '-')") != "complete":
            if time.time() > end:
                raise RuntimeError("the page does not start: %s" % self.js("window.ERR"))
            time.sleep(0.05)

    def call(self, method, params=None):
        self.n += 1
        m = {"id": self.n, "method": method, "params": params or {}}
        if getattr(self, "s", None):
            m["sessionId"] = self.s
        data = json.dumps(m).encode() + b"\0"
        while data:
            data = data[os.write(self.w, data):]
        while True:
            while b"\0" not in self.buf:
                c = os.read(self.r, 1 << 20)
                if not c:
                    raise RuntimeError("Chrome went away")
                self.buf += c
            x, self.buf = self.buf.split(b"\0", 1)
            x = json.loads(x)
            if x.get("id") == self.n:
                if "error" in x:
                    raise RuntimeError(x["error"])
                return x["result"]

    def js(self, e):
        r = self.call("Runtime.evaluate", {"expression": e, "returnByValue": True})
        if "exceptionDetails" in r:
            raise RuntimeError(json.dumps(r["exceptionDetails"])[:600])
        return r["result"].get("value")

    def shot(self, t, fmt="jpeg"):
        self.js("seek(%f)" % t)
        p = {"format": fmt}
        if fmt == "jpeg":
            p["quality"] = 95
        return base64.b64decode(self.call("Page.captureScreenshot", p)["data"])

    def close(self):
        try:
            self.s = None
            self.call("Browser.close")
        except (RuntimeError, OSError):
            pass
        try:
            self.p.wait(10)
        except subprocess.TimeoutExpired:  # a busy Mac: everything is drawn by now
            self.p.kill()
            self.p.wait()
        shutil.rmtree(self.dir, ignore_errors=True)


# ---- the sounds, made here
def tone(f, d, vol, decay, f2=None, noise=0.0):
    n = int(d * RATE); out = []; ph = 0; rnd = random.Random(1)
    for i in range(n):
        u = i / RATE; ff = f + ((f2 or f) - f) * i / n; ph += 2 * math.pi * ff / RATE
        a = min(1, u / 0.003) * math.exp(-u * decay) * min(1, (n - i) / (0.005 * RATE))
        out.append(vol * a * ((1 - noise) * (math.sin(ph) + 0.25 * math.sin(2 * ph)) + noise * rnd.uniform(-1, 1)))
    return out


def mix(*parts):
    n = max(int(o * RATE) + len(p) for o, p in parts); out = [0.0] * n
    for o, p in parts:
        k = int(o * RATE)
        for i, v in enumerate(p):
            out[k + i] += v
    return out


def note(kind, f, d, vol):
    """A note of the piezo buzzer ("square"), or of the quiet music ("soft")."""
    n = int(d * RATE); out = []
    for i in range(n):
        ph = 2 * math.pi * f * i / RATE; edge = min(1, i / (.004 * RATE), (n - i) / (.01 * RATE))
        if kind == "square":
            out.append(vol * edge * (math.sin(ph) + math.sin(3 * ph) / 3 + math.sin(5 * ph) / 5))
        else:
            out.append(vol * edge * math.exp(-3.2 * i / n) * (math.sin(ph) + .3 * math.sin(2 * ph) + .1 * math.sin(3 * ph)))
    return out


def soundtrack(info, path):
    S = {"click": mix((0, tone(1900, .03, .20, 160, 900, .35)), (.055, tone(1300, .025, .10, 190, 700, .3))),
         "key": tone(950, .03, .09, 130, 600, .5), "pop": tone(420, .12, .15, 30, 700), "tick": tone(1250, .05, .07, 70),
         "kick": tone(125, .2, .30, 16, 42), "hat": tone(7000, .03, .035, 130, None, .95),
         "plug": mix((0, tone(190, .10, .32, 45, 90, .25)), (.03, tone(1500, .02, .08, 200, 800, .5))),
         "step": mix((0, tone(523, .5, .11, 7)), (.10, tone(784, .6, .11, 6))),
         "done": mix((0, tone(659, .4, .11, 8)), (.11, tone(880, .4, .11, 8)), (.22, tone(1319, .7, .10, 5)))}
    buf = [0.0] * int((info["total"] + 1) * RATE)
    for t, n in info["sounds"]:
        k = int(t * RATE)
        if isinstance(n, list):
            n = tuple(n)
            if n not in S:
                S[n] = note(*n)
        for i, v in enumerate(S[n]):
            if k + i < len(buf):
                buf[k + i] += v
    if SIZE[1] > SIZE[0]:  # it plays between other people's: as loud as they are
        buf = [2 * v for v in buf]
    with wave.open(path, "wb") as w:
        w.setnchannels(1); w.setsampwidth(2); w.setframerate(RATE)
        w.writeframes(b"".join(struct.pack("<h", int(max(-1, min(1, v)) * 32000)) for v in buf))


def srt(info, path):
    f = lambda t: "%02d:%02d:%02d,%03d" % (t // 3600, t // 60 % 60, t % 60, t * 1000 % 1000)
    with open(path, "w", encoding="utf-8") as fh:
        for i, (a, b, s) in enumerate(info["captions"]):
            fh.write("%d\n%s --> %s\n%s\n\n" % (i + 1, f(a), f(b), s))


def make_loops(lang, folder, fps=10):
    """The stage alone, without the captions: one GIF for both languages."""
    p = Page(lang); info = json.loads(p.js("INFO()"))
    for name, a, b in info["loops"]:
        out = os.path.join(folder, name + ".gif")
        ff = subprocess.Popen(["ffmpeg", "-y", "-loglevel", "error", "-f", "image2pipe", "-framerate", str(fps), "-c:v", "mjpeg", "-i", "-", "-vf",
                               "crop=1920:810:0:92,scale=800:-2:flags=lanczos,split[a][b];[a]palettegen=max_colors=96:stats_mode=diff[p];[b][p]paletteuse=dither=none:diff_mode=rectangle", "-loop", "0", out], stdin=subprocess.PIPE)
        for i in range(int((b - a) * fps)):
            ff.stdin.write(p.shot(a + i / fps))
        ff.stdin.close()
        if ff.wait():
            raise RuntimeError("ffmpeg failed")
        print("wrote %s, %.1f s, %d KB" % (out, b - a, os.path.getsize(out) // 1024), flush=True)
    p.close()


def main():
    lang = sys.argv[1]
    if sys.argv[2] == "--at":
        p = Page(lang); info = json.loads(p.js("INFO()")); print("total %.1f s" % info["total"])
        for t in sys.argv[3:-1]:
            open(os.path.join(sys.argv[-1], "%s_%06.1f.jpg" % (lang, float(t))), "wb").write(p.shot(float(t)))
        p.close(); return
    if sys.argv[2] == "--loops":
        return make_loops(lang, sys.argv[3])
    out = os.path.abspath(sys.argv[2]); tmp = tempfile.mkdtemp(prefix="video-")
    p = Page(lang); info = json.loads(p.js("INFO()")); p.close()
    frames = int(info["total"] * FPS); size = -(-frames // JOBS); err = []

    def part(k):
        try:
            pg = Page(lang)
            ff = subprocess.Popen(["ffmpeg", "-y", "-loglevel", "error", "-f", "image2pipe", "-framerate", str(FPS), "-c:v", "mjpeg", "-i", "-",
                                   "-vf", "scale=in_range=pc:out_range=tv:in_color_matrix=bt601:out_color_matrix=bt709,format=yuv420p", "-c:v", "libx264", "-preset", "medium", "-crf", "18", "-threads", "2", "-g", "60",
                                   "-color_primaries", "bt709", "-color_trc", "bt709", "-colorspace", "bt709", "%s/%d.mp4" % (tmp, k)], stdin=subprocess.PIPE)
            for i in range(k * size, min(frames, (k + 1) * size)):
                for again in range(4):
                    try:
                        shot = pg.shot(i / FPS)
                        break
                    except (RuntimeError, OSError) as e:  # Chrome sometimes dies: draw this frame with a new one
                        print("frame %d: %r, trying again" % (i, e), flush=True)
                        if again == 3:
                            raise
                        pg.p.kill(); pg.p.wait(); shutil.rmtree(pg.dir, ignore_errors=True); time.sleep(1)
                        pg = Page(lang)
                ff.stdin.write(shot)
            ff.stdin.close()
            if ff.wait():
                raise RuntimeError("ffmpeg failed")
            pg.close()
        except Exception as e:
            err.append(repr(e))
    th = [threading.Thread(target=part, args=(k,)) for k in range(JOBS)]
    [t.start() for t in th]; soundtrack(info, tmp + "/a.wav"); [t.join() for t in th]
    if err:
        sys.exit("\n".join(err))
    open(tmp + "/l.txt", "w").write("".join("file '%s/%d.mp4'\n" % (tmp, k) for k in range(JOBS)))
    subprocess.check_call(["ffmpeg", "-y", "-loglevel", "error", "-f", "concat", "-safe", "0", "-i", tmp + "/l.txt", "-i", tmp + "/a.wav",
                           "-c:v", "copy", "-c:a", "aac", "-b:a", "160k", "-shortest", "-movflags", "+faststart", out])
    chapters = [[0, {"ja": "はじめに", "en": "Introduction"}[lang]]] + info["chapters"]
    text = open(os.path.join(HERE, "description.%s%s.txt" % ("" if VIDEO == "start" else VIDEO + ".", lang)), encoding="utf-8").read()
    text = text.replace("{chapters}", "\n".join("%d:%02d %s" % (t // 60, t % 60, n) for t, n in chapters))
    open(os.path.splitext(out)[0] + ".txt", "w", encoding="utf-8").write(text)
    if info["captions"]:
        srt(info, os.path.splitext(out)[0] + ".srt")
    shutil.rmtree(tmp)
    print("wrote %s, %.1f s, %d frames" % (out, info["total"], frames))


main()
