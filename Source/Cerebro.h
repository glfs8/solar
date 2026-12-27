#pragma once
#include "Relogio.h"
#include <juce_audio_utils/juce_audio_utils.h>

// Tudo que decide: setlist, trava, fim de musica, loop, timecode de cada musica.
// Roda numa thread propria, pra nao depender da tela do Live.
class Cerebro : private juce::Thread
{
public:
    enum Quem { publico, remoto, dono };
    struct Parte { juce::String n; double b = 0; };
    struct Musica { juce::String id, n, key; double beat0 = 0, limit = 1e12, endMark = -1; double dur = 0; bool timed = true; std::vector<Parte> parts, notes; std::shared_ptr<lunar::Andamento> memo; };

    Cerebro();
    ~Cerebro() override;

    void prepare (double sr) { relogio.prepare (sr); }
    void process (const lunar::Relogio::Host&, float* out, int n); // thread de audio

    void command (const juce::var& list, Quem);    // de qualquer thread
    void midi (int kind, int ch, int num);         // aperto de pedal ou nota
    juce::String state() const;                     // muda o tempo todo
    juce::String doc (bool full) const;             // muda quando alguem mexe. full inclui o PIN
    int docVersion() const { return ver; }
    bool wantsMidi() const { return midiWanted; }
    juce::String pin() const { const juce::ScopedLock l (lock); return pinCode; }
    bool remoteOn() const { return remOn; }
    void remoteInfo (const juce::String& url, int clients);

    juce::String save() const;
    void load (const juce::String&);
    static juce::Array<juce::var> parseDur (const juce::String&);

    lunar::Relogio relogio;

    // LTC gravado que chega de outra track. Escrito pela thread de audio.
    struct Fita { std::atomic<juce::int64> tc { 0 }; std::atomic<const char*> fps { "" }; std::atomic<bool> ok { false }; } fita;
    bool fromTrack() const { return track; }
    bool ltcIsOn() const { return ltcOut; }

private:
    struct Item { juce::String id, n, kind, key; double b = 0, dur = 0; }; // cada locator do projeto
    struct Show { juce::String n; juce::StringArray o, off, go; };
    void run() override;
    void link();                                    // conversa com o script do Live
    void tick();
    void readCues (const juce::var& list);
    void parse();
    const Musica* expected() const;                 // a que deveria vir depois desta
    double songDur (const Musica&) const;
    void rebuildTable();
    void changed (bool table = false) { if (table) rebuildTable(); ++ver; }
    void tell (std::initializer_list<std::pair<const char*, juce::var>>);
    void press (const juce::String&);
    void unloop();
    void goTo (const Musica*, double rel = 0);
    const Musica* find (const juce::String& id) const { for (auto& m : songs) if (m.id == id) return &m; return nullptr; }
    const Musica* at (double beat) const;
    const Musica* neighbour (int d) const;
    juce::StringArray active() const;
    double endBeat (const Musica&) const;
    double partEnd (const Musica&, int k) const;
    int partAt (const Musica&, double rel) const;
    double nextBar (const Musica&, double ppq) const;
    Show& show() { return shows.getReference (sh); }
    const Show& show() const { return shows.getReference (sh); }
    juce::String newTc (const juce::String& id) const;
    juce::var docVar (bool full) const;

    juce::CriticalSection lock;
    juce::DatagramSocket sock;
    juce::uint32 sockTry = 0, linkAt = 0, askAt = 0;
    std::vector<Musica> songs; std::vector<Item> lib; juce::StringArray picked;
    juce::StringArray bad;
    juce::Array<juce::var> cues; int cueVer = -1, cuePartVer = -1; juce::Array<juce::var> cueBuf;
    std::map<juce::String, juce::String> tcs; std::map<juce::String, int> planet;
    std::map<juce::String, std::shared_ptr<lunar::Andamento>> memos;
    juce::Array<Show> shows; int sh = 0;
    juce::String fps { "25" }, pinCode, url;
    bool runMode = false, ltcOn = true; int pal = 0, clients = 0;
    juce::StringArray prop;
    std::atomic<bool> track { true }, ltcOut { true }, remOn { false }, midiWanted { false };
    juce::String learning; std::map<juce::String, juce::String> pedal; juce::uint32 pedalAt = 0; juce::String pedalLast;

    // vindo do Live, vale com o som parado
    double lpos = 0, lbpm = 120, bar = 4, lastEvent = 0; bool lplay = false; juce::uint32 orderedAt = 0; double orderedPos = 0;
    // andamento do show
    juce::String cur, started, marked, goingTo; int loop = -1, leaving = -1, cue = -1, laps0 = 0, laps = 0, seenJumps = 0; bool cueSent = false, endSent = false, wasOn = false; double cueBeat = 0;

    std::atomic<int> ver { 1 };
    juce::SpinLock tableLock; std::shared_ptr<lunar::Tabela> table, inUse; std::vector<std::shared_ptr<lunar::Tabela>> old;
};
