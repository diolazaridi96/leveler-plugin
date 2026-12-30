#include "PluginProcessor.h"
#include "PluginEditor.h"

LevelerAudioProcessor::LevelerAudioProcessor()
    : AudioProcessor(BusesProperties()
        .withInput("Input", juce::AudioChannelSet::stereo(), true)
        .withOutput("Output", juce::AudioChannelSet::stereo(), true))
{
    for (auto& g : regionGains) g.store(0.0f);
}

void LevelerAudioProcessor::prepareToPlay(double sampleRate, int)
{
    currentSampleRate = sampleRate;
    const int capacity = static_cast<int>(maxCaptureSeconds * sampleRate);
    captureBuffer.setSize(2, capacity, false, true, false);
    writePosition = 0;
    playbackPosition = 0;
    wasPlaying = false;
}

bool LevelerAudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    const auto in = layouts.getMainInputChannelSet();
    const auto out = layouts.getMainOutputChannelSet();
    return (in == juce::AudioChannelSet::mono() || in == juce::AudioChannelSet::stereo())
        && in == out;
}

void LevelerAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int channels = juce::jmin(2, buffer.getNumChannels());
    auto* playHead = getPlayHead();
    const auto position = playHead != nullptr ? playHead->getPosition()
                                              : juce::Optional<juce::AudioPlayHead::PositionInfo>{};
    const bool playing = position.hasValue() && position->getIsPlaying();

    int state = captureState.load(std::memory_order_acquire);
    if (state == 1)
    {
        if (playing)
        {
            const int remaining = captureBuffer.getNumSamples() - writePosition;
            const int count = juce::jmin(buffer.getNumSamples(), remaining);
            for (int ch = 0; ch < channels; ++ch)
                captureBuffer.copyFrom(ch, writePosition, buffer, ch, 0, count);
            if (channels == 1)
                captureBuffer.copyFrom(1, writePosition, buffer, 0, 0, count);
            writePosition += count;
            capturedSamples.store(writePosition, std::memory_order_release);
            if (writePosition >= captureBuffer.getNumSamples())
                captureState.store(2, std::memory_order_release);
        }
        else if (writePosition > 0)
        {
            captureState.store(2, std::memory_order_release);
        }
    }
    else if (state == 2)
    {
        if (playing && !wasPlaying)
            playbackPosition = 0;

        if (playing && playbackPosition < capturedSamples.load(std::memory_order_acquire))
        {
            const int available = capturedSamples.load(std::memory_order_relaxed) - playbackPosition;
            const int count = juce::jmin(buffer.getNumSamples(), available);
            for (int i = 0; i < count; ++i)
            {
                const int sampleIndex = playbackPosition + i;
                const int region = juce::jlimit(0, regionCount - 1,
                    static_cast<int>((static_cast<double>(sampleIndex) * regionCount)
                        / juce::jmax(1, capturedSamples.load(std::memory_order_relaxed))));
                const float gain = juce::Decibels::decibelsToGain(
                    regionGains[static_cast<size_t>(region)].load(std::memory_order_relaxed));
                for (int ch = 0; ch < channels; ++ch)
                    buffer.setSample(ch, i, captureBuffer.getSample(ch, sampleIndex) * gain);
            }
            playbackPosition += count;
        }
        else if (!playing)
        {
            playbackPosition = 0;
        }
    }

    wasPlaying = playing;
}

void LevelerAudioProcessor::armCapture()
{
    writePosition = 0;
    playbackPosition = 0;
    capturedSamples.store(0, std::memory_order_release);
    for (auto& g : regionGains) g.store(0.0f, std::memory_order_release);
    captureState.store(1, std::memory_order_release);
}

void LevelerAudioProcessor::clearCapture()
{
    captureState.store(0, std::memory_order_release);
    capturedSamples.store(0, std::memory_order_release);
    writePosition = 0;
    playbackPosition = 0;
    for (auto& g : regionGains) g.store(0.0f, std::memory_order_relaxed);
}

float LevelerAudioProcessor::getWaveformPeak(int bin) const
{
    const int total = capturedSamples.load(std::memory_order_acquire);
    if (total <= 0 || bin < 0 || bin >= 512) return 0.0f;
    const int start = static_cast<int>((static_cast<int64_t>(bin) * total) / 512);
    const int end = juce::jmax(start + 1,
        static_cast<int>((static_cast<int64_t>(bin + 1) * total) / 512));
    float peak = 0.0f;
    for (int i = start; i < juce::jmin(end, total); i += 8)
        for (int ch = 0; ch < 2; ++ch)
            peak = juce::jmax(peak, std::abs(captureBuffer.getSample(ch, i)));
    return peak;
}

float LevelerAudioProcessor::getRegionGain(int region) const
{
    return regionGains[static_cast<size_t>(juce::jlimit(0, regionCount - 1, region))]
        .load(std::memory_order_relaxed);
}

void LevelerAudioProcessor::setRegionGainRange(int first, int last, float gainDb)
{
    first = juce::jlimit(0, regionCount - 1, first);
    last = juce::jlimit(0, regionCount - 1, last);
    if (first > last) std::swap(first, last);
    gainDb = juce::jlimit(-24.0f, 12.0f, gainDb);
    for (int i = first; i <= last; ++i)
        regionGains[static_cast<size_t>(i)].store(gainDb, std::memory_order_relaxed);
}

float LevelerAudioProcessor::getPlaybackProgress() const
{
    const int total = capturedSamples.load(std::memory_order_relaxed);
    return total > 0 ? juce::jlimit(0.0f, 1.0f, static_cast<float>(playbackPosition) / total) : 0.0f;
}

void LevelerAudioProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    juce::MemoryOutputStream stream(destData, false);
    stream.writeInt(1);
    for (const auto& g : regionGains) stream.writeFloat(g.load());
}

void LevelerAudioProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    juce::MemoryInputStream stream(data, static_cast<size_t>(sizeInBytes), false);
    if (stream.readInt() != 1) return;
    for (auto& g : regionGains) g.store(stream.readFloat());
    // Captured audio is intentionally not embedded in the project state in this prototype.
}

juce::AudioProcessorEditor* LevelerAudioProcessor::createEditor()
{
    return new LevelerAudioProcessorEditor(*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new LevelerAudioProcessor();
}
