#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_utils/juce_audio_utils.h>
#include <atomic>
#include "LiraEngine.h"

class LiraProcessor : public juce::AudioProcessor
{
public:
    LiraProcessor();
    ~LiraProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "LIRA INGLESA"; }
    bool acceptsMidi()  const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 8.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;

    // El editor toca las barras con el raton a traves de este estado de teclado;
    // processBlock lo mezcla con el MIDI que llega del host.
    juce::MidiKeyboardState keyboardState;

    // Bit i = nota (60 + i). strikeMask: golpes nuevos desde la ultima lectura de la GUI.
    std::atomic<uint64_t> strikeMask { 0 };
    std::atomic<uint64_t> heldMask   { 0 };

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

    lira::Synth synth;
    juce::SmoothedValue<float> volume;
    bool firstBlock = true;
    double currentSampleRate = 44100.0;

    std::atomic<float>* pDynamic = nullptr;
    std::atomic<float>* pSustain = nullptr;
    std::atomic<float>* pRelease = nullptr;
    std::atomic<float>* pVolume  = nullptr;
    std::atomic<float>* pTimbre  = nullptr;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (LiraProcessor)
};
