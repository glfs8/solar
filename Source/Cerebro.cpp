#include "Cerebro.h"
using namespace juce;
namespace
{
constexpr int LIVE = 47830, HERE = 47831, PEDAL_GAP = 60;
uint32 now() { return Time::getMillisecondCounter(); }
var arr (const StringArray& s) { Array<var> a; for (auto& x : s) a.add (x); return a; }
StringArray strs (const var& v) { StringArray s; if (auto* a = v.getArray()) for (auto& x : *a) s.add (x.toString()); return s; }
var obj (std::initializer_list<std::pair<const char*, var>> l) { auto* o = new DynamicObject(); var v (o); for (auto& p : l) o->setProperty (p.first, p.second); return v; }
bool validTc (const String& t) { if (t.length() != 11) return false; auto c = solar::Tc::parse (t.toStdString()); return c.h >= 0 && c.h < 24 && c.m >= 0 && c.m < 60 && c.s >= 0 && c.s < 60 && c.f >= 0 && c.f < 30 && String (c.str()) == t; }
}

Cerebro::Cerebro() : Thread ("Solar"), sock (false)
{
    pinCode = String (Random::getSystemRandom().nextInt (9000) + 1000);
    shows.add ({ "show 1", {}, {}, {} });
    rebuildTable(); startThread (Priority::high);
}
Cerebro::~Cerebro() { signalThreadShouldExit(); sock.shutdown(); stopThread (2000); }

void Cerebro::process (const solar::Relogio::Host& h, float* out, int n)
{
    { const SpinLock::ScopedTryLockType l (tableLock); if (l.isLocked()) inUse = table; } // se a troca cair neste instante, segue com a anterior
    relogio.process (inUse.get(), h, out, n);
}

void Cerebro::rebuildTable()
{
    auto t = std::make_shared<solar::Tabela>(); static std::atomic<int> id { 0 }; t->ver = ++id;
    for (auto& m : songs) t->rows.push_back ({ m.beat0, solar::Tc::parse (tcs[m.id].toStdString()), m.memo });
    t->fps = solar::fpsIndex (fps.toStdString()); t->on = ltcOn && ! track; t->run = runMode; ltcOut = ltcOn;
    if (table) old.push_back (table); // quem solta a memoria e esta thread, nunca a de audio
    if (old.size() > 16) old.erase (old.begin());
    const SpinLock::ScopedLockType l (tableLock); table = t;
}

// ---- locators ----
Array<var> Cerebro::parseDur (const String& raw)
{
    // devolve [nome, segundos, tom] ou vazio
    auto m = StringArray::fromTokens (raw, "/", ""); m.trim(); if (m.size() < 2) return {};
    const int k = m.size() > 2 ? m.size() - 2 : 1; auto d = StringArray::fromTokens (m[k], ":.'", "");
    if (d.size() != 2 || d[0].isEmpty() || d[1].length() != 2 || ! d[0].containsOnly ("0123456789") || ! d[1].containsOnly ("0123456789")) return {};
    StringArray n; for (int i = 0; i < k; ++i) n.add (m[i]);
    return { n.joinIntoString (" / "), d[0].getIntValue() * 60.0 + d[1].getIntValue(), m.size() > 2 ? m[m.size() - 1] : String() };
}

String Cerebro::newTc (const String& id) const
{
    for (int half = 0; half < 2; ++half) for (int h = 1; h < 24; ++h)
    {
        auto t = String (h).paddedLeft ('0', 2) + (half ? ":30:00:00" : ":00:00:00"); bool used = false;
        for (auto& p : tcs) used = used || (p.first != id && p.second == t);
        if (! used) return t;
    }
    return "00:00:00:00";
}

void Cerebro::readCues (const var& list)
{
    if (! lib.empty() && JSON::toString (var (cues)) == JSON::toString (list)) return; // o Live so engasgou: nao mexe em nada
    cues = *list.getArray(); parse();
}

