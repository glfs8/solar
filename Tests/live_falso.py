"""Finge ser o Ableton: roda o script de verdade (Live/Lunar) contra o Palco."""
import json, os, socket, sys, threading, time, types
C = socket.create_connection(("127.0.0.1", 47899)); F = C.makefile("rw"); L = threading.Lock()
def ask(x):
    with L:
        F.write(x + "\n"); F.flush(); return F.readline().strip()
_g = [0, None]
def G():
    if time.time() - _g[0] > .004: _g[1] = ask("get").split(); _g[0] = time.time()
    return _g[1]
class Cue:
    def __init__(s, t, n): s.time, s.name = t, n
    def jump(s): ask("jump %r" % s.time)
class Song:
    signature_numerator = signature_denominator = 4
    cue_points = []
    last_event_time = property(lambda s: (max([c.time for c in s.cue_points] or [0]) + 32))
    is_playing = property(lambda s: G()[1] == "1"); tempo = property(lambda s: float(G()[2]))
    def continue_playing(s): ask("on 1")
    def stop_playing(s): ask("on 0")
def prop(i, k, t): return property(lambda s: t(float(G()[i])), lambda s, v: ask("%s %s" % (k, int(v) if t is not float else repr(v))) and None)
Song.current_song_time = prop(0, "p", float); Song.loop = prop(3, "lp", bool); Song.loop_start = prop(4, "la", float); Song.loop_length = prop(5, "ll", float); Song.clip_trigger_quantization = prop(6, "q", int)
SONG = Song(); LOG = []
class Timer:
    all = []
    def __init__(s, callback, interval, repeat): s.f = callback; s.on = False; Timer.all.append(s)
    def start(s): s.on = True
    def stop(s): s.on = False
class CS:
    def __init__(s, c): pass
    def song(s): return SONG
    def log_message(s, *a): LOG.append(" ".join(map(str, a)))
    show_message = log_message
    def disconnect(s): pass
live = types.ModuleType("Live"); live.Base = types.SimpleNamespace(Timer=Timer); sys.modules["Live"] = live
fw = types.ModuleType("_Framework"); cs = types.ModuleType("_Framework.ControlSurface"); cs.ControlSurface = CS; sys.modules["_Framework"] = fw; sys.modules["_Framework.ControlSurface"] = cs
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "Live")); import Lunar
def liga(cues):
    SONG.cue_points = [Cue(t, n) for t, n in cues]; s = Lunar.create_instance(None); parar = threading.Event()
    def roda():
        while not parar.is_set():
            for t in Timer.all:
                if t.on: t.f()
            time.sleep(.01)
    h = threading.Thread(target=roda, daemon=True); h.start(); return s, parar
own = lambda *c: ask("own " + json.dumps(c)); st = lambda: json.loads(ask("st")); doc = lambda: json.loads(ask("doc"))
