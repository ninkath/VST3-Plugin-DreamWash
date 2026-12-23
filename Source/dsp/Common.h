// DreamWash - shared DSP building blocks (plain C++, no JUCE dependency)
#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

namespace dw
{

constexpr float kPi    = 3.14159265358979323846f;
constexpr float kTwoPi = 2.0f * kPi;

inline float clampf (float x, float lo, float hi) { return x < lo ? lo : (x > hi ? hi : x); }
inline float lerpf  (float a, float b, float t)   { return a + (b - a) * t; }

/** Pedal-style mix law: dry and wet are both at unity with the knob at noon. */
inline void mixGains (float mix, float& dry, float& wet)
{
    dry = std::min (1.0f, 2.0f * (1.0f - mix));
    wet = std::min (1.0f, 2.0f * mix);
}

//==============================================================================
/** One-pole smoother for parameters. */
struct Smooth
{
    float z = 0.0f, a = 0.0f;

    void setTime (float ms, float fs) { a = std::exp (-1.0f / (0.001f * ms * fs)); }
    void reset (float v)              { z = v; }
    float process (float target)      { z = target + a * (z - target); return z; }
};

//==============================================================================
struct LP1
{
    float z = 0.0f, a = 1.0f;

    void setCutoff (float hz, float fs) { a = 1.0f - std::exp (-kTwoPi * clampf (hz, 1.0f, fs * 0.45f) / fs); }
    void reset()                        { z = 0.0f; }
    float process (float x)             { z += a * (x - z); return z; }
};

struct HP1
{
    LP1 lp;

    void setCutoff (float hz, float fs) { lp.setCutoff (hz, fs); }
    void reset()                        { lp.reset(); }
    float process (float x)             { return x - lp.process (x); }
};

//==============================================================================
/** State variable filter (TPT form), gives LP / BP / HP at once. */
struct SVF
{
    float ic1 = 0.0f, ic2 = 0.0f;
    float g = 0.1f, k = 1.0f, a1 = 0.0f, a2 = 0.0f, a3 = 0.0f;

    void set (float hz, float q, float fs)
    {
        g  = std::tan (kPi * clampf (hz, 10.0f, fs * 0.45f) / fs);
        k  = 1.0f / std::max (0.1f, q);
        a1 = 1.0f / (1.0f + g * (g + k));
        a2 = g * a1;
        a3 = g * a2;
    }

    void reset() { ic1 = ic2 = 0.0f; }

    void process (float x, float& lp, float& bp, float& hp)
    {
        const float v3 = x - ic2;
        const float v1 = a1 * ic1 + a2 * v3;
        const float v2 = ic2 + a2 * ic1 + a3 * v3;
        ic1 = 2.0f * v1 - ic1;
        ic2 = 2.0f * v2 - ic2;
        lp = v2;
        bp = v1;
        hp = x - k * v1 - v2;
    }
};

//==============================================================================
struct EnvFollower
{
    float env = 0.0f, aAtt = 0.0f, aRel = 0.0f;

    void prepare (float fs, float attackMs, float releaseMs)
    {
        aAtt = std::exp (-1.0f / (0.001f * attackMs * fs));
        aRel = std::exp (-1.0f / (0.001f * releaseMs * fs));
        env  = 0.0f;
    }

    float process (float x)
    {
        x = std::abs (x);
        const float a = x > env ? aAtt : aRel;
        env = x + a * (env - x);
        return env;
    }
};

//==============================================================================
struct LFO
{
    float phase = 0.0f, inc = 0.0f;

    void setRate (float hz, float fs) { inc = hz / fs; }
    void advance()                    { phase += inc; if (phase >= 1.0f) phase -= 1.0f; }
    float sine (float offset = 0.0f) const { return std::sin (kTwoPi * (phase + offset)); }
};

//==============================================================================
struct Rng
{
    uint32_t s = 0x9E3779B9u;

    float next01()
    {
        s ^= s << 13; s ^= s >> 17; s ^= s << 5;
        return (float) (s & 0xFFFFFFu) / (float) 0x1000000u;
    }
};

//==============================================================================
/** Power-of-two circular delay line. Convention: read first, then write.
    A delay of d means "the sample written d calls ago" (d >= 1). */
class DelayLine
{
public:
    void prepare (int maxDelaySamples)
    {
        int size = 16;
        while (size < maxDelaySamples + 8) size <<= 1;
        buf.assign ((size_t) size, 0.0f);
        mask = size - 1;
        w = 0;
    }

    void clear() { std::fill (buf.begin(), buf.end(), 0.0f); }

    void write (float x)
    {
        buf[(size_t) w] = x;
        w = (w + 1) & mask;
    }

    float at (int d) const { return buf[(size_t) ((w - d) & mask)]; }

    /** Linear interpolation, d >= 1. */
    float read (float d) const
    {
        const int   i = (int) d;
        const float f = d - (float) i;
        const float a = at (i), b = at (i + 1);
        return a + f * (b - a);
    }

    /** Cubic (Hermite) interpolation, d >= 2. */
    float readCubic (float d) const
    {
        const int   i = (int) d;
        const float f = d - (float) i;
        const float y0 = at (i - 1), y1 = at (i), y2 = at (i + 1), y3 = at (i + 2);
        const float c1 = 0.5f * (y2 - y0);
        const float c2 = y0 - 2.5f * y1 + 2.0f * y2 - 0.5f * y3;
        const float c3 = 0.5f * (y3 - y0) + 1.5f * (y1 - y2);
        return ((c3 * f + c2) * f + c1) * f + y1;
    }

    int capacity() const { return mask - 4; }

private:
    std::vector<float> buf;
    int mask = 0, w = 0;
};

//==============================================================================
/** Schroeder allpass used for diffusion. */
class Allpass
{
public:
    void prepare (int delaySamples)
    {
        len = std::max (1, delaySamples);
        dl.prepare (len + 2);
    }

    void clear() { dl.clear(); }

    float process (float x, float c)
    {
        const float z = dl.at (len);
        const float v = x - c * z;
        dl.write (v);
        return c * v + z;
    }

private:
    DelayLine dl;
    int len = 1;
};

//==============================================================================
/** Two-grain delay-line pitch shifter. Cheap, slightly grainy, which is what
    makes shimmer feedback sound like shimmer. */
class PitchShifter
{
public:
    void prepare (float fs, float windowMs = 70.0f)
    {
        win = windowMs * 0.001f * fs;
        dl.prepare ((int) win + 16);
        phase = 0.0f;
    }

    void clear() { dl.clear(); phase = 0.0f; }

    float process (float x, float ratio)
    {
        dl.write (x);

        phase += (1.0f - ratio) / win;
        phase -= std::floor (phase);

        float p2 = phase + 0.5f;
        if (p2 >= 1.0f) p2 -= 1.0f;

        const float s1 = std::sin (kPi * phase);
        const float s2 = std::sin (kPi * p2);

        return dl.read (phase * win + 2.0f) * s1 * s1
             + dl.read (p2    * win + 2.0f) * s2 * s2;
    }

private:
    DelayLine dl;
    float win = 1.0f, phase = 0.0f;
};

} // namespace dw
