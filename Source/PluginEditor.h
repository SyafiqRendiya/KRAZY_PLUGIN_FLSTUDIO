#pragma once
#include <juce_gui_extra/juce_gui_extra.h>
#include "PluginProcessor.h"

class KraziAudioProcessorEditor : public juce::AudioProcessorEditor,
                                  private juce::Timer
{
public:
    explicit KraziAudioProcessorEditor (KraziAudioProcessor&);
    ~KraziAudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;
    void timerCallback() override;

private:
    KraziAudioProcessor& audioProcessor;
    std::unique_ptr<juce::WebBrowserComponent> webView;

    static std::optional<juce::WebBrowserComponent::Resource> getResource (const juce::String& url);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (KraziAudioProcessorEditor)
};
