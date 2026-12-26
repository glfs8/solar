#pragma once
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <string>

// Timecode linear (SMPTE 12M), derivado da posicao em segundos. Nao depende do JUCE.
namespace solar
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
}
