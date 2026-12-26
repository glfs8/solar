"""Solar para o Ableton Live 11 e 12. Le os locators e executa o que o plugin pede.
So conversa com o proprio computador (127.0.0.1)."""
import json
import socket

import Live
from _Framework.ControlSurface import ControlSurface

HERE, PLUGIN = 47830, 47831  # portas UDP
PAGE = 30  # o macOS limita o tamanho de cada pacote
ONE_BAR, NOW = 4, 0  # Song.clip_trigger_quantization


class Solar(ControlSurface):
    def __init__(self, c_instance):
        ControlSurface.__init__(self, c_instance)
        self._cues, self._ver, self._n, self._undo_q, self._bye = [], 0, 0, None, False
        self._sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
        self._sock.setblocking(False)
        try:
            self._sock.bind(("127.0.0.1", HERE))
        except OSError as e:
            self.log_message("Solar: porta ocupada, %s" % e)
            self.show_message("Solar: choose it in one control surface slot only")
        self._timer = Live.Base.Timer(callback=self._tick, interval=10, repeat=True)
        self._timer.start()
        self.log_message("Solar pronto")

    def disconnect(self):
        self._bye = True
        self._timer.stop()
        self._restore()
        self._sock.close()
        ControlSurface.disconnect(self)

    # ---- laco ----
    def _tick(self):
        if self._bye:
            return
        try:
            for _ in range(32):
                try:
                    data = self._sock.recv(4096)
                except OSError:
                    break
                try:
                    self._do(json.loads(data.decode("utf-8")))
                except Exception as e:  # um pedido ruim nao pode parar o show
                    self.log_message("Solar: %r em %r" % (e, data))
            if self._undo_q is not None:
                self._undo_q[1] -= 1
                if self._undo_q[1] <= 0:
                    self._restore()
            self._n += 1
            if self._n % 50 == 1:
                self._look()
            if self._n % 5 == 0:
                self._state()
        except Exception as e:
            self.log_message("Solar: %r" % e)

    def _send(self, msg):
        try:
            self._sock.sendto(json.dumps(msg).encode("utf-8"), ("127.0.0.1", PLUGIN))
        except OSError:
            pass

    def _state(self):
        s = self.song()
        self._send({"t": "st", "p": s.current_song_time, "on": bool(s.is_playing), "bpm": s.tempo,
                    "num": s.signature_numerator, "den": s.signature_denominator, "last": s.last_event_time, "v": self._ver})

    def _look(self):
        now = sorted((float(c.time), c.name) for c in self.song().cue_points)
        if now != self._cues or not self._ver:
            self._cues = now
            self._ver += 1
            self._send_cues()

    def _send_cues(self):
        c = self._cues
        for i in range(0, max(1, len(c)), PAGE):
            self._send({"t": "cues", "v": self._ver, "i": i, "n": len(c), "a": c[i:i + PAGE]})

    # ---- pedidos do plugin ----
    def _do(self, m):
        s, c = self.song(), m.get("c")
        if c == "cues":
            self._send_cues()
        elif c == "play":
            s.continue_playing()
        elif c == "stop":
            s.stop_playing()
            if "b" in m:
                self._jump(m["b"], False)
        elif c == "jump":
            self._jump(m["b"], bool(m.get("q")))
        elif c == "loop":
            s.loop = False
            s.loop_start = m["b"]
            s.loop_length = m["l"]
            s.loop = True
        elif c == "unloop":
            s.loop = False

    def _jump(self, beat, on_bar):
        s = self.song()
        cue = min(s.cue_points, key=lambda q: abs(q.time - beat), default=None)
        if cue is None or abs(cue.time - beat) > 0.01:
            s.current_song_time = beat
            return
        if s.is_playing:
            want = ONE_BAR if on_bar else NOW
            if self._undo_q is None:
                self._undo_q = [s.clip_trigger_quantization, 0]
            self._undo_q[1] = 80 if on_bar else 5  # em voltas de 10 ms
            s.clip_trigger_quantization = want
        cue.jump()

    def _restore(self):
        if self._undo_q is not None:
            try:
                self.song().clip_trigger_quantization = self._undo_q[0]
            finally:
                self._undo_q = None


def create_instance(c_instance):
    return Solar(c_instance)
