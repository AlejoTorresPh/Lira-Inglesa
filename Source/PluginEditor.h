#pragma once

#include "PluginProcessor.h"

//==============================================================================
// Aspecto: perillas negras brillantes con anillo, y botones tipo pastilla.
class LiraLookAndFeel : public juce::LookAndFeel_V4
{
public:
    LiraLookAndFeel();

    void drawRotarySlider (juce::Graphics&, int x, int y, int width, int height,
                           float sliderPos, float startAngle, float endAngle,
                           juce::Slider&) override;

    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&,
                               bool isMouseOver, bool isButtonDown) override;
    void drawButtonText (juce::Graphics&, juce::TextButton&, bool isMouseOver, bool isButtonDown) override;
};

//==============================================================================
class LiraEditor : public juce::AudioProcessorEditor,
                   private juce::Timer
{
public:
    explicit LiraEditor (LiraProcessor&);
    ~LiraEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;

private:
    struct Bar
    {
        int note = 0;
        bool black = false;
        bool valid = false;
        juce::Rectangle<float> rect;
        float glow = 0.0f;
        juce::Image image;
    };

    struct Key
    {
        juce::Rectangle<float> rect;
        bool black = false;
        bool valid = false;
    };

    void timerCallback() override;
    void buildLayout();
    void rebuildCaches();
    void rebuildBarImages();
    void paintBackground (juce::Graphics&) const;
    juce::Image renderBar (const Bar&) const;
    int  barAt (juce::Point<float>) const;
    void playBar (int index, juce::Point<float> position);
    void stopMouseNote();
    void updateTimbre (int index);
    float displayScale() const;

    LiraProcessor& lira;
    LiraLookAndFeel lnf;

    juce::Slider dynamicSlider, sustainSlider, releaseSlider, volumeSlider;
    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    std::unique_ptr<SliderAttachment> dynamicAttach, sustainAttach, releaseAttach, volumeAttach;

    juce::TextButton liraButton, woodButton;
    juce::ParameterAttachment timbreAttach;
    bool woodMode = false;

    std::array<Bar, lira::kNumNotes> bars;
    std::array<Key, lira::kNumNotes> keys;

    juce::Image background;
    float cacheScale = 1.0f;
    int mouseNote = -1;
    int mouseBar  = -1;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (LiraEditor)
};
