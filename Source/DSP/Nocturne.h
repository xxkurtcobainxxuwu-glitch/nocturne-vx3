#pragma once
// Nocturne - 16-bit digital reverb engine in the spirit of mid-80s rack reverbs.
//
// The character it models (typical of mid-80s 16-bit rack reverbs):
//   * 16-bit linear converters, 31.25 kHz internal sample rate, 12 kHz audio bandwidth, ~75 dB dynamic range
//   * mono input, stereo output, reverb time up to 99 s, pre-delay up to 50 ms
//   * programs HALL / ROOM / VOCAL / PLATE, EARLY REF., GATE REVERB, REVERSE GATE
// The reverb structures below (early reflection taps + input
// diffusion + 8-line feedback delay network) are my own design, voiced to sound like that era of machine.
//
// Modes
//   ORIGINAL 85  core at 31.25 kHz, 12 kHz band limit, 16-bit storage (truncated in the loop, like fixed point),
//                converter clipping, -75 dB hiss. Pre-delay 0-50 ms, time 0.3-99 s.
//   HI-FI        same algorithms at the host rate, float, no hiss, no band limit. Pre-delay 0-500 ms.
//   OVERDRIVE    the lo-fi core pushed: DIRT = converter drive + sample-rate / bit crushing + deep modulation,
//                pre-delay up to 2 s, TIME fully up = infinite (soft-clipped loop).
// CHAOS (all modes): slow random drift of decay, pre-delay, size (pitch drift) and damping.
// FREEZE (all modes): the tail is held forever, new input no longer enters.

#include <cmath>
#include <vector>
#include <array>
#include <algorithm>
#include <cstdint>

