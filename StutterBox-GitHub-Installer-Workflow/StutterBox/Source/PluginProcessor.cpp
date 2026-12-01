#include "PluginProcessor.h"
#include "PluginEditor.h"

using namespace juce;

StutterProcessor::StutterProcessor()
    : AudioProcessor (BusesProperties()
                        .withInput  ("Input",  AudioChannelSet::stereo(), true)
                        .withOutput ("Output", AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "STATE", makeLayout())
{
}

AudioProcessorValueTreeState::ParameterLayout StutterProcessor::makeLayout()
{
    AudioProcessorValueTreeState::ParameterLayout l;
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "repeats", 1 }, "Repeats", StringArray { "2", "4", "8" }, 1));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "rate", 1 },    "Rate",    StringArray { "1/32", "1/16", "1/8", "1/4" }, 1));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "pan", 1 },     "Pan",     StringArray { "Off", "Alternate", "Sweep" }, 0));
    l.add (std::make_unique<AudioParameterBool>   (ParameterID { "fadein", 1 },  "Fade In", false));
    l.add (std::make_unique<AudioParameterBool>   (ParameterID { "phone", 1 },   "Phone",   false));
    l.add (std::make_unique<AudioParameterBool>   (ParameterID { "chorus", 1 },  "Chorus",  false));
    l.add (std::make_unique<AudioParameterBool>   (ParameterID { "backverb", 1 },"Backverb",false));
    return l;
}

bool StutterProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    auto out = l.getMainOutputChannelSet();
    return (out == AudioChannelSet::stereo() || out == AudioChannelSet::mono())
           && l.getMainInputChannelSet() == out;
}

void StutterProcessor::prepareToPlay (double sr, int)
{
    currentSr = sr;
    capture.setSize (2, (int) (sr * captureSeconds));
    capture.clear();
    writePos = 0;
    capturedLength = 0;
}

void StutterProcessor::setCapturing (bool shouldCapture)
{
    if (shouldCapture)
    {
        previewing = false;
        writePos = 0;
        capturedLength = 0;
    }
    capturing = shouldCapture;
}

void StutterProcessor::processBlock (AudioBuffer<float>& buffer, MidiBuffer&)
{
    ScopedNoDenormals noDenormals;

    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
            if (auto bpm = pos->getBpm())
                if (*bpm > 20.0) lastBpm = *bpm;

    const int n  = buffer.getNumSamples();
    const int ch = buffer.getNumChannels();
    if (ch == 0) return;

    if (capturing.load())
    {
        const int w = writePos;
        const int toCopy = jmin (n, capture.getNumSamples() - w);
        if (toCopy > 0)
        {
            for (int c = 0; c < 2; ++c)
                capture.copyFrom (c, w, buffer, jmin (c, ch - 1), 0, toCopy);
            writePos = w + toCopy;
            capturedLength = writePos;
        }
        if (writePos >= capture.getNumSamples())
            capturing = false;
    }

    if (previewing.load())
    {
        const SpinLock::ScopedTryLockType lock (resultLock);
        if (lock.isLocked())
        {
            const int len = result.getNumSamples();
            const int m = jmin (n, len - previewPos);
            if (m > 0)
                for (int c = 0; c < ch; ++c)
                    buffer.addFrom (c, 0, result, jmin (c, 1), previewPos, m);
            previewPos += m;
            if (previewPos >= len) previewing = false;
        }
    }
}

AudioBuffer<float> StutterProcessor::getCapturedCopy() const
{
    const int len = capturedLength.load();
    AudioBuffer<float> b (2, jmax (0, len));
    for (int c = 0; c < 2 && len > 0; ++c)
        b.copyFrom (c, 0, capture, c, 0, len);
    return b;
}

int StutterProcessor::getSliceLengthSamples() const
{
    static const double beats[] = { 0.125, 0.25, 0.5, 1.0 };   // 1/32, 1/16, 1/8, 1/4 note, in quarter-note beats
    const int idx = (int) *apvts.getRawParameterValue ("rate");
    return jmax (64, (int) (60.0 / lastBpm.load() * beats[idx] * currentSr));
}

