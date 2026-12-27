#include "PluginProcessor.h"
using namespace juce;

SolarProcessor::SolarProcessor() : AudioProcessor (BusesProperties().withInput ("Input", AudioChannelSet::stereo()).withInput ("LTC", AudioChannelSet::stereo(), true).withOutput ("Output", AudioChannelSet::stereo())) { startTimer (250); }
SolarProcessor::~SolarProcessor() { stopTimer(); inputs.clear(); }

void SolarProcessor::processBlock (AudioBuffer<float>& b, MidiBuffer&)
{
    solar::Relogio::Host h;
    if (auto* p = getPlayHead()) if (auto q = p->getPosition()) { h.playing = q->getIsPlaying() && q->getPpqPosition().hasValue(); h.ppq = q->getPpqPosition().orFallback (0); h.bpm = jmax (20.0, q->getBpm().orFallback (120)); }
    if (b.getNumChannels() == 0 || b.getNumSamples() == 0) return;
    const int n = b.getNumSamples(), outs = jmin (getMainBusNumOutputChannels(), b.getNumChannels());
    if (cerebro.fromTrack())
    {
        for (int i = 0; i < n; i += (int) extra.size()) { auto k = h; k.ppq += h.playing ? i * h.bpm / 60 / getSampleRate() : 0; cerebro.process (k, extra.data(), jmin (n - i, (int) extra.size())); }
        const int mains = getMainBusNumInputChannels(), total = jmin (getTotalNumInputChannels(), b.getNumChannels()); int src[4] = { -1, -1, -1, -1 };
        for (int c = 0; c < 2; ++c) { if (mains + c < total) src[c] = mains + c; if (c < jmin (mains, total)) src[2 + c] = c; }
        int found = -1; for (int k = 0; k < 4; ++k) if (src[k] >= 0) { leitor[(size_t) k].process (b.getReadPointer (src[k]), n); if (found < 0 && leitor[(size_t) k].locked()) found = k; }
        noise = found < 0 && pick >= 0 && leitor[(size_t) pick].loud() ? noise + n : 0; if (noise > getSampleRate() / 4) { pick = -1; noise = 0; } // tem som e nao e LTC: corta
        if (found >= 0) pick = found; // sem sinal agora, segue no mesmo canal: o comeco da proxima musica passa inteiro
        if (found >= 0) { const auto& l = leitor[(size_t) found]; const auto t = l.now(); cerebro.fita.tc = (int64) t.h << 24 | t.m << 16 | t.s << 8 | t.f; cerebro.fita.fps = l.name(); }
        cerebro.fita.ok = found >= 0;
        if (pick >= 0 && src[pick] >= 0 && cerebro.ltcIsOn()) { if (src[pick] != 0) b.copyFrom (0, 0, b, src[pick], 0, n); } else b.clear (0, 0, n);
    }
    else { cerebro.process (h, b.getWritePointer (0), n); b.applyGain (0, 0, n, .5f); }
    for (int c = 1; c < b.getNumChannels(); ++c) if (c < outs) b.copyFrom (c, 0, b, 0, 0, n); else b.clear (c, 0, n);
}

// O pedal vem direto do Mac, sem depender de track nem de mapeamento no Live
void SolarProcessor::timerCallback()
{
    if (! cerebro.wantsMidi()) { if (! inputs.empty()) { inputs.clear(); opened.clear(); } return; }
    if (turn++ % 8 != 0 && ! inputs.empty()) return; // a cada 2 s ve se ligaram outro
    StringArray ids; const auto all = MidiInput::getAvailableDevices(); for (auto& d : all) ids.add (d.identifier);
    if (ids == opened) return;
    inputs.clear(); opened = ids; for (auto& d : all) if (auto i = MidiInput::openDevice (d.identifier, this)) { i->start(); inputs.push_back (std::move (i)); }
}
void SolarProcessor::handleIncomingMidiMessage (MidiInput*, const MidiMessage& m)
{
    if (m.isNoteOn()) cerebro.midi (0, m.getChannel(), m.getNoteNumber());
    else if (m.isController() && m.getControllerValue() >= 64) cerebro.midi (1, m.getChannel(), m.getControllerNumber());
    else if (m.isProgramChange()) cerebro.midi (2, m.getChannel(), m.getProgramChangeNumber());
}
void SolarProcessor::getStateInformation (MemoryBlock& d) { MemoryOutputStream s (d, false); s.writeInt (1); s.writeInt (width); s.writeString (cerebro.save()); }
void SolarProcessor::setStateInformation (const void* d, int n) { MemoryInputStream s (d, (size_t) n, false); if (s.readInt() != 1) return; width = jlimit (624, 1664, s.readInt()); cerebro.load (s.readString()); }
AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new SolarProcessor(); }
