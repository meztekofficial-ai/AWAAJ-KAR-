#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_dsp/juce_dsp.h>

class StutterProcessor : public juce::AudioProcessor
{
public:
    StutterProcessor();
    ~StutterProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "StutterBox"; }
    bool acceptsMidi() const override  { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    // ---- Capture / build / preview / export ----
    void setCapturing (bool shouldCapture);
    bool isCapturing() const            { return capturing.load(); }
    int  getCapturedLength() const      { return capturedLength.load(); }
    juce::AudioBuffer<float> getCapturedCopy() const;
    int  getSliceLengthSamples() const;                // length of one repeat at current rate + tempo
    bool buildStutter (int startSample);               // message thread
    void startPreview();
    bool hasResult() const;
    juce::File writeResultToTempWav();                 // for drag-to-DAW

    juce::AudioProcessorValueTreeState apvts;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout makeLayout();

    static constexpr int captureSeconds = 10;
    juce::AudioBuffer<float> capture;
    std::atomic<bool> capturing { false };
    std::atomic<int>  capturedLength { 0 };
    int writePos = 0;

    mutable juce::SpinLock resultLock;
    juce::AudioBuffer<float> result;
    std::atomic<bool> previewing { false };
    int previewPos = 0;

    std::atomic<double> lastBpm { 120.0 };
    double currentSr = 44100.0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (StutterProcessor)
};