// Musica e o que tem duracao no nome, ou o que o usuario escolheu na tela de locators (id com @).
void Cerebro::parse()
{
    std::vector<Musica> s; lib.clear(); bad.clear(); picked.clear(); std::map<String, int> seen, raw;
    for (auto& w : shows) for (auto& i : w.o) if (i.startsWithChar ('@')) picked.addIfNotAlreadyThere (i);
    auto song = [&] (Musica m) { if (! s.empty()) s.back().limit = m.beat0; auto& w = memos[m.id]; if (! w) w = std::make_shared<solar::Andamento>(); m.memo = w; s.push_back (std::move (m)); };
    for (auto& c : cues)
    {
        const double b = c[0]; const auto name = c[1].toString().trim(); const auto l = name.toLowerCase(); const auto p = parseDur (name); Item it; it.b = b; it.n = name;
        it.id = "@" + l; if (const int k = ++raw[l]; k > 1) it.id << " #" << k;
        if (name.startsWithChar ('!')) { it.kind = "note"; it.n = name.substring (1).trim(); if (! s.empty() && it.n.isNotEmpty()) s.back().notes.push_back ({ it.n, b - s.back().beat0 }); }
        else if (! p.isEmpty() && (double) p[1] >= 1)
        {
            Musica m; m.n = p[0].toString().isEmpty() ? "no name" : p[0].toString(); m.dur = p[1]; m.key = p[2]; m.beat0 = b; m.id = m.n.toLowerCase(); if (const int k = ++seen[m.id]; k > 1) m.id << " #" << k;
            it.id = m.id; it.n = m.n; it.key = m.key; it.dur = m.dur; it.kind = "song"; song (std::move (m));
        }
        else if (picked.contains (it.id)) { Musica m; m.id = it.id; m.n = name.isEmpty() ? "no name" : name; m.beat0 = b; m.timed = false; it.kind = "song"; song (std::move (m)); }
        else if (l == "end" || l == "fim") { it.kind = "end"; if (! s.empty() && s.back().endMark < 0) s.back().endMark = b; }
        else { it.kind = s.empty() || name.containsChar ('/') ? "other" : "part"; if (name.containsChar ('/')) bad.add (name); else if (! s.empty() && name.isNotEmpty() && s.back().endMark < 0) s.back().parts.push_back ({ name, b - s.back().beat0 }); }
        lib.push_back (it);
    }
    for (auto& m : s) if (m.parts.empty() || m.parts[0].b > .01) m.parts.insert (m.parts.begin(), { m.parts.empty() ? "song" : "start", 0 });
    songs = std::move (s);
    for (auto& m : songs) if (tcs.find (m.id) == tcs.end()) tcs[m.id] = newTc (m.id);
    for (auto& m : songs) if (planet.find (m.id) == planet.end()) { const int k = (int) planet.size() % 8; planet[m.id] = k; } // cada musica fica sempre com o mesmo
    unloop(); cue = -1; cueSent = false; changed (true);
}

// ---- consultas ----
const Cerebro::Musica* Cerebro::at (double b) const { const Musica* r = songs.empty() ? nullptr : &songs.front(); for (auto& m : songs) if (m.beat0 <= b + 1e-3) r = &m; return r; }
StringArray Cerebro::active() const { StringArray r; for (auto& i : show().o) if (! show().off.contains (i) && find (i)) r.add (i); return r; }
// Conta a partir da marcada, senao da atual. Se a atual entrou sem ser do setlist, vale a ultima que era.
const Cerebro::Musica* Cerebro::neighbour (int d) const
{
    const auto o = active(); int i = o.indexOf (marked); if (i < 0) i = o.indexOf (cur); if (i < 0 || (marked.isEmpty() && relogio.playing && o.contains (started))) i = o.indexOf (started);
    if (i < 0) return o.isEmpty() ? nullptr : find (o[0]); return isPositiveAndBelow (i + d, o.size()) ? find (o[i + d]) : nullptr;
}
const Cerebro::Musica* Cerebro::expected() const { auto* m = find (marked); return m ? m : neighbour (1); }
double Cerebro::songDur (const Musica& m) const { return m.timed ? m.dur : jmax (0.0, (endBeat (m) - m.beat0) * 60 / jmax (20.0, lbpm)); }
int Cerebro::partAt (const Musica& m, double rel) const { int k = 0; for (int i = 0; i < (int) m.parts.size(); ++i) if (rel >= m.parts[(size_t) i].b - 1e-3) k = i; return k; }
double Cerebro::partEnd (const Musica& m, int k) const { return k + 1 < (int) m.parts.size() ? m.beat0 + m.parts[(size_t) k + 1].b : endBeat (m); }
double Cerebro::nextBar (const Musica& m, double p) const { return m.beat0 + std::ceil ((p - m.beat0) / bar - 1e-6) * bar; }
double Cerebro::endBeat (const Musica& m) const
{
    if (m.endMark > 0) return jmin (m.endMark, m.limit);
    if (! m.timed) return m.limit < 1e11 ? m.limit : jmax (m.beat0 + bar, lastEvent); // sem duracao: ate a proxima musica
    const bool here = relogio.playing && m.id == cur; const double bpm = jmax (20.0, here ? relogio.bpm.load() : lbpm);
    double e = m.beat0 + m.dur * bpm / 60;
    if (here) e = relogio.ppq + (m.dur - relogio.posSec) * bpm / 60;
    const double b = m.beat0 + std::round ((e - m.beat0) / bar) * bar; // a duracao do nome vem em segundos inteiros: encosta no compasso
    if (std::abs (b - e) * 60 / bpm < .75) e = b;
    return jmin (jmax (e, m.beat0 + bar), m.limit);
}