namespace n85
{
constexpr double kPi = 3.14159265358979323846;
constexpr double kCoreRate = 31250.0;

enum Type { Hall = 0, Room, Vocal, Plate, EarlyRef, Gate, Reverse, NumTypes };
enum Mode { Original = 0, HiFi, Overdrive };

struct Rng
{
    uint32_t s = 0x2545f491u;
    explicit Rng (uint32_t seed = 0x2545f491u) : s (seed ? seed : 1u) {}
    float next() noexcept { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return (float) (s >> 8) * (1.0f / 16777216.0f); }
    float bi() noexcept { return next() * 2.0f - 1.0f; }
};

/** power-of-two delay line; read (d) = the sample pushed d samples ago (d >= 1) */
struct Delay
{
    std::vector<float> b; int w = 0, mask = 0;
    void setMax (int n)       // never shrinks: re-preparing at another rate does not allocate if the buffer is already big enough
    {
        int s = 1; while (s < n + 8) s <<= 1;
        if ((size_t) s > b.size()) b.assign ((size_t) s, 0.0f); else std::fill (b.begin(), b.end(), 0.0f);
        mask = s - 1; w = 0;
    }
    void clear() { std::fill (b.begin(), b.end(), 0.0f); }
    void push (float x) noexcept { b[(size_t) w] = x; w = (w + 1) & mask; }
    float read (int d) const noexcept { return b[(size_t) ((w - d) & mask)]; }
    float readL (float d) const noexcept { const int i = (int) d; const float t = d - (float) i; const float a = read (i); return a + (read (i + 1) - a) * t; }
};

struct Biquad
{
    double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;
    void setLP (double fs, double f, double q) { rbj (0, fs, f, q, 0.0); }
    void setHP (double fs, double f, double q) { rbj (1, fs, f, q, 0.0); }
    void setPeak (double fs, double f, double q, double dB) { rbj (2, fs, f, q, dB); }
    void setHighShelf (double fs, double f, double dB) { rbj (3, fs, f, 0.707, dB); }
    void rbj (int type, double fs, double f, double q, double dB)
    {
        const double w0 = 2.0 * kPi * std::clamp (f, 10.0, fs * 0.45) / fs, cs = std::cos (w0), sn = std::sin (w0), al = sn / (2.0 * q);
        const double A = std::pow (10.0, dB / 40.0);
        double a0;
        switch (type)
        {
            case 0:  b0 = (1 - cs) / 2; b1 = 1 - cs; b2 = (1 - cs) / 2; a0 = 1 + al; a1 = -2 * cs; a2 = 1 - al; break;
            case 1:  b0 = (1 + cs) / 2; b1 = -(1 + cs); b2 = (1 + cs) / 2; a0 = 1 + al; a1 = -2 * cs; a2 = 1 - al; break;
            case 2:  b0 = 1 + al * A; b1 = -2 * cs; b2 = 1 - al * A; a0 = 1 + al / A; a1 = -2 * cs; a2 = 1 - al / A; break;
            default:
            {
                const double sq = 2.0 * std::sqrt (A) * al;
                b0 = A * ((A + 1) + (A - 1) * cs + sq); b1 = -2 * A * ((A - 1) + (A + 1) * cs); b2 = A * ((A + 1) + (A - 1) * cs - sq);
                a0 = (A + 1) - (A - 1) * cs + sq; a1 = 2 * ((A - 1) - (A + 1) * cs); a2 = (A + 1) - (A - 1) * cs - sq;
            }
        }
        b0 /= a0; b1 /= a0; b2 /= a0; a1 /= a0; a2 /= a0;
    }
    float operator() (float x) noexcept { const double y = b0 * x + z1; z1 = b1 * x - a1 * y + z2; z2 = b2 * x - a2 * y; return (float) y; }
    void reset() { z1 = z2 = 0.0; }
};

/** Schroeder allpass, fixed length */
struct Allpass
{
    Delay d; int len = 1; float g = 0.5f;
    void setup (int maxLen) { d.setMax (maxLen + 2); }
    float operator() (float x) noexcept
    {
        const float v = d.read (len);
        const float w = x + g * v;
        d.push (w);
        return v - g * w;
    }
    void clear() { d.clear(); }
};

// -----------------------------------------------------------------------------------------------------------
/** Streaming arbitrary-ratio windowed-sinc resampler (Kaiser window, 12 zero crossings each side).
    cutoffHz sets the band limit: this is also where the original 12 kHz bandwidth comes from. */
template <int NCh>
class Resampler
{
public:
    void prepare (double fsIn, double fsOut, double cutoffHz)
    {
        step = fsIn / fsOut;
        fc = std::min (cutoffHz, 0.48 * std::min (fsIn, fsOut)) / fsIn;      // cycles per input sample
        halfW = (double) kZero / (2.0 * fc);
        halfWi = (int) std::ceil (halfW) + 1;
        int s = 1; while (s < 4 * halfWi + 64) s <<= 1;
        for (auto& b : buf) if ((size_t) s > b.size()) b.assign ((size_t) s, 0.0f);
        mask = s - 1;
        if (table.empty()) buildTable();
        reset();
    }
    void reset()
    {
        for (auto& b : buf) std::fill (b.begin(), b.end(), 0.0f);
        count = 0; tInt = 0; tFrac = 0.0;
    }
    int latencyIn() const { return halfWi; }
    void push (const float* x) noexcept
    {
        for (int c = 0; c < NCh; ++c) buf[(size_t) c][(size_t) (count & mask)] = x[c];
        ++count;
    }
    bool canPull() const noexcept { return tInt + halfWi + 1 < count; }
    void pull (float* y) noexcept
    {
        const int r0 = (int) std::ceil (tFrac - halfW), r1 = (int) std::floor (tFrac + halfW);
        float acc[NCh] {};
        const double sc = 2.0 * fc * kRes;
        for (int rel = r0; rel <= r1; ++rel)
        {
            const double u = std::abs (tFrac - (double) rel) * sc;      // in table units
            const int i = (int) u;
            if (i >= kZero * kRes) continue;
            const float f = (float) (u - (double) i);
            const float h = table[(size_t) i] + (table[(size_t) i + 1] - table[(size_t) i]) * f;
            const int64_t k = tInt + rel;
            for (int c = 0; c < NCh; ++c) acc[c] += h * buf[(size_t) c][(size_t) (k & mask)];
        }
        for (int c = 0; c < NCh; ++c) y[c] = acc[c] * (float) (2.0 * fc);
        tFrac += step;
        const double whole = std::floor (tFrac);
        tInt += (int64_t) whole; tFrac -= whole;
    }
private:
    static constexpr int kZero = 12, kRes = 512;
    static double bessel0 (double x) { double s = 1, t = 1; for (int k = 1; k < 30; ++k) { t *= (x / (2.0 * k)) * (x / (2.0 * k)); s += t; } return s; }
    void buildTable()
    {
        table.resize ((size_t) (kZero * kRes + 2));
        const double beta = 8.0, i0b = bessel0 (beta);
        for (size_t i = 0; i < table.size(); ++i)
        {
            const double u = (double) i / kRes;           // zero crossings
            const double sinc = u < 1e-9 ? 1.0 : std::sin (kPi * u) / (kPi * u);
            const double r = u / kZero;
            const double w = r >= 1.0 ? 0.0 : bessel0 (beta * std::sqrt (1.0 - r * r)) / i0b;
            table[i] = (float) (sinc * w);
        }
    }
    std::array<std::vector<float>, NCh> buf;
    std::vector<float> table;
    int mask = 0, halfWi = 1;
    int64_t count = 0, tInt = 0;
    double tFrac = 0.0, step = 1.0, fc = 0.25, halfW = 1.0;
};

// -----------------------------------------------------------------------------------------------------------
/** smooth random drift in [-1, 1] (cosine interpolated random steps) */
struct Drift
{
    Rng r; float a = 0.0f, b = 0.0f, ph = 0.0f, v = 0.0f;
    explicit Drift (uint32_t seed = 7u) : r (seed) { b = r.bi(); }
    float advance (float dPhase) noexcept
    {
        ph += dPhase;
        while (ph >= 1.0f) { ph -= 1.0f; a = b; b = r.bi(); }
        v = a + (b - a) * (0.5f - 0.5f * std::cos ((float) kPi * ph));
        return v;
    }
};

inline float softClip (float x) noexcept     // tanh-like, |y| < 1.5
{
    x = std::clamp (x, -3.0f, 3.0f);
    return x * (27.0f + x * x) / (27.0f + 9.0f * x * x) * 1.0f;
}

// -----------------------------------------------------------------------------------------------------------
class Core
{
public:
    struct Settings
    {
        int type = Hall, mode = Original;
        float time = 2.5f;          // s (or liveness for gate / reverse / early ref)
        float predelay = 0.2f;      // 0..1 of the mode's range
        float size = 0.5f;          // 0..1
        float diffusion = 0.7f;     // 0..1
        float high = 0.6f;          // HF decay ratio 0.1..1
        float lowcut = 40.0f;       // Hz
        float dirt = 0.0f, chaos = 0.0f;
        bool freeze = false;
    };

