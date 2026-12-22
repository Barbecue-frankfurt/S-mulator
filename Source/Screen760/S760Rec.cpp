#include "S760Rec.h"
#include <algorithm>
#include <cmath>

namespace s760
{
static int16_t toS16 (float v) { return (int16_t) std::max (-32768.f, std::min (32767.f, std::round (v * 32767.f))); }

int Recorder::lit (float p)
{
    if (p <= 1e-6f) return 0;
    const float db = 20.f * std::log10 (p);
    return std::max (0, std::min (16, (int) std::lround (16.f * (1.f + db / 48.f))));
}

std::string Recorder::arm (const RecCfg& c, double hostRate)
{
    if (hostRate < 8000.0 || c.secs <= 0.0) return "Cannot Execute";
    st.store (Idle, std::memory_order_release);
    cfg = c; rate = hostRate;
    maxN = (int) (c.secs * hostRate);
    preN = c.trigType == 1 || c.trigType == 2 ? (int) (c.preSec * hostRate) : 0;
    ringN = c.trigType == 3 ? maxN : preN;
    want = preN + maxN;
    thrLin = c.thr <= 0 ? 0.f : std::pow (10.f, (float) ((c.thr / 127.0 - 1.0) * 48.0 / 20.0));
    const int chs = c.stereo ? 2 : 1;
    const size_t total = (size_t) std::max (want, ringN) + 2;
    try { for (int k = 0; k < chs; ++k) { data[k].assign (total, 0); ring[k].assign ((size_t) std::max (1, ringN), 0); } }
    catch (...) { return "Memory full"; }
    for (int k = chs; k < 2; ++k) { data[k].clear(); ring[k].clear(); }
    ringFill = ringW = 0; got.store (0); nMarks.store (0); marksAt[0] = marksAt[1] = -1;
    startReq = stopReq = markReq = midiFlag = false;
    st.store (Armed, std::memory_order_release);
    return "";
}

void Recorder::start() { if (state() == Armed) startReq.store (true, std::memory_order_release); }
void Recorder::mark() { if (state() == Rec) markReq.store (true, std::memory_order_release); }
void Recorder::stop() { const int s = state(); if (s == Rec || s == Wait) stopReq.store (true, std::memory_order_release); }
void Recorder::cancel() { st.store (Idle, std::memory_order_release); startReq = stopReq = markReq = false; got.store (0); nMarks.store (0); }

void Recorder::beginRecording()
{
    const int chs = cfg.stereo ? 2 : 1;
    const int fill = std::min (ringFill, ringN);
    for (int k = 0; k < chs; ++k)
        for (int i = 0; i < fill; ++i)                                           // oldest first
            data[k][(size_t) i] = ring[k][(size_t) ((ringW - fill + i + ringN * 2) % ringN)];
    got.store (fill); target = fill + maxN;
    st.store (Rec, std::memory_order_release);
}

void Recorder::feed (const float* l, const float* r, int n, double hostRate)
{
    if (! r) r = l;
    float a = pkL.load (std::memory_order_relaxed) * std::exp (-(float) n / (float) (hostRate * 0.18)), b = pkR.load (std::memory_order_relaxed) * std::exp (-(float) n / (float) (hostRate * 0.18));
    for (int i = 0; i < n; ++i) { a = std::max (a, std::fabs (l[i])); b = std::max (b, std::fabs (r[i])); }
    pkL.store (a, std::memory_order_relaxed); pkR.store (b, std::memory_order_relaxed);
    int s = st.load (std::memory_order_acquire);
    if (s == Idle || s == Done) return;
    const bool stereo = cfg.stereo;
    if (startReq.exchange (false) && s == Armed)
    {
        if (cfg.trigType == 3) { beginRecording(); got.store (std::min (ringFill, ringN)); st.store (Done, std::memory_order_release); return; }     // Prev: the last Sampling Time
        if (cfg.trigType == 2 || ((cfg.trigSrc == 0) && cfg.thr <= 0)) { beginRecording(); s = Rec; }
        else { st.store (Wait, std::memory_order_release); s = Wait; midiFlag.store (false); }
    }
    if (stopReq.exchange (false))
    {
        if (s == Rec) { st.store (Done, std::memory_order_release); return; }
        if (s == Wait) { cancel(); return; }
    }
    if (markReq.exchange (false) && s == Rec && nMarks.load() < 2) { marksAt[nMarks.load()] = got.load(); nMarks.fetch_add (1); }
    for (int i = 0; i < n; ++i)
    {
        const float xl = l[i], xr = stereo ? r[i] : 0.5f * (l[i] + r[i]);
        if (s == Armed || s == Wait)
        {
            bool go = false;
            if (s == Wait) go = cfg.trigSrc == 1 ? midiFlag.exchange (false) : std::max (std::fabs (l[i]), std::fabs (r[i])) >= thrLin;
            if (! go)
            {
                if (ringN > 0) { ring[0][(size_t) ringW] = toS16 (xl); if (stereo) ring[1][(size_t) ringW] = toS16 (xr); ringW = (ringW + 1) % ringN; if (ringFill < ringN) ++ringFill; }
                continue;
            }
            beginRecording(); s = Rec;
        }
        const int g = got.load (std::memory_order_relaxed);
        data[0][(size_t) g] = toS16 (xl); if (stereo) data[1][(size_t) g] = toS16 (xr);
        got.store (g + 1, std::memory_order_relaxed);
        if (g + 1 >= target) { st.store (Done, std::memory_order_release); return; }
    }
}

bool Recorder::take (Take& out)
{
    if (state() != Done) return false;
    const int n = got.load();
    out.n = n; out.hostRate = rate; out.stereo = cfg.stereo; out.nMarks = nMarks.load();
    for (int k = 0; k < 2; ++k) { out.ch[k].clear(); if (k == 0 || cfg.stereo) { out.ch[k].resize ((size_t) n); for (int i = 0; i < n; ++i) out.ch[k][(size_t) i] = data[k][(size_t) i] / 32768.f; } }
    for (int k = 0; k < 2; ++k) out.marks[k] = marksAt[k];
    for (int k = 0; k < 2; ++k) { std::vector<int16_t>().swap (data[k]); std::vector<int16_t>().swap (ring[k]); }
    st.store (Idle, std::memory_order_release);
    return true;
}

// RBJ shelving filters
struct Bq
{
    double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;
    void shelf (bool high, double fs, double f0, double dB)
    {
        if (std::fabs (dB) < 1e-6 || f0 >= fs * 0.49) { *this = Bq(); return; }
        const double A = std::pow (10.0, dB / 40.0), w = 2.0 * 3.14159265358979 * f0 / fs, cs = std::cos (w), sn = std::sin (w);
        const double al = sn / 2.0 * std::sqrt (2.0), tq = 2.0 * std::sqrt (A) * al;
        double a0;
        if (high) { b0 = A * ((A + 1) + (A - 1) * cs + tq); b1 = -2 * A * ((A - 1) + (A + 1) * cs); b2 = A * ((A + 1) + (A - 1) * cs - tq); a0 = (A + 1) - (A - 1) * cs + tq; a1 = 2 * ((A - 1) - (A + 1) * cs); a2 = (A + 1) - (A - 1) * cs - tq; }
        else { b0 = A * ((A + 1) - (A - 1) * cs + tq); b1 = 2 * A * ((A - 1) - (A + 1) * cs); b2 = A * ((A + 1) - (A - 1) * cs - tq); a0 = (A + 1) + (A - 1) * cs + tq; a1 = -2 * ((A - 1) + (A + 1) * cs); a2 = (A + 1) + (A - 1) * cs - tq; }
        b0 /= a0; b1 /= a0; b2 /= a0; a1 /= a0; a2 /= a0; z1 = z2 = 0;
    }
    double run (double x) { const double y = b0 * x + z1; z1 = b1 * x - a1 * y + z2; z2 = b2 * x - a2 * y; return y; }
};

std::vector<float> renderChannel (const std::vector<float>& in, double hostRate, double targetRate, const EqCfg& eq, double gainDb)
{
    std::vector<float> x (in);
    const float g = (float) std::pow (10.0, gainDb / 20.0);
    Bq h, lo; if (eq.on) { h.shelf (true, hostRate, eq.hf, eq.hg); lo.shelf (false, hostRate, eq.lf, eq.lg); }
    for (auto& v : x) { double d = v; if (eq.on) d = lo.run (h.run (d)); v = (float) d * g; }
    const long total = (long) x.size();
    const long nOut = (long) std::floor ((double) total / hostRate * targetRate);
    std::vector<float> out ((size_t) std::max (0L, nOut), 0.f);
    const double ratio = hostRate / targetRate;
    for (long i = 0; i < nOut; ++i)
    {
        const double pos = (double) i * ratio;
        if (ratio > 1.0)                                                         // down: average over the source span
        {
            const long a = (long) pos, e = std::min (total, std::max (a + 1, (long) (pos + ratio)));
            double sum = 0; for (long k = a; k < e; ++k) sum += x[(size_t) k];
            out[(size_t) i] = (float) (sum / (double) (e - a));
        }
        else
        {
            const long a = std::min (total - 1, (long) pos); const double fr = pos - (double) a;
            const float x0 = x[(size_t) a], x1 = x[(size_t) std::min (a + 1, total - 1)];
            out[(size_t) i] = (float) (x0 + (x1 - x0) * fr);
        }
    }
    return out;
}
}
