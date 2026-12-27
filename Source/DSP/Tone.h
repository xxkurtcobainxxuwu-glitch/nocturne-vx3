#pragma once
// Nocturne VX-3 - the colour stages that come before the reverb:
//   Opto   : optical leveling amplifier with a tube make-up stage (one knob of compression, the colour is the point)
//   ColorEq: seven fixed bands (60 / 150 / 400 / 1k / 2.5k / 6k / 12k) and a COLOR control that goes from a clean,
//            tight EQ to a broad "passive + transformer" character (wider curves, low-end weight, softer top).
// Original designs: inspired by how classic studio gear behaves, not a copy of any product's circuit.
#include <cmath>
#include <algorithm>
#include <array>

namespace vx
{
constexpr double kPi = 3.14159265358979323846;

struct TanhADAA
{
    double x1 = 0.0, F1 = 0.0;
    static double lc (double x) { const double a = std::abs (x); return a + std::log1p (std::exp (-2.0 * a)) - 0.69314718055994531; }
    double operator() (double x) noexcept
    {
        const double Fx = lc (x), d = x - x1;
        const double y = std::abs (d) > 1.0e-7 ? (Fx - F1) / d : std::tanh (0.5 * (x + x1));
        x1 = x; F1 = Fx;
        return y;
    }
    void reset() { x1 = 0.0; F1 = 0.0; }
};

struct Bq
{
    double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;
    enum Kind { Peak, LowShelf, HighShelf, LP, HP };
    void set (Kind k, double fs, double f, double q, double dB)
    {
        const double w0 = 2.0 * kPi * std::clamp (f, 10.0, fs * 0.45) / fs, cs = std::cos (w0), sn = std::sin (w0), al = sn / (2.0 * q);
        const double A = std::pow (10.0, dB / 40.0);
        double a0;
        switch (k)
        {
            case Peak: b0 = 1 + al * A; b1 = -2 * cs; b2 = 1 - al * A; a0 = 1 + al / A; a1 = -2 * cs; a2 = 1 - al / A; break;
            case LowShelf:
            {
                const double sq = 2.0 * std::sqrt (A) * al;
                b0 = A * ((A + 1) - (A - 1) * cs + sq); b1 = 2 * A * ((A - 1) - (A + 1) * cs); b2 = A * ((A + 1) - (A - 1) * cs - sq);
                a0 = (A + 1) + (A - 1) * cs + sq; a1 = -2 * ((A - 1) + (A + 1) * cs); a2 = (A + 1) + (A - 1) * cs - sq; break;
            }
            case HighShelf:
            {
                const double sq = 2.0 * std::sqrt (A) * al;
                b0 = A * ((A + 1) + (A - 1) * cs + sq); b1 = -2 * A * ((A - 1) + (A + 1) * cs); b2 = A * ((A + 1) + (A - 1) * cs - sq);
                a0 = (A + 1) - (A - 1) * cs + sq; a1 = 2 * ((A - 1) - (A + 1) * cs); a2 = (A + 1) - (A - 1) * cs - sq; break;
            }
            case LP: b0 = (1 - cs) / 2; b1 = 1 - cs; b2 = b0; a0 = 1 + al; a1 = -2 * cs; a2 = 1 - al; break;
            default: b0 = (1 + cs) / 2; b1 = -(1 + cs); b2 = b0; a0 = 1 + al; a1 = -2 * cs; a2 = 1 - al; break;
        }
        b0 /= a0; b1 /= a0; b2 /= a0; a1 /= a0; a2 /= a0;
    }
    double operator() (double x) noexcept { const double y = b0 * x + z1; z1 = b1 * x - a1 * y + z2; z2 = b2 * x - a2 * y; return y; }
    void reset() { z1 = z2 = 0.0; }
};

// -----------------------------------------------------------------------------------------------------------
/** Optical leveler: PEAK REDUCTION drives the detector, the "cell" has a fast attack (~10 ms) and a two-stage
    program-dependent release (quick first half, slow tail), EMPHASIS tilts what the detector hears,
    COMP/LIMIT changes the ratio, TUBE is the make-up stage character, MIX = parallel blend. Stereo-linked. */
class Opto
{
public:
    struct Settings { float peak = 0.3f, gainDb = 0.0f, tube = 0.3f, emphasis = 0.0f, mix = 1.0f; bool limit = false; };
    void prepare (double sampleRate)
    {
        fs = sampleRate;
        aAtt = coef (0.010); aRelFast = coef (0.060); aRelSlow = coef (1.6); aChargeSlow = coef (0.35);
        lastEmph = 99.0f;
        reset();
    }
    void reset() { gF = gS = 0.0; for (auto& s : sc) s.reset(); for (auto& t : tube) t.reset(); dcX[0] = dcX[1] = dcY[0] = dcY[1] = 0.0; }
    void set (const Settings& s)
    {
        st = s;
        if (std::abs (s.emphasis - lastEmph) > 0.002f)
        {
            lastEmph = s.emphasis;
            // detector tilt: + = listens to the highs (softer, smoother top), - = listens to the lows (thicker, pumps more)
            sc[0].set (Bq::HighShelf, fs, 2500.0, 0.7, 12.0 * s.emphasis);
            sc[1].set (Bq::LowShelf, fs, 180.0, 0.7, -9.0 * s.emphasis);
        }
    }
    double grDb() const { return grNow; }