    static float predelayMaxMs (int mode) { return mode == Original ? 50.0f : (mode == HiFi ? 500.0f : 2000.0f); }
    static float predelayMs (int mode, float norm) { return predelayMaxMs (mode) * (mode == Original ? norm : norm * norm); }
    static bool infinite (int mode, float time) { return mode == Overdrive && time >= 90.0f; }

    void prepare (double sampleRate, int typeNow, int modeNow)
    {
        fs = sampleRate;
        type = typeNow; mode = modeNow;
        const double ms = fs / 1000.0;
        pre.setMax ((int) (ms * (2000.0 * 1.7 + 900.0 * 1.8)));
        for (int i = 0; i < 4; ++i) { dif[(size_t) i].setup ((int) (ms * 32.0)); }
        for (int c = 0; c < 2; ++c) for (int i = 0; i < 2; ++i) erAp[(size_t) c][(size_t) i].setup ((int) (ms * 20.0));
        for (int i = 0; i < 8; ++i) { line[(size_t) i].setMax ((int) (ms * 130.0 * 1.8 * 1.3 + 64)); pap[(size_t) i].setup ((int) (ms * 12.0)); }
        lenSlew = (float) (1.0 - std::exp (-1.0 / (0.06 * fs)));
        hissEnvRel = (float) std::exp (-1.0 / (0.4 * fs));
        hissAtt = (float) (1.0 - std::exp (-1.0 / (0.02 * fs)));
        hissRel = (float) (1.0 - std::exp (-1.0 / (0.7 * fs)));
        freezeSlew = (float) (1.0 - std::exp (-1.0 / (0.05 * fs)));
        reset();
        configureType();
    }

    void reset()
    {
        pre.clear();
        for (auto& d : dif) d.clear();
        for (auto& c : erAp) for (auto& a : c) a.clear();
        for (auto& l : line) l.clear();
        for (auto& a : pap) a.clear();
        damp.fill (0.0f);
        lowcutF.reset(); voiceA.reset(); voiceB.reset();
        holdPh = 0.0f; heldL = heldR = heldIn = 0.0f;
        hissAmt = 0.0f; inEnv = 0.0f; quietCount = 0;
        blockPos = 0;
        first = true;
    }

    void setType (int t) { if (t != type) { type = t; reset(); configureType(); } }
    int getType() const { return type; }

