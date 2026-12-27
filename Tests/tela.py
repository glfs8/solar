"""Abre as duas telas num navegador, com o motor de verdade atras. Uso: python3 tela.py <LunarPalco> <pasta das fotos>"""
import asyncio, subprocess, sys, time, json
P = subprocess.Popen([sys.argv[1]]); time.sleep(1.2); OUT = sys.argv[2]
from live_falso import *
from playwright.async_api import async_playwright
N = [("Contagem", "0:32", "Am", 64), ("Maré Alta", "3:28", "Dm", 416), ("Rua de Trás", "2:56", "G", 352), ("Meia Luz", "4:10", "Bm", 500), ("Trem das Sete", "3:05", "E", 370), ("Vinheta", "0:42", "Em", 84), ("Quase Domingo", "3:12", "C", 384), ("Pavio", "2:48", "Gm", 336), ("Volta Cedo", "4:32", "D", 544)]
C = []; b = 0
for n, d, k, l in N:
    C.append((b, "%s / %s / %s" % (n, d, k))); C.append((b + 40, "! Troca de violão")) if n == "Contagem" else None; C.append((b + 8, "Troca de roupa")) if n == "Rua de Trás" else None; q = ["verso", "refrão", "final"] if n != "Maré Alta" else ["verso 1", "pré", "refrão 1", "verso 2", "pré 2", "refrão 2", "ponte", "solo", "refrão final", "coda"]
    for i, p in enumerate(q): C.append((b + 16 * round(l * (i + 1) / (len(q) + 1) / 16), p))
    b += (l + 15) // 16 * 16 + 16
async def main():
    async with async_playwright() as p:
        L = []; br = await p.chromium.launch(executable_path="/usr/bin/google-chrome"); c = await br.new_page(viewport={"width": 1040, "height": 760}); c.on("pageerror", lambda e: L.append(str(e)))
        own("remote", True); await asyncio.sleep(.6); R = doc()["remote"]; U = R["url"]; print(R)
        async def fw(r): ask("own " + r.request.post_data); await r.fulfill(body="{}")
        await c.route("**/cmd", fw); await c.goto(U + "/index.html?dono"); await c.wait_for_timeout(700)
        global S_; S_ = liga(C); await c.wait_for_timeout(1400); await c.screenshot(path=OUT + "/1.png")
        async def lib():  # o remoto nao recebe a lista de locators, so a janela do plugin
            await c.evaluate("d=>window._doc(d)", doc())
        await lib(); await c.wait_for_timeout(200); await c.screenshot(path=OUT + "/2.png"); await c.click("#ls .key"); await c.wait_for_timeout(200)
        for n in ("Contagem", "Vinheta", "Maré Alta", "Meia Luz", "Pavio"): await c.click(f"#cfg .lb:has-text('{n}')"); await c.wait_for_timeout(120); await lib()
        await c.wait_for_timeout(200); await c.screenshot(path=OUT + "/3.png"); await c.click("#hd .key >> nth=0"); await c.wait_for_timeout(200); await c.click("#cfg .lb:has-text('Troca de roupa')"); await c.wait_for_timeout(200); await lib(); await c.wait_for_timeout(200); await c.screenshot(path=OUT + "/4.png")
        print("setlist:", doc()["shows"][0]["o"]); await c.click("#hd .key:has-text('done')"); await c.wait_for_timeout(200)
        await c.keyboard.press(" "); await c.wait_for_timeout(1500); await c.keyboard.press("ArrowRight"); await c.keyboard.press("ArrowRight"); await c.wait_for_timeout(400); v = st(); print("2x next:", v["on"], v["cur"], v["marked"]); await c.screenshot(path=OUT + "/5.png")
        await c.keyboard.press("ArrowLeft"); await c.keyboard.press("ArrowLeft"); await c.wait_for_timeout(200); print("desmarca:", repr(st()["marked"])); ask("p 58"); await c.wait_for_timeout(900); await c.screenshot(path=OUT + "/6.png")
        m = await (await br.new_context(viewport={"width": 390, "height": 844}, device_scale_factor=2, has_touch=True)).new_page(); m.on("pageerror", lambda e: L.append("cel " + str(e))); await m.goto(U); await m.wait_for_timeout(1000); await m.screenshot(path=OUT + "/7.png")
        await m.fill("#pin", R["pin"]); await m.click("#login button"); await m.wait_for_timeout(400); await m.click("#play"); await m.wait_for_timeout(500); print("celular, um toque para:", st()["on"]); await m.click("#next"); await m.wait_for_timeout(500); print("celular next:", st()["cur"], st()["on"]); await m.click("#play"); await m.wait_for_timeout(900); await m.click("#next"); await m.wait_for_timeout(300); print("celular marca:", st()["marked"]); await m.screenshot(path=OUT + "/8.png")
        print("erros:", L); await br.close()
    ask("quit")
asyncio.run(main()); P.wait(10); print("log do script:", LOG)
