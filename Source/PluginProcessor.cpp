#include "PluginProcessor.h"
#include "PluginEditor.h"

using namespace juce;

//==============================================================================
AudioProcessorValueTreeState::ParameterLayout LiraProcessor::createLayout()
{
    AudioProcessorValueTreeState::ParameterLayout layout;

    layout.add (std::make_unique<AudioParameterFloat> (
        ParameterID { "dynamic", 1 }, String::fromUTF8 ("Din\xC3\xA1" "mica"),
        NormalisableRange<float> (0.0f, 1.0f), 0.75f,
        AudioParameterFloatAttributes().withStringFromValueFunction (
            [] (float v, int) { return String (roundToInt (v * 100.0f)) + " %"; })));

    layout.add (std::make_unique<AudioParameterFloat> (
        ParameterID { "sustain", 1 }, "Sustain",
        NormalisableRange<float> (0.0f, 1.0f), 0.5f,
        AudioParameterFloatAttributes().withStringFromValueFunction (
            [] (float v, int) { return String (lira::sustainToT60 (v), 1) + " s"; })));

    layout.add (std::make_unique<AudioParameterFloat> (
        ParameterID { "release", 1 }, "Release",
        NormalisableRange<float> (0.0f, 1.0f), 0.45f,
        AudioParameterFloatAttributes().withStringFromValueFunction (
            [] (float v, int)
            {
                const float s = lira::releaseToSeconds (v);
                return s < 1.0f ? String (roundToInt (s * 1000.0f)) + " ms" : String (s, 2) + " s";
            })));

    layout.add (std::make_unique<AudioParameterFloat> (
        ParameterID { "volume", 1 }, "Volumen",
        NormalisableRange<float> (-36.0f, 6.0f, 0.1f), -6.0f,
        AudioParameterFloatAttributes().withStringFromValueFunction (
            [] (float v, int) { return String (v, 1) + " dB"; })));

    layout.add (std::make_unique<AudioParameterChoice> (
        ParameterID { "timbre", 1 }, "Timbre",
        StringArray { "Lira", String::fromUTF8 ("Xil\xC3\xB3" "fono") }, 0));

    return layout;
}

LiraProcessor::LiraProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "LIRA_INGLESA", createLayout())
{
    pDynamic = apvts.getRawParameterValue ("dynamic");
    pSustain = apvts.getRawParameterValue ("sustain");
    pRelease = apvts.getRawParameterValue ("release");
    pVolume  = apvts.getRawParameterValue ("volume");
    pTimbre  = apvts.getRawParameterValue ("timbre");
}

//==============================================================================
void LiraProcessor::prepareToPlay (double sampleRate, int)
{
    currentSampleRate = sampleRate;
    synth.prepare (sampleRate);
    volume.reset (sampleRate, 0.03);
    firstBlock = true;
}

bool LiraProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    return layouts.getMainOutputChannelSet() == AudioChannelSet::stereo();
}

void LiraProcessor::processBlock (AudioBuffer<float>& buffer, MidiBuffer& midi)
{
    ScopedNoDenormals noDenormals;

    const int numSamples = buffer.getNumSamples();
    buffer.clear();
    if (buffer.getNumChannels() < 2)
        return;

    // mezcla el MIDI del host con los golpes hechos con el raton en la GUI
    keyboardState.processNextMidiBuffer (midi, 0, numSamples, true);

    const float sustain = pSustain->load();
    const float dynamic = pDynamic->load();
    const float relSec  = lira::releaseToSeconds (pRelease->load());
    const bool  wood    = pTimbre->load() > 0.5f;

    const float volGain = Decibels::decibelsToGain (pVolume->load());
    if (firstBlock) { volume.setCurrentAndTargetValue (volGain); firstBlock = false; }
    else            { volume.setTargetValue (volGain); }

    float* L = buffer.getWritePointer (0);
    float* R = buffer.getWritePointer (1);

    int pos = 0;
    for (const auto meta : midi)
    {
        const auto msg = meta.getMessage();
        const int  at  = jlimit (0, numSamples, meta.samplePosition);

        if (at > pos)
        {
            synth.render (L + pos, R + pos, at - pos);
            pos = at;
        }

        if (msg.isNoteOn())
        {
            const int n = msg.getNoteNumber();
            if (n >= lira::kFirstNote && n <= lira::kLastNote)
            {
                synth.noteOn (n, msg.getFloatVelocity(), sustain, dynamic, wood);
                const auto bit = 1ull << (n - lira::kFirstNote);
                strikeMask.fetch_or (bit);
                heldMask.fetch_or (bit);
            }
        }
        else if (msg.isNoteOff())
        {
            const int n = msg.getNoteNumber();
            if (n >= lira::kFirstNote && n <= lira::kLastNote)
            {
                synth.noteOff (n, relSec);
                heldMask.fetch_and (~(1ull << (n - lira::kFirstNote)));
            }
        }
        else if (msg.isController() && msg.getControllerNumber() == 64)
        {
            synth.setPedal (msg.getControllerValue() >= 64, relSec);
        }
        else if (msg.isAllNotesOff() || msg.isAllSoundOff())
        {
            synth.allNotesOff (0.05f);
            heldMask.store (0);
        }
    }

    if (pos < numSamples)
        synth.render (L + pos, R + pos, numSamples - pos);

    for (int i = 0; i < numSamples; ++i)
    {
        const float g = volume.getNextValue();
        L[i] = lira::softClip (L[i] * g);
        R[i] = lira::softClip (R[i] * g);
    }
}

//==============================================================================
AudioProcessorEditor* LiraProcessor::createEditor()
{
    return new LiraEditor (*this);
}

void LiraProcessor::getStateInformation (MemoryBlock& destData)
{
    auto state = apvts.copyState();
    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, destData);
}

void LiraProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (ValueTree::fromXml (*xml));
}

AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new LiraProcessor();
}
