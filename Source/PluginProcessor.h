#pragma once
#include <JuceHeader.h>

class LevelerAudioProcessor : public juce::AudioProcessor
{
public:
    static constexpr int regionCount = 8192;
    LevelerAudioProcessor();
    ~LevelerAudioProcessor() override = default;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Leveler"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}
    void getStateInformation(juce::MemoryBlock&) override;
    void setStateInformation(const void*, int) override;

    void armCapture();
    void clearCapture();
    bool isCapturing() const { return captureState.load() == 1; }
    bool hasCapture() const { return captureState.load() == 2; }
    int getCapturedSamples() const { return capturedSamples.load(); }
    double getCaptureSampleRate() const { return currentSampleRate; }
    float getPeak(int startSample, int endSample) const;
    float getRegionGain(int region) const;
    void setRegionGainRange(int first, int last, float gainDb);
    float getPlaybackProgress() const;

private:
    static constexpr double maxCaptureSeconds = 180.0;
    juce::AudioBuffer<float> captureBuffer;
    std::atomic<int> captureState { 0 }; // 0 empty, 1 recording, 2 captured
    std::atomic<int> capturedSamples { 0 };
    std::array<std::atomic<float>, regionCount> regionGains;
    double currentSampleRate = 44100.0;
    int writePosition = 0;
    int playbackPosition = 0;
    bool wasPlaying = false;
    bool captureStartTimeValid = false;
    double captureStartTimeSeconds = 0.0;
    std::atomic<float> hostPlaybackProgress { 0.0f };
    juce::SmoothedValue<float> smoothedGain { 1.0f };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(LevelerAudioProcessor)
};
