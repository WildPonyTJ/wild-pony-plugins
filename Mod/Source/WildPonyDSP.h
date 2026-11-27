#pragma once
#include <cmath>
#include <vector>
#include <algorithm>

// The Wild Pony sound engine: BBD-style pitch vibrato into a stereo chorus/flanger.
// Ported 1:1 from the browser prototype so presets sound the same.
struct WildPonyParams
{
    bool  vbOn = true, vbLatch = true, vbHold = false;
    float vbRate = 5.5f, vbDepth = 0.45f, vbRise = 0.0f;
    bool  chOn = true;
    int   chMode = 0;                 // 0 chorus, 1 flanger, 2 pitch mod
    float chSpeed = 0.8f, chWidth = 0.6f, chDelay = 0.4f, chInt = 0.3f;
};

class WildPonyDSP
{
public:
    void prepare (double sampleRate)
    {
        sr = sampleRate;
        int n = 1;
        while (n < (int) (sr * 0.06)) n <<= 1;          // 60 ms is plenty at any rate
        size = n; mask = n - 1;
        vbBuf.assign ((size_t) size, 0.0f);
        chBuf.assign ((size_t) size, 0.0f);
        reset();
    }

    void reset()
    {
        std::fill (vbBuf.begin(), vbBuf.end(), 0.0f);
        std::fill (chBuf.begin(), chBuf.end(), 0.0f);
        w = 0; vbPh = chPh = 0.0; env = 0.0f; lp = 0.0f; fb = 0.0f;
        vbX = vbActive (current) ? 1.0f : 0.0f;
        chX = current.chOn ? 1.0f : 0.0f;
    }

    void setParams (const WildPonyParams& p) { current = p; }

    void process (const float* inL, const float* inR, float* outL, float* outR, int n)
    {
        const auto& p = current;
        const double TWO = 6.283185307179586;
        const float msS = (float) (sr / 1000.0);
        const bool active = vbActive (p);
        const float riseInc = p.vbRise < 0.01f ? 1.0f : (float) (1.0 / (p.vbRise * sr));
        const float fallInc = (float) (1.0 / (0.04 * sr));
        const float vbXT = active ? 1.0f : 0.0f, chXT = p.chOn ? 1.0f : 0.0f;
        const float xInc = (float) (1.0 / (0.012 * sr));
        const double vbIncr = TWO * p.vbRate / sr, chIncr = TWO * p.chSpeed / sr;
        const float vbSwing = 6.5f * p.vbDepth * msS, vbBase = 1.2f * msS;
        const float lpC = 1.0f - std::pow (0.45f, (float) (48000.0 / sr));   // same tone at any sample rate

        float base, sweep, fbAmt;
        if (p.chMode == 1) { base = (0.25f + p.chDelay * 4.5f) * msS; sweep = base * 0.92f * p.chWidth; fbAmt = p.chInt * 0.88f; }
        else               { base = (3.0f + p.chDelay * 18.0f) * msS; sweep = (0.3f + p.chWidth * 6.0f) * msS; fbAmt = p.chInt * 0.35f; }
        if (sweep > base - 2.0f) sweep = base - 2.0f;
        const float wetGain = p.chMode == 1 ? 0.75f / (1.0f + fbAmt) : 0.75f;

        for (int s = 0; s < n; ++s)
        {
            const float x = ((inL ? inL[s] : 0.0f) + (inR ? inR[s] : (inL ? inL[s] : 0.0f))) * 0.5f;

            // Side A: pitch vibrato, 100% wet
            env += active ? std::min (riseInc, 1.0f - env) : -std::min (fallInc, env);
            vbX += step (vbX, vbXT, xInc);
            vbPh += vbIncr; if (vbPh > TWO) vbPh -= TWO;
            vbBuf[(size_t) w] = x;
            float v = read (vbBuf, vbBase + vbSwing * env * (0.5f + 0.5f * (float) std::sin (vbPh)));
            lp += lpC * (v - lp);
            v = std::tanh (lp * 1.15f) / 1.15f;
            const float a = x + (v - x) * vbX;

            // Side B: stereo chorus / flanger / pitch mod, L and R swept in opposite phase
            chX += step (chX, chXT, xInc);
            chPh += chIncr; if (chPh > TWO) chPh -= TWO;
            chBuf[(size_t) w] = a + fb * fbAmt;
            const float sn = (float) std::sin (chPh);
            const float tl = read (chBuf, base + sweep * sn), tr = read (chBuf, base - sweep * sn);
            fb = (tl + tr) * 0.5f;
            float wl, wr;
            if (p.chMode == 2) { wl = tl; wr = tr; }
            else { wl = (a + tl) * wetGain; wr = (a + tr) * wetGain; }
            w = (w + 1) & mask;

            outL[s] = a + (wl - a) * chX;
            if (outR) outR[s] = a + (wr - a) * chX;
        }
    }

private:
    static bool vbActive (const WildPonyParams& p) { return p.vbOn && (p.vbLatch || p.vbHold); }
    static float step (float cur, float target, float inc) { float d = target - cur; return d > 0 ? std::min (inc, d) : -std::min (inc, -d); }

    float read (const std::vector<float>& b, float d) const
    {
        const float pos = (float) w - d;
        const int i = (int) std::floor (pos);
        const float f = pos - (float) i;
        const float y0 = b[(size_t) ((i - 1) & mask)], y1 = b[(size_t) (i & mask)], y2 = b[(size_t) ((i + 1) & mask)], y3 = b[(size_t) ((i + 2) & mask)];
        return y1 + 0.5f * f * (y2 - y0 + f * (2.0f * y0 - 5.0f * y1 + 4.0f * y2 - y3 + f * (3.0f * (y1 - y2) + y3 - y0)));
    }

    double sr = 48000.0, vbPh = 0.0, chPh = 0.0;
    int size = 4096, mask = 4095, w = 0;
    std::vector<float> vbBuf, chBuf;
    float env = 0.0f, vbX = 1.0f, chX = 1.0f, lp = 0.0f, fb = 0.0f;
    WildPonyParams current;
};