    void set (const Settings& s) { st = s; }

    /** one sample at the core rate */
    void process (float x, float& outL, float& outR) noexcept
    {
        if (blockPos == 0) updateBlock();
        blockPos = (blockPos + 1) & (kBlock - 1);

        // ---- converter model -----------------------------------------------------------------
        if (mode != HiFi)
        {
            if (mode == Overdrive && st.dirt > 0.001f) x = quant (x, bitsIn);
            else x = quant16 (x);
        }
        inEnv = std::max (std::abs (x), inEnv * hissEnvRel);

        x = lowcutF (x);
        if (type == Vocal) x = voiceB (voiceA (x));

        pre.push (x);
        const float pdS = pdCur + (pdTgt - pdCur) * ((float) blockPos / (float) kBlock);

        // ---- early reflections / gate / reverse taps ------------------------------------------
        float eL = 0.0f, eR = 0.0f;
        for (int i = 0; i < nTaps; ++i)
        {
            const float v = pre.readL (pdS + tapT[(size_t) i] * tapScale + 1.0f);
            eL += v * tapL[(size_t) i]; eR += v * tapR[(size_t) i];
        }
        if (smoothEr)
        {
            eL = erAp[0][1] (erAp[0][0] (eL));
            eR = erAp[1][1] (erAp[1][0] (eR));
        }

        // ---- late reverb (FDN) -----------------------------------------------------------------
        float lL = 0.0f, lR = 0.0f;
        if (hasLate)
        {
            float in = pre.readL (pdS + lateGap + 1.0f) * (1.0f - frz);
            for (int i = 0; i < nDif; ++i) in = dif[(size_t) i] (in);
            in *= 0.42f;

            float y[8], s[8];
            const float modA = std::sin (lfoA) * modDepth, modB = std::sin (lfoB) * modDepth;
            lfoA += lfoAInc; if (lfoA > (float) (2.0 * kPi)) lfoA -= (float) (2.0 * kPi);
            lfoB += lfoBInc; if (lfoB > (float) (2.0 * kPi)) lfoB -= (float) (2.0 * kPi);
            for (int i = 0; i < 8; ++i)
            {
                lenCur[(size_t) i] += (lenTgt[(size_t) i] - lenCur[(size_t) i]) * lenSlew;
                float d = lenCur[(size_t) i];
                if (i == 1) d += modA; else if (i == 6) d += modB; else if (i == 3) d -= modA * 0.7f;
                y[i] = line[(size_t) i].readL (std::max (2.0f, d));
                // HF damping (one pole) with the DC loop gain folded in
                damp[(size_t) i] = gB[(size_t) i] * y[i] + gA[(size_t) i] * damp[(size_t) i];
                s[i] = damp[(size_t) i];
                if (plateAp) s[i] = pap[(size_t) i] (s[i]);
            }
            // 8-point fast Hadamard, normalised
            for (int h = 1; h < 8; h <<= 1)
                for (int i = 0; i < 8; i += h << 1)
                    for (int j = i; j < i + h; ++j) { const float a = s[j], b = s[j + h]; s[j] = a + b; s[j + h] = a - b; }
            constexpr float nrm = 0.35355339f;
            for (int i = 0; i < 8; ++i)
            {
                float v = s[i] * nrm + in * ((i & 1) ? -1.0f : 1.0f);
                if (loopClip) v = softClip (v);
                if (loopQuant) v = truncate16 (v);
                line[(size_t) i].push (v);
            }
            lL = (y[0] - y[1] + y[2] - y[3] + y[4] - y[5] + y[6] - y[7]) * 0.5f;
            lR = (y[0] + y[1] - y[2] - y[3] + y[4] + y[5] - y[6] - y[7]) * 0.5f;
            if (type == Plate) { lL = plateTone (lL, 0); lR = plateTone (lR, 1); }
        }

        float L = eL * erLevel + lL * lateLevel * lateComp;
        float R = eR * erLevel + lR * lateLevel * lateComp;

        // ---- output converter: hiss, crusher ---------------------------------------------------
        if (mode != HiFi)
        {
            const float wetAbs = std::max (std::abs (L), std::abs (R));
            const bool alive = inEnv > 2.0e-4f || wetAbs > 3.0e-5f;
            hissAmt += ((alive ? 1.0f : 0.0f) - hissAmt) * (alive ? hissAtt : hissRel);
            if (hissAmt > 1.0e-4f)
            {
                const float h = hissAmt * kHiss;
                L += h * noise.bi(); R += h * noise.bi();
            }
            else hissAmt = 0.0f;
            if (mode == Overdrive && st.dirt > 0.001f)
            {
                holdPh += 1.0f;
                if (holdPh >= holdLen) { holdPh -= holdLen; heldL = quant (L, bitsOut); heldR = quant (R, bitsOut); }
                L = heldL; R = heldR;
            }
            else { L = quant16 (L); R = quant16 (R); }
        }

        // ---- silence detection: clear everything once the tail is below -140 dB --------------
        if (std::abs (L) + std::abs (R) + std::abs (x) < 2.0e-7f && frz < 0.01f) ++quietCount; else quietCount = 0;
        if (quietCount > (int) (fs * 0.5) && hasLate && ! cleared) { for (auto& l : line) l.clear(); damp.fill (0.0f); for (auto& a : pap) a.clear(); cleared = true; }
        if (quietCount == 0) cleared = false;

        outL = L; outR = R;
    }