    void process (float* l, float* r, int n) noexcept
    {
        const double drive = std::pow (10.0, (-12.0 + 48.0 * st.peak) / 20.0);    // detector gain
        const double ratio = st.limit ? 12.0 : 3.0, knee = st.limit ? 4.0 : 9.0, thr = -18.0;
        const double makeup = std::pow (10.0, st.gainDb / 20.0);
        const double td = 1.0 + 3.2 * st.tube, bias = 0.12 * st.tube;
        const double tb0 = std::tanh (td * bias);
        const double tubeNorm = 1.0 / (td * 0.5 * (1.0 - tb0 * tb0));            // unity gain for small signals
        const double wet = st.mix, dryM = 1.0 - st.mix;
        double grMax = 0.0;
        for (int i = 0; i < n; ++i)
        {
            const double xl = l[i], xr = r != nullptr ? r[i] : xl;
            const double m = sc[1] (sc[0] (0.5 * (xl + xr))) * drive;
            const double lev = 20.0 * std::log10 (std::abs (m) + 1.0e-9);
            // soft-knee gain computer
            const double over = lev - thr;
            double target;
            if (over <= -knee * 0.5) target = 0.0;
            else if (over >= knee * 0.5) target = over * (1.0 - 1.0 / ratio);
            else { const double k = over + knee * 0.5; target = (1.0 - 1.0 / ratio) * k * k / (2.0 * knee); }
            // optical cell: fast part + slow part (the slow part charges with sustained reduction)
            gF += (target - gF) * (target > gF ? aAtt : aRelFast);
            gS += (target - gS) * (target > gS ? aChargeSlow : aRelSlow);
            const double gr = 0.6 * gF + 0.4 * std::max (gS, 0.0);
            grMax = std::max (grMax, gr);
            const double g = std::pow (10.0, -gr / 20.0) * makeup;
            for (int c = 0; c < 2; ++c)
            {
                double y = (c == 0 ? xl : xr) * g;
                if (st.tube > 0.001f)
                {
                    // asymmetric tube stage: even harmonics + soft compression of peaks
                    y = (tube[c] (td * (y * 0.5 + bias)) - tb0) * tubeNorm;
                    // DC blocker for the bias
                    const double yo = y - dcX[c] + 0.9995 * dcY[c]; dcX[c] = y; dcY[c] = yo; y = yo;
                }
                const double out = (c == 0 ? xl : xr) * dryM + y * wet;
                if (c == 0) l[i] = (float) out; else if (r != nullptr) r[i] = (float) out;
            }
        }
        grNow = grMax;
    }
private:
    double coef (double t) const { return 1.0 - std::exp (-1.0 / (t * fs)); }
    double fs = 48000.0, aAtt = 0.01, aRelFast = 0.001, aRelSlow = 0.0001, aChargeSlow = 0.001;
    double gF = 0.0, gS = 0.0, grNow = 0.0;
    double dcX[2] {}, dcY[2] {};
    Settings st;
    float lastEmph = 99.0f;
    std::array<Bq, 2> sc;
    std::array<TanhADAA, 2> tube;
};

// -----------------------------------------------------------------------------------------------------------
class ColorEq
{
public:
    static constexpr int NB = 7;
    static constexpr double freqs[NB] = { 60.0, 150.0, 400.0, 1000.0, 2500.0, 6000.0, 12000.0 };
    void prepare (double sampleRate) { fs = sampleRate; for (auto& v : last) v = 1e9f; lastColor = -1.0f; reset(); }
    void reset() { for (auto& c : bands) for (auto& b : c) b.reset(); for (auto& c : top) c.reset(); for (auto& s : sat) s.reset(); for (auto& c : lowSplit) c.reset(); }
    void set (const float* gainsDb, float color)
    {
        bool dirty = std::abs (color - lastColor) > 0.002f;
        for (int b = 0; b < NB; ++b) if (std::abs (gainsDb[b] - last[(size_t) b]) > 0.01f) dirty = true;
        col = color;
        if (! dirty) return;
        lastColor = color;
        for (int b = 0; b < NB; ++b) last[(size_t) b] = gainsDb[b];
        // clean: tight curves (Q 1.3); passive: broad overlapping curves (Q 0.55) like an inductor / passive network
        const double q = 1.3 + (0.55 - 1.3) * color;
        for (int c = 0; c < 2; ++c)
        {
            bands[(size_t) c][0].set (Bq::LowShelf, fs, 115.0 * (1.0 + 0.3 * color), 0.7, gainsDb[0]);      // full effect at 60 Hz
            for (int b = 1; b < NB - 1; ++b) bands[(size_t) c][(size_t) b].set (Bq::Peak, fs, freqs[b], q, gainsDb[b]);
            bands[(size_t) c][NB - 1].set (Bq::HighShelf, fs, 6800.0 * (1.0 - 0.2 * color), 0.7, gainsDb[NB - 1]);   // full effect at 12 kHz
            // the passive side rounds the very top off (transformer + output network)
            top[(size_t) c].set (Bq::LP, fs, 21000.0 - 6000.0 * color, 0.6, 0.0);
            lowSplit[(size_t) c].set (Bq::LP, fs, 140.0, 0.7, 0.0);
        }
    }
    void process (float* l, float* r, int n) noexcept
    {
        const double sat = 2.5 * col;            // transformer: low end saturates first (weight, glue)
        for (int c = 0; c < 2; ++c)
        {
            float* x = c == 0 ? l : r;
            if (x == nullptr) continue;
            auto& bs = bands[(size_t) c];
            for (int i = 0; i < n; ++i)
            {
                double y = x[i];
                for (auto& b : bs) y = b (y);
                if (col > 0.001f)
                {
                    const double lo = lowSplit[(size_t) c] (y);
                    const double s = sat > 1e-6 ? this->sat[(size_t) c] (lo * (1.0 + sat)) / (1.0 + sat) : lo;
                    y += (s - lo) + 0.12 * col * lo;     // saturated lows + a little low-end bump
                    y = top[(size_t) c] (y);
                }
                x[i] = (float) y;
            }
        }
    }
private:
    double fs = 48000.0;
    float col = 0.0f, lastColor = -1.0f;
    std::array<float, NB> last {};
    std::array<std::array<Bq, NB>, 2> bands;
    std::array<Bq, 2> top, lowSplit;
    std::array<TanhADAA, 2> sat;
};
} // namespace vx
