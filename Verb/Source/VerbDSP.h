#pragma once
#include <cmath>
#include <vector>
#include <array>
#include <algorithm>

// Wild Pony - Verb engine: diffused 8-line feedback delay network with
// modulation, damping, octave-up shimmer fed back into the tank, and freeze.
// Ported from the Traveler Verb browser prototype.
struct VerbParams
{
    float mix = 0.42f, pre = 40.0f, size = 0.75f, decay = 9.0f, damp = 0.5f,
          lowcut = 160.0f, mod = 0.35f, shimmer = 0.0f, width = 1.2f;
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
        const int apL[4] = { 142, 107, 379, 277 }, apR[4] = { 151, 113, 367, 283 };
        for (int i = 0; i < 4; ++i) { allL[i].init ((int) std::ceil (apL[i] * k) + 1); allR[i].init ((int) std::ceil (apR[i] * k) + 1); }
        lineSize = pow2 ((int) (sr * 0.3));
        for (int i = 0; i < 8; ++i)
        {
            lines[i].buf.assign ((size_t) lineSize, 0.0f);
            lines[i].rate = (float) ((0.11 + i * 0.07) * 6.283185307179586 / sr);
            lines[i].ph = 0.7f * (float) i;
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
        for (auto& a : allL) a.clear();
        for (auto& a : allR) a.clear();
        for (auto& l : lines) { std::fill (l.buf.begin(), l.buf.end(), 0.0f); l.lp = 0.0f; }
        std::fill (sh.begin(), sh.end(), 0.0f);
        pw = w = sw = 0; sp = 0; shOut = shLp = hpL = hpR = 0.0f;
    }

    void setParams (const VerbParams& p) { params = p; update(); }

    void process (const float* inL, const float* inR, float* outL, float* outR, int n)
    {
        const auto& p = params;
        const bool frz = p.freeze;
        const float wet = std::sin (p.mix * 1.5707963f), dry = std::cos (p.mix * 1.5707963f);
        const float shAmt = p.shimmer * 0.55f;
        const int half = shW / 2, lmask = lineSize - 1, pmask = preSize - 1, smask = shSize - 1;
        float v[8], o[8];

        for (int s = 0; s < n; ++s)
        {
            const float xl = inL ? inL[s] : 0.0f, xr = inR ? inR[s] : xl;
            preL[(size_t) pw] = xl; preR[(size_t) pw] = xr;
            const int rp = (pw - preN) & pmask; pw = (pw + 1) & pmask;
            float dl = preL[(size_t) rp], dr = preR[(size_t) rp];
            for (auto& a : allL) dl = a.process (dl);
            for (auto& a : allR) dr = a.process (dr);
            if (frz) { dl = 0.0f; dr = 0.0f; }
            const float shIn = shOut * shAmt;

            for (int i = 0; i < 8; ++i)
            {
                auto& L = lines[i];
                L.ph += L.rate; if (L.ph > 6.2831853f) L.ph -= 6.2831853f;
                const float d = L.len + modD * (1.0f + std::sin (L.ph));
                const float pos = (float) w - d;
                const int fi = (int) std::floor (pos);
                const float fr = pos - (float) fi;
                const float a = L.buf[(size_t) (fi & lmask)], b = L.buf[(size_t) ((fi + 1) & lmask)];
                const float x = a + (b - a) * fr;
                o[i] = x;
                if (frz) v[i] = x;
                else { L.lp += dampC * (x - L.lp); v[i] = L.lp * L.g; }
            }
            // 8x8 Hadamard mix (lossless, so Freeze holds forever)
            for (int len = 1; len < 8; len <<= 1)
                for (int j = 0; j < 8; j += len << 1)
                    for (int k = j; k < j + len; ++k) { const float a = v[k], b = v[k + len]; v[k] = a + b; v[k + len] = a - b; }
            for (int i = 0; i < 8; ++i)
            {
                float y = v[i] * 0.35355339f + (i < 4 ? dl : dr) * 0.3f + shIn * 0.3f;
                if (y > 1.2f || y < -1.2f) y = std::tanh (y);
                lines[i].buf[(size_t) w] = y;
            }
            w = (w + 1) & lmask;

            float wl = (o[0] + o[2] + o[4] + o[6]) * 0.45f, wr = (o[1] + o[3] + o[5] + o[7]) * 0.45f;

            // octave-up shimmer (two crossfaded taps), fed back into the tank next sample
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
            outL[s] = xl * dry + wl * wet;
            if (outR) outR[s] = xr * dry + wr * wet;
        }
    }

private:
    struct Allpass
    {
        std::vector<float> buf; int i = 0;
        void init (int n) { buf.assign ((size_t) n, 0.0f); i = 0; }
        void clear() { std::fill (buf.begin(), buf.end(), 0.0f); i = 0; }
        float process (float x) { const float d = buf[(size_t) i]; const float y = -0.7f * x + d; buf[(size_t) i] = x + 0.7f * y; i = (i + 1) % (int) buf.size(); return y; }
    };
    struct Line { std::vector<float> buf; float lp = 0, ph = 0, rate = 0, len = 0, g = 0; };

    static int pow2 (int n) { int p = 1; while (p < n) p <<= 1; return p; }
    // one-pole coefficient tuned at 48 kHz, kept the same at other sample rates
    float rateFix (float c48) const { return 1.0f - std::pow (1.0f - c48, (float) (48000.0 / sr)); }

    void update()
    {
        const auto& p = params;
        const float s = 0.35f + p.size * 2.6f;
        const float ms[8] = { 29.7f, 37.1f, 41.1f, 43.7f, 53.3f, 59.9f, 67.7f, 79.3f };
        for (int i = 0; i < 8; ++i)
        {
            lines[i].len = ms[i] * s * (float) sr / 1000.0f;
            lines[i].g = std::pow (10.0f, -3.0f * lines[i].len / (p.decay * (float) sr));
        }
        dampC = rateFix (1.0f - p.damp * 0.92f);
        shC = rateFix (0.35f);
        hpC = std::exp (-6.2831853f * p.lowcut / (float) sr);
        preN = std::min (preSize - 1, (int) std::round (p.pre * sr / 1000.0));
        modD = p.mod * 14.0f * (float) (sr / 48000.0);
    }

    double sr = 48000.0;
    VerbParams params;
    std::vector<float> preL, preR, sh;
    int preSize = 1, lineSize = 1, shSize = 1, shW = 4096, pw = 0, w = 0, sw = 0, sp = 0, preN = 0;
    std::array<Allpass, 4> allL, allR;
    std::array<Line, 8> lines;
    float dampC = 0.5f, shC = 0.35f, hpC = 0.98f, modD = 0.0f, shOut = 0, shLp = 0, hpL = 0, hpR = 0;
};
