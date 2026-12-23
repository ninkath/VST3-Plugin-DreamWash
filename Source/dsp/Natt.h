// DreamWash - NATT: big stereo reverb with pitch regeneration and auto swell
#pragma once

#include "Common.h"
#include "ReverbCore.h"

namespace dw
{

class Natt
{
public:
    enum Algo  { plate = 0, cathedral };
    enum Pitch { octDown = 0, pitchOff, detune, fifth, shimmer };

    struct Params
    {
        bool  on       = true;
        float decay    = 0.6f;    // 0..1
        float modulate = 0.4f;    // 0..1
        float mix      = 0.5f;    // 0..1
        float lo       = 0.7f;    // 0..1, how long the lows live
        float hi       = 0.6f;    // 0..1, how long the highs live
        int   pitch    = pitchOff;
        int   algo     = cathedral;
        bool  swell    = false;
    };

    void prepare (float sampleRate)
    {
        fs = sampleRate;

        static const ReverbCore::Tuning plateT {
            { 23.1f, 29.3f, 31.7f, 37.1f, 41.9f, 47.3f, 53.9f, 59.3f },
            { 4.7f, 3.6f, 5.3f, 4.1f },
            0.62f
        };

        static const ReverbCore::Tuning cathedralT {
            { 41.3f, 53.7f, 61.1f, 71.9f, 83.3f, 97.1f, 109.7f, 127.3f },
            { 11.3f, 7.9f, 12.7f, 8.9f },
            0.7f
        };

        core[plate].prepare (fs, plateT);
        core[cathedral].prepare (fs, cathedralT);
        core[plate].setPreDelayMs (4.0f);
        core[cathedral].setPreDelayMs (28.0f);

        shifter.prepare (fs, 80.0f);
        regenLp.setCutoff (5500.0f, fs);
        regenHp.setCutoff (140.0f, fs);

        envFast.prepare (fs, 1.0f, 60.0f);
        envSlow.prepare (fs, 40.0f, 300.0f);

        sendSm.setTime (25.0f, fs);
        drySm.setTime (30.0f, fs);
        wetSm.setTime (30.0f, fs);
        regenSm.setTime (60.0f, fs);
        swellMixSm.setTime (30.0f, fs);
        fadeSm.setTime (8.0f, fs);
        reset();
    }

    void reset()
    {
        core[0].clear();
        core[1].clear();
        shifter.clear();
        regenLp.reset();
        regenHp.reset();
        sendSm.reset (1.0f);
        drySm.reset (1.0f);
        wetSm.reset (0.0f);
        regenSm.reset (0.0f);
        swellMixSm.reset (0.0f);
        fadeSm.reset (1.0f);
        swellGain = 0.0f;
        holdOff = 0;
        snap = true;
    }

    void process (float* L, float* R, int n, const Params& p)
    {
        // switching algorithm: fade out, swap, fade back in
        const int wanted = p.algo == plate ? plate : cathedral;
        float fadeT = 1.0f;

        if (wanted != current)
        {
            fadeT = 0.0f;

            if (fadeSm.z < 0.01f)
            {
                current = wanted;
                core[current].clear();
                shifter.clear();
                fadeT = 1.0f;
            }
        }

        auto& rv = core[current];

        const float decay = clampf (p.decay, 0.0f, 1.0f);
        float rt60 = 0.4f * std::pow (100.0f, decay);
        if (current == cathedral) rt60 *= 1.4f;
        if (decay > 0.985f)       rt60 = 150.0f;          // close to frozen

        const float mod = clampf (p.modulate, 0.0f, 1.0f);

        rv.setDecay (rt60);
        rv.setDamping (1000.0f * std::pow (18.0f, clampf (p.hi, 0.0f, 1.0f)),
                       20.0f   * std::pow (25.0f, 1.0f - clampf (p.lo, 0.0f, 1.0f)));
        rv.setMod (0.4f + 0.9f * mod, 2.2f * std::pow (mod, 1.5f));

        const float comp    = rv.buildUpComp();
        const float wetNorm = 0.8f * std::sqrt (comp);

        float ratio = 1.0f, regenT = 0.0f;

        switch (p.pitch)
        {
            case octDown: ratio = 0.5f;      regenT = 0.80f; break;
            case detune:  ratio = 1.00580f;  regenT = 0.55f; break;   // about +10 cents per pass
            case fifth:   ratio = 1.49831f;  regenT = 0.75f; break;
            case shimmer: ratio = 2.0f;      regenT = 0.85f; break;
            default: break;
        }

        // scale with decay so that every pass round the pitch loop loses a little
        regenT *= comp;

        float dryT, wetT;
        mixGains (clampf (p.mix, 0.0f, 1.0f), dryT, wetT);
        if (! p.on) dryT = 1.0f;                       // trails
        const float sendT  = p.on ? 1.0f : 0.0f;
        const float swellT = p.swell ? 1.0f : 0.0f;

        if (snap)
        {
            snap = false;
            sendSm.reset (sendT);
            drySm.reset (dryT);
            wetSm.reset (wetT);
            swellMixSm.reset (swellT);
        }

        const float swellUp   = 1.0f / (0.45f * fs);
        const float swellDown = 1.0f / (0.10f * fs);

        for (int i = 0; i < n; ++i)
        {
            const float inL = L[i], inR = R[i];
            const float mono = 0.5f * (inL + inR);

            // auto swell: every new attack fades the reverb input in from nothing
            const float eF = envFast.process (mono);
            const float eS = envSlow.process (mono);

            if (holdOff > 0) --holdOff;

            if (eF > 0.004f && eF > 2.0f * eS && holdOff == 0)
            {
                swellGain *= 0.05f;
                holdOff = (int) (0.12f * fs);
            }

            if (eF > 0.002f) swellGain = std::min (1.0f, swellGain + swellUp);
            else             swellGain = std::max (0.0f, swellGain - swellDown);

            const float sw   = lerpf (1.0f, swellGain * swellGain, swellMixSm.process (swellT));
            const float send = sendSm.process (sendT) * sw;

            // intra-tank pitch regeneration
            const float regen = regenSm.process (regenT);
            float fb = 0.0f;

            if (regen > 1.0e-4f)
            {
                const float sh = shifter.process (rv.tankMono(), ratio);
                fb = std::tanh (regenHp.process (regenLp.process (sh)) * regen);
            }

            float wl, wr;
            rv.process (inL * send, inR * send, fb, wl, wr);

            const float wetG = wetSm.process (wetT) * wetNorm * fadeSm.process (fadeT);
            const float dryG = drySm.process (dryT);

            L[i] = inL * dryG + wl * wetG;
            R[i] = inR * dryG + wr * wetG;
        }
    }

private:
    float fs = 48000.0f;
    ReverbCore core[2];
    PitchShifter shifter;
    LP1 regenLp;
    HP1 regenHp;
    EnvFollower envFast, envSlow;
    Smooth sendSm, drySm, wetSm, regenSm, swellMixSm, fadeSm;
    float swellGain = 0.0f;
    int holdOff = 0, current = cathedral;
    bool snap = true;
};

} // namespace dw