    // ---- read-outs for the display ------------------------------------------------------------
    float effectiveTime() const { return rtNow; }
    float effectivePredelayMs() const { return pdTgt / (float) (fs / 1000.0); }

private:
    static constexpr int kBlock = 32;
    static constexpr float kHiss = 1.8e-4f;        // ~ -75 dB re full scale (rms of 2 uniform channels)

    static float quant16 (float x) noexcept { return std::round (std::clamp (x, -1.0f, 1.0f) * 32767.0f) * (1.0f / 32767.0f); }
    static float truncate16 (float x) noexcept { return std::trunc (std::clamp (x, -1.5f, 1.5f) * 32768.0f) * (1.0f / 32768.0f); }
    static float quant (float x, float bits) noexcept
    {
        const float q = std::pow (2.0f, bits - 1.0f);
        return std::round (std::clamp (x, -1.0f, 1.0f) * q) / q;
    }

    float plateTone (float x, int c) noexcept { auto& z = plateZ[(size_t) c]; const float y = x - z; z += 0.02f * (x - z); return y; }   // gentle low cut (plates are light in the bass)

    void configureType()
    {
        hasLate = type <= Plate;
        smoothEr = type >= EarlyRef;
        plateAp = type == Plate;
        switch (type)
        {
            case Hall:  erLevel = 0.50f; lateLevel = 1.00f; fdnScale = 1.00f; break;
            case Room:  erLevel = 0.70f; lateLevel = 0.70f; fdnScale = 0.42f; break;
            case Vocal: erLevel = 0.34f; lateLevel = 0.85f; fdnScale = 0.66f; break;
            case Plate: erLevel = 0.00f; lateLevel = 1.00f; fdnScale = 0.34f; break;
            default:    erLevel = 1.00f; lateLevel = 0.00f; fdnScale = 1.00f; break;
        }
        const double ms = fs / 1000.0;
        lowcutF.setHP (fs, st.lowcut, 0.707);
        voiceA.setHP (fs, 190.0, 0.8);
        voiceB.setPeak (fs, 2600.0, 0.9, 3.0);
        // early reflection base patterns (ms at size scale 1)
        Rng r (1234u + (uint32_t) type * 7919u);
        nTaps = 0;
        auto add = [&] (float tMs, float g, float pan)
        {
            if (nTaps >= kMaxTaps) return;
            tapBaseT[(size_t) nTaps] = tMs; tapBaseG[(size_t) nTaps] = g; tapPan[(size_t) nTaps] = pan; ++nTaps;
        };
        switch (type)
        {
            case Hall:  for (int i = 0; i < 16; ++i) { const float u = (float) i / 15.0f; const float t = 7.0f + 105.0f * std::pow (u, 1.3f) + 3.0f * r.bi(); add (t, std::exp (-t / 45.0f), 0.8f * r.bi()); } break;
            case Room:  for (int i = 0; i < 22; ++i) { const float u = (float) i / 21.0f; const float t = 2.5f + 55.0f * std::pow (u, 1.15f) + 1.2f * r.bi(); add (std::max (1.0f, t), std::exp (-t / 20.0f), 0.85f * r.bi()); } break;
            case Vocal: for (int i = 0; i < 10; ++i) { const float u = (float) i / 9.0f;  const float t = 9.0f + 70.0f * std::pow (u, 1.2f) + 2.0f * r.bi(); add (t, 0.8f * std::exp (-t / 30.0f), 0.6f * r.bi()); } break;
            case Plate: break;
            case EarlyRef: { std::vector<float> ts; for (int i = 0; i < 19; ++i) ts.push_back (4.0f + 300.0f * r.next()); std::sort (ts.begin(), ts.end()); for (float t : ts) add (t, r.next() < 0.5f ? 1.0f : -1.0f, 0.9f * r.bi()); } break;
            default: { std::vector<float> ts; for (int i = 0; i < 96; ++i) ts.push_back (2.0f + 478.0f * r.next()); std::sort (ts.begin(), ts.end()); for (float t : ts) add (t, r.next() < 0.5f ? 1.0f : -1.0f, 0.9f * r.bi()); } break;
        }
        // late network base lengths (ms), mutually detuned
        static const float hallL[8]  = { 29.7f, 37.1f, 41.9f, 47.3f, 53.9f, 61.1f, 69.7f, 79.3f };
        static const float plateL[8] = { 21.1f, 25.3f, 29.9f, 33.7f, 38.3f, 43.9f, 48.1f, 55.7f };
        for (int i = 0; i < 8; ++i) lenBase[(size_t) i] = (float) ms * (type == Plate ? plateL[i] : hallL[i]) * (type == Plate ? 1.0f : fdnScale);
        static const float difL[4] = { 4.77f, 3.59f, 12.73f, 9.30f };
        for (int i = 0; i < 4; ++i) dif[(size_t) i].len = std::max (2, (int) (ms * difL[i] * (type == Plate ? 0.7f : 1.0f)));
        static const float papL[8] = { 3.1f, 4.3f, 5.3f, 6.1f, 7.3f, 8.9f, 9.7f, 11.3f };
        for (int i = 0; i < 8; ++i) { pap[(size_t) i].len = std::max (2, (int) (ms * papL[i])); pap[(size_t) i].g = 0.55f; }
        for (int c = 0; c < 2; ++c) { erAp[(size_t) c][0].len = std::max (2, (int) (ms * (c ? 5.3 : 4.1))); erAp[(size_t) c][1].len = std::max (2, (int) (ms * (c ? 11.9 : 13.7))); }
        plateZ.fill (0.0f);
        lastLive = -1.0f; lastSizeScale = -1.0f;
        first = true;
    }

