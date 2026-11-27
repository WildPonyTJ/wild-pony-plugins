#pragma once
#include <cmath>
#include <vector>
#include <array>
#include <algorithm>
#include <cstdint>

// Wild Pony - Verb engine (beta 2).
// 8-line feedback delay network with: input diffusion, Gravity swell (rising echo ramp
// in front of the tank), in-loop density allpasses, Motion (sine) + Wander (random drift)
// modulation, darkness + bass-decay crossover, octave-up shimmer, freeze, and a
// Modern / 80s / 70s character stage (lower sample rate + bit depth flavour).
struct VerbParams
{
    float mix = 0.42f, pre = 40.0f, size = 0.75f, decay = 9.0f, damp = 0.5f, bass = 0.5f,
          lowcut = 160.0f, density = 0.5f, mod = 0.35f, wander = 0.4f, gravity = 0.0f,
          shimmer = 0.0f, width = 1.2f;
    int character = 0;          // 0 Modern, 1 80s, 2 70s
    bool freeze = false;
};

class VerbDSP
{
public:
    void prepare (double sampleRate)
    {
        sr = sampleRate;
        const double k = sr / 48000.0;
        preSize = pow2 ((int) (sr * 0.5));
        preL.assign ((size_t) preSize, 0.0f); preR.assign ((size_t) preSize, 0.0f);
        gSize = pow2 ((int) (sr * 1.6));
        gL.assign ((size_t) gSize, 0.0f); gR.assign ((size_t) gSize, 0.0f);
        const int apL[4] = { 142, 107, 379, 277 }, apR[4] = { 151, 113, 367, 283 };
        for (int i = 0; i < 4; ++i) { allL[i].init ((int) std::ceil (apL[i] * k) + 1); allR[i].init ((int) std::ceil (apR[i] * k) + 1); }
        lineSize = pow2 ((int) (sr * 0.9));
        const float apMs[8] = { 4.1f, 5.3f, 6.7f, 7.9f, 9.1f, 10.7f, 12.3f, 13.9f };
        for (int i = 0; i < 8; ++i)
        {
            auto& L = lines[(size_t) i];
            L.buf.assign ((size_t) lineSize, 0.0f);
            L.ap.init ((int) std::round (apMs[i] * sr / 1000.0));
            L.rate = (float) ((0.11 + i * 0.07) * 6.283185307179586 / sr);
        }
        shW = 2 * (int) std::round (2048.0 * k);
        shSize = pow2 (shW * 2);
        sh.assign ((size_t) shSize, 0.0f);
        reset();
        update();
    }

    void reset()
    {
        std::fill (preL.begin(), preL.end(), 0.0f); std::fill (preR.begin(), preR.end(), 0.0f);
        std::fill (gL.begin(), gL.end(), 0.0f); std::fill (gR.begin(), gR.end(), 0.0f);
        for (auto& a : allL) a.clear();
        for (auto& a : allR) a.clear();
        int i = 0;
        for (auto& l : lines) { std::fill (l.buf.begin(), l.buf.end(), 0.0f); l.ap.clear(); l.lp = l.lo = l.wv = l.wt = 0.0f; l.wc = 0; l.ph = 0.7f * (float) i++; }
        std::fill (sh.begin(), sh.end(), 0.0f);
        pw = gw = w = sw = sp = 0; seed = 12345u;
        shOut = shLp = hpL = hpR = inL = inR = a1L = a1R = a2L = a2R = hL = hR = 0.0f; hPh = 0.0f;
    }

    void setParams (const VerbParams& p) { params = p; update(); }

