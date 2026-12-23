#include "PluginEditor.h"
#include "BinaryData.h"
#include <cmath>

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
    const auto webViewDataDir = juce::File::getSpecialLocation (juce::File::tempDirectory)
                                    .getChildFile ("KRAZI_WebView2");
    webViewDataDir.createDirectory();

    auto winWebViewOpts = juce::WebBrowserComponent::Options::WinWebView2{}
        .withBackgroundColour (juce::Colour (0xFF1A1613))
        .withUserDataFolder (webViewDataDir);

    auto options = juce::WebBrowserComponent::Options{}
        .withBackend (juce::WebBrowserComponent::Options::Backend::webview2)
        .withWinWebView2Options (winWebViewOpts)
        .withResourceProvider ([] (const juce::String& url) { return getResource (url); })
        .withUserScript ("window.__KRAZI_NATIVE__ = true;")
        .withEventListener ("setParam", [this] (const juce::var& data)
        {
            if (auto* obj = data.getDynamicObject())
            {
                if (! obj->hasProperty ("id") || ! obj->hasProperty ("value"))
                    return;

                const auto id = obj->getProperty ("id").toString();
                if (id.isEmpty())
                    return;

                const double rawVal = static_cast<double> (obj->getProperty ("value"));
                if (! std::isfinite (rawVal))
                    return;

                audioProcessor.setParamNormalized (id, static_cast<float> (rawVal));
            }
        });

    webView = std::make_unique<juce::WebBrowserComponent> (options);
    addAndMakeVisible (*webView);
    webView->goToURL (juce::WebBrowserComponent::getResourceProviderRoot());

    setResizable (true, true);
    setResizeLimits (780, 500, 1400, 960);
    setSize (940, 620);
    startTimerHz (24);
}

KraziAudioProcessorEditor::~KraziAudioProcessorEditor()
{
    stopTimer();
}

void KraziAudioProcessorEditor::timerCallback()
{
    if (webView)
    {
        const auto js = "window.__kraziOnHostAudio && window.__kraziOnHostAudio(" + audioProcessor.getLiveVisualSnapshot() + ");";
        webView->evaluateJavascript (js);
    }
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