    void updateBlock() noexcept
    {
        const double ms = fs / 1000.0;
        const float bt = (float) kBlock / (float) fs;
        // ---- chaos drift ----
        const float ch = st.chaos;
        const float rate = 0.07f + 2.6f * ch * ch;
        float d[6];
        for (int i = 0; i < 6; ++i) d[i] = drift[(size_t) i].advance (rate * bt * (0.8f + 0.11f * (float) i));
        const float rtF   = std::exp (ch * 1.3f * d[0]);
        const float pdF   = std::max (0.0f, 1.0f + ch * 0.6f * d[1]);
        const float szF   = 1.0f + ch * 0.22f * d[2];
        const float hiF   = std::exp (ch * 0.8f * d[3]);

        loopQuant = mode == Original && st.freeze == false;
        loopClip = mode == Overdrive;
        nDif = mode == HiFi ? 4 : 3;
        const float dg = 0.40f + 0.32f * st.diffusion;
        for (auto& a : dif) a.g = dg;
        for (auto& c : erAp) for (auto& a : c) a.g = 0.25f + 0.45f * st.diffusion;
        if (std::abs (st.lowcut - lastLowcut) > 0.5f) { lowcutF.setHP (fs, st.lowcut, 0.707); lastLowcut = st.lowcut; }

        // ---- overdrive crusher ----
        const float dirt = mode == Overdrive ? st.dirt : 0.0f;
        holdLen = 1.0f + dirt * dirt * 9.0f;
        bitsIn = 16.0f - 8.0f * dirt;
        bitsOut = 16.0f - 11.0f * dirt;
        modDepth = (float) ms * (0.22f + (mode == Overdrive ? dirt * 2.8f : 0.0f) + ch * 0.6f);
        lfoAInc = (float) (2.0 * kPi * 0.53 / fs);
        lfoBInc = (float) (2.0 * kPi * 0.77 / fs);

        // ---- freeze ----
        const float fzT = st.freeze ? 1.0f : 0.0f;
        frz += (fzT - frz) * std::min (1.0f, freezeSlew * (float) kBlock);
        if (frz > 0.999f) frz = 1.0f;
        if (frz < 0.001f) frz = 0.0f;

        // ---- pre-delay ----
        pdTgt = (float) ms * Core::predelayMs (mode, st.predelay) * pdF;
        if (first) pdCur = pdTgt; else pdCur = pdNext;
        pdNext = pdTgt;
        // the inner loop ramps from pdCur to pdTgt over the block

        // ---- size ----
        const float sizeScale = (0.55f + 1.05f * st.size) * szF;
        const bool tapsOnly = type >= EarlyRef;
        float live = 0.0f;
        if (tapsOnly)
        {
            live = std::clamp (std::log (std::max (0.3f, st.time) / 0.3f) / std::log (330.0f), 0.0f, 1.0f);
            // early ref: room size spreads the taps (40..340 ms), gate / reverse: length 60..480 ms
            tapScale = (float) ms * (type == EarlyRef ? (0.12f + 1.0f * st.size) * szF : (0.12f + 0.88f * st.size) * szF);
        }
        else tapScale = (float) ms * sizeScale;
        if (std::abs (live - lastLive) > 0.003f || first) { lastLive = live; makeTapGains (live); }

        for (int i = 0; i < 8; ++i)
        {
            float l = lenBase[(size_t) i] * sizeScale;
            if (ch > 0.5f) l *= 1.0f + (ch - 0.5f) * 0.12f * d[4 + (i & 1)] * ((i & 2) ? -1.0f : 1.0f);
            lenTgt[(size_t) i] = std::max (8.0f, l);
            if (first) lenCur[(size_t) i] = lenTgt[(size_t) i];
        }
        lateGap = hasLate ? (float) ms * (type == Plate ? 0.5f : (type == Room ? 4.0f : 12.0f)) * sizeScale : 0.0f;

        // ---- decay ----
        float rt = std::max (0.1f, st.time) * rtF;
        const bool inf = Core::infinite (mode, st.time);
        rtNow = inf ? 1.0e9f : rt;
        // long tails pile up: keep the wet level in a usable window (a real hall also gets louder, but less)
        lateComp = 1.0f / std::sqrt (1.0f + (inf || frz > 0.5f ? 60.0f : std::min (rt, 60.0f)) / 6.0f);
        float hi = std::clamp (st.high * hiF, 0.08f, 1.0f);
        for (int i = 0; i < 8; ++i)
        {
            float g0 = inf ? 1.0f : (float) std::pow (10.0, -3.0 * (double) lenTgt[(size_t) i] / ((double) rt * fs));
            float a = (float) (std::log (10.0) / 4.0 * std::log10 (std::max (1.0e-6f, g0)) * (1.0 - 1.0 / ((double) hi * hi)));
            if (inf) a = 0.25f * (1.0f - hi);
            a = std::clamp (a, 0.0f, 0.97f);
            // freeze: lossless loop
            g0 = g0 + (1.0f - g0) * frz;
            a = a * (1.0f - frz);
            gA[(size_t) i] = a;
            gB[(size_t) i] = g0 * (1.0f - a);
        }
        first = false;
    }