// ---- pedidos ----
void Cerebro::tell (std::initializer_list<std::pair<const char*, var>> l) { const auto s = JSON::toString (obj (l), true); sock.write ("127.0.0.1", LIVE, s.toRawUTF8(), (int) s.getNumBytesAsUTF8()); }
void Cerebro::unloop() { if (loop >= 0 || leaving >= 0) tell ({ { "c", "unloop" } }); relogio.loopB = relogio.loopA.load(); loop = leaving = -1; laps = 0; }
// So com o som parado. Ninguem comeca musica por aqui.
void Cerebro::goTo (const Musica* m, double rel)
{
    if (m == nullptr) return;
    unloop(); cue = -1; endSent = false; marked.clear(); started = cur = m->id; orderedPos = lpos = m->beat0 + rel; orderedAt = now(); tell ({ { "c", "jump" }, { "b", m->beat0 + rel } });
}
void Cerebro::press (const String& a)
{
    const bool on = relogio.playing || lplay;
    if (a == "stop" || (a == "play" && on))
    {
        if (! on) return;
        unloop(); cue = -1; auto* m = find (marked); if (m == nullptr) m = find (started); if (m == nullptr) m = find (cur); marked.clear(); goingTo.clear();
        if (m == nullptr) { tell ({ { "c", "stop" } }); return; }
        tell ({ { "c", "stop" }, { "b", m->beat0 } }); started = m->id; orderedPos = lpos = m->beat0; orderedAt = now();
    }
    else if (a == "play") { if (find (cur)) started = cur; tell ({ { "c", "play" } }); } // o unico que comeca uma musica
    else if (a == "next" || a == "prev" || a.startsWith ("go:"))
    {
        auto* c = find (cur); const Musica* m = a == "next" ? neighbour (1) : a == "prev" ? neighbour (-1) : find (a.substring (3));
        if (! on) { goTo (a == "prev" && c && lpos - c->beat0 > .01 ? c : m); return; }
        if (m == nullptr) return; // tocando, so marca
        marked = m->id == cur || (m->id == marked && a.startsWith ("go:")) ? String() : m->id;
    }
    else if (a == "loop")
    {
        auto* m = find (cur); if (m == nullptr || ! relogio.playing) return;
        if (loop >= 0) { tell ({ { "c", "unloop" } }); relogio.loopB = relogio.loopA.load(); leaving = loop; loop = -1; return; }
        const int k = partAt (*m, relogio.ppq - m->beat0); const double a0 = m->beat0 + m->parts[(size_t) k].b, b0 = partEnd (*m, k);
        if (b0 - a0 < .5 || b0 - relogio.ppq < .25) return;
        relogio.loopB = 0; relogio.loopA = a0; relogio.loopB = b0; loop = k; leaving = -1; laps0 = relogio.laps; laps = 0; cue = -1;
        tell ({ { "c", "loop" }, { "b", a0 }, { "l", b0 - a0 } });
    }
}
void Cerebro::midi (int kind, int ch, int num)
{
    const ScopedLock l (lock); const auto id = String (kind) + ":" + String (ch) + ":" + String (num);
    if (learning.isNotEmpty())
    {
        for (auto i = pedal.begin(); i != pedal.end();) i = i->second == id ? pedal.erase (i) : std::next (i);
        pedal[learning] = id; learning.clear(); pedalLast = id; pedalAt = now(); midiWanted = true; changed(); return;
    }
    if (pedalLast == id && now() - pedalAt < (uint32) PEDAL_GAP) return; // repique do contato
    pedalLast = id; pedalAt = now();
    for (auto& p : pedal) if (p.second == id) { press (p.first); return; }
}
void Cerebro::remoteInfo (const String& u, int n) { const ScopedLock l (lock); if (u != url || n != clients) { url = u; clients = n; changed(); } }

