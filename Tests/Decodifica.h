#pragma once
#include "../Source/Ltc.h"
#include <string>
#include <vector>
// Le o audio do LTC como um equipamento leria: pelo tempo entre as trocas de lado
struct Lido { solar::Tc tc; bool df; size_t at; };
inline std::vector<Lido> decodifica (const std::vector<float>& x, double fs, double rate)
{
    std::vector<size_t> e; for (size_t i = 1; i < x.size(); ++i) if (x[i] != 0 && x[i - 1] != 0 && (x[i] > 0) != (x[i - 1] > 0)) e.push_back (i);
    const double bit = fs / rate / 80; std::string b; std::vector<size_t> at;
    for (size_t i = 0; i + 2 < e.size();) { const double d = (double) (e[i + 1] - e[i]); at.push_back (e[i]); if (d > bit * .75) { b += '0'; ++i; } else { b += '1'; i += 2; } }
    std::vector<Lido> r; size_t k = 0;
    while ((k = b.find ("0011111111111101", k)) != std::string::npos)
    {
        if (k >= 64) { auto v = [&] (size_t a, int n) { int q = 0; for (int i = n; --i >= 0;) q = q * 2 + (b[k - 64 + a + (size_t) i] - '0'); return q; };
            r.push_back ({ { v (56, 2) * 10 + v (48, 4), v (40, 3) * 10 + v (32, 4), v (24, 3) * 10 + v (16, 4), v (8, 2) * 10 + v (0, 4) }, b[k - 64 + 10] == '1', at[k - 64] }); }
        ++k;
    }
    return r;
}
