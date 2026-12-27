#include "PluginProcessor.h"
#include <juce_gui_extra/juce_gui_extra.h>
using namespace juce;

// A tela e a pagina de Web/, rodando no navegador que ja vem no Mac
class LunarEditor : public AudioProcessorEditor, private Timer
{
public:
    explicit LunarEditor (LunarProcessor& p) : AudioProcessorEditor (p), proc (p), web (options (this))
    {
        addAndMakeVisible (web); web.goToURL (WebBrowserComponent::getResourceProviderRoot());
        setResizable (true, true); getConstrainer()->setFixedAspectRatio (1040.0 / 760); getConstrainer()->setSizeLimits (624, 456, 1664, 1216);
        const int w = p.width; setSize (w, roundToInt (w * 760 / 1040.0)); ready = true; startTimerHz (30);
    }
    void resized() override { web.setBounds (getLocalBounds()); if (ready) proc.width = getWidth(); }
    void paint (Graphics& g) override { g.fillAll (Colour (0xff22160f)); }
private:
    static WebBrowserComponent::Options options (LunarEditor* e)
    {
        return WebBrowserComponent::Options().withNativeIntegrationEnabled().withKeepPageLoadedWhenBrowserIsHidden()
            .withEventListener ("cmd", [e] (var t) { const auto v = JSON::fromString (t.toString()); if (v.isArray() && v[0].toString() == "hello") e->sent = -1; else e->proc.cerebro.command (v, Cerebro::dono); })
            .withResourceProvider ([] (const String& path) -> std::optional<WebBrowserComponent::Resource>
            {
                const char* d; int n; String mime; if (! Pagina::get (path == "/" ? "/index.html" : path, d, n, mime)) return std::nullopt;
                auto* b = reinterpret_cast<const std::byte*> (d); return WebBrowserComponent::Resource { std::vector<std::byte> (b, b + n), mime };
            });
    }
    void timerCallback() override
    {
        const int v = proc.cerebro.docVersion(); if (v != sent) { sent = v; web.emitEventIfBrowserIsVisible ("doc", proc.cerebro.doc (true)); }
        web.emitEventIfBrowserIsVisible ("st", proc.cerebro.state());
    }
    LunarProcessor& proc; WebBrowserComponent web; int sent = -1; bool ready = false;
};
AudioProcessorEditor* LunarProcessor::createEditor() { return new LunarEditor (*this); }
