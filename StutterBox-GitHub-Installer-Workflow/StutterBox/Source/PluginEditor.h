#pragma once
#include "PluginProcessor.h"

// Small pad you drag out of the plugin window into the DAW timeline / a track.
class DragPad : public juce::Component
{
public:
    std::function<juce::File()> getFile;
    void paint (juce::Graphics& g) override
    {
        g.setColour (juce::Colour (0xff2b6cff));
        g.fillRoundedRectangle (getLocalBounds().toFloat(), 8.0f);
        g.setColour (juce::Colours::white);
        g.setFont (juce::FontOptions (15.0f, juce::Font::bold));
        g.drawText ("DRAG TO DAW", getLocalBounds(), juce::Justification::centred);
    }
    void mouseDrag (const juce::MouseEvent& e) override
    {
        if (dragging || e.getDistanceFromDragStart() < 6 || ! getFile) return;
        auto f = getFile();
        if (f.existsAsFile())
        {
            dragging = true;
            juce::DragAndDropContainer::performExternalDragDropOfFiles ({ f.getFullPathName() }, false, this,
                                                                       [this] { dragging = false; });
        }
    }
    void mouseUp (const juce::MouseEvent&) override { dragging = false; }
private:
    bool dragging = false;
};

class StutterEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit StutterEditor (StutterProcessor&);
    ~StutterEditor() override { stopTimer(); }

    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent& e) override { pickStart (e.getPosition()); }
    void mouseDrag (const juce::MouseEvent& e) override { pickStart (e.getPosition()); }
private:
    void pickStart (juce::Point<int> p);
    void timerCallback() override;

    StutterProcessor& proc;

    juce::TextButton captureBtn { "CAPTURE" }, buildBtn { "BUILD + PREVIEW" };
    juce::ComboBox repeatsBox, rateBox, panBox;
    juce::Label repeatsLbl { {}, "Repeats" }, rateLbl { {}, "Rate" }, panLbl { {}, "Pan" }, status;
    juce::ToggleButton fadeBtn { "Fade In" }, phoneBtn { "Phone" }, chorusBtn { "Chorus" }, backBtn { "Backverb" };
    DragPad dragPad;

    using CA = juce::AudioProcessorValueTreeState::ComboBoxAttachment;
    using BA = juce::AudioProcessorValueTreeState::ButtonAttachment;
    std::unique_ptr<CA> repeatsAtt, rateAtt, panAtt;
    std::unique_ptr<BA> fadeAtt, phoneAtt, chorusAtt, backAtt;

    juce::Rectangle<int> waveArea;
    juce::AudioBuffer<float> captured;
    int lastLen = -1;
    float startFrac = 0.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (StutterEditor)
};
