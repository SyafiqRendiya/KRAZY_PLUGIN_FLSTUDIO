#pragma once
#include <juce_gui_extra/juce_gui_extra.h>
#include "PluginProcessor.h"

class KraziAudioProcessorEditor : public juce::AudioProcessorEditor
{
public:
    explicit KraziAudioProcessorEditor (KraziAudioProcessor&);
    ~KraziAudioProcessorEditor() override = default;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    KraziAudioProcessor& audioProcessor;
    std::unique_ptr<juce::WebBrowserComponent> webView;

    static std::optional<juce::WebBrowserComponent::Resource> getResource (const juce::String& url);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (KraziAudioProcessorEditor)
};
