#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace
{
using APF = juce::AudioParameterFloat;
using APC = juce::AudioParameterChoice;
using APB = juce::AudioParameterBool;
using Range = juce::NormalisableRange<float>;

juce::ParameterID pid (const char* id) { return { id, 1 }; }

std::unique_ptr<APF> percent (const char* id, const char* name, float def, float maxValue = 1.0f)
{
    return std::make_unique<APF> (pid (id), name, Range (0.0f, maxValue, 0.001f), def,
                                  juce::AudioParameterFloatAttributes()
                                      .withStringFromValueFunction ([] (float v, int) { return juce::String (juce::roundToInt (v * 100.0f)) + " %"; }));
}

std::unique_ptr<APF> millis (const char* id, const char* name, float def)
{
    Range r (40.0f, 1500.0f, 1.0f);
    r.setSkewForCentre (350.0f);
    return std::make_unique<APF> (pid (id), name, r, def,
                                  juce::AudioParameterFloatAttributes()
                                      .withStringFromValueFunction ([] (float v, int) { return juce::String (juce::roundToInt (v)) + " ms"; }));
}

std::unique_ptr<APF> hertz (const char* id, const char* name, float lo, float hi, float centre, float def)
{
    Range r (lo, hi, 0.01f);
    r.setSkewForCentre (centre);
    return std::make_unique<APF> (pid (id), name, r, def,
                                  juce::AudioParameterFloatAttributes()
                                      .withStringFromValueFunction ([] (float v, int) { return juce::String (v, 2) + " Hz"; }));
}

std::unique_ptr<APC> choice (const char* id, const char* name, juce::StringArray items, int def)
{
    return std::make_unique<APC> (pid (id), name, std::move (items), def);
}

std::unique_ptr<APB> toggle (const char* id, const char* name, bool def)
{
    return std::make_unique<APB> (pid (id), name, def);
}

/** Keeps the output below 0 dBFS when delays self-oscillate. Untouched below -1 dBFS. */
inline float safety (float x)
{
    constexpr float t = 0.891f, room = 1.0f - t;
    const float a = std::abs (x);
    if (a <= t) return x;
    const float y = t + room * std::tanh ((a - t) / room);
    return x < 0.0f ? -y : y;
}

struct PresetValue { const char* id; float value; };

// The first preset is also the default state of the plugin.
const PresetValue presetWash[] = {
    { "tv_on", 1 }, { "tv_prim", 1 }, { "tv_secmode", 1 }, { "tv_depth", 0.60f }, { "tv_rate", 0.40f },
    { "tv_regen", 0.12f }, { "tv_mix", 0.50f }, { "tv_sec", 0.22f },

    { "nl_on", 1 }, { "nl_dtime", 190 }, { "nl_dreps", 0.28f }, { "nl_dsens", 0.25f }, { "nl_dmix", 0.28f },
    { "nl_dmode", 0 }, { "nl_subdiv", 0 }, { "nl_rdecay", 0.35f }, { "nl_rdamp", 0.45f }, { "nl_rsens", 0.30f },
    { "nl_rmix", 0.18f }, { "nl_rmode", 0 }, { "nl_order", 0 },

    { "ek_on", 1 }, { "ek_time", 440 }, { "ek_fdbk", 0.50f }, { "ek_blend", 0.38f }, { "ek_rate", 0.45f },
    { "ek_depth", 0.30f }, { "ek_tone", 0.62f }, { "ek_mode", 1 },

    { "nt_on", 1 }, { "nt_decay", 0.68f }, { "nt_mod", 0.50f }, { "nt_mix", 0.52f }, { "nt_lo", 0.60f },
    { "nt_hi", 0.62f }, { "nt_pitch", 1 }, { "nt_algo", 1 }, { "nt_swell", 0 }
};

const PresetValue presetRhythm[] = {
    { "tv_on", 1 }, { "tv_prim", 1 }, { "tv_secmode", 1 }, { "tv_depth", 0.55f }, { "tv_rate", 0.50f },
    { "tv_regen", 0.10f }, { "tv_mix", 0.50f }, { "tv_sec", 0.0f },

    { "nl_on", 1 }, { "nl_dtime", 150 }, { "nl_dreps", 0.22f }, { "nl_dsens", 0.10f }, { "nl_dmix", 0.30f },
    { "nl_dmode", 0 }, { "nl_subdiv", 0 }, { "nl_rdecay", 0.30f }, { "nl_rdamp", 0.40f }, { "nl_rsens", 0.20f },
    { "nl_rmix", 0.22f }, { "nl_rmode", 0 }, { "nl_order", 0 },

    { "ek_on", 0 }, { "nt_on", 0 }, { "nt_swell", 0 }
};

const PresetValue presetShimmer[] = {
    { "tv_on", 1 }, { "tv_prim", 1 }, { "tv_secmode", 1 }, { "tv_depth", 0.50f }, { "tv_rate", 0.25f },
    { "tv_regen", 0.10f }, { "tv_mix", 0.50f }, { "tv_sec", 0.12f },

    { "nl_on", 1 }, { "nl_dtime", 380 }, { "nl_dreps", 0.45f }, { "nl_dsens", 0.70f }, { "nl_dmix", 0.35f },
    { "nl_dmode", 2 }, { "nl_subdiv", 0 }, { "nl_rdecay", 0.55f }, { "nl_rdamp", 0.35f }, { "nl_rsens", 0.60f },
    { "nl_rmix", 0.30f }, { "nl_rmode", 1 }, { "nl_order", 0 },

    { "ek_on", 1 }, { "ek_time", 520 }, { "ek_fdbk", 0.45f }, { "ek_blend", 0.30f }, { "ek_rate", 0.30f },
    { "ek_depth", 0.35f }, { "ek_tone", 0.55f }, { "ek_mode", 2 },

    { "nt_on", 1 }, { "nt_decay", 0.80f }, { "nt_mod", 0.60f }, { "nt_mix", 0.60f }, { "nt_lo", 0.55f },
    { "nt_hi", 0.70f }, { "nt_pitch", 4 }, { "nt_algo", 1 }, { "nt_swell", 1 }
};
} // namespace