void Cerebro::command (const var& c, Quem who)
{
    if (who == publico || ! c.isArray() || c.size() < 1) return;
    const ScopedLock l (lock); const auto k = c[0].toString(); const var a = c.size() > 1 ? c[1] : var();
    if (k == "press") { if (a.toString().length() < 300) press (a.toString()); return; }
    if (k == "part")
    {
        auto* m = find (cur); const int i = a; if (m == nullptr || ! isPositiveAndBelow (i, (int) m->parts.size())) return;
        if (! relogio.playing) { goTo (m, m->parts[(size_t) i].b); return; }
        if (cueSent) return;
        cue = cue == i ? -1 : i; return;
    }
    if (k == "prop") { StringArray p; for (auto& i : strs (a)) if (find (i)) p.addIfNotAlreadyThere (i); if (! p.isEmpty()) { prop = p; changed(); } return; }
    if (who != dono) return;
    if (k == "accept") { auto& o = show().o; for (auto& i : prop) o.removeString (i); prop.addArray (o); o = prop; prop.clear(); changed(); }
    else if (k == "ignore") { prop.clear(); changed(); }
    else if (k == "doc")
    {
        if (auto* w = a["shows"].getArray())
        {
            Array<Show> n;
            for (auto& s : *w) { Show x { s["n"].toString().substring (0, 40), strs (s["o"]), strs (s["off"]), strs (s["go"]) }; x.o.removeDuplicates (false); n.add (x); }
            if (! n.isEmpty()) { shows = n; sh = jlimit (0, n.size() - 1, (int) a["sh"]); }
        }
        if (auto* o = a["tcs"].getDynamicObject()) for (auto& p : o->getProperties()) if (validTc (p.value.toString())) tcs[p.name.toString()] = p.value.toString();
        StringArray now_; for (auto& w : shows) for (auto& i : w.o) if (i.startsWithChar ('@')) now_.addIfNotAlreadyThere (i);
        auto was = picked; was.sort (false); now_.sort (false); if (was != now_) parse(); else changed (true);
        if (! active().contains (marked)) marked.clear();
    }
    else if (k == "fps") { fps = solar::FPS[(size_t) solar::fpsIndex (a.toString().toStdString())].id; changed (true); }
    else if (k == "mode") { runMode = a.toString() == "run"; changed (true); }
    else if (k == "src") { track = a.toString() != "gen"; changed (true); }
    else if (k == "ltc") { ltcOn = a; changed (true); }
    else if (k == "pal") { pal = jlimit (0, 4, (int) a); changed(); }
    else if (k == "remote") { remOn = (bool) a; changed(); }
    else if (k == "learn") { learning = learning == a.toString() ? String() : a.toString(); midiWanted = learning.isNotEmpty() || ! pedal.empty(); changed(); }
    else if (k == "unlearn") { pedal.erase (a.toString()); midiWanted = ! pedal.empty(); changed(); }
}

// ---- laco ----
void Cerebro::run() { while (! threadShouldExit()) { { const ScopedLock l (lock); link(); tick(); } wait (4); } }

