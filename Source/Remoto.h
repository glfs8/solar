#pragma once
#include "Cerebro.h"

// Servidor pra iPad e celular na mesma rede. So liga quando o usuario pede.
// Ver e livre na rede local; comandar precisa do PIN.
struct Pagina { static bool get (const juce::String& path, const char*& data, int& size, juce::String& mime); };

class Remoto : private juce::Thread
{
public:
    explicit Remoto (Cerebro&);
    ~Remoto() override;
private:
    struct Cliente;
    void run() override;
    bool allow (const juce::String& ip, const juce::String& pin);
    Cerebro& cerebro; juce::CriticalSection lock; juce::OwnedArray<Cliente> clients; std::map<juce::String, std::pair<int, juce::uint32>> wrong;
};