    void makeTapGains (float live)
    {
        float eL = 0.0f, eR = 0.0f;
        const float lastT = nTaps > 0 ? tapBaseT[(size_t) nTaps - 1] : 1.0f;
        for (int i = 0; i < nTaps; ++i)
        {
            float g = tapBaseG[(size_t) i];
            const float t = tapBaseT[(size_t) i];
            float tt = t;
            if (type == EarlyRef) g *= std::exp (-t / (lastT * (0.08f + 1.1f * live)));
            else if (type == Gate) g *= 1.0f - (1.0f - live) * 0.85f * (t / lastT);
            else if (type == Reverse) g *= std::pow (t / lastT, 1.6f - 1.2f * live);
            tapT[(size_t) i] = tt;
            const float p = tapPan[(size_t) i];
            tapL[(size_t) i] = g * std::sqrt (0.5f * (1.0f - p));
            tapR[(size_t) i] = g * std::sqrt (0.5f * (1.0f + p));
            eL += tapL[(size_t) i] * tapL[(size_t) i]; eR += tapR[(size_t) i] * tapR[(size_t) i];
        }
        // normalise the energy of the pattern (each type then has its own level)
        const float target = type >= EarlyRef ? 1.0f : 0.55f;
        const float k = std::sqrt (target / std::max (1.0e-6f, 0.5f * (eL + eR)));
        for (int i = 0; i < nTaps; ++i) { tapL[(size_t) i] *= k; tapR[(size_t) i] *= k; }
    }

