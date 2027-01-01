#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"

class LevelerAudioProcessorEditor : public juce::AudioProcessorEditor,
                                    private juce::Timer,
                                    private juce::ScrollBar::Listener
{
public:
    explicit LevelerAudioProcessorEditor(LevelerAudioProcessor&);
    ~LevelerAudioProcessorEditor() override;
    void paint(juce::Graphics&) override;
    void resized() override;
    void mouseDown(const juce::MouseEvent&) override;
    void mouseDrag(const juce::MouseEvent&) override;
    void mouseWheelMove(const juce::MouseEvent&, const juce::MouseWheelDetails&) override;

private:
    void timerCallback() override;
    void scrollBarMoved(juce::ScrollBar*, double newStart) override;
    double positionAt(int x) const;      // 0..1 of the whole capture
    float xFor(double position) const;
    void setView(double start, double length);
    void zoom(double factor, double anchor);
    void resetSelection();

    LevelerAudioProcessor& processor;
    juce::TextButton captureButton { "CAPTURE PASS" };
    juce::TextButton clearButton { "CLEAR" };
    juce::TextButton zoomOutButton { "-" }, zoomInButton { "+" }, showAllButton { "ALL" };
    juce::TextButton verticalZoomOutButton { "V-" }, verticalZoomInButton { "V+" }, verticalZoomResetButton { "V1x" };
    juce::Label statusLabel;
    juce::Slider gainFader;
    juce::ScrollBar scrollBar { false };
    juce::Rectangle<int> waveformArea;
    double viewStart = 0.0, viewLength = 1.0;
    double anchorPosition = 0.0, selectionStart = 0.0, selectionEnd = 0.0;
    float verticalZoom = 1.0f;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(LevelerAudioProcessorEditor)
};