    void process (const float* inLp, const float* inRp, float* outL, float* outR, int n)
    {
        const auto& p = params;
        const bool frz = p.freeze;
        const float wet = std::sin (p.mix * 1.5707963f), dry = std::cos (p.mix * 1.5707963f);
        const float shAmt = p.shimmer * 0.55f, grav = p.gravity;
        const int half = shW / 2, lmask = lineSize - 1, pmask = preSize - 1, gmask = gSize - 1, smask = shSize - 1;
        float v[8], o[8];

        for (int s = 0; s < n; ++s)
        {
            const float xl = inLp ? inLp[s] : 0.0f, xr = inRp ? inRp[s] : xl;
            preL[(size_t) pw] = xl; preR[(size_t) pw] = xr;
            const int rp = (pw - preN) & pmask; pw = (pw + 1) & pmask;
            float dl = preL[(size_t) rp], dr = preR[(size_t) rp];

            if (grav > 0.001f)
            {
                gL[(size_t) gw] = dl; gR[(size_t) gw] = dr;
                float sl = 0.0f, sr2 = 0.0f;
                for (int j = 0; j < 12; ++j) { const int idx = (gw - gTap[j]) & gmask; sl += gL[(size_t) idx] * gGain[j]; sr2 += gR[(size_t) idx] * gGain[j]; }
                gw = (gw + 1) & gmask;
                dl = dl * (1.0f - grav) + sl * grav; dr = dr * (1.0f - grav) + sr2 * grav;
            }
            if (charOn) { inL += icC * (dl - inL); inR += icC * (dr - inR); dl = inL; dr = inR; }
            for (auto& a : allL) dl = a.process (dl, 0.7f);
            for (auto& a : allR) dr = a.process (dr, 0.7f);
            if (frz) { dl = 0.0f; dr = 0.0f; }
            const float shIn = shOut * shAmt;

            for (int i = 0; i < 8; ++i)
            {
                auto& L = lines[(size_t) i];
                L.ph += L.rate; if (L.ph > 6.2831853f) L.ph -= 6.2831853f;
                if (--L.wc <= 0) { L.wt = rnd() * 2.0f - 1.0f; L.wc = (int) ((0.4f + rnd()) * (float) sr); }
                L.wv += wS * (L.wt - L.wv);
                const float d = L.len + modD * (1.0f + std::sin (L.ph)) + wanderD * (1.0f + L.wv);
                const float pos = (float) w - d;
                const int fi = (int) std::floor (pos);
                const float fr = pos - (float) fi;
                const float a = L.buf[(size_t) (fi & lmask)], b = L.buf[(size_t) ((fi + 1) & lmask)];
                float x = a + (b - a) * fr;
                if (apG > 0.001f) x = L.ap.process (x, apG);
                o[i] = x;
                if (frz) v[i] = x;
                else
                {
                    L.lo += xC * (x - L.lo);
                    const float hi = x - L.lo;
                    L.lp += dampC * (hi - L.lp);
                    v[i] = L.lo * L.gLow + L.lp * L.gHigh;
                }
            }
            for (int len = 1; len < 8; len <<= 1)
                for (int j = 0; j < 8; j += len << 1)
                    for (int k = j; k < j + len; ++k) { const float a = v[k], b = v[k + len]; v[k] = a + b; v[k + len] = a - b; }
            for (int i = 0; i < 8; ++i)
            {
                float y = v[i] * 0.35355339f + (i < 4 ? dl : dr) * 0.3f + shIn * 0.3f;
                if (y > 1.2f || y < -1.2f) y = std::tanh (y);
                lines[(size_t) i].buf[(size_t) w] = y;
            }
            w = (w + 1) & lmask;

            float wl = (o[0] + o[2] + o[4] + o[6]) * 0.45f, wr = (o[1] + o[3] + o[5] + o[7]) * 0.45f;

            sh[(size_t) sw] = (wl + wr) * 0.5f;
            const int p1 = sp, p2 = (sp + half) % shW;
            const float g1 = std::sin (3.14159265f * (float) p1 / (float) shW), g2 = std::sin (3.14159265f * (float) p2 / (float) shW);
            const float r1 = sh[(size_t) ((sw - (shW - p1)) & smask)], r2 = sh[(size_t) ((sw - (shW - p2)) & smask)];
            sp = (sp + 1) % shW; sw = (sw + 1) & smask;
            shLp += shC * ((r1 * g1 + r2 * g2) * 0.7f - shLp); shOut = shLp;

            const float m = (wl + wr) * 0.5f, sd = (wl - wr) * 0.5f * p.width;
            wl = m + sd; wr = m - sd;
            hpL = hpC * hpL + (1.0f - hpC) * wl; wl -= hpL;
            hpR = hpC * hpR + (1.0f - hpC) * wr; wr -= hpR;

            if (charOn)
            {
                a1L += cC * (wl - a1L); a1R += cC * (wr - a1R);
                hPh += hInc;
                if (hPh >= 1.0f) { hPh -= 1.0f; hL = quant (a1L); hR = quant (a1R); }
                a2L += cC * (hL - a2L); a2R += cC * (hR - a2R);
                wl = a2L; wr = a2R;
            }

            outL[s] = xl * dry + wl * wet;
            if (outR) outR[s] = xr * dry + wr * wet;
        }
    }

private:
    struct Allpass
    {
        std::vector<float> buf; int i = 0;
        void init (int n) { buf.assign ((size_t) std::max (1, n), 0.0f); i = 0; }
        void clear() { std::fill (buf.begin(), buf.end(), 0.0f); i = 0; }
        float process (float x, float g) { const float d = buf[(size_t) i]; const float y = -g * x + d; buf[(size_t) i] = x + g * y; if (++i >= (int) buf.size()) i = 0; return y; }
    };
    struct Line
    {
        std::vector<float> buf; Allpass ap;
        float lp = 0, lo = 0, ph = 0, rate = 0, len = 0, gHigh = 0, gLow = 0, wv = 0, wt = 0;
        int wc = 0;
    };

