"""Um show inteiro no palco de mentira. Uso: python3 show.py <LunarPalco>"""
import subprocess, sys, time
P = subprocess.Popen([sys.argv[1], "ltc.f32"]); time.sleep(1.2)
from live_falso import *
bad = 0
def ok(c, n):
    global bad; bad += not c; print(("ok     " if c else "FALHOU ") + n, flush=True)
def ate(f, t=8, n=""):
    a = time.time()
    while time.time() - a < t:
        v = st()
        if f(v): return v
        time.sleep(.02)
    print("   tempo esgotado:", n, st()); return st()
own("src", "gen")
# 120 bpm: 4 batidas = 2 s. Na timeline: um, dois, tres, vinheta. A ordem do show e outra.
CUES = [(0, "Um / 0:12 / Am"), (8, "refrao"), (12, "! troca de violao"), (16, "ponte"), (32, "Dois / 0:08 / C"), (40, "final"), (64, "Tres / 0:10 / F#m"), (72, "solo"), (84, "end"), (96, "Vinheta"), (120, "Sem Duracao / Dm")]
s, parar = liga(CUES); v = ate(lambda v: v["link"] and v["cur"] == "um", n="ligar"); d = doc()
ok([l["k"] for l in d["lib"]] == ["song", "part", "note", "part", "song", "part", "song", "part", "end", "part", "other"] and d["bad"] == ["Sem Duracao / Dm"], "le todos os locators e separa por tipo"); ok(d["shows"][0]["o"] == [] and not v["in"], "setlist comeca vazio")
def poe(o, go=[]): own("doc", {"shows": [{"n": "a", "o": o, "off": [], "go": go}], "sh": 0, "tcs": {"tres": "07:00:00:00"}})
poe(["um", "tres", "@vinheta", "dois"]); d = doc(); q = [g for g in d["songs"].values() if g["id"] == "@vinheta"]; ok(len(q) == 1 and abs(q[0]["dur"] - 28) < .1, "locator sem duracao vira musica, conta ate o fim do projeto: %s" % (q and q[0]["dur"]))
own("press", "next"); time.sleep(.4); v = st(); ok(v["cur"] == "tres" and not v["on"], "parado, next vai pra proxima e nao toca"); own("press", "prev"); time.sleep(.4); ok(st()["cur"] == "um" and not st()["on"], "prev volta")
own("press", "play"); v = ate(lambda v: v["on"], n="play"); ok(v["on"], "play comeca")
for a in "next", "next": own("press", a); time.sleep(.3)
v = st(); ok(v["on"] and v["cur"] == "um" and v["marked"] == "@vinheta" and v["next"] == "@vinheta", "tocando, 2x next so marca, o som segue"); own("press", "go:@vinheta"); time.sleep(.05); ok(st()["marked"] == "" and st()["next"] == "tres", "clicar na marcada desmarca")
own("press", "loop"); time.sleep(.1); ok(st()["loop"] == 0, "loop liga"); v = ate(lambda v: v["laps"] >= 1, n="volta"); ok(v["laps"] == 1 and v["beat"] < 2 and not v["extra"] and v["tc"].startswith("01:00:00"), "loop volta e o ltc volta junto: %s" % v["tc"])
own("press", "loop"); v = ate(lambda v: v["beat"] > 8.3, n="sair"); ok(v["leaving"] == -1 and v["tc"].startswith("01:00:04"), "sai do loop: %s" % v["tc"]); ok(v.get("note", {}).get("n") == "troca de violao", "aviso aparece antes da hora")
own("part", 2); a = st(); own("part", 2); time.sleep(.05); ok(a["cue"] == 2 and st()["cue"] == -1, "marca e desmarca a parte"); own("part", 2); v = ate(lambda v: v["part"] == 2 and v["beat"] >= 16, n="parte"); ok(v["beat"] < 16.6, "vai pra parte no compasso"); time.sleep(.9); ok(ask("get").split()[6] == "4", "devolve a quantizacao do Live")
v = ate(lambda v: v["beat"] > 24.2 or v["cur"] != "um"); ok(v["on"] and v["cur"] == "um", "passa do fim e nao para sozinho"); ok(v.get("wrong", {}).get("n") == "Dois", "avisa que a errada vem ai: %s" % v.get("wrong"))
v = ate(lambda v: v["cur"] == "dois"); ok(v["on"] and v["tc"].startswith("02:00:00") and v["next"] == "tres", "segue a timeline, ltc da que entrou, e a vez continua sendo da tres"); own("press", "play"); v = ate(lambda v: not v["on"], 2); time.sleep(.4); v = st(); ok(not v["on"] and v["cur"] == "um" and abs(v["beat"]) < .01, "um toque para, e volta pro comeco da que era a vez")
own("press", "play"); ate(lambda v: v["on"]); own("press", "go:dois"); time.sleep(.3); own("press", "stop"); time.sleep(.5); v = st(); ok(v["cur"] == "dois" and not v["on"] and v["marked"] == "", "marcou, parou: espera na marcada"); own("press", "play"); ate(lambda v: v["on"]); own("press", "go:um"); time.sleep(.2); SONG.stop_playing(); time.sleep(.6); v = st(); ok(v["cur"] == "um" and not v["on"] and v["marked"] == "", "parou pelo proprio Ableton: vai pra marcada tambem"); own("press", "go:dois"); time.sleep(.4)
own("press", "stop"); time.sleep(.3); ok(not st()["on"] and st()["cur"] == "dois", "stop com o som parado nao faz nada")
poe(["um", "tres", "dois"], ["um"]); own("press", "go:um"); time.sleep(.4); own("press", "play"); ate(lambda v: v["on"]); t0 = time.time(); v = ate(lambda v: v["cur"] != "um", 14); ok(v["cur"] == "tres" and v["on"] and v["tc"].startswith("07:00:00"), "com go, emenda fora da ordem da timeline em %.2f s (12 no nome)" % (time.time() - t0)); own("press", "stop"); time.sleep(.5); ok(st()["cur"] == "tres" and abs(st()["beat"]) < .01, "parou no meio: comeco da mesma")
own("learn", "play"); ask("midi 1 20"); own("learn", "stop"); ask("midi 1 21"); ok(doc()["pedal"] == {"play": "1:1:20", "stop": "1:1:21"}, "aprende play e stop no pedal"); time.sleep(.1); ask("midi 1 21"); time.sleep(.3); ok(not st()["on"], "pedal de stop nao comeca nada"); ask("midi 1 20"); v = ate(lambda v: v["on"], 2); ok(v["on"], "pedal de play comeca"); ask("midi 1 21"); v = ate(lambda v: not v["on"], 2); ok(not v["on"], "pedal de stop para")
SONG.cue_points = SONG.cue_points + [Cue(108, "Quatro / 1:00 / E")]; ate(lambda v: len(doc()["lib"]) == 12, 3); ok(doc()["shows"][0]["o"] == ["um", "tres", "dois"] and any(l["id"] == "quatro" for l in doc()["lib"]), "locator novo aparece na tela e nao entra sozinho")
own("src", "track"); poe(["um", "tres", "dois"]); own("press", "go:um"); time.sleep(.4); own("press", "play"); ate(lambda v: v["on"]); time.sleep(1); ok(not st()["sig"], "esperando ltc da track, sem sinal: avisa"); own("press", "stop"); ate(lambda v: not v["on"], 2)
for fonte, nome in (1, "outra track, so no lado direito"), (2, "a propria track"):
    ask("fita %d" % fonte); own("press", "go:tres"); time.sleep(.5); own("press", "play"); ate(lambda v: v["on"]); time.sleep(1); v = st(); p = 32 + v["beat"] / 2; q = [int(k) for k in v["tc"].split(":")]
    ok(v["sig"] and q[0] == 10 and abs(q[1] * 60 + q[2] + q[3] / 25 - p) < .12 and v["infps"] == "25", "le o ltc gravado: %s, %s, %s fps" % (nome, v["tc"], v["infps"])); own("press", "stop"); ate(lambda v: not v["on"], 2)
ask("fita 3"); time.sleep(.5); ok(not st()["sig"], "musica na entrada nao engana"); ask("fita 0"); own("src", "gen")
own("press", "play"); quedas = 0
for _ in range(300): quedas += not st()["link"]; time.sleep(.01)
ok(quedas == 0, "conexao firme por 3 s, quedas: %d" % quedas); own("press", "stop"); time.sleep(.3)
parar.set(); s.disconnect(); time.sleep(1.8); ok(not st()["link"] and len(doc()["songs"]) == 4, "sem o script, avisa e mantem as musicas"); print("log do script:", LOG)
if len(sys.argv) < 3: ask("quit"); P.wait(10)
print("falhas:", bad); sys.exit(bad != 0)
