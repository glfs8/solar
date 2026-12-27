#include "../Source/PluginProcessor.h"
#include "Decodifica.h"
#include <iostream>
using namespace lunar;
static int bad = 0;
static void ok (bool c, const std::string& n) { std::cout << (c ? "ok     " : "FALHOU ") << n << "\n"; if (! c) ++bad; }

// Transporte de mentira. Andamento por batida, loop e pulos no meio do caminho.
struct Rolo
{
    Relogio r; double fs = 48000, ppq = 0; std::vector<float> out; std::vector<double> bpmAt; int block = 512;
    Rolo() { r.prepare (fs); }
    double bpm() const { const auto k = (size_t) std::max (0.0, ppq); return bpmAt.empty() ? 120 : bpmAt[std::min (k, bpmAt.size() - 1)]; }
    void go (const Tabela& t, double sec, double la = 0, double lb = 0)
    {
        int64_t n = (int64_t) (sec * fs); std::vector<float> b ((size_t) block);
        while (n > 0) { int k = (int) std::min<int64_t> (n, block); const double per = bpm() / 60 / fs; if (lb > la && ppq < lb) k = std::min (k, std::max (1, (int) std::ceil ((lb - ppq) / per)));
            r.process (&t, { true, ppq, bpm() }, b.data(), k); out.insert (out.end(), b.begin(), b.begin() + k); ppq += k * per; if (lb > la && ppq >= lb) ppq -= lb - la; n -= k; }
    }
};

