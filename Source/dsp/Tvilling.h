// DreamWash - TVILLING: two modulations running in parallel
#pragma once

#include "Common.h"

namespace dw
{

class Tvilling
{
public:
    enum Primary   { primTremolo = 0, primChorus, primPhaser };
    enum Secondary { secTremolo = 0, secChorus };

    struct Params
    {
        bool  on        = true;
        float depth     = 0.5f;   // 0..1
        float rateHz    = 0.6f;   // 0.05..10
        float regen     = 0.2f;   // 0..1
        float mix       = 0.5f;   // 0..1
        float secondary = 0.3f;   // 0..1, one knob moves volume, rate, depth and delay offset
        int   primary   = primChorus;
        int   secMode   = secChorus;
    };

    void prepare (float sampleRate)
    {
        fs = sampleRate;

        for (int c = 0; c < 2; ++c)
        {
            chorus[c].prepare ((int) (0.03f * fs));
            second[c].prepare ((int) (0.2f * fs));
        }

        onSm.setTime (20.0f, fs);
        mixSm.setTime (30.0f, fs);
        volSm.setTime (40.0f, fs);
        offSm.setTime (180.0f, fs);
        depSm.setTime (30.0f, fs);
        reset();
    }

    void reset()
    {
        for (int c = 0; c < 2; ++c)
        {
            chorus[c].clear();
            second[c].clear();
            phFb[c] = 0.0f;
            for (int s = 0; s < kStages; ++s) apZ[c][s] = 0.0f;
        }

        ph1 = ph2 = 0.0f;
        onSm.reset (1.0f);
        mixSm.reset (0.5f);
        volSm.reset (0.0f);
        offSm.reset (1.0f);
        depSm.reset (0.5f);
        snap = true;
    }

    void process (float* L, float* R, int n, const Params& p)
    {
        const float rate   = clampf (p.rateHz, 0.02f, 12.0f);
        const float inc1   = rate / fs;
        const float regen  = clampf (p.regen, 0.0f, 1.0f);
        const float s      = clampf (p.secondary, 0.0f, 1.0f);

        // primary chorus depth shrinks as the rate goes up so it never turns seasick
        const float chDepth  = std::min (4.5f, 2.2f / std::pow (rate, 0.7f)) * 0.001f * fs;
        const float chCentre = 9.0f * 0.001f * fs;

        // tremolo: regen hardens the waveform from sine towards square
        const float tk     = 1.0f + regen * 10.0f;
        const float tkNorm = 1.0f / std::tanh (tk);

        // secondary voice: everything hangs off the one knob
        const float volT    = std::min (1.0f, 5.0f * s);
        const float rate2   = 0.25f + 5.5f * s;
        const float depth2  = std::min (1.0f, 1.8f * s);
        const float offsetT = (1.0f + 140.0f * s * s * s * s) * 0.001f * fs;
        const float ch2Centre = 7.0f * 0.001f * fs;
        const float ch2Depth  = 2.5f * 0.001f * fs * depth2;

        const float onT = p.on ? 1.0f : 0.0f;

        if (snap)
        {
            snap = false;
            onSm.reset (onT);
            mixSm.reset (clampf (p.mix, 0.0f, 1.0f));
            volSm.reset (volT);
            offSm.reset (offsetT);
            depSm.reset (clampf (p.depth, 0.0f, 1.0f));
        }

        for (int i = 0; i < n; ++i)
        {
            const float in[2] = { L[i], R[i] };
            const float depth = depSm.process (clampf (p.depth, 0.0f, 1.0f));

            ph1 += inc1;
            if (ph1 >= 1.0f) ph1 -= 1.0f;

            const float lfo[2] = { std::sin (kTwoPi * ph1), std::sin (kTwoPi * (ph1 + 0.25f)) };

            float prim[2];

            if (p.primary == primChorus)
            {
                for (int c = 0; c < 2; ++c)
                {
                    const float y = chorus[c].readCubic (chCentre + chDepth * depth * lfo[c]);
                    chorus[c].write (in[c] + std::tanh (y * regen * 0.75f));
                    prim[c] = y;
                }
            }
            else if (p.primary == primTremolo)
            {
                const float shaped = std::tanh (tk * lfo[0]) * tkNorm;
                const float g = 1.0f - depth * 0.5f * (1.0f - shaped);

                for (int c = 0; c < 2; ++c)
                {
                    chorus[c].write (in[c]);
                    prim[c] = in[c] * g;
                }
            }
            else
            {
                for (int c = 0; c < 2; ++c)
                {
                    const float hz = 280.0f * std::pow (2.0f, (0.5f + 0.5f * lfo[c]) * (0.4f + depth * 3.0f));
                    const float t  = std::tan (kPi * std::min (hz, fs * 0.45f) / fs);
                    const float a  = (t - 1.0f) / (t + 1.0f);

                    float x = in[c] + std::tanh (phFb[c] * regen * 0.85f);

                    for (int st = 0; st < kStages; ++st)
                    {
                        const float y = a * x + apZ[c][st];
                        apZ[c][st] = x - a * y;
                        x = y;
                    }

                    phFb[c] = x;
                    chorus[c].write (in[c]);
                    prim[c] = x;
                }
            }

            // secondary: its rate is pushed and pulled by the primary LFO
            const float vol    = volSm.process (volT);
            const float offset = offSm.process (offsetT);

            ph2 += rate2 * (1.0f + 0.8f * std::abs (lfo[0])) / fs;
            if (ph2 >= 1.0f) ph2 -= 1.0f;

            const float s2 = std::sin (kTwoPi * ph2);
            const float c2 = std::cos (kTwoPi * ph2);

            float sec[2];

            if (p.secMode == secChorus)
            {
                sec[0] = second[0].readCubic (offset + ch2Centre + ch2Depth * s2);
                sec[1] = second[1].readCubic (offset + ch2Centre - ch2Depth * s2);
            }
            else
            {
                sec[0] = second[0].read (offset + 1.0f) * (1.0f - depth2 * 0.5f * (1.0f - s2));
                sec[1] = second[1].read (offset + 1.0f) * (1.0f - depth2 * 0.5f * (1.0f - c2));
            }

            second[0].write (in[0]);
            second[1].write (in[1]);

            const float wetNorm = 1.0f / (1.0f + 0.45f * vol);
            const float m = mixSm.process (clampf (p.mix, 0.0f, 1.0f)) * onSm.process (onT);

            L[i] = in[0] * (1.0f - m) + (prim[0] + vol * sec[0]) * wetNorm * m;
            R[i] = in[1] * (1.0f - m) + (prim[1] + vol * sec[1]) * wetNorm * m;
        }
    }

private:
    static constexpr int kStages = 6;

    float fs = 48000.0f;
    DelayLine chorus[2], second[2];
    float apZ[2][kStages] {};
    float phFb[2] {};
    float ph1 = 0.0f, ph2 = 0.0f;
    Smooth onSm, mixSm, volSm, offSm, depSm;
    bool snap = true;
};

} // namespace dw
