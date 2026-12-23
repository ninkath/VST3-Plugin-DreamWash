// DreamWash - NORDLYS: delay and reverb that react to picking dynamics
#pragma once

#include "Common.h"
#include "ReverbCore.h"

namespace dw
{

class Nordlys
{
public:
    enum DelayMode  { dMod = 0, dSampleHold, dOctave };
    enum ReverbMode { rMod = 0, rLowpass, rHighpass };
    enum Order      { delayFirst = 0, reverbFirst };

    struct Params
    {
        bool  on       = true;

        float dTimeMs  = 180.0f;  // 40..1500
        float dRepeats = 0.3f;    // 0..1.05
        float dSens    = 0.3f;    // 0..1
        float dMix     = 0.3f;    // 0..1
        int   dMode    = dMod;
        int   subdiv   = 0;       // 0 = 1/4, 1 = dotted 1/8, 2 = 1/8

        float rDecay   = 0.4f;    // 0..1
        float rDamp    = 0.4f;    // 0..1
        float rSens    = 0.3f;    // 0..1
        float rMix     = 0.2f;    // 0..1
        int   rMode    = rMod;

        int   order    = delayFirst;
    };

    void prepare (float sampleRate)
    {
        fs = sampleRate;

        static const ReverbCore::Tuning tuning {
            { 29.7f, 34.3f, 39.1f, 44.9f, 51.7f, 58.1f, 66.7f, 73.9f },
            { 6.1f, 4.3f, 6.9f, 4.9f },
            0.65f
        };

        core.prepare (fs, tuning);
        core.setPreDelayMs (8.0f);

        for (int c = 0; c < 2; ++c)
        {
            line[c].prepare ((int) (1.6f * fs));
            fbLp[c].setCutoff (6500.0f, fs);
            fbHp[c].setCutoff (90.0f, fs);
        }

        shifter.prepare (fs, 60.0f);
        octLp.setCutoff (7000.0f, fs);

        envFast.prepare (fs, 3.0f, 220.0f);
        envSlow.prepare (fs, 12.0f, 550.0f);

        timeSm.setTime (120.0f, fs);
        sendSm.setTime (25.0f, fs);
        octSm.setTime (60.0f, fs);
        cutSm.setTime (6.0f, fs);
        for (auto* s : { &dDrySm, &dWetSm, &rDrySm, &rWetSm }) s->setTime (30.0f, fs);

        delayLfo.setRate (0.63f, fs);
        reset();
    }

    void reset()
    {
        core.clear();

        for (int c = 0; c < 2; ++c)
        {
            line[c].clear();
            fbLp[c].reset();
            fbHp[c].reset();
            shFilter[c].reset();
            dynFilter[c].reset();
        }

        shifter.clear();
        octLp.reset();
        timeSm.reset (0.18f * fs);
        sendSm.reset (1.0f);
        octSm.reset (0.0f);
        cutSm.reset (4000.0f);
        dDrySm.reset (1.0f); dWetSm.reset (0.0f);
        rDrySm.reset (1.0f); rWetSm.reset (0.0f);
        shCounter = 0;
        shTarget = 2000.0f;
        ctrl = 0;
        snap = true;
    }

    void process (float* L, float* R, int n, const Params& p)
    {
        static const float subMul[3] = { 1.0f, 0.75f, 0.5f };

        const float timeT = clampf (p.dTimeMs * subMul[clampi (p.subdiv)], 20.0f, 1500.0f) * 0.001f * fs;
        const float reps  = clampf (p.dRepeats, 0.0f, 1.05f);
        const float dSens = clampf (p.dSens, 0.0f, 1.0f);
        const float rSens = clampf (p.rSens, 0.0f, 1.0f);

        const float rt60 = 0.3f * std::pow (80.0f, clampf (p.rDecay, 0.0f, 1.0f));
        core.setDecay (rt60);
        core.setDamping (14000.0f * std::pow (0.1f, clampf (p.rDamp, 0.0f, 1.0f)), 45.0f);
        const float revNorm = 0.8f * std::sqrt (core.buildUpComp());

        float dDryT, dWetT, rDryT, rWetT;
        mixGains (clampf (p.dMix, 0.0f, 1.0f), dDryT, dWetT);
        mixGains (clampf (p.rMix, 0.0f, 1.0f), rDryT, rWetT);
        if (! p.on) dDryT = rDryT = 1.0f;
        const float sendT = p.on ? 1.0f : 0.0f;

        if (snap)
        {
            snap = false;
            sendSm.reset (sendT);
            timeSm.reset (timeT);
            dDrySm.reset (dDryT); dWetSm.reset (dWetT);
            rDrySm.reset (rDryT); rWetSm.reset (rWetT);
        }

        const int shPeriod = (int) clampf (timeT * 0.25f, 0.05f * fs, 0.5f * fs);

        for (int i = 0; i < n; ++i)
        {
            float x[2] = { L[i], R[i] };

            // picking dynamics, roughly normalised for a guitar DI level
            const float mono = 0.5f * (x[0] + x[1]);
            const float eF = std::min (1.0f, envFast.process (mono) * 4.0f);
            const float eS = std::min (1.0f, envSlow.process (mono) * 4.0f);

            const float send = sendSm.process (sendT);
            st.dDry = dDrySm.process (dDryT);  st.dWet = dWetSm.process (dWetT);
            st.rDry = rDrySm.process (rDryT);  st.rWet = rWetSm.process (rWetT);

            if (p.order == delayFirst)
            {
                delayStage (x, p, send, timeT, reps, dSens, eF, eS, shPeriod);
                reverbStage (x, p, send, rSens, eS, revNorm);
            }
            else
            {
                reverbStage (x, p, send, rSens, eS, revNorm);
                delayStage (x, p, send, timeT, reps, dSens, eF, eS, shPeriod);
            }

            L[i] = x[0];
            R[i] = x[1];
            ctrl = (ctrl + 1) & 7;
        }
    }

private:
    static int clampi (int v) { return v < 0 ? 0 : (v > 2 ? 2 : v); }

