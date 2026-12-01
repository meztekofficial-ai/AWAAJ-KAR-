#include "PluginEditor.h"

using namespace juce;

StutterEditor::StutterEditor (StutterProcessor& p)
    : AudioProcessorEditor (&p), proc (p)
{
    setSize (640, 400);

    auto fillBox = [this] (ComboBox& box, const String& id)
    {
        if (auto* choice = dynamic_cast<AudioParameterChoice*> (proc.apvts.getParameter (id)))
            box.addItemList (choice->choices, 1);
        addAndMakeVisible (box);
    };
    fillBox (repeatsBox, "repeats");
    fillBox (rateBox,    "rate");
    fillBox (panBox,     "pan");

    repeatsAtt = std::make_unique<CA> (proc.apvts, "repeats", repeatsBox);
    rateAtt    = std::make_unique<CA> (proc.apvts, "rate",    rateBox);
    panAtt     = std::make_unique<CA> (proc.apvts, "pan",     panBox);

    for (auto* b : { &fadeBtn, &phoneBtn, &chorusBtn, &backBtn }) addAndMakeVisible (b);
    fadeAtt   = std::make_unique<BA> (proc.apvts, "fadein",   fadeBtn);
    phoneAtt  = std::make_unique<BA> (proc.apvts, "phone",    phoneBtn);
    chorusAtt = std::make_unique<BA> (proc.apvts, "chorus",   chorusBtn);
    backAtt   = std::make_unique<BA> (proc.apvts, "backverb", backBtn);

    for (auto* l : { &repeatsLbl, &rateLbl, &panLbl })
    {
        l->setJustificationType (Justification::centredLeft);
        l->setColour (Label::textColourId, Colours::white);
        addAndMakeVisible (l);
    }
    status.setColour (Label::textColourId, Colours::lightgrey);
    status.setText ("1) Press CAPTURE and play your vocal   2) Click the waveform to pick the word", dontSendNotification);
    addAndMakeVisible (status);

    addAndMakeVisible (captureBtn);
    addAndMakeVisible (buildBtn);
    addAndMakeVisible (dragPad);

    captureBtn.setClickingTogglesState (false);
    captureBtn.onClick = [this]
    {
        proc.setCapturing (! proc.isCapturing());
        status.setText (proc.isCapturing() ? "Recording... play the vocal in your DAW, then press STOP"
                                           : "Click the waveform to pick where the stutter starts",
                        dontSendNotification);
    };

    buildBtn.onClick = [this]
    {
        if (proc.isCapturing()) proc.setCapturing (false);
        const int start = (int) (startFrac * (float) proc.getCapturedLength());
        if (proc.buildStutter (start))
        {
            proc.startPreview();
            status.setText ("Built. Press play in your DAW to hear it, then drag the blue pad into a track.",
                            dontSendNotification);
        }
        else
            status.setText ("Capture a vocal first.", dontSendNotification);
    };

    dragPad.getFile = [this] { return proc.writeResultToTempWav(); };

    startTimerHz (15);
}

void StutterEditor::pickStart (Point<int> p)
{
    if (waveArea.contains (p) && proc.getCapturedLength() > 0)
    {
        startFrac = jlimit (0.0f, 1.0f, (float) (p.x - waveArea.getX()) / (float) waveArea.getWidth());
        repaint (waveArea);
    }
}

void StutterEditor::timerCallback()
{
    const int len = proc.getCapturedLength();
    if (len != lastLen)
    {
        lastLen = len;
        captured = proc.getCapturedCopy();
        repaint (waveArea);
    }
    captureBtn.setButtonText (proc.isCapturing() ? "STOP" : "CAPTURE");
    captureBtn.setColour (TextButton::buttonColourId, proc.isCapturing() ? Colours::red : Colour (0xff3a3f4b));
}

void StutterEditor::paint (Graphics& g)
{
    g.fillAll (Colour (0xff15171c));
    g.setColour (Colours::white);
    g.setFont (FontOptions (22.0f, Font::bold));
    g.drawText ("STUTTERBOX", 20, 12, 300, 30, Justification::centredLeft);

    g.setColour (Colour (0xff22252d));
    g.fillRoundedRectangle (waveArea.toFloat(), 8.0f);

    const int n = captured.getNumSamples();
    if (n > 0 && waveArea.getWidth() > 0)
    {
        const auto* d = captured.getReadPointer (0);
        const float midY = (float) waveArea.getCentreY();
        const float halfH = (float) waveArea.getHeight() * 0.45f;
        g.setColour (Colour (0xff5c8dff));
        for (int x = 0; x < waveArea.getWidth(); ++x)
        {
            const int i0 = (int) ((int64) x * n / waveArea.getWidth());
            const int i1 = jmax (i0 + 1, (int) ((int64) (x + 1) * n / waveArea.getWidth()));
            float mn = 0.0f, mx = 0.0f;
            for (int i = i0; i < jmin (i1, n); ++i) { mn = jmin (mn, d[i]); mx = jmax (mx, d[i]); }
            g.drawLine ((float) (waveArea.getX() + x), midY - mx * halfH,
                        (float) (waveArea.getX() + x), midY - mn * halfH);
        }

        const float sliceFrac = (float) proc.getSliceLengthSamples() / (float) n;
        const float x0 = (float) waveArea.getX() + startFrac * (float) waveArea.getWidth();
        const float w  = jmax (2.0f, jmin (1.0f - startFrac, sliceFrac) * (float) waveArea.getWidth());
        g.setColour (Colours::orange.withAlpha (0.35f));
        g.fillRect (x0, (float) waveArea.getY(), w, (float) waveArea.getHeight());
        g.setColour (Colours::orange);
        g.drawVerticalLine ((int) x0, (float) waveArea.getY(), (float) waveArea.getBottom());
    }
    else
    {
        g.setColour (Colours::grey);
        g.setFont (FontOptions (15.0f));
        g.drawText ("No capture yet", waveArea, Justification::centred);
    }
}

void StutterEditor::resized()
{
    auto r = getLocalBounds().reduced (20);
    auto top = r.removeFromTop (34);
    buildBtn.setBounds (top.removeFromRight (170));
    top.removeFromRight (8);
    captureBtn.setBounds (top.removeFromRight (120));
    r.removeFromTop (10);

    waveArea = r.removeFromTop (150);
    r.removeFromTop (14);

    auto row = r.removeFromTop (28);
    repeatsLbl.setBounds (row.removeFromLeft (60));
    repeatsBox.setBounds (row.removeFromLeft (70));
    row.removeFromLeft (16);
    rateLbl.setBounds (row.removeFromLeft (40));
    rateBox.setBounds (row.removeFromLeft (80));
    row.removeFromLeft (16);
    panLbl.setBounds (row.removeFromLeft (36));
    panBox.setBounds (row.removeFromLeft (110));

    r.removeFromTop (10);
    auto fx = r.removeFromTop (28);
    fadeBtn.setBounds   (fx.removeFromLeft (100));
    phoneBtn.setBounds  (fx.removeFromLeft (100));
    chorusBtn.setBounds (fx.removeFromLeft (100));
    backBtn.setBounds   (fx.removeFromLeft (110));

    r.removeFromTop (14);
    dragPad.setBounds (r.removeFromTop (44).removeFromRight (200));
    status.setBounds (getLocalBounds().reduced (20).removeFromBottom (24));
}