void Cerebro::link()
{
    if (sock.getBoundPort() < 0)
    {
        if (now() - sockTry < 1000 && sockTry != 0) return;
        sockTry = jmax ((uint32) 1, now()); if (! sock.bindToPort (HERE, "127.0.0.1")) return;
    }
    static thread_local HeapBlock<char> buf (65536);
    for (int i = 0; i < 64 && sock.waitUntilReady (true, 0) == 1; ++i)
    {
        const int n = sock.read (buf, 65535, false); if (n <= 0) break;
        const auto m = JSON::fromString (String::fromUTF8 (buf, n)); const auto t = m["t"].toString();
        if (t == "st")
        {
            if (linkAt == 0) ++ver;
            linkAt = jmax ((uint32) 1, now()); lplay = m["on"]; lbpm = jmax (20.0, (double) m["bpm"]); bar = jmax (1.0, (double) m["num"] * 4 / jmax (1.0, (double) m["den"])); lastEvent = m["last"];
            if (orderedAt == 0 || now() - orderedAt > 400 || std::abs ((double) m["p"] - orderedPos) < .01) { lpos = m["p"]; orderedAt = 0; }
            if ((int) m["v"] != cueVer && now() - askAt > 300) { askAt = now(); tell ({ { "c", "cues" } }); }
        }
        else if (t == "cues")
        {
            const int v = m["v"], at = m["i"], total = m["n"]; if (v != cuePartVer || at == 0) { cueBuf.clear(); cuePartVer = v; }
            if (at == cueBuf.size()) if (auto* a = m["a"].getArray()) cueBuf.addArray (*a);
            if (cueBuf.size() == total && (v != cueVer || at + 30 >= total)) { cueVer = v; readCues (cueBuf); }
        }
    }
    if (linkAt != 0 && now() - linkAt > 1500) { linkAt = 0; lplay = false; cueVer = -1; ++ver; }
}

void Cerebro::tick()
{
    const bool on = relogio.playing; const double p = on ? relogio.ppq.load() : lpos;
    if (on != wasOn) { wasOn = on; endSent = false; cue = -1; cueSent = false; goingTo.clear(); if (! on) { loop = leaving = -1; laps = 0; relogio.loopB = relogio.loopA.load(); } }
    if (! on && ! lplay && marked.isNotEmpty()) { goTo (find (marked)); marked.clear(); return; } // parou, por aqui ou pelo proprio Live: vai pra marcada
    auto* m = at (p); if (m == nullptr) { cur.clear(); return; }
    const bool jumped = relogio.jumps != seenJumps; if (jumped) { seenJumps = relogio.jumps; endSent = false; if (cueSent) { cue = -1; cueSent = false; } if (leaving >= 0) leaving = -1; }
    if (m->id != cur)
    {
        auto* e = expected(); const bool right = e != nullptr && e->id == m->id; cur = m->id; endSent = false; cue = -1; cueSent = false; if (loop >= 0) unloop(); loop = leaving = -1; laps = 0;
        if (! on || goingTo == cur || right || started.isEmpty() || (jumped && goingTo.isEmpty())) { started = cur; if (! on || marked == cur || goingTo == cur) marked.clear(); } // senao, a timeline trouxe outra: started continua na certa
        goingTo.clear();
    }
    if (! on) return;
    const double bps = relogio.bpm / 60, ahead = .25 * bps;
    if (loop >= 0 || leaving >= 0) laps = relogio.laps - laps0;
    if (leaving >= 0 && p >= partEnd (*m, leaving) - 1e-3) { leaving = -1; laps = 0; }
    if (cue >= 0)
    {
        if (! cueSent)
        {
            double b = nextBar (*m, p); if (b - p < ahead * .4) b += bar; // em cima da linha nao da tempo: vai no compasso seguinte
            if (b - p <= ahead) { unloop(); tell ({ { "c", "jump" }, { "b", m->beat0 + m->parts[(size_t) cue].b }, { "q", true } }); cueSent = true; cueBeat = b; }
        }
        else if (p > cueBeat + bar) { cue = -1; cueSent = false; }
        return;
    }
    // Emenda: so se o usuario ligou nesta musica. Fora isso o plugin nunca para nem pula sozinho.
    if (loop >= 0 || endSent || ! active().contains (cur) || ! show().go.contains (cur)) return;
    auto* nx = expected(); if (nx == nullptr) return;
    const double e = endBeat (*m); if (nx->beat0 >= e - 1e-3 && nx->beat0 - e < .5) return; // ja e a proxima na timeline: emenda sozinha
    const bool onBar = std::abs (std::remainder (e - m->beat0, bar)) < 1e-3;
    if (p < e + bar && (onBar ? p >= e - ahead : p >= e - .02 * bps)) { goingTo = nx->id; tell ({ { "c", "jump" }, { "b", nx->beat0 }, { "q", onBar } }); endSent = true; }
}