//==============================================================================
juce::AudioProcessorValueTreeState::ParameterLayout DreamWashProcessor::createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;

    // TVILLING - parallel modulator
    layout.add (toggle  ("tv_on",      "Tvilling On", true),
                percent ("tv_depth",   "Tvilling Depth", 0.60f),
                hertz   ("tv_rate",    "Tvilling Rate", 0.05f, 10.0f, 1.0f, 0.40f),
                percent ("tv_regen",   "Tvilling Regen", 0.12f),
                percent ("tv_mix",     "Tvilling Mix", 0.50f),
                percent ("tv_sec",     "Tvilling Secondary", 0.22f),
                choice  ("tv_prim",    "Tvilling Primary", { "Tremolo", "Chorus", "Phaser" }, 1),
                choice  ("tv_secmode", "Tvilling Secondary Mode", { "Tremolo", "Chorus" }, 1));

    // NORDLYS - dynamic delay and reverb
    layout.add (toggle  ("nl_on",      "Nordlys On", true),
                millis  ("nl_dtime",   "Nordlys Delay Time", 190.0f),
                percent ("nl_dreps",   "Nordlys Repeats", 0.28f, 1.05f),
                percent ("nl_dsens",   "Nordlys Delay Sens", 0.25f),
                percent ("nl_dmix",    "Nordlys Delay Mix", 0.28f),
                choice  ("nl_dmode",   "Nordlys Delay Mode", { "Mod", "S/H", "Oct" }, 0),
                choice  ("nl_subdiv",  "Nordlys Subdivision", { "1/4", "1/8 dotted", "1/8" }, 0),
                percent ("nl_rdecay",  "Nordlys Decay", 0.35f),
                percent ("nl_rdamp",   "Nordlys Damp", 0.45f),
                percent ("nl_rsens",   "Nordlys Reverb Sens", 0.30f),
                percent ("nl_rmix",    "Nordlys Reverb Mix", 0.18f),
                choice  ("nl_rmode",   "Nordlys Reverb Mode", { "Mod", "Lowpass", "Highpass" }, 0),
                choice  ("nl_order",   "Nordlys Order", { "Delay > Reverb", "Reverb > Delay" }, 0));

    // EKKO - tape echo
    layout.add (toggle  ("ek_on",      "Ekko On", true),
                millis  ("ek_time",    "Ekko Time", 440.0f),
                percent ("ek_fdbk",    "Ekko Feedback", 0.50f, 1.1f),
                percent ("ek_blend",   "Ekko Blend", 0.38f),
                hertz   ("ek_rate",    "Ekko Rate", 0.05f, 8.0f, 0.8f, 0.45f),
                percent ("ek_depth",   "Ekko Depth", 0.30f),
                percent ("ek_tone",    "Ekko Tone", 0.62f),
                choice  ("ek_mode",    "Ekko Mode", { "Single", "Dual", "Ping-Pong" }, 1));

    // NATT - reverb
    layout.add (toggle  ("nt_on",      "Natt On", true),
                percent ("nt_decay",   "Natt Decay", 0.68f),
                percent ("nt_mod",     "Natt Modulate", 0.50f),
                percent ("nt_mix",     "Natt Mix", 0.52f),
                percent ("nt_lo",      "Natt Low", 0.60f),
                percent ("nt_hi",      "Natt High", 0.62f),
                choice  ("nt_pitch",   "Natt Pitch", { "-Oct", "Off", "Detune", "+5th", "Shimmer" }, 1),
                choice  ("nt_algo",    "Natt Algorithm", { "Plate", "Cathedral" }, 1),
                toggle  ("nt_swell",   "Natt Swell", false));

    return layout;
}

