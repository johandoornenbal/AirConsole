#pragma once
#include <JuceHeader.h>
#include "PurestConsole4Engine.h"
#include "BusMeter.h"
#include "SpectrumDisplay.h"

class ConsoleProcessor final : public juce::AudioProcessor {
public:
    enum Mode { channel, dry, bus };
    ConsoleProcessor();
    void prepareToPlay(double,int) override;
    void releaseResources() override { monitoring=false; }
    void processBlock(juce::AudioBuffer<float>&,juce::MidiBuffer&) override;
    void processBlock(juce::AudioBuffer<double>&,juce::MidiBuffer&) override;
    void processBlockBypassed(juce::AudioBuffer<float>&,juce::MidiBuffer&) override;
    void processBlockBypassed(juce::AudioBuffer<double>&,juce::MidiBuffer&) override;
    bool isBusesLayoutSupported(const BusesLayout&) const override;
    bool supportsDoublePrecisionProcessing() const override { return true; }
    bool hasEditor() const override { return true; }
    juce::AudioProcessorEditor* createEditor() override;
    const juce::String getName() const override { return "AirConsole"; }
    double getTailLengthSeconds() const override { return 0.; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int,const juce::String&) override {}
    void getStateInformation(juce::MemoryBlock&) override;
    void setStateInformation(const void*,int) override;

    Mode getMode() const { return static_cast<Mode>(static_cast<int>(mode->load())); }
    float takePeak(size_t channelIndex) { return peaks[channelIndex].exchange(0.f,std::memory_order_relaxed); }
    juce::AudioProcessorValueTreeState state;
    SpectrumFeed spectrum;
    BusMeterFeed busMeter;
    std::atomic<bool> editorOpen{false};
    std::atomic<int> uiSize{2};
private:
    static juce::AudioProcessorValueTreeState::ParameterLayout layout();
    template<class Sample> void process(juce::AudioBuffer<Sample>&,bool bypassed);
    PurestConsole4Engine engine;
    std::atomic<float>* mode=nullptr;
    std::atomic<float>* channelBlend=nullptr;
    std::atomic<float>* busBlend=nullptr;
    std::atomic<float>* smooth=nullptr;
    std::atomic<float>* pan=nullptr;
    std::atomic<float>* fader=nullptr;
    std::array<std::atomic<float>,2> peaks{{0.f,0.f}};
    double sampleRate=44100.;
    bool monitoring=false;
};
