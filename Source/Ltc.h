#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <string>
#include <utility>

// Timecode linear (SMPTE 12M), derivado da posicao em segundos. Nao depende do JUCE.
namespace lunar
{
struct Fps { const char* id; double rate; int n; bool df; };
inline const std::array<Fps, 5> FPS {{ { "24", 24, 24, false }, { "25", 25, 25, false }, { "29.97df", 30000.0 / 1001, 30, true }, { "29.97", 30000.0 / 1001, 30, false }, { "30", 30, 30, false } }};
inline int fpsIndex (const std::string& id) { for (int i = 0; i < 5; ++i) if (id == FPS[(size_t) i].id) return i; return 1; }

struct Tc
{
    int h = 1, m = 0, s = 0, f = 0;
    static Tc parse (const std::string& t) { Tc r; r.h = r.m = r.s = r.f = 0; std::sscanf (t.c_str(), "%d:%d:%d:%d", &r.h, &r.m, &r.s, &r.f); return r; }
    std::string str() const { char b[24]; std::snprintf (b, sizeof b, "%02d:%02d:%02d:%02d", h % 100, m % 100, s % 100, f % 100); return b; }
    int64_t frames (const Fps& r) const
    {
        const int64_t M = h * 60 + m; int q = f < r.n ? f : r.n - 1;
        if (r.df && s == 0 && m % 10 && q < 2) q = 2; // numeros pulados no drop frame
        return (M * 60 + s) * r.n + q - (r.df ? 2 * (M - M / 10) : 0);
    }
    static Tc from (int64_t F, const Fps& r)
    {
        const int64_t day = r.df ? 2589408 : (int64_t) 86400 * r.n; F = ((F % day) + day) % day;
        if (r.df) { const auto d = F / 17982, k = F % 17982; F += 18 * d + (k >= 2 ? 2 * ((k - 2) / 1798) : 0); }
        return { (int) (F / r.n / 3600 % 24), (int) (F / r.n / 60 % 60), (int) (F / r.n % 60), (int) (F % r.n) };
    }
};

class Ltc
{
public:
    void start (const Tc& at, int fps) { rate = &FPS[(size_t) fps]; base = at.frames (*rate); slot = -1; }
    Tc at (double sec) const { return Tc::from (base + (int64_t) std::floor (sec * rate->rate + 1e-6), *rate); }
    // uma amostra, -1 ou 1. Cada bit troca de lado no comeco; o bit 1 troca de novo no meio.
    float next (double sec)
    {
        const double x = sec * rate->rate + 1e-6; const auto F = (int64_t) std::floor (x); const int h = (int) ((x - (double) F) * 160); const int64_t q = F * 160 + h;
        if (q != slot) { if (slot < 0 || slot / 160 != F) encode (Tc::from (base + F, *rate)); if (h % 2 == 0 || bits[(size_t) (h >> 1)]) level = -level; slot = q; }
        return level;
    }
private:
    void encode (const Tc& t)
    {
        bits.fill (0); auto w = [this] (int at, int v, int n) { for (int i = 0; i < n; ++i) bits[(size_t) (at + i)] = (uint8_t) (v >> i & 1); };
        w (0, t.f % 10, 4); w (8, t.f / 10, 2); bits[10] = rate->df; w (16, t.s % 10, 4); w (24, t.s / 10, 3); w (32, t.m % 10, 4); w (40, t.m / 10, 3); w (48, t.h % 10, 4); w (56, t.h / 10, 2);
        for (size_t i = 66; i < 78; ++i) bits[i] = 1;
        bits[79] = 1; int z = 0; for (auto b : bits) z += 1 - b;
        if (z & 1) bits[rate->n == 25 ? 59 : 27] = 1;
    }
    const Fps* rate = &FPS[1]; int64_t base = 0, slot = -1; float level = 1; std::array<uint8_t, 80> bits {};
};

// Le LTC gravado: tolera volume baixo, polaridade trocada, som abafado e um pouco de chiado.
class Leitor
{
public:
    void prepare (double sr) { fs = sr; reset(); }
    void reset() { hp = last = peak = 0; hi = false; run = 0; half = false; got = 0; good = 0; prev = -9; T = fs / 2000; since = 1 << 30; avg = 0; navg = 0; bits.fill (0); }
    void process (const float* x, int n)
    {
        for (int i = 0; i < n; ++i)
        {
            hp += .002f * (x[i] - hp); const float v = x[i] - hp; peak = std::max (std::abs (v), peak * decay); ++run; if (since < (1 << 30)) ++since;
            const float th = peak * .22f; if (peak < .003f) continue;
            if (hi ? v < -th : v > th) { hi = ! hi; edge (run); run = 0; }
        }
    }
    bool loud() const { return peak > .003f; }
    bool locked() const { return good >= 2 && since < fs * .12; }
    // quadro que esta passando agora: o ultimo lido por inteiro, mais um
    Tc now() const { return Tc::from (prev + 1, rate()); }
    const Fps& rate() const { return nominal == 24 ? FPS[0] : nominal == 25 ? FPS[1] : df ? FPS[2] : FPS[4]; }
    const char* name() const
    {
        if (navg < 8) return rate().id; const double r = fs / avg; const char* b = "25"; double d = 9;
        for (auto& k : std::array<std::pair<const char*, double>, 5> {{ { "23.98", 24000.0 / 1001 }, { "24", 24 }, { "25", 25 }, { "29.97", 30000.0 / 1001 }, { "30", 30 } }}) if (std::abs (k.second - r) < d) { d = std::abs (k.second - r); b = k.first; }
        return df && b[0] != '2' ? "30df" : df && b[1] == '9' ? "29.97df" : b;
    }
private:
    void edge (int d)
    {
        if (d > T * 1.6 || d < T * .3) { half = false; got = 0; return; }
        if (d > T * .75) { half = false; T += .05 * (d - T); bit (0); }
        else if (half) { half = false; T += .05 * (d + first - T); bit (1); }
        else { half = true; first = d; }
        T = std::min (fs / 1750, std::max (fs / 2650, T));
    }
    void bit (int b)
    {
        for (size_t i = 0; i < 79; ++i) bits[i] = bits[i + 1];
        bits[79] = (uint8_t) b; if (got < 1000) ++got; if (got < 80) return;
        static constexpr const char* S = "0011111111111101"; for (int i = 0; i < 16; ++i) if (bits[(size_t) (64 + i)] != S[i] - '0') return;
        auto v = [this] (int a, int n) { int q = 0; for (int i = n; --i >= 0;) q = q * 2 + bits[(size_t) (a + i)]; return q; };
        const int u[] = { v (0, 4), v (16, 4), v (32, 4), v (48, 4) }; for (int k : u) if (k > 9) { good = 0; return; }
        const Tc t { v (56, 2) * 10 + u[3], v (40, 3) * 10 + u[2], v (24, 3) * 10 + u[1], v (8, 2) * 10 + u[0] }; if (t.h > 23 || t.m > 59 || t.s > 59 || t.f > 29) { good = 0; return; }
        df = bits[10] != 0; const double len = since < (1 << 30) ? since : 0; const double r = 80 * T; nominal = r > fs / 24.5 ? 24 : r > fs / 27.4 ? 25 : 30;
        const auto F = t.frames (rate()); const bool seq = F == prev + 1; good = seq ? std::min (good + 1, 100) : 1; prev = F;
        if (seq && len > 0) { if (navg < 50) ++navg; avg += (len - avg) / navg; } else navg = 0;
        since = 0;
    }
    double fs = 48000, T = 24, avg = 0; float hp = 0, last = 0, peak = 0; static constexpr float decay = .9995f; bool hi = false, half = false, df = false;
    int run = 0, first = 0, got = 0, good = 0, navg = 0, nominal = 25, since = 1 << 30; int64_t prev = -9; std::array<uint8_t, 80> bits {};
};
}
