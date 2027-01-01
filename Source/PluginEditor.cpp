#include "PluginEditor.h"

LevelerAudioProcessorEditor::LevelerAudioProcessorEditor(LevelerAudioProcessor& p)
    : AudioProcessorEditor(&p), processor(p)
{
    for (auto* b : { &captureButton, &clearButton, &zoomOutButton, &zoomInButton, &showAllButton,
                      &verticalZoomOutButton, &verticalZoomInButton, &verticalZoomResetButton })
        addAndMakeVisible(b);

    captureButton.onClick = [this] { resetSelection(); processor.armCapture(); };
    clearButton.onClick = [this] { resetSelection(); processor.clearCapture(); };
    zoomInButton.onClick = [this] { zoom(0.5, viewStart + viewLength * 0.5); };
    zoomOutButton.onClick = [this] { zoom(2.0, viewStart + viewLength * 0.5); };
    showAllButton.onClick = [this] { setView(0.0, 1.0); };
    verticalZoomOutButton.onClick = [this] { verticalZoom = juce::jmax(1.0f, verticalZoom * 0.5f); repaint(); };
    verticalZoomInButton.onClick = [this] { verticalZoom = juce::jmin(32.0f, verticalZoom * 2.0f); repaint(); };
    verticalZoomResetButton.onClick = [this] { verticalZoom = 1.0f; repaint(); };

    gainFader.setSliderStyle(juce::Slider::LinearVertical);
    gainFader.setRange(-24.0, 12.0, 0.1);
    gainFader.setValue(0.0, juce::dontSendNotification);
    gainFader.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 70, 20);
    gainFader.setTextValueSuffix(" dB");
    gainFader.setDoubleClickReturnValue(true, 0.0);
    gainFader.setEnabled(false);
    gainFader.onValueChange = [this]
    {
        if (selectionEnd <= selectionStart) return;
        const int count = LevelerAudioProcessor::regionCount;
        const int first = static_cast<int>(selectionStart * count);
        const int last = juce::jmax(first, static_cast<int>(std::ceil(selectionEnd * count)) - 1);
        processor.setRegionGainRange(first, last, static_cast<float>(gainFader.getValue()));
        repaint();
    };
    addAndMakeVisible(gainFader);

    scrollBar.setRangeLimits(0.0, 1.0);
    scrollBar.setAutoHide(false);
    scrollBar.addListener(this);
    addAndMakeVisible(scrollBar);

    statusLabel.setColour(juce::Label::textColourId, juce::Colour(0xffc8cbd0));
    addAndMakeVisible(statusLabel);

    setSize(800, 400);
    setView(0.0, 1.0);
    startTimerHz(20);
}

LevelerAudioProcessorEditor::~LevelerAudioProcessorEditor()
{
    scrollBar.removeListener(this);
}

void LevelerAudioProcessorEditor::resized()
{
    captureButton.setBounds(24, 16, 140, 32);
    clearButton.setBounds(172, 16, 76, 32);
    zoomOutButton.setBounds(getWidth() - 172, 16, 40, 32);
    zoomInButton.setBounds(getWidth() - 126, 16, 40, 32);
    showAllButton.setBounds(getWidth() - 80, 16, 56, 32);
    verticalZoomOutButton.setBounds(getWidth() - 330, 16, 42, 32);
    verticalZoomInButton.setBounds(getWidth() - 282, 16, 42, 32);
    verticalZoomResetButton.setBounds(getWidth() - 234, 16, 48, 32);
    statusLabel.setBounds(20, 54, getWidth() - 40, 24);

    auto area = getLocalBounds().reduced(24).withTrimmedTop(64);
    gainFader.setBounds(area.removeFromRight(76));
    area.removeFromRight(12);
    scrollBar.setBounds(area.removeFromBottom(16));
    area.removeFromBottom(6);
    waveformArea = area;
}

double LevelerAudioProcessorEditor::positionAt(int x) const
{
    const double proportion = (x - waveformArea.getX()) / static_cast<double>(juce::jmax(1, waveformArea.getWidth()));
    return juce::jlimit(0.0, 1.0, viewStart + juce::jlimit(0.0, 1.0, proportion) * viewLength);
}

float LevelerAudioProcessorEditor::xFor(double position) const
{
    return static_cast<float>(waveformArea.getX() + (position - viewStart) / viewLength * waveformArea.getWidth());
}

void LevelerAudioProcessorEditor::setView(double start, double length)
{
    viewLength = juce::jlimit(0.005, 1.0, length);
    viewStart = juce::jlimit(0.0, 1.0 - viewLength, start);
    scrollBar.setCurrentRange(viewStart, viewLength, juce::dontSendNotification);
    repaint();
}

void LevelerAudioProcessorEditor::zoom(double factor, double anchor)
{
    const double newLength = juce::jlimit(0.005, 1.0, viewLength * factor);
    const double relative = (anchor - viewStart) / viewLength;
    setView(anchor - relative * newLength, newLength);
}

void LevelerAudioProcessorEditor::resetSelection()
{
    selectionStart = selectionEnd = 0.0;
    gainFader.setValue(0.0, juce::dontSendNotification);
    gainFader.setEnabled(false);
    setView(0.0, 1.0);
}