bool StutterProcessor::buildStutter (int startSample)
{
    const int capLen = capturedLength.load();
    if (capLen < 256) return false;

    const double sr = currentSr;
    const int sliceLen = getSliceLengthSamples();
    const int repeats  = 2 << (int) *apvts.getRawParameterValue ("repeats");   // idx 0,1,2 -> 2,4,8
    const int panMode  = (int) *apvts.getRawParameterValue ("pan");
    const bool fadeIn  = *apvts.getRawParameterValue ("fadein")   > 0.5f;
    const bool phone   = *apvts.getRawParameterValue ("phone")    > 0.5f;
    const bool chorus  = *apvts.getRawParameterValue ("chorus")   > 0.5f;
    const bool backv   = *apvts.getRawParameterValue ("backverb") > 0.5f;

    startSample = jlimit (0, capLen - 1, startSample);
    const int total = sliceLen * repeats;
    const int edge  = jmax (8, (int) (0.004 * sr));   // 4 ms click-free edges

    AudioBuffer<float> out (2, total);
    out.clear();

    for (int r = 0; r < repeats; ++r)
    {
        const float gain = fadeIn ? (float) (r + 1) / (float) repeats : 1.0f;
        float p = 0.0f;                                         // -1 .. +1
        if (panMode == 1) p = (r % 2 == 0 ? -0.7f : 0.7f);
        if (panMode == 2) p = -1.0f + 2.0f * (float) r / (float) (repeats - 1);
        const float gl = std::sqrt (2.0f) * std::cos ((p + 1.0f) * MathConstants<float>::pi * 0.25f);
        const float gr = std::sqrt (2.0f) * std::sin ((p + 1.0f) * MathConstants<float>::pi * 0.25f);

        for (int i = 0; i < sliceLen; ++i)
        {
            const int src = startSample + i;
            float l = 0.0f, rr = 0.0f;
            if (src < capLen) { l = capture.getSample (0, src); rr = capture.getSample (1, src); }

            const float env = jmin (1.0f, (float) jmin (i, sliceLen - 1 - i) / (float) edge);
            if (panMode == 0) { out.setSample (0, r * sliceLen + i, l * gain * env);
                                out.setSample (1, r * sliceLen + i, rr * gain * env); }
            else { const float m = 0.5f * (l + rr);
                   out.setSample (0, r * sliceLen + i, m * gl * gain * env);
                   out.setSample (1, r * sliceLen + i, m * gr * gain * env); }
        }
    }

    if (phone)
    {
        for (int c = 0; c < 2; ++c)
        {
            IIRFilter hp, lp;
            hp.setCoefficients (IIRCoefficients::makeHighPass (sr, 400.0));
            lp.setCoefficients (IIRCoefficients::makeLowPass  (sr, 3400.0));
            hp.processSamples (out.getWritePointer (c), total);
            lp.processSamples (out.getWritePointer (c), total);
        }
    }

    if (chorus)
    {
        dsp::Chorus<float> ch;
        ch.prepare ({ sr, (uint32) total, 2 });
        ch.setRate (1.2f); ch.setDepth (0.35f); ch.setCentreDelay (7.0f);
        ch.setFeedback (0.0f); ch.setMix (0.4f);
        dsp::AudioBlock<float> block (out);
        ch.process (dsp::ProcessContextReplacing<float> (block));
    }

    AudioBuffer<float> finalBuf = out;

    if (backv)
    {
        const int tail = (int) (1.5 * sr);
        const int N = total + tail;
        AudioBuffer<float> wet (2, N);
        wet.clear();
        for (int c = 0; c < 2; ++c) wet.copyFrom (c, 0, out, c, 0, total);

        Reverb rev;
        rev.setSampleRate (sr);
        Reverb::Parameters rp;
        rp.roomSize = 0.85f; rp.damping = 0.5f; rp.wetLevel = 1.0f; rp.dryLevel = 0.0f; rp.width = 1.0f;
        rev.setParameters (rp);
        rev.processStereo (wet.getWritePointer (0), wet.getWritePointer (1), N);
        wet.reverse (0, N);                                    // reverse reverb swell

        finalBuf.setSize (2, N + total);
        finalBuf.clear();
        for (int c = 0; c < 2; ++c)
        {
            finalBuf.addFromWithRamp (c, 0, wet.getReadPointer (c), N, 0.0f, 0.7f);  // swell builds in
            finalBuf.addFrom (c, N, out, c, 0, total);                               // then the stutter hits
        }
    }

    const float peak = finalBuf.getMagnitude (0, finalBuf.getNumSamples());
    if (peak > 0.99f) finalBuf.applyGain (0.99f / peak);

    {
        const SpinLock::ScopedLockType lock (resultLock);
        result = std::move (finalBuf);
    }
    return true;
}

void StutterProcessor::startPreview()
{
    previewPos = 0;
    previewing = true;
}

bool StutterProcessor::hasResult() const
{
    const SpinLock::ScopedLockType lock (resultLock);
    return result.getNumSamples() > 0;
}

File StutterProcessor::writeResultToTempWav()
{
    AudioBuffer<float> copy;
    {
        const SpinLock::ScopedLockType lock (resultLock);
        if (result.getNumSamples() == 0) return {};
        copy = result;
    }

    auto file = File::getSpecialLocation (File::tempDirectory)
                    .getChildFile ("StutterBox_" + String (Time::currentTimeMillis()) + ".wav");

    WavAudioFormat wav;
    auto* stream = new FileOutputStream (file);
    if (! stream->openedOk()) { delete stream; return {}; }

    std::unique_ptr<AudioFormatWriter> writer (wav.createWriterFor (stream, currentSr, 2, 24, {}, 0));
    if (writer == nullptr) { delete stream; return {}; }

    writer->writeFromAudioSampleBuffer (copy, 0, copy.getNumSamples());
    writer.reset();
    return file;
}

void StutterProcessor::getStateInformation (MemoryBlock& dest)
{
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary (*xml, dest);
}

void StutterProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (ValueTree::fromXml (*xml));
}

AudioProcessorEditor* StutterProcessor::createEditor() { return new StutterEditor (*this); }

AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new StutterProcessor(); }
