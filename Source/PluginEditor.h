#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"

class LevelerAudioProcessorEditor : public juce::AudioProcessorEditor,
                                    private juce::Timer
{
public:
    explicit LevelerAudioProcessorEditor(LevelerAudioProcessor&);
    ~LevelerAudioProcessorEditor() override = default;
    void paint(juce::Graphics&) override;
    void resized() override;
    void mouseDown(const juce::MouseEvent&) override;
    void mouseDrag(const juce::MouseEvent&) override;

private:
    void timerCallback() override;
    int regionAt(float x) const;
    LevelerAudioProcessor& processor;
    juce::TextButton captureButton { "CAPTURE PASS" };
    juce::TextButton clearButton { "CLEAR" };
    juce::Label statusLabel;
    juce::Rectangle<int> waveformArea;
    int dragStartRegion = 0;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(LevelerAudioProcessorEditor)
};
