#include "Remoto.h"
#include "BinaryData.h"
using namespace juce;

bool Pagina::get (const String& path, const char*& data, int& size, String& mime)
{
    const auto name = path.fromLastOccurrenceOf ("/", false, false).upToFirstOccurrenceOf ("?", false, false);
    for (int i = 0; i < BinaryData::namedResourceListSize; ++i) if (name == BinaryData::originalFilenames[i])
    {
        data = BinaryData::getNamedResource (BinaryData::namedResourceList[i], size);
        mime = name.endsWith (".html") ? "text/html; charset=utf-8" : name.endsWith (".js") ? "text/javascript; charset=utf-8" : name.endsWith (".css") ? "text/css; charset=utf-8" : name.endsWith (".webp") ? "image/webp" : "font/ttf"; return true;
    }
    return false;
}

struct Remoto::Cliente : Thread
{
    Cliente (Remoto& r, StreamingSocket* s) : Thread ("Solar cliente"), owner (r), sock (s) { startThread(); }
    ~Cliente() override { signalThreadShouldExit(); sock->close(); stopThread (3000); }
    bool send (const void* d, int n) { auto* p = static_cast<const char*> (d); while (n > 0 && ! threadShouldExit()) { const int r = sock->waitUntilReady (false, 2000); if (r != 1) return false; const int k = sock->write (p, jmin (n, 16384)); if (k <= 0) return false; p += k; n -= k; } return n == 0; }
    bool send (const String& s) { return send (s.toRawUTF8(), (int) s.getNumBytesAsUTF8()); }
    bool reply (const String& code, const String& mime, const void* d, int n) { return send ("HTTP/1.1 " + code + "\r\nContent-Type: " + mime + "\r\nContent-Length: " + String (n) + "\r\nCache-Control: no-cache\r\nX-Content-Type-Options: nosniff\r\nConnection: close\r\n\r\n") && send (d, n); }
    void run() override
    {
        MemoryOutputStream in; char b[4096]; int head = -1, want = 0; const auto t0 = Time::getMillisecondCounter();
        while (! threadShouldExit() && Time::getMillisecondCounter() - t0 < 5000 && in.getDataSize() < 65536)
        {
            if (sock->waitUntilReady (true, 200) != 1) continue;
            const int n = sock->read (b, sizeof b, false); if (n <= 0) return;
            in.write (b, (size_t) n); const auto s = in.toUTF8();
            if (head < 0) { const std::string raw (static_cast<const char*> (in.getData()), in.getDataSize()); const auto k = raw.find ("\r\n\r\n"); if (k == std::string::npos) continue; head = (int) k + 4; want = s.fromFirstOccurrenceOf ("content-length:", false, true).getIntValue(); if (want > 60000) return; }
            if ((int) in.getDataSize() >= head + want) break;
        }
        if (head < 0) return;
        const String h = String::fromUTF8 (static_cast<const char*> (in.getData()), head), body = String::fromUTF8 (static_cast<const char*> (in.getData()) + head, jmin (want, (int) in.getDataSize() - head));
        const auto line = StringArray::fromTokens (h.upToFirstOccurrenceOf ("\r\n", false, false), " ", ""); const auto path = line[1];
        if (line[0] == "POST" && path == "/cmd")
        {
            const auto pin = h.fromFirstOccurrenceOf ("x-pin:", false, true).upToFirstOccurrenceOf ("\r\n", false, false).trim();
            const bool ok = owner.allow (sock->getHostName(), pin); if (ok) owner.cerebro.command (JSON::fromString (body), Cerebro::remoto);
            const String r = ok ? "{\"ok\":true}" : "{\"ok\":false}"; reply (ok ? "200 OK" : "403 Forbidden", "application/json", r.toRawUTF8(), (int) r.getNumBytesAsUTF8()); return;
        }
        if (line[0] == "GET" && path == "/events")
        {
            live = true; if (! send ("HTTP/1.1 200 OK\r\nContent-Type: text/event-stream\r\nCache-Control: no-cache\r\nConnection: keep-alive\r\n\r\n")) return;
            int v = -1; while (! threadShouldExit() && owner.cerebro.remoteOn()) { const int n = owner.cerebro.docVersion(); if (n != v) { v = n; if (! send ("event: doc\ndata: " + owner.cerebro.doc (false) + "\n\n")) break; } if (! send ("event: st\ndata: " + owner.cerebro.state() + "\n\n")) break; wait (66); }
            live = false; return;
        }
        const char* d; int n; String mime;
        if (line[0] == "GET" && Pagina::get (path == "/" ? "/remote.html" : path, d, n, mime)) reply ("200 OK", mime, d, n); else reply ("404 Not Found", "text/plain", "", 0);
    }
    Remoto& owner; std::unique_ptr<StreamingSocket> sock; std::atomic<bool> live { false };
};

Remoto::Remoto (Cerebro& c) : Thread ("Solar rede"), cerebro (c) { startThread(); }
Remoto::~Remoto() { signalThreadShouldExit(); stopThread (4000); clients.clear(); }

bool Remoto::allow (const String& ip, const String& pin)
{
    const ScopedLock l (lock); auto& w = wrong[ip]; const auto t = Time::getMillisecondCounter();
    if (w.first >= 6 && t - w.second < 30000) return false; // seis erros: espera meio minuto
    if (pin == cerebro.pin()) { w.first = 0; return true; }
    if (t - w.second > 30000) w.first = 0;
    ++w.first; w.second = t; return false;
}

void Remoto::run()
{
    while (! threadShouldExit())
    {
        if (! cerebro.remoteOn()) { clients.clear(); wait (150); continue; }
        StreamingSocket s; int port = 47833; while (port < 47843 && ! s.createListener (port)) ++port;
        if (port == 47843) { cerebro.remoteInfo ("no free port", 0); wait (1000); continue; }
        while (! threadShouldExit() && cerebro.remoteOn())
        {
            if (s.waitUntilReady (true, 200) == 1) if (auto* c = s.waitForNextConnection()) { if (clients.size() < 40) clients.add (new Cliente (*this, c)); else delete c; }
            for (int i = clients.size(); --i >= 0;) if (! clients[i]->isThreadRunning()) clients.remove (i);
            int n = 0; for (auto* c : clients) n += c->live ? 1 : 0;
            cerebro.remoteInfo ("http://" + IPAddress::getLocalAddress().toString() + ":" + String (port), n);
        }
        s.close(); clients.clear(); cerebro.remoteInfo ({}, 0);
    }
}
