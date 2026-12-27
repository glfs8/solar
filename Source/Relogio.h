#pragma once
#include "Ltc.h"
#include <atomic>
#include <memory>
#include <vector>

// Parte que roda na thread de audio: acompanha o Live e gera o LTC.
namespace lunar
{
// Duracao medida de cada batida da musica. Serve pra LTC continuar certo ao entrar no meio
// de uma musica que muda de andamento, depois que ela ja tocou uma vez.
struct Andamento
{
    static constexpr int MAX = 4096;
    std::array<std::atomic<float>, MAX> beat {};
    double seconds (double b, double bpm) const
    {
        double t = 0, last = 60 / bpm; const int n = (int) std::floor (b); if (b <= 0) return 0;
        for (int k = 0; k <= n && k < MAX; ++k) if (const float v = beat[(size_t) k].load (std::memory_order_relaxed); v > 0) { last = v; break; }
        for (int k = 0; k <= n; ++k) { const float v = k < MAX ? beat[(size_t) k].load (std::memory_order_relaxed) : 0; if (v > 0) last = v; t += k < n ? last : (b - n) * last; }
        return t;
    }
};
struct Linha { double beat0 = 0; Tc tc; std::shared_ptr<Andamento> memo; };
struct Tabela { int ver = 0; std::vector<Linha> rows; int fps = 1; bool on = true, run = true; };

class Relogio
{
public:
    struct Host { bool playing = false; double ppq = 0, bpm = 120; };
    // lido pelas outras threads
    std::atomic<double> ppq { 0 }, bpm { 120 }, tcSec { 0 }, posSec { 0 };
    std::atomic<bool> playing { false };
    std::atomic<int> laps { 0 }, jumps { 0 }, row { -1 };
    // escrito pelo cerebro: trecho em loop, em batidas. b > a quer dizer ligado
    std::atomic<double> loopA { 0 }, loopB { 0 };

    void prepare (double sr) { fs = sr; was = false; cur = -1; }
    void process (const Tabela* t, const Host& h, float* out, int n)
    {
        for (int i = 0; i < n; ++i) out[i] = 0;
        bpm = h.bpm; playing = h.playing;
        if (! h.playing) { ppq = h.ppq; was = false; cur = -1; extra = false; return; }
        const double per = h.bpm / 60 / fs; bool jump = ! was || std::abs (h.ppq - expect) > .02;
        if (jump && was)
        {
            const double a = loopA, b = loopB, len = b - a;
            if (len > 0 && std::abs (expect - h.ppq - len) < .25) // o Live voltou pro comeco do loop
            {
                laps.fetch_add (1);
                if (t && t->run && cur >= 0 && cur < (int) t->rows.size()) { pos = secs (*t, h.ppq, h.bpm); extra = true; jump = false; mark = -1; }
            }
            else jumps.fetch_add (1);
        }
        if (t) run (*t, h, jump, per, out, n);
        expect = h.ppq + n * per; ppq = expect; was = true;
    }
private:
    static int find (const Tabela& t, double b) { int r = -1; for (int i = 0; i < (int) t.rows.size(); ++i) if (t.rows[(size_t) i].beat0 <= b + 1e-6) r = i; return r; }
    double secs (const Tabela& t, double b, double bp) const { auto& r = t.rows[(size_t) cur]; return r.memo ? r.memo->seconds (b - r.beat0, bp) : (b - r.beat0) * 60 / bp; }
    void run (const Tabela& t, const Host& h, bool jump, double per, float* out, int n)
    {
        if (t.ver != seen) { seen = t.ver; jump = jump || cur != find (t, h.ppq) || ! sameTc (t); }
        for (int i = 0; i < n;)
        {
            const double b = h.ppq + i * per;
            if (jump || cur < 0 || (cur + 1 < (int) t.rows.size() && t.rows[(size_t) cur + 1].beat0 <= b + 1e-9))
            {
                cur = find (t, b); jump = false; extra = false; mark = -1;
                if (cur >= 0) { auto& r = t.rows[(size_t) cur]; pos = tc = secs (t, b, h.bpm); ltc.start (r.tc, t.fps); last = r.tc; lastFps = t.fps; }
            }
            int e = n; // ate onde vai este trecho
            if (cur + 1 < (int) t.rows.size()) { const double k = (t.rows[(size_t) cur + 1].beat0 - b) / per; if (k < n - i) e = i + std::max (1, (int) std::ceil (k)); }
            if (extra && loopB <= loopA && b >= endLoop - 1e-9) { tc = pos; extra = false; } // saiu do loop: volta pro lugar da musica
            if (loopB > loopA) endLoop = loopB;
            else if (extra && endLoop > b) { const double k = (endLoop - b) / per; if (k < e - i) e = i + std::max (1, (int) std::ceil (k)); }
            if (cur >= 0) learn (t.rows[(size_t) cur], b, per, e - i);
            for (; i < e; ++i) { if (cur >= 0 && t.on) out[i] = ltc.next (tc); pos += 1 / fs; tc += 1 / fs; }
        }
        row = cur; posSec = pos; tcSec = tc;
    }
    bool sameTc (const Tabela& t) const { if (cur < 0 || cur >= (int) t.rows.size()) return false; auto& a = t.rows[(size_t) cur].tc; return a.h == last.h && a.m == last.m && a.s == last.s && a.f == last.f && t.fps == lastFps; }
    void learn (const Linha& r, double b, double per, int n) // cronometra cada batida inteira
    {
        const double x = b - r.beat0, y = x + n * per; const int k = (int) std::floor (y + 1e-9);
        if (mark < 0 && std::abs (x - std::round (x)) < 1e-6) { mark = (int) std::round (x); markT = pos; }
        if (k > (int) std::floor (x + 1e-9)) { const double t = pos + (k - x) / per / fs; if (mark == k - 1 && r.memo && k - 1 < Andamento::MAX && k > 0) { const auto d = (float) (t - markT); if (d > .05f && d < 4.f) r.memo->beat[(size_t) (k - 1)].store (d, std::memory_order_relaxed); } mark = k; markT = t; }
    }
    double fs = 48000, expect = 0, pos = 0, tc = 0, markT = 0, endLoop = 0; int cur = -1, mark = -1, lastFps = 1; bool was = false, extra = false; Tc last; int seen = -1; Ltc ltc;
};
}
