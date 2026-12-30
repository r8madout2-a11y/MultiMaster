#pragma once
#include "PluginProcessor.h"

struct MxLook : juce::LookAndFeel_V4
{
    MxLook();
    void drawRotarySlider (juce::Graphics&, int, int, int, int, float, float, float, juce::Slider&) override;
};

class Panel : public juce::Component, private juce::Timer
{
public:
    explicit Panel (MultiMasterProcessor&);
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    std::function<void()> onSize;
private:
    using A = juce::AudioProcessorValueTreeState;
    void timerCallback() override;
    void knob (const juce::String& id, const juce::String& name, const juce::String& tip, juce::Colour, juce::Rectangle<int>);
    void toggle (const juce::String& id, const juce::String& name, const juce::String& tip, juce::Rectangle<int>);
    void fader (const juce::String& id, const juce::String& tip, juce::Rectangle<int>, bool horizontal);
    void setParam (const juce::String& id, float);
    void gesture (int band, bool begin);
    juce::Point<float> node (int band) const;
    int nodeAt (juce::Point<float>) const;
    void button (juce::TextButton&, const juce::String&, juce::Rectangle<int>, std::function<void()>);

    MultiMasterProcessor& proc;
    juce::OwnedArray<juce::Slider> sliders;
    juce::OwnedArray<juce::Label> labels;
    juce::OwnedArray<juce::TextButton> toggles;
    std::vector<std::pair<juce::Label*, juce::String>> freqLabels;
    int dragging = -1, selected = -1;
    juce::OwnedArray<juce::ComboBox> combos;
    juce::OwnedArray<A::SliderAttachment> sa;
    juce::OwnedArray<A::ButtonAttachment> ba;
    juce::OwnedArray<A::ComboBoxAttachment> ca;
    juce::ComboBox presets;
    int shownProgram = 0;
    juce::TextButton prev, next, save, load, reset, ab, sizeBtn;
    bool showingB = false;
    std::unique_ptr<juce::FileChooser> chooser;
    juce::dsp::FFT fft { 11 };
    juce::dsp::WindowingFunction<float> window { 2048, juce::dsp::WindowingFunction<float>::hann };
    std::array<float, 4096> fftData {};
    std::array<float, 1024> spectrum {};
};

class MultiMasterEditor : public juce::AudioProcessorEditor
{
public:
    explicit MultiMasterEditor (MultiMasterProcessor&);
    ~MultiMasterEditor() override;
    void resized() override;
private:
    MxLook look;
    Panel panel;
    juce::TooltipWindow tips { this, 500 };
};
