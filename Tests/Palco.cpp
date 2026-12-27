// Um "Ableton" de mentira pra testar plugin, script e tela juntos. Toca em tempo real,
// respeita loop e pulo quantizado, e obedece pela porta 47899. So pra teste.
#include "../Source/PluginProcessor.h"
#include <iostream>
#include <thread>
using namespace juce;
struct Toca : AudioPlayHead
{
    CriticalSection l; double p = 0, bpm = 120, la = 0, ll = 4, to = -1; bool on = false, lp = false; int q = 4;
    Optional<PositionInfo> getPosition() const override { PositionInfo i; i.setPpqPosition (p); i.setBpm (bpm); i.setIsPlaying (on); return i; }
};
int main (int argc, char** argv)
{
    ScopedJuceInitialiser_GUI gui; LunarProcessor x; Toca t; x.setPlayHead (&t); x.setRateAndBufferSizeDetails (48000, 256); std::atomic<int> tape { 0 }; lunar::Ltc rolo; rolo.start (lunar::Tc::parse ("10:00:00:00"), 1); x.prepareToPlay (48000, 256); std::atomic<bool> quit { false }; std::vector<float> rec; rec.reserve (48000 * 400);
    std::thread audio ([&]
    {
        auto next = std::chrono::steady_clock::now(); AudioBuffer<float> b (4, 256); MidiBuffer m;
        while (! quit)
        {
            int left = 256;
            while (left > 0)
            {
                const ScopedLock s (t.l); int n = left; const double per = t.bpm / 60 / 48000; const double bar = std::ceil (t.p / 4 - 1e-9) * 4;
                if (t.on && t.to >= 0 && bar - t.p < 1e-9) { t.p = t.to; t.to = -1; }
                else if (t.on && t.to >= 0) n = jmin (n, jmax (1, (int) std::ceil ((bar - t.p) / per)));
                const double e = t.la + t.ll; if (t.on && t.lp && t.p < e) n = jmin (n, jmax (1, (int) std::ceil ((e - t.p) / per)));
                AudioBuffer<float> c (b.getArrayOfWritePointers(), 4, 0, n); c.clear(); if (tape && t.on) for (int i = 0; i < n; ++i) c.setSample (tape == 1 ? 3 : 0, i, -.2f * rolo.next ((t.p + i * per) * 60 / t.bpm)); if (tape == 3) for (int i = 0; i < n; ++i) c.setSample (0, i, .5f * std::sin (i * .1f)); x.processBlock (c, m); if (rec.size() < rec.capacity()) rec.insert (rec.end(), c.getReadPointer (0), c.getReadPointer (0) + n);
                if (t.on) { const bool in = t.p < e; t.p += n * per; if (t.to >= 0 && t.p >= bar - per) t.p = bar; if (t.lp && in && t.p >= e - per * .5) t.p -= t.ll; }
                left -= n;
            }
            next += std::chrono::nanoseconds (5333333); std::this_thread::sleep_until (next);
        }
    });
    std::thread rpc ([&]
    {
        StreamingSocket s; s.createListener (47899, "127.0.0.1");
        while (! quit) { if (s.waitUntilReady (true, 200) != 1) continue; std::unique_ptr<StreamingSocket> c (s.waitForNextConnection()); std::string in; char b[2048];
            while (c && ! quit) { if (c->waitUntilReady (true, 200) != 1) continue; const int n = c->read (b, sizeof b, false); if (n <= 0) break; in.append (b, (size_t) n);
                for (size_t nl; (nl = in.find ('\n')) != std::string::npos;) { const auto a = String::fromUTF8 (in.data(), (int) nl); in.erase (0, nl + 1); const auto k = a.upToFirstOccurrenceOf (" ", false, false), v = a.fromFirstOccurrenceOf (" ", false, false); String r = "ok";
                    if (k == "own") x.cerebro.command (JSON::fromString (v), Cerebro::dono); else if (k == "midi") { auto z = StringArray::fromTokens (v, " ", ""); x.cerebro.midi (z[0].getIntValue(), 1, z[1].getIntValue()); } else if (k == "fita") tape = v.getIntValue(); else if (k == "doc") r = x.cerebro.doc (true); else if (k == "st") r = x.cerebro.state();
                    else if (k == "quit") { quit = true; MessageManager::getInstance()->stopDispatchLoop(); }
                    else { const ScopedLock g (t.l); if (k == "get") r = String (t.p, 9) + " " + String ((int) t.on) + " " + String (t.bpm) + " " + String ((int) t.lp) + " " + String (t.la) + " " + String (t.ll) + " " + String (t.q);
                        else if (k == "p") t.p = v.getDoubleValue(); else if (k == "bpm") t.bpm = v.getDoubleValue(); else if (k == "lp") t.lp = v.getIntValue(); else if (k == "la") t.la = v.getDoubleValue(); else if (k == "ll") t.ll = v.getDoubleValue(); else if (k == "q") t.q = v.getIntValue();
                        else if (k == "on") { t.on = v.getIntValue(); t.to = -1; } else if (k == "jump") { if (t.on && t.q == 4) t.to = v.getDoubleValue(); else t.p = v.getDoubleValue(); } }
                    r << "\n"; c->write (r.toRawUTF8(), (int) r.getNumBytesAsUTF8()); } } }
    });
    std::unique_ptr<AudioProcessorEditor> ed; if (argc > 2) { ed.reset (x.createEditor()); ed->addToDesktop (0); ed->setVisible (true); }
    MessageManager::getInstance()->runDispatchLoop(); ed.reset();
    audio.join(); rpc.join(); if (argc > 1) { File f = File::getCurrentWorkingDirectory().getChildFile (argv[1]); f.deleteFile(); FileOutputStream o (f); o.write (rec.data(), rec.size() * 4); } return 0;
}