int main()
{
    juce::ScopedJuceInitialiser_GUI gui;
    for (int f = 0; f < 5; ++f) // conta sozinho por um minuto e meio, passando pela virada do minuto
    {
        Tabela t; t.ver = 1; t.fps = f; t.rows.push_back ({ 0, Tc::parse ("01:09:20:00"), std::make_shared<Andamento>() }); Rolo x; x.go (t, 90); auto l = decodifica (x.out, x.fs, FPS[(size_t) f].rate);
        bool seq = l.size() > 85 * FPS[(size_t) f].rate; for (size_t i = 1; i < l.size(); ++i) seq = seq && l[i].tc.frames (FPS[(size_t) f]) == l[i - 1].tc.frames (FPS[(size_t) f]) + 1;
        const double late = l.empty() ? 9 : std::abs ((double) l[100].at / x.fs - (double) (l[100].tc.frames (FPS[(size_t) f]) - t.rows[0].tc.frames (FPS[(size_t) f])) / FPS[(size_t) f].rate);
        ok (seq && l[50].df == FPS[(size_t) f].df, std::string ("ltc ") + FPS[(size_t) f].id + " em sequencia"); ok (late < .0005, "  no tempo certo, erro " + std::to_string (late * 1000) + " ms");
        bool round = true; for (int64_t q = 0; q < 200000; q += 7) round = round && Tc::from (q, FPS[(size_t) f]).frames (FPS[(size_t) f]) == q; ok (round, "  ida e volta dos numeros");
    }
    {   // troca de musica no meio de um bloco
        Tabela t; t.ver = 2; t.rows.push_back ({ 0, Tc::parse ("01:00:00:00"), nullptr }); t.rows.push_back ({ 8, Tc::parse ("05:00:00:00"), nullptr }); Rolo x; x.block = 700; x.go (t, 8); auto l = decodifica (x.out, x.fs, 25);
        double at = 0; for (auto& q : l) if (q.tc.h == 5) { at = (double) q.at / x.fs - q.tc.frames (FPS[1]) / 25.0 + 5 * 3600; break; } ok (std::abs (at - 4) < .001, "musica nova comeca na amostra certa: " + std::to_string (at) + " s");
    }
    for (int run = 0; run < 2; ++run) // loop de 4 batidas, tres voltas, depois sai
    {
        Tabela t; t.ver = 3 + run; t.run = run; t.rows.push_back ({ 0, Tc::parse ("02:00:00:00"), std::make_shared<Andamento>() }); Rolo x; x.go (t, 2); x.r.loopA = 4; x.r.loopB = 8; x.go (t, 6.5, 4, 8); ok (x.r.laps == 3, "conta 3 voltas"); const double in = x.r.tcSec; x.r.loopB = 4; x.go (t, 3);
        ok (std::abs (in - (run ? 8.5 : 2.5)) < .002, std::string (run ? "ltc correndo" : "ltc repetindo") + " no loop: " + std::to_string (in)); ok (std::abs (x.r.tcSec - 5.5) < .002, "  volta ao lugar depois do loop: " + std::to_string (x.r.tcSec.load()));
        if (run) { auto l = decodifica (x.out, x.fs, 25); int s = 0; for (size_t i = 1; i < l.size(); ++i) s += l[i].tc.frames (FPS[1]) != l[i - 1].tc.frames (FPS[1]) + 1; ok (s <= 3, "  um salto so, na saida"); }
    }
    {   // andamento mudando: aprende na primeira passada e entra certo no meio na segunda
        auto memo = std::make_shared<Andamento>(); Tabela t; t.ver = 9; t.rows.push_back ({ 0, Tc::parse ("01:00:00:00"), memo }); Rolo a; for (int i = 0; i < 64; ++i) a.bpmAt.push_back (i < 32 ? 90 : 150); a.block = 64; a.go (t, 34);
        Rolo b; b.bpmAt = a.bpmAt; b.ppq = 40; b.go (t, .1); ok (std::abs (b.r.tcSec - .1 - (32 * 60 / 90.0 + 8 * 60 / 150.0)) < .01, "entra no meio de musica com andamento variavel: " + std::to_string (b.r.tcSec.load()));
    }
    {
        auto p = Cerebro::parseDur ("AC / DC / 3:42 / F#m"); ok (p.size() == 3 && p[0] == "AC / DC" && (double) p[1] == 222 && p[2] == "F#m", "nome com barra"); ok (Cerebro::parseDur ("refrao").isEmpty() && Cerebro::parseDur ("Nome / Dm").isEmpty(), "parte e nome sem duracao");
        LunarProcessor x; juce::MemoryBlock m; x.cerebro.command (juce::JSON::fromString ("[\"fps\",\"30\"]"), Cerebro::dono); x.cerebro.command (juce::JSON::fromString ("[\"pal\",2]"), Cerebro::remoto); x.getStateInformation (m); LunarProcessor y; y.setStateInformation (m.getData(), (int) m.getSize());
        const auto d = juce::JSON::fromString (y.cerebro.doc (true)); ok (d["fps"] == "30", "guarda no projeto"); ok ((int) d["pal"] == 0, "remoto nao muda ajuste"); ok (! y.cerebro.doc (false).contains ("\"pin\""), "pin nao vai pra rede");
    }
    for (double sr : { 44100.0, 48000.0, 96000.0 }) for (int f = 0; f < 5; ++f) // gravacao ruim: baixa, invertida, abafada, com chiado e fora do zero
    {
        Tabela t; t.ver = 40; t.fps = f; t.rows.push_back ({ 0, Tc::parse ("01:09:50:00"), nullptr }); Rolo x; x.fs = sr; x.r.prepare (sr); x.go (t, 20); Leitor l; l.prepare (sr); float lp = 0; juce::Random q (3); int lost = 0, wrong = 0, first = -1;
        for (size_t i = 0; i < x.out.size(); ++i)
        {
            lp += .45f * (float) std::min (1.0, 48000 / sr * 1.0) * (-.04f * x.out[i] - lp); const float v = lp + .002f * (q.nextFloat() - .5f) + .01f; l.process (&v, 1);
            if (i % 480 == 0) { if (l.locked()) { if (first < 0) first = (int) i; const auto want = t.rows[0].tc.frames (FPS[(size_t) f]) + (int64_t) std::floor ((double) i / sr * FPS[(size_t) f].rate); wrong += std::abs (l.now().frames (FPS[(size_t) f]) - want) > 1; } else if (first >= 0) ++lost; }
        }
        ok (first >= 0 && first < sr * .3 && lost == 0 && wrong == 0 && std::string (l.name()) == FPS[(size_t) f].id, "le gravado " + std::to_string ((int) sr) + " " + FPS[(size_t) f].id + ": trava em " + std::to_string (first / sr) + " s, perdeu " + std::to_string (lost) + ", errou " + std::to_string (wrong) + ", achou " + l.name());
    }
    {   Leitor l; l.prepare (48000); juce::Random q (5); int k = 0; for (int i = 0; i < 48000 * 60; ++i) { const float v = .4f * std::sin (i * .03f) * std::sin (i * .0007f) + .2f * (q.nextFloat() - .5f); l.process (&v, 1); k += l.locked(); } ok (k == 0, "musica e chiado nao viram ltc"); }
    std::cout << (bad ? "FALHAS: " : "tudo certo ") << bad << "\n"; return bad != 0;
}
