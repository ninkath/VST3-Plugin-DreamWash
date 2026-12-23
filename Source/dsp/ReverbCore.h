// DreamWash - 8-line feedback delay network reverb, shared by NATT and NORDLYS
#pragma once

#include "Common.h"

namespace dw
{

class ReverbCore
{
public:
    struct Tuning
    {
        float lineMs[8];
        float apMs[4];
        float apCoef;
    };

    void prepare (float sampleRate, const Tuning& t)
    {
        fs = sampleRate;
        apCoef = t.apCoef;

        const int modRoom = (int) (0.005f * fs) + 8;
        float sum = 0.0f;

        for (int i = 0; i < 8; ++i)
        {
            len[i] = t.lineMs[i] * 0.001f * fs;
            sum += len[i];
            lines[i].prepare ((int) len[i] + modRoom);
        }

        meanLen = sum / 8.0f;

        for (int i = 0; i < 4; ++i)
            ap[i].prepare ((int) (t.apMs[i] * 0.001f * fs));

        maxPre = (int) (0.2f * fs);
        preL.prepare (maxPre + 4);
        preR.prepare (maxPre + 4);

        lfoA.phase = 0.0f;
        lfoB.phase = 0.37f;

        setDecay (2.0f);
        setDamping (6000.0f, 40.0f);
        setMod (0.5f, 0.3f);
        setPreDelayMs (0.0f);
        clear();
    }

    void clear()
    {
        for (auto& l : lines) l.clear();
        for (auto& a : ap)    a.clear();
        for (auto& f : hi)    f.reset();
        for (auto& f : lo)    f.reset();
        preL.clear();
        preR.clear();
        tank = 0.0f;
    }

    /** RT60 in seconds. */
    void setDecay (float rt60)
    {
        rt60 = std::max (0.05f, rt60);
        for (int i = 0; i < 8; ++i)
            gain[i] = std::pow (10.0f, -3.0f * len[i] / (rt60 * fs));

        meanGain = std::pow (10.0f, -3.0f * meanLen / (rt60 * fs));
    }

    /** In-loop damping: highs above hiHz and lows below loHz die faster. */
    void setDamping (float hiHz, float loHz)
    {
        for (auto& f : hi) f.setCutoff (hiHz, fs);
        for (auto& f : lo) f.setCutoff (loHz, fs);
    }

    void setMod (float rateHz, float depthMs)
    {
        lfoA.setRate (rateHz, fs);
        lfoB.setRate (rateHz * 0.817f, fs);
        modDepth = clampf (depthMs, 0.0f, 4.0f) * 0.001f * fs;
    }

    void setPreDelayMs (float ms)
    {
        pre = std::max (1, std::min (maxPre, (int) (ms * 0.001f * fs)));
    }

    /** sqrt(1 - g^2): how much a sustained signal builds up in the tank.
        Used to keep wet level and pitch feedback under control at long decays. */
    float buildUpComp() const { return std::sqrt (std::max (1.0e-4f, 1.0f - meanGain * meanGain)); }

    /** Mono sum of the tank from the previous sample (for pitch regeneration). */
    float tankMono() const { return tank; }

    void process (float inL, float inR, float feedbackIn, float& outL, float& outR)
    {
        // pre-delay
        float xl = preL.at (pre);
        float xr = preR.at (pre);
        preL.write (inL);
        preR.write (inR);

        xl += feedbackIn;
        xr += feedbackIn;

        // input diffusion
        xl = ap[1].process (ap[0].process (xl, apCoef), apCoef);
        xr = ap[3].process (ap[2].process (xr, apCoef), apCoef);

        // read the eight lines, each with its own modulation phase
        float r[8], f[8];

        for (int i = 0; i < 8; ++i)
        {
            const float m = (i & 1) ? lfoB.sine ((float) i * 0.125f)
                                    : lfoA.sine ((float) i * 0.125f);
            r[i] = lines[i].readCubic (len[i] + modDepth * m);
        }

        lfoA.advance();
        lfoB.advance();

        // damping and decay
        for (int i = 0; i < 8; ++i)
        {
            float v = hi[i].process (r[i]);
            v -= lo[i].process (v);
            f[i] = v * gain[i];
        }

        // Hadamard mixing matrix (fast Walsh-Hadamard transform)
        for (int h = 1; h < 8; h <<= 1)
            for (int i = 0; i < 8; i += h << 1)
                for (int j = i; j < i + h; ++j)
                {
                    const float a = f[j], b = f[j + h];
                    f[j]     = a + b;
                    f[j + h] = a - b;
                }

        constexpr float norm = 0.35355339f; // 1 / sqrt(8)

        for (int i = 0; i < 8; ++i)
            lines[i].write (limit (((i & 1) ? xr : xl) + f[i] * norm));

        outL = 0.5f * (r[0] - r[2] + r[4] - r[6]);
        outR = 0.5f * (r[1] - r[3] + r[5] - r[7]);
        tank = 0.35f * (r[0] + r[1] + r[2] + r[3] + r[4] + r[5] + r[6] + r[7]);
    }

private:
    static float limit (float x)
    {
        constexpr float t = 3.0f;
        if (x >  t) return  t + std::tanh (x - t);
        if (x < -t) return -t - std::tanh (-x - t);
        return x;
    }

    float fs = 48000.0f;
    DelayLine lines[8];
    Allpass ap[4];
    DelayLine preL, preR;
    LP1 hi[8], lo[8];
    LFO lfoA, lfoB;

    float len[8] {}, gain[8] {};
    float meanLen = 1.0f, meanGain = 0.5f;
    float apCoef = 0.6f, modDepth = 0.0f, tank = 0.0f;
    int pre = 1, maxPre = 1;
};

} // namespace dw
