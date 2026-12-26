#include "PluginProcessor.h"
using namespace juce;

SolarProcessor::SolarProcessor() : AudioProcessor (BusesProperties().withInput ("Input", AudioChannelSet::stereo()).withOutput ("Output", AudioChannelSet::stereo())) { startTimer (250); }
SolarProcessor::~SolarProcessor() { stopTimer(); inputs.clear(); }

void SolarProcessor::processBlock (AudioBuffer<float>& b, MidiBuffer&)
{
    solar::Relogio::Host h;
    if (auto* p = getPlayHead()) if (auto q = p->getPosition()) { h.playing = q->getIsPlaying() && q->getPpqPosition().hasValue(); h.ppq = q->getPpqPosition().orFallback (0); h.bpm = jmax (20.0, q->getBpm().orFallback (120)); }
    if (b.getNumChannels() == 0 || b.getNumSamples() == 0) return;
    cerebro.process (h, b.getWritePointer (0), b.getNumSamples()); b.applyGain (0, 0, b.getNumSamples(), .5f);
    for (int c = 1; c < b.getNumChannels(); ++c) b.copyFrom (c, 0, b, 0, 0, b.getNumSamples());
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
