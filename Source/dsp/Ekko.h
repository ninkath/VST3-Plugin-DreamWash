// DreamWash - EKKO: stereo tape-style echo with wow and tape flange
#pragma once

#include "Common.h"

namespace dw
{

class Ekko
{
public:
    enum Mode { single = 0, dual, pingPong };

    struct Params
    {
        bool  on       = true;
        float timeMs   = 420.0f;  // 40..1500
        float feedback = 0.45f;   // 0..1.1 (above 1 the repeats run away, tape saturation holds them)
        float blend    = 0.4f;    // 0..1
        float rateHz   = 0.5f;    // 0.05..8
        float depth    = 0.3f;    // 0..1
        float tone     = 0.6f;    // 0..1
        int   mode     = dual;
    };

    void prepare (float sampleRate)
    {
        fs = sampleRate;

        for (int c = 0; c < 2; ++c)
        {
            line[c].prepare ((int) (1.62f * fs));
            flange[c].prepare ((int) (0.02f * fs));
            timeSm[c].setTime (140.0f, fs);
            hp[c].setCutoff (110.0f, fs);
        }

        sendSm.setTime (25.0f, fs);
        drySm.setTime (30.0f, fs);
        wetSm.setTime (30.0f, fs);
        reset();
    }

    void reset()
    {
        for (int c = 0; c < 2; ++c)
        {
            line[c].clear();
            flange[c].clear();
            lp[c].reset();
            hp[c].reset();
            timeSm[c].reset (0.42f * fs);
        }

        wow.phase = 0.0f;
        slow.phase = 0.0f;
        sendSm.reset (1.0f);
        drySm.reset (1.0f);
        wetSm.reset (0.0f);
        snap = true;
    }

    void process (float* L, float* R, int n, const Params& p)
    {
        const float timeS = clampf (p.timeMs, 20.0f, 1500.0f) * 0.001f * fs;
        const float tT[2] = { timeS, p.mode == dual ? timeS * 0.75f : timeS };

        const float rate  = clampf (p.rateHz, 0.02f, 10.0f);
        const float depth = clampf (p.depth, 0.0f, 1.0f);
        const float fbk   = clampf (p.feedback, 0.0f, 1.1f);

        // wow depth is set so that the pitch wobble tops out around a third of a semitone
        const float wowDepth = depth * std::min (0.004f, 0.017f / (kTwoPi * rate)) * fs;

        wow.setRate (rate, fs);
        slow.setRate (0.11f + rate * 0.07f, fs);

        const float toneHz = 900.0f * std::pow (14.0f, clampf (p.tone, 0.0f, 1.0f));
        lp[0].setCutoff (toneHz, fs);
        lp[1].setCutoff (toneHz, fs);

        const float flAmt  = 0.65f * depth;
        const float flNorm = 1.0f / (1.0f + 0.5f * flAmt);
        const float flBase = 0.0016f * fs, flSwing = 0.0012f * fs;

        float dryT, wetT;
        mixGains (clampf (p.blend, 0.0f, 1.0f), dryT, wetT);
        if (! p.on) dryT = 1.0f;                       // trails: the echoes ring out
        const float sendT = p.on ? 1.0f : 0.0f;

        if (snap)
        {
            snap = false;
            sendSm.reset (sendT);
            drySm.reset (dryT);
            wetSm.reset (wetT);
            timeSm[0].reset (tT[0]);
            timeSm[1].reset (tT[1]);
        }

        for (int i = 0; i < n; ++i)
        {
            const float in[2] = { L[i], R[i] };
            const float send  = sendSm.process (sendT);
            const float dryG  = drySm.process (dryT);
            const float wetG  = wetSm.process (wetT);

            const float m[2] = { wow.sine(), wow.sine (0.25f) };
            const float fm   = slow.sine();
            wow.advance();
            slow.advance();

            float y[2], fb[2];

            for (int c = 0; c < 2; ++c)
            {
                const float d = std::max (3.0f, timeSm[c].process (tT[c]) + wowDepth * m[c]);
                y[c]  = hp[c].process (lp[c].process (line[c].readCubic (d)));
                fb[c] = std::tanh (y[c] * fbk);
            }

            switch (p.mode)
            {
                case pingPong:
                    line[0].write (0.5f * (in[0] + in[1]) * send + fb[1]);
                    line[1].write (fb[0]);
                    break;

                case dual:
                    line[0].write (in[0] * send + 0.75f * fb[0] + 0.25f * fb[1]);
                    line[1].write (in[1] * send + 0.75f * fb[1] + 0.25f * fb[0]);
                    break;

                default:
                    line[0].write (in[0] * send + fb[0]);
                    line[1].write (in[1] * send + fb[1]);
                    break;
            }

            // tape flange on the repeats only
            float out[2];

            for (int c = 0; c < 2; ++c)
            {
                const float fd = flBase + flSwing * (c == 0 ? fm : -fm);
                const float fl = flange[c].read (std::max (1.0f, fd));
                flange[c].write (y[c]);
                out[c] = (y[c] + flAmt * fl) * flNorm;
            }

            L[i] = in[0] * dryG + out[0] * wetG;
            R[i] = in[1] * dryG + out[1] * wetG;
        }
    }

private:
    float fs = 48000.0f;
    DelayLine line[2], flange[2];
    LP1 lp[2];
    HP1 hp[2];
    LFO wow, slow;
    Smooth timeSm[2], sendSm, drySm, wetSm;
    bool snap = true;
};

} // namespace dw