// ---- pra tela ----
String Cerebro::state() const
{
    const ScopedLock l (lock); const bool on = relogio.playing; auto* m = find (cur); auto* o = new DynamicObject(); var v (o);
    o->setProperty ("link", linkAt != 0); o->setProperty ("port", sock.getBoundPort() > 0); o->setProperty ("on", on); o->setProperty ("marked", marked); { auto* e = expected(); o->setProperty ("next", e ? e->id : String()); } o->setProperty ("in", active().contains (cur)); o->setProperty ("cur", cur);
    if (m)
    {
        const double p = on ? relogio.ppq.load() : lpos, e = endBeat (*m), bpm = jmax (20.0, on ? relogio.bpm.load() : lbpm);
        o->setProperty ("beat", p - m->beat0); o->setProperty ("len", e - m->beat0); o->setProperty ("left", jmax (0.0, p <= m->beat0 + .01 && m->endMark < 0 && m->timed ? m->dur : (e - p) * 60 / bpm));
        o->setProperty ("part", partAt (*m, p - m->beat0)); o->setProperty ("loop", loop); o->setProperty ("leaving", leaving); o->setProperty ("laps", laps); o->setProperty ("cue", cue);
        for (auto& n : m->notes) if (const double t = (n.b - (p - m->beat0)) * 60 / bpm; t < 10 && t > -5) { o->setProperty ("note", obj ({ { "n", n.n }, { "s", t } })); break; }
        if (on && loop < 0 && m->limit < 1e11 && ! show().go.contains (cur)) // a timeline vai trazer uma que nao e a vez
            if (const double t = (m->limit - p) * 60 / bpm; t < 10) { auto* w = at (m->limit); auto* x = expected(); if (w && w != x) o->setProperty ("wrong", obj ({ { "n", w->n }, { "s", t } })); }
        const auto& r = solar::FPS[(size_t) solar::fpsIndex (fps.toStdString())]; auto i = tcs.find (m->id);
        const auto a = solar::Tc::parse (i == tcs.end() ? "01:00:00:00" : i->second.toStdString()); const double s = on ? relogio.tcSec.load() : (p - m->beat0) * 60 / bpm;
        o->setProperty ("tc", String (solar::Tc::from (a.frames (r) + (int64_t) std::floor (s * r.rate + 1e-6), r).str())); o->setProperty ("extra", ! track && on && relogio.tcSec - relogio.posSec > .01);
    }
    if (track)
    {
        const auto t = fita.tc.load(); o->setProperty ("tc", String (solar::Tc { (int) (t >> 24 & 255), (int) (t >> 16 & 255), (int) (t >> 8 & 255), (int) (t & 255) }.str()));
        o->setProperty ("sig", fita.ok.load()); o->setProperty ("infps", String (fita.fps.load()));
    }
    return JSON::toString (v, true);
}
var Cerebro::docVar (bool full) const
{
    auto* so = new DynamicObject(); var sv (so); int k = 0;
    for (auto& m : songs)
    {
        Array<var> ps; for (auto& p : m.parts) ps.add (obj ({ { "n", p.n }, { "b", p.b } }));
        auto t = tcs.find (m.id); so->setProperty (Identifier ("s" + String (k)), obj ({ { "id", m.id }, { "n", m.n }, { "key", m.key }, { "dur", songDur (m) }, { "tc", t == tcs.end() ? String() : t->second }, { "pl", planet.count (m.id) ? planet.at (m.id) : 0 }, { "parts", ps } })); ++k;
    }
    Array<var> w; for (auto& s : shows) w.add (obj ({ { "n", s.n }, { "o", arr (s.o) }, { "off", arr (s.off) }, { "go", arr (s.go) } }));
    Array<var> lb; if (full) for (auto& i : lib) { auto* m = find (i.id); lb.add (obj ({ { "id", i.id }, { "n", i.n }, { "k", i.kind }, { "bar", (int) (i.b / bar) + 1 }, { "dur", m ? songDur (*m) : i.dur }, { "key", i.key } })); }
    auto d = obj ({ { "lib", lb }, { "songs", sv }, { "shows", w }, { "sh", sh }, { "fps", fps }, { "mode", runMode ? "run" : "follow" }, { "pal", pal }, { "ltc", ltcOn }, { "src", track ? "track" : "gen" }, { "prop", arr (prop) }, { "bad", arr (bad) } });
    if (full) { auto* pm = new DynamicObject(); var pv (pm); for (auto& p : pedal) pm->setProperty (p.first, p.second); auto* q = d.getDynamicObject(); q->setProperty ("remote", obj ({ { "on", remOn.load() }, { "url", url }, { "pin", pinCode }, { "n", clients } })); q->setProperty ("pedal", pv); q->setProperty ("learn", learning); }
    return d;
}
String Cerebro::doc (bool full) const { const ScopedLock l (lock); return JSON::toString (docVar (full), true); }