    void delayStage (float* x, const Params& p, float send, float timeT, float reps,
                     float sens, float eF, float eS, int shPeriod)
    {
        const float t = timeSm.process (timeT);
        float mod = 0.0f;

        if (p.dMode == dMod)
        {
            // tape-like sway: barely there when played softly, pitch bends when hit hard
            mod = (0.08f + 1.7f * sens * eS) * 0.003f * fs * delayLfo.sine();
            delayLfo.advance();
        }

        float y[2], fb[2];

        for (int c = 0; c < 2; ++c)
        {
            const float d = std::max (3.0f, t + (c == 0 ? mod : -mod));
            y[c]  = line[c].readCubic (d);
            fb[c] = std::tanh (fbHp[c].process (fbLp[c].process (y[c])) * reps);
        }

        float in[2] = { x[0] * send, x[1] * send };
        float wet[2] = { y[0], y[1] };

        if (p.dMode == dSampleHold)
        {
            // a stepped, sequencer-like filter in front of the delay line
            if (--shCounter <= 0)
            {
                shCounter = shPeriod;
                shTarget  = 220.0f * std::pow (2.0f, rng.next01() * 4.6f);
            }

            const float amount = clampf (0.2f + 1.7f * sens * eS, 0.0f, 1.0f);
            const float cut    = cutSm.process (5000.0f * std::pow (shTarget / 5000.0f, amount));

            if (ctrl == 0)
                for (auto& f : shFilter) f.set (cut, 0.8f + 5.0f * amount, fs);

            for (int c = 0; c < 2; ++c)
            {
                float lp, bp, hp;
                shFilter[c].process (in[c], lp, bp, hp);
                in[c] = lp;
            }
        }
        else if (p.dMode == dOctave)
        {
            // a high octave blooms as the note dies away
            const float gate = (1.0f - eF) * (1.0f - eF);
            const float g    = octSm.process (sens * gate);
            const float oct  = octLp.process (shifter.process (0.5f * (y[0] + y[1]), 2.0f)) * g * 1.3f;

            wet[0] += oct;
            wet[1] += oct;
            fb[0]  += 0.22f * oct * reps;
            fb[1]  += 0.22f * oct * reps;
        }

        line[0].write (in[0] + fb[0]);
        line[1].write (in[1] + fb[1]);

        x[0] = x[0] * st.dDry + wet[0] * st.dWet;
        x[1] = x[1] * st.dDry + wet[1] * st.dWet;
    }

    void reverbStage (float* x, const Params& p, float send, float sens, float eS, float norm)
    {
        if (ctrl == 0)
        {
            core.setMod (0.8f, p.rMode == rMod ? 0.25f + 2.6f * sens * eS : 0.15f);

            if (p.rMode == rLowpass)
            {
                // the harder you pick, the more the lowpass opens
                const float open = clampf ((1.0f - sens) + eS * sens * 2.2f, 0.0f, 1.0f);
                for (auto& f : dynFilter) f.set (500.0f * std::pow (28.0f, open), 0.9f, fs);
            }
            else if (p.rMode == rHighpass)
            {
                // the harder you pick, the more low end is cut
                const float amt = clampf (eS * sens * 2.2f, 0.0f, 1.0f);
                for (auto& f : dynFilter) f.set (40.0f * std::pow (40.0f, amt), 0.8f, fs);
            }
        }

        float w[2];
        core.process (x[0] * send, x[1] * send, 0.0f, w[0], w[1]);

        if (p.rMode != rMod)
        {
            for (int c = 0; c < 2; ++c)
            {
                float lp, bp, hp;
                dynFilter[c].process (w[c], lp, bp, hp);
                w[c] = p.rMode == rLowpass ? lp : hp;
            }
        }

        x[0] = x[0] * st.rDry + w[0] * norm * st.rWet;
        x[1] = x[1] * st.rDry + w[1] * norm * st.rWet;
    }

    struct Gains { float dDry = 1, dWet = 0, rDry = 1, rWet = 0; } st;

    float fs = 48000.0f;
    ReverbCore core;
    DelayLine line[2];
    LP1 fbLp[2], octLp;
    HP1 fbHp[2];
    SVF shFilter[2], dynFilter[2];
    PitchShifter shifter;
    EnvFollower envFast, envSlow;
    LFO delayLfo;
    Rng rng;
    Smooth timeSm, sendSm, octSm, cutSm, dDrySm, dWetSm, rDrySm, rWetSm;
    int shCounter = 0, ctrl = 0;
    float shTarget = 2000.0f;
    bool snap = true;
};

} // namespace dw
