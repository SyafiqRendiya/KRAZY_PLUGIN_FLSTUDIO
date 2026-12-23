#include "PluginEditor.h"
#include "BinaryData.h"

std::optional<juce::WebBrowserComponent::Resource> KraziAudioProcessorEditor::getResource (const juce::String& url)
{
    if (url == "/" || url == "/index.html")
    {
        const auto* begin = reinterpret_cast<const std::byte*> (BinaryData::index_html);
        return juce::WebBrowserComponent::Resource {
            std::vector<std::byte> (begin, begin + BinaryData::index_htmlSize),
            "text/html; charset=utf-8"
        };
    }
    return std::nullopt;
}

KraziAudioProcessorEditor::KraziAudioProcessorEditor (KraziAudioProcessor& p)
    : AudioProcessorEditor (&p), audioProcessor (p)
{
    auto options = juce::WebBrowserComponent::Options{}
        .withBackend (juce::WebBrowserComponent::Options::Backend::webview2)
        .withResourceProvider ([] (const juce::String& url) { return getResource (url); })
        .withUserScript ("window.__KRAZI_NATIVE__ = true;")
        .withEventListener ("setParam", [this] (const juce::var& data)
        {
            if (auto* obj = data.getDynamicObject())
            {
                const auto id = obj->getProperty ("id").toString();
                const float val = static_cast<float> (obj->getProperty ("value"));
                audioProcessor.setParamNormalized (id, val);
            }
        });

    webView = std::make_unique<juce::WebBrowserComponent> (options);
    addAndMakeVisible (*webView);
    webView->goToURL (juce::WebBrowserComponent::getResourceProviderRoot());

    setResizable (true, true);
    setResizeLimits (720, 580, 1280, 960);
    setSize (880, 720);
}

void KraziAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colour (0xFF1A1613));
}

void KraziAudioProcessorEditor::resized()
{
    if (webView)
        webView->setBounds (getLocalBounds());
}