// ---- guardado junto com o projeto do Live ----
String Cerebro::save() const
{
    const ScopedLock l (lock); auto d = docVar (true); auto* o = d.getDynamicObject(); o->removeProperty ("songs"); o->removeProperty ("lib"); o->removeProperty ("prop"); o->setProperty ("cues", cues);
    auto* t = new DynamicObject(); var tv (t); for (auto& p : tcs) if (p.first.isNotEmpty()) t->setProperty (p.first, p.second);
    auto* mm = new DynamicObject(); var mv (mm);
    for (auto& p : memos)
    {
        if (! p.second) continue; int n = solar::Andamento::MAX; while (n > 0 && p.second->beat[(size_t) n - 1].load() <= 0) --n; if (n == 0) continue;
        MemoryOutputStream s; for (int i = 0; i < n; ++i) s.writeFloat (p.second->beat[(size_t) i].load()); mm->setProperty (p.first, Base64::toBase64 (s.getData(), s.getDataSize()));
    }
    auto* pl = new DynamicObject(); var plv (pl); for (auto& p : planet) if (p.first.isNotEmpty()) pl->setProperty (p.first, p.second);
    o->setProperty ("planet", plv); o->setProperty ("tcs", tv); o->setProperty ("memo", mv); return JSON::toString (d, true);
}
void Cerebro::load (const String& text)
{
    const auto d = JSON::fromString (text); if (! d.isObject()) return;
    const ScopedLock l (lock); tcs.clear(); planet.clear(); memos.clear();
    if (auto* o = d["planet"].getDynamicObject()) for (auto& p : o->getProperties()) planet[p.name.toString()] = jlimit (0, 7, (int) p.value); shows.clear(); prop.clear(); pedal.clear();
    if (auto* o = d["tcs"].getDynamicObject()) for (auto& p : o->getProperties()) if (validTc (p.value.toString())) tcs[p.name.toString()] = p.value.toString();
    if (auto* o = d["memo"].getDynamicObject()) for (auto& p : o->getProperties())
    {
        MemoryOutputStream s; if (! Base64::convertFromBase64 (s, p.value.toString())) continue; MemoryInputStream in (s.getData(), s.getDataSize(), false);
        auto w = std::make_shared<solar::Andamento>(); for (int i = 0; i < solar::Andamento::MAX && in.getNumBytesRemaining() >= 4; ++i) w->beat[(size_t) i] = in.readFloat(); memos[p.name.toString()] = w;
    }
    if (auto* a = d["shows"].getArray()) for (auto& s : *a) shows.add ({ s["n"].toString(), strs (s["o"]), strs (s["off"]), strs (s["go"]) });
    if (shows.isEmpty()) shows.add ({ "show 1", {}, {}, {} });
    sh = jlimit (0, shows.size() - 1, (int) d["sh"]); fps = solar::FPS[(size_t) solar::fpsIndex (d["fps"].toString().toStdString())].id; runMode = d["mode"].toString() == "run"; ltcOn = d.getProperty ("ltc", true); track = d["src"].toString() != "gen"; pal = jlimit (0, 4, (int) d["pal"]);
    if (auto* o = d["pedal"].getDynamicObject()) for (auto& p : o->getProperties()) pedal[p.name.toString()] = p.value.toString();
    midiWanted = ! pedal.empty(); if (d["remote"]["pin"].toString().length() == 4) pinCode = d["remote"]["pin"].toString(); remOn = (bool) d["remote"]["on"];
    lib.clear(); if (d["cues"].isArray()) readCues (d["cues"]); // sem o Live conectado, o LTC ja sai certo
    cueVer = -1; changed (true);
}