std::atomic<float>* DreamWashProcessor::raw (const char* id) const
{
    auto* p = apvts.getRawParameterValue (id);
    jassert (p != nullptr);
    return p;
}

//==============================================================================
DreamWashProcessor::DreamWashProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "DreamWash", createLayout())
{
    tv = { raw ("tv_on"), raw ("tv_depth"), raw ("tv_rate"), raw ("tv_regen"), raw ("tv_mix"),
           raw ("tv_sec"), raw ("tv_prim"), raw ("tv_secmode") };

    nl = { raw ("nl_on"), raw ("nl_dtime"), raw ("nl_dreps"), raw ("nl_dsens"), raw ("nl_dmix"),
           raw ("nl_dmode"), raw ("nl_subdiv"), raw ("nl_rdecay"), raw ("nl_rdamp"), raw ("nl_rsens"),
           raw ("nl_rmix"), raw ("nl_rmode"), raw ("nl_order") };

    ek = { raw ("ek_on"), raw ("ek_time"), raw ("ek_fdbk"), raw ("ek_blend"), raw ("ek_rate"),
           raw ("ek_depth"), raw ("ek_tone"), raw ("ek_mode") };

    nt = { raw ("nt_on"), raw ("nt_decay"), raw ("nt_mod"), raw ("nt_mix"), raw ("nt_lo"),
           raw ("nt_hi"), raw ("nt_pitch"), raw ("nt_algo"), raw ("nt_swell") };
}

void DreamWashProcessor::prepareToPlay (double sampleRate, int)
{
    const auto fs = (float) sampleRate;
    tvilling.prepare (fs);
    nordlys.prepare (fs);
    ekko.prepare (fs);
    natt.prepare (fs);
}

bool DreamWashProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto in  = layouts.getMainInputChannelSet();
    const auto out = layouts.getMainOutputChannelSet();

    const bool inOk  = in  == juce::AudioChannelSet::mono() || in  == juce::AudioChannelSet::stereo();
    const bool outOk = out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo();

    return inOk && outOk && out.size() >= in.size();
}

void DreamWashProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    const int numSamples  = buffer.getNumSamples();
    const int numChannels = buffer.getNumChannels();

    if (numSamples == 0 || numChannels == 0)
        return;

    const auto b = [] (std::atomic<float>* p) { return p->load (std::memory_order_relaxed) > 0.5f; };
    const auto f = [] (std::atomic<float>* p) { return p->load (std::memory_order_relaxed); };
    const auto i = [] (std::atomic<float>* p) { return juce::roundToInt (p->load (std::memory_order_relaxed)); };

    dw::Tvilling::Params tp;
    tp.on = b (tv.on);            tp.depth = f (tv.depth);      tp.rateHz = f (tv.rate);
    tp.regen = f (tv.regen);      tp.mix = f (tv.mix);          tp.secondary = f (tv.sec);
    tp.primary = i (tv.prim);     tp.secMode = i (tv.secMode);

    dw::Nordlys::Params np;
    np.on = b (nl.on);
    np.dTimeMs = f (nl.dTime);    np.dRepeats = f (nl.dReps);   np.dSens = f (nl.dSens);
    np.dMix = f (nl.dMix);        np.dMode = i (nl.dMode);      np.subdiv = i (nl.subdiv);
    np.rDecay = f (nl.rDecay);    np.rDamp = f (nl.rDamp);      np.rSens = f (nl.rSens);
    np.rMix = f (nl.rMix);        np.rMode = i (nl.rMode);      np.order = i (nl.order);

    dw::Ekko::Params ep;
    ep.on = b (ek.on);            ep.timeMs = f (ek.time);      ep.feedback = f (ek.fdbk);
    ep.blend = f (ek.blend);      ep.rateHz = f (ek.rate);      ep.depth = f (ek.depth);
    ep.tone = f (ek.tone);        ep.mode = i (ek.mode);

    dw::Natt::Params rp;
    rp.on = b (nt.on);            rp.decay = f (nt.decay);      rp.modulate = f (nt.mod);
    rp.mix = f (nt.mix);          rp.lo = f (nt.lo);            rp.hi = f (nt.hi);
    rp.pitch = i (nt.pitch);      rp.algo = i (nt.algo);        rp.swell = b (nt.swell);

    float* ch0 = buffer.getWritePointer (0);
    float* ch1 = numChannels > 1 ? buffer.getWritePointer (1) : nullptr;

    const bool stereoIn  = getTotalNumInputChannels()  > 1 && ch1 != nullptr;
    const bool stereoOut = getTotalNumOutputChannels() > 1 && ch1 != nullptr;

    constexpr int chunk = 512;
    float l[chunk], r[chunk];

    for (int pos = 0; pos < numSamples; pos += chunk)
    {
        const int n = juce::jmin (chunk, numSamples - pos);

        for (int s = 0; s < n; ++s)
        {
            l[s] = ch0[pos + s];
            r[s] = stereoIn ? ch1[pos + s] : l[s];
        }

        // Signal flow, like the pedalboard reads from right to left:
        // TVILLING -> NORDLYS -> EKKO -> NATT
        tvilling.process (l, r, n, tp);
        nordlys.process  (l, r, n, np);
        ekko.process     (l, r, n, ep);
        natt.process     (l, r, n, rp);

        if (stereoOut)
        {
            for (int s = 0; s < n; ++s)
            {
                ch0[pos + s] = safety (l[s]);
                ch1[pos + s] = safety (r[s]);
            }
        }
        else
        {
            for (int s = 0; s < n; ++s)
                ch0[pos + s] = safety (0.5f * (l[s] + r[s]));
        }
    }

    for (int c = 2; c < numChannels; ++c)
        buffer.clear (c, 0, numSamples);
}

//==============================================================================
void DreamWashProcessor::applyPreset (int index)
{
    const PresetValue* values = presetWash;
    size_t count = std::size (presetWash);

    if (index == 1) { values = presetRhythm;  count = std::size (presetRhythm); }
    if (index == 2) { values = presetShimmer; count = std::size (presetShimmer); }

    for (size_t k = 0; k < count; ++k)
    {
        if (auto* p = apvts.getParameter (values[k].id))
        {
            p->beginChangeGesture();
            p->setValueNotifyingHost (p->convertTo0to1 (values[k].value));
            p->endChangeGesture();
        }
    }
}

void DreamWashProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.setProperty ("editorWidth", editorWidth, nullptr);

    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, destData);
}

void DreamWashProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
    {
        if (xml->hasTagName (apvts.state.getType()))
        {
            auto state = juce::ValueTree::fromXml (*xml);
            editorWidth = juce::jlimit (800, 2480, (int) state.getProperty ("editorWidth", editorWidth));
            apvts.replaceState (state);
        }
    }
}

juce::AudioProcessorEditor* DreamWashProcessor::createEditor()
{
    return new DreamWashEditor (*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new DreamWashProcessor();
}
