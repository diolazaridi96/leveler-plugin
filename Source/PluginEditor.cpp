#include "PluginEditor.h"

LevelerAudioProcessorEditor::LevelerAudioProcessorEditor(LevelerAudioProcessor& p)
    : AudioProcessorEditor(&p), processor(p)
{
    setSize(720, 330);
    captureButton.onClick = [this] { processor.armCapture(); };
    clearButton.onClick = [this] { processor.clearCapture(); };
    addAndMakeVisible(captureButton);
    addAndMakeVisible(clearButton);
    statusLabel.setJustificationType(juce::Justification::centredLeft);
    statusLabel.setColour(juce::Label::textColourId, juce::Colour(0xffc8cbd0));
    addAndMakeVisible(statusLabel);
    startTimerHz(20);
}

void LevelerAudioProcessorEditor::resized()
{
    captureButton.setBounds(24, 20, 150, 34);
    clearButton.setBounds(184, 20, 82, 34);
    statusLabel.setBounds(285, 20, 410, 34);
    waveformArea = getLocalBounds().reduced(24).withTrimmedTop(76);
}

void LevelerAudioProcessorEditor::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colour(0xff17191d));
    g.setColour(juce::Colour(0xff252a31));
    g.fillRoundedRectangle(waveformArea.toFloat(), 8.0f);

    if (!processor.hasCapture())
    {
        g.setColour(juce::Colour(0xff858b94));
        g.setFont(15.0f);
        g.drawFittedText("Press CAPTURE PASS, play the vocal from the beginning, then stop playback.",
                         waveformArea.reduced(20), juce::Justification::centred, 2);
        return;
    }

    const auto area = waveformArea.reduced(8);
    const float mid = area.getCentreY();
    g.setColour(juce::Colour(0xff424a54));
    g.drawHorizontalLine(static_cast<int>(mid), static_cast<float>(area.getX()), static_cast<float>(area.getRight()));

    const int selectedCount = LevelerAudioProcessor::regionCount;
    for (int r = 0; r < selectedCount; ++r)
    {
        const float db = processor.getRegionGain(r);
        if (std::abs(db) > 0.01f)
        {
            const float x1 = area.getX() + area.getWidth() * (static_cast<float>(r) / selectedCount);
            const float x2 = area.getX() + area.getWidth() * (static_cast<float>(r + 1) / selectedCount);
            g.setColour(db > 0 ? juce::Colour(0x554d9b75) : juce::Colour(0x55b97854));
            g.fillRect(juce::Rectangle<float>(x1, area.getY(), x2 - x1, static_cast<float>(area.getHeight())));
        }
    }

    juce::Path waveform;
    for (int i = 0; i < 512; ++i)
    {
        const float x = area.getX() + area.getWidth() * static_cast<float>(i) / 511.0f;
        const float peak = processor.getWaveformPeak(i);
        const float h = juce::jmax(1.0f, peak * area.getHeight() * 0.44f);
        waveform.startNewSubPath(x, mid - h);
        waveform.lineTo(x, mid + h);
    }
    g.setColour(juce::Colour(0xff73c7a0));
    g.strokePath(waveform, juce::PathStrokeType(1.3f));

    g.setColour(juce::Colour(0xffaab0b8));
    g.setFont(11.0f);
    g.drawText("-24 dB", area.getX(), area.getBottom() - 16, 50, 14, juce::Justification::left);
    g.drawText("+12 dB", area.getRight() - 50, area.getBottom() - 16, 50, 14, juce::Justification::right);
}

void LevelerAudioProcessorEditor::mouseDown(const juce::MouseEvent& e)
{
    if (waveformArea.contains(e.getPosition()) && processor.hasCapture())
        dragStartRegion = regionAt(static_cast<float>(e.x));
}

void LevelerAudioProcessorEditor::mouseDrag(const juce::MouseEvent& e)
{
    if (!waveformArea.contains(e.getPosition()) || !processor.hasCapture()) return;
    const int endRegion = regionAt(static_cast<float>(e.x));
    const float normalized = 1.0f - (static_cast<float>(e.y - waveformArea.getY()) / waveformArea.getHeight());
    const float gainDb = juce::jlimit(-24.0f, 12.0f, -24.0f + normalized * 36.0f);
    processor.setRegionGainRange(dragStartRegion, endRegion, gainDb);
    repaint();
}

int LevelerAudioProcessorEditor::regionAt(float x) const
{
    const float proportion = (x - waveformArea.getX()) / juce::jmax(1.0f, static_cast<float>(waveformArea.getWidth()));
    return juce::jlimit(0, LevelerAudioProcessor::regionCount - 1,
        static_cast<int>(proportion * LevelerAudioProcessor::regionCount));
}

void LevelerAudioProcessorEditor::timerCallback()
{
    if (processor.isCapturing())
        statusLabel.setText("Recording pass… stop playback to finish capture.", juce::dontSendNotification);
    else if (processor.hasCapture())
        statusLabel.setText("Captured " + juce::String(processor.getCapturedSamples() / processor.getCaptureSampleRate(), 1)
                            + " s  |  Drag vertically to set gain; horizontally to apply across a range.",
                            juce::dontSendNotification);
    else
        statusLabel.setText("Ready — capture a full pass first.", juce::dontSendNotification);
    repaint();
}