void LevelerAudioProcessorEditor::scrollBarMoved(juce::ScrollBar*, double newStart)
{
    setView(newStart, viewLength);
}

void LevelerAudioProcessorEditor::mouseWheelMove(const juce::MouseEvent& e, const juce::MouseWheelDetails& wheel)
{
    if (!waveformArea.contains(e.getPosition())) return;

    if (std::abs(wheel.deltaX) > std::abs(wheel.deltaY))
        setView(viewStart - wheel.deltaX * viewLength, viewLength);
    else
        zoom(std::pow(2.0, -wheel.deltaY * 2.0), positionAt(e.x));
}

void LevelerAudioProcessorEditor::mouseDown(const juce::MouseEvent& e)
{
    anchorPosition = -1.0;
    if (!waveformArea.contains(e.getPosition()) || !processor.hasCapture()) return;

    anchorPosition = selectionStart = selectionEnd = positionAt(e.x);
    gainFader.setEnabled(false);
    repaint();
}

void LevelerAudioProcessorEditor::mouseDrag(const juce::MouseEvent& e)
{
    if (anchorPosition < 0.0 || !processor.hasCapture()) return;

    const double position = positionAt(e.x);
    selectionStart = juce::jmin(anchorPosition, position);
    selectionEnd = juce::jmax(anchorPosition, position);

    const int region = juce::jlimit(0, LevelerAudioProcessor::regionCount - 1,
        static_cast<int>(selectionStart * LevelerAudioProcessor::regionCount));
    gainFader.setValue(processor.getRegionGain(region), juce::dontSendNotification);
    gainFader.setEnabled(selectionEnd > selectionStart);
    repaint();
}

void LevelerAudioProcessorEditor::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colour(0xff17191d));
    g.setColour(juce::Colour(0xff252a31));
    g.fillRect(waveformArea);

    if (!processor.hasCapture())
    {
        g.setColour(juce::Colour(0xff858b94));
        g.setFont(15.0f);
        g.drawFittedText("Press CAPTURE PASS, play the vocal from the beginning, then stop playback.",
                         waveformArea.reduced(20), juce::Justification::centred, 2);
        return;
    }

    const int total = processor.getCapturedSamples();
    const float mid = static_cast<float>(waveformArea.getCentreY());
    const float half = waveformArea.getHeight() * 0.46f;

    for (int px = 0; px < waveformArea.getWidth(); ++px)
    {
        const int x = waveformArea.getX() + px;
        const double from = viewStart + viewLength * px / waveformArea.getWidth();
        const double to = viewStart + viewLength * (px + 1) / waveformArea.getWidth();
        const int region = juce::jlimit(0, LevelerAudioProcessor::regionCount - 1,
            static_cast<int>(from * LevelerAudioProcessor::regionCount));
        const float db = processor.getRegionGain(region);

        const int start = static_cast<int>(from * total);
        const float peak = processor.getPeak(start, juce::jmax(start + 1, static_cast<int>(to * total)));
        // Draw the waveform as it will sound, with the gain applied.
        const float h = juce::jlimit(1.0f, half, peak * juce::Decibels::decibelsToGain(db) * half * verticalZoom);

        g.setColour(db > 0.01f ? juce::Colour(0xffe0b354)
                    : db < -0.01f ? juce::Colour(0xff6aa8e0) : juce::Colour(0xff73c7a0));
        g.drawVerticalLine(x, mid - h, mid + h);
    }

    const float playheadX = xFor(processor.getPlaybackProgress());
    if (processor.hasCapture() && playheadX >= waveformArea.getX() && playheadX <= waveformArea.getRight())
    {
        g.setColour(juce::Colour(0xffff6b6b));
        g.drawLine(playheadX, static_cast<float>(waveformArea.getY()),
                   playheadX, static_cast<float>(waveformArea.getBottom()), 2.0f);
        g.fillTriangle(playheadX - 5.0f, static_cast<float>(waveformArea.getY()),
                       playheadX + 5.0f, static_cast<float>(waveformArea.getY()),
                       playheadX, static_cast<float>(waveformArea.getY() + 8));
    }

    if (selectionEnd > selectionStart)
    {
        const float left = juce::jmax(xFor(selectionStart), static_cast<float>(waveformArea.getX()));
        const float right = juce::jmin(xFor(selectionEnd), static_cast<float>(waveformArea.getRight()));
        if (right > left)
        {
            g.setColour(juce::Colour(0x33ffffff));
            g.fillRect(left, static_cast<float>(waveformArea.getY()), right - left,
                       static_cast<float>(waveformArea.getHeight()));
        }
    }
}

void LevelerAudioProcessorEditor::timerCallback()
{
    juce::String text = "Ready - capture a full pass first.";

    if (processor.isCapturing())
        text = "Recording pass... stop playback to finish capture.";
    else if (processor.hasCapture())
        text = "Captured " + juce::String(processor.getCapturedSamples() / processor.getCaptureSampleRate(), 1)
             + " s  |  Drag to select, move the fader. H-wheel = horizontal zoom; V+/- = vertical zoom (" + juce::String(verticalZoom, 0) + "x).";

    statusLabel.setText(text, juce::dontSendNotification);

    if (processor.hasCapture() || processor.isCapturing())
        repaint();
}