    static int pow2 (int n) { int p = 1; while (p < n) p <<= 1; return p; }
    float rateFix (float c48) const { return 1.0f - std::pow (1.0f - c48, (float) (48000.0 / sr)); }
    float rnd() { seed = seed * 1664525u + 1013904223u; return (float) seed / 4294967296.0f; }
    float quant (float x) { return bits >= 16 ? x : std::round (x * q + (rnd() - 0.5f) * 0.6f) / q; }

    void update()
    {
        const auto& p = params;
        const float k = (float) (sr / 48000.0);
        const float s = 0.35f + p.size * 2.6f + std::max (0.0f, p.size - 0.75f) * 16.0f;
        const float bassMult = 0.5f * std::pow (4.0f, p.bass);
        modD = p.mod * 14.0f * k;
        wanderD = p.wander * 30.0f * k;
        const float cap = (float) lineSize - modD * 2.0f - wanderD * 2.0f - 8.0f;
        const float ms[8] = { 29.7f, 37.1f, 41.1f, 43.7f, 53.3f, 59.9f, 67.7f, 79.3f };
        for (int i = 0; i < 8; ++i)
        {
            auto& L = lines[(size_t) i];
            L.len = std::min (cap, ms[i] * s * (float) sr / 1000.0f);
            L.gHigh = std::pow (10.0f, -3.0f * L.len / (p.decay * (float) sr));
            L.gLow  = std::pow (10.0f, -3.0f * L.len / (p.decay * bassMult * (float) sr));
        }
        dampC = rateFix (1.0f - p.damp * 0.92f);
        xC = 1.0f - std::exp (-6.2831853f * 250.0f / (float) sr);
        apG = p.density * 0.62f;
        hpC = std::exp (-6.2831853f * p.lowcut / (float) sr);
        preN = std::min (preSize - 1, (int) std::round (p.pre * sr / 1000.0));
        shC = rateFix (0.35f);
        wS = 1.0f / (0.6f * (float) sr);
        const float T = (0.08f + p.gravity * 1.4f) * (float) sr;
        for (int j = 0; j < 12; ++j) { gTap[j] = (int) std::round (T * (float) (j + 1) / 12.0f); gGain[j] = (float) (j + 1) / 78.0f * 3.2f; }

        charOn = p.character > 0;
        if (charOn)
        {
            const float fs    = p.character == 1 ? 34000.0f : 20000.0f;
            const float cut   = p.character == 1 ? 11000.0f : 7000.0f;
            const float inCut = p.character == 1 ? 13000.0f : 8500.0f;
            bits = p.character == 1 ? 16 : 12;
            const float nyq = (float) sr * 0.45f;
            cC  = 1.0f - std::exp (-6.2831853f * std::min (cut, nyq) / (float) sr);
            icC = 1.0f - std::exp (-6.2831853f * std::min (inCut, nyq) / (float) sr);
            hInc = std::min (1.0f, fs / (float) sr);
            q = std::pow (2.0f, (float) (bits - 1));
        }
    }

    double sr = 48000.0;
    VerbParams params;
    std::vector<float> preL, preR, gL, gR, sh;
    int preSize = 1, gSize = 1, lineSize = 1, shSize = 1, shW = 4096;
    int pw = 0, gw = 0, w = 0, sw = 0, sp = 0, preN = 0, bits = 16;
    std::array<Allpass, 4> allL, allR;
    std::array<Line, 8> lines;
    int gTap[12] {};
    float gGain[12] {};
    std::uint32_t seed = 12345u;
    bool charOn = false;
    float dampC = 0.5f, xC = 0.03f, apG = 0.3f, shC = 0.35f, hpC = 0.98f, modD = 0, wanderD = 0, wS = 0;
    float cC = 1, icC = 1, hInc = 1, q = 32768, hPh = 0;
    float shOut = 0, shLp = 0, hpL = 0, hpR = 0, inL = 0, inR = 0, a1L = 0, a1R = 0, a2L = 0, a2R = 0, hL = 0, hR = 0;
};