    double fs = kCoreRate;
    int type = Hall, mode = Original;
    Settings st;
    Delay pre;
    std::array<Allpass, 4> dif;
    std::array<std::array<Allpass, 2>, 2> erAp;
    std::array<Delay, 8> line;
    std::array<Allpass, 8> pap;
    std::array<float, 8> lenBase {}, lenCur {}, lenTgt {}, gA {}, gB {}, damp {};
    std::array<float, 2> plateZ {};
    Biquad lowcutF, voiceA, voiceB;
    static constexpr int kMaxTaps = 100;
    std::array<float, kMaxTaps> tapBaseT {}, tapBaseG {}, tapPan {}, tapT {}, tapL {}, tapR {};
    int nTaps = 0, nDif = 3;
    float tapScale = 1.0f, lateGap = 0.0f, erLevel = 0.5f, lateLevel = 1.0f, fdnScale = 1.0f;
    bool hasLate = true, smoothEr = false, plateAp = false, loopQuant = true, loopClip = false, first = true, cleared = false;
    float lateComp = 1.0f, pdCur = 0.0f, pdTgt = 0.0f, pdNext = 0.0f, rtNow = 2.5f;
    float lenSlew = 0.001f, modDepth = 0.0f, lfoA = 0.0f, lfoB = 1.3f, lfoAInc = 0.0f, lfoBInc = 0.0f;
    float frz = 0.0f, freezeSlew = 0.001f;
    float holdLen = 1.0f, holdPh = 0.0f, heldL = 0.0f, heldR = 0.0f, heldIn = 0.0f, bitsIn = 16.0f, bitsOut = 16.0f;
    float hissAmt = 0.0f, hissAtt = 0.01f, hissRel = 0.0001f, inEnv = 0.0f, hissEnvRel = 0.9999f;
    float lastLive = -1.0f, lastSizeScale = -1.0f, lastLowcut = -1.0f;
    int quietCount = 0, blockPos = 0;
    std::array<Drift, 6> drift { Drift (11u), Drift (23u), Drift (37u), Drift (53u), Drift (71u), Drift (97u) };
    Rng noise { 0x1234567u };
};

// -----------------------------------------------------------------------------------------------------------
/** Host-rate wrapper: converter drive/clip, resampling to the 31.25 kHz core (or not, in HI-FI). */
class Machine
{
public:
    void prepare (double hostRate, int type, int mode)
    {
        fsHost = hostRate;
        curMode = mode;
        const bool lofi = mode != HiFi;
        coreRate = lofi ? kCoreRate : hostRate;
        core.prepare (coreRate, type, mode);
        if (lofi)
        {
            down.prepare (fsHost, coreRate, 12600.0);
            up.prepare (coreRate, fsHost, 12600.0);
            // prime the output side so it can always deliver a full block
            const int prime = up.latencyIn() + (int) std::ceil (down.latencyIn() * coreRate / fsHost) + 4;
            const float z[2] { 0.0f, 0.0f };
            for (int i = 0; i < prime; ++i) up.push (z);
        }
    }
    void reset() { prepare (fsHost, core.getType(), curMode); }
    int mode() const { return curMode; }
    Core& getCore() { return core; }
    const Core& getCore() const { return core; }

    /** x: mono input already scaled by the input level; returns the wet stereo pair */
    void process (float x, float& L, float& R) noexcept
    {
        if (curMode == HiFi) { core.process (x, L, R); return; }
        // analog clip at the converter (ORIGINAL) / overdriven front end (OVERDRIVE)
        if (curMode == Original) x = std::clamp (x, -1.0f, 1.0f);
        else
        {
            const float drive = 1.0f + 30.0f * dirt * dirt;
            x = std::tanh (x * drive) / std::pow (drive, 0.85f);
        }
        down.push (&x);
        while (down.canPull())
        {
            float c; down.pull (&c);
            float o[2]; core.process (c, o[0], o[1]);
            up.push (o);
        }
        float y[2] { 0.0f, 0.0f };
        if (up.canPull()) up.pull (y);
        L = y[0]; R = y[1];
    }
    float dirt = 0.0f;
private:
    double fsHost = 44100.0, coreRate = kCoreRate;
    int curMode = Original;
    Core core;
    Resampler<1> down;
    Resampler<2> up;
};
} // namespace n85
