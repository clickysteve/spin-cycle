// Sound goes in, gets cut up into garments, and goes round. Drum.h does the physics; this decides what it sounds like.
// Everything happens on a clock of its own, about 750 steps a second, so it comes out the same whatever block size the host uses.
#pragma once
#include "Drum.h"
#include "Programmes.h"
#include <atomic>
#include <memory>
#include <vector>

namespace wash
{
enum class Pocket { nothing, change, keys, duck, brick };
enum Kind { sock, undies, tee, jumper, jeans, towel, numKinds };
constexpr int kLine = 8, kSlots = kMaxGarments + kLine + 6, kVoices = 56, kMaxBubbles = 28;
constexpr double kMaxSeconds = 2.0;

struct Host { bool known = false, playing = false, hasPpq = false; double bpm = 120, ppq = 0, barBeats = 4; };

struct Controls
{
    int programme = 0;
    double chopBeats = 0;        // 0: when it hears a hit
    double turnBeats = 2;        // 0: by hand, from rpm
    double ironBeats = 0.25;
    double cycleBars = 0;        // 0: stay on this programme
    Pocket pocket = Pocket::nothing;
    float rpm = 50, water = 0.3f, heat = 30, suds = 0.2f, softener = 0.15f, gravity = 1, fresh = 1, iron = 0.5f, insideOut = 0, colourRun = 0,
          fade = 0, wobble = 0.15f, length = 1, pocketLevel = 0.5f, width = 1, mix = 0.5f, levelDb = 0, peg = 0;
    int load = 9;
    bool door = false, kick = false;   // door: locked, so nothing goes in or out
};

struct Fragment   // a garment, folded up to go in a project file
{
    std::vector<float> l, r; int kind = 0, colour = 0; float low = 0, high = 0, life = 1; int size = 0; bool insideOut = false; double rate = 0;   // 0: the same as the engine
};
using Laundry = std::vector<Fragment>;

struct Picture   // for the window: what is going on in there
{
    struct Thing { bool live = false, garment = true, insideOut = false; int kind = 0, colour = 0, stain = -1; float x = 0, y = 0, r = 0, angle = 0, wet = 0, life = 1, glow = 0, size = 0; uint32_t id = 0; };
    struct Bubble { bool live = false; float x = 0, y = 0, r = 0; };
    std::array<Thing, kMaxBodies> body; std::array<Bubble, kMaxBubbles> bubble; std::array<Thing, kLine> line;
    float angle = 0, omega = 0, water = 0, foam = 0, shakeX = 0, shakeY = 0, flung = 0, gees = 0, rpm = 0, pegGlow = 0, phase = -1, in = 0, out = 0; int garments = 0; bool paused = false;
};

class WashEngine
{
public:
    void prepare (double sampleRate)
    {
        rate = sampleRate; stepLen = std::max (16, (int) std::lround (sampleRate / 750)); dt = (float) (stepLen / rate);
        maxLen = (int) (kMaxSeconds * rate) + 8;
        for (auto& s : slots) { s.a[0].assign ((size_t) maxLen + 4, 0); s.a[1].assign ((size_t) maxLen + 4, 0); }
        size_t n = 1; while (n < (size_t) maxLen + (size_t) (0.1 * rate) + 8192) n *= 2;
        for (auto& r : ring) r.assign (n, 0);
        mask = (int64_t) n - 1;
        for (size_t i = 0; i < 4; ++i) foamLine[i].assign ((size_t) (rate * std::array<double, 4> { 0.0297, 0.0411, 0.0533, 0.0677 }[i]) + 1, 0);
        for (auto& e : echoLine) e.assign ((size_t) (rate * 2.05) + 4, 0);
        kLow = 1 - std::exp (-kTwoPi * 250 / (float) rate); kHigh = 1 - std::exp (-kTwoPi * 2500 / (float) rate);
        reset();
    }
    void reset()
    {
        for (auto& r : ring) std::fill (r.begin(), r.end(), 0.0f);
        for (auto& s : slots) s.state = Slot::empty;
        for (auto& v : voices) v = Voice();
        for (auto& c : clinks) c = Clink();
        for (auto& f : foamLine) std::fill (f.begin(), f.end(), 0.0f);
        for (auto& e : echoLine) std::fill (e.begin(), e.end(), 0.0f);
        drum.reset(); dice = dice2 = Dice(); for (auto& i : inDrum) i = -1; line.fill (-1); bubbles = {}; slotUse.fill ({ -1, 0 }); info = {};
        now = fragStart = 0; stepPos = 0; freeBeat = 0; omega = 0; water = 0; foam = 0; slow = 0; peakStep = 0; lowE = midE = highE = 0; lpA = lpB = 0; fragPeak = 0;
        quiet = 0; born = 0; colours = 0; pegGlow = 0; lastCut = -1; wasPocket = Pocket::nothing; foamAt.fill (0); foamLp.fill (0); echoAt = 0; echoLp[0] = echoLp[1] = 0; gainSmooth = -1; lastKick = false;
        outPeak = inPeak = 0; lastPeak = 0; echoTime = -1;
    }

    // ---- from the window. Any thread.
    std::atomic<int> kicks { 0 }, throwBack { -1 }, emptyLine { 0 };
    std::atomic<int> held { -1 }; std::atomic<float> heldX { 0 }, heldY { 0 };   // a garment somebody has hold of
    bool look (Picture& p) { if (busy.test_and_set (std::memory_order_acquire)) return false; p = shown; busy.clear (std::memory_order_release); return true; }

    // ---- the load, for the project file. Message thread only.
    Laundry takeOut() const
    {
        Laundry out;
        for (int b = 0; b < kMaxGarments; ++b)
        {
            const int s = inDrum[(size_t) b].load (std::memory_order_acquire); if (s < 0) continue;
            const auto& q = slots[(size_t) s]; const auto gen = q.gen.load (std::memory_order_acquire); const int n = std::min (q.len, maxLen);
            Fragment f; f.l.assign (q.a[0].begin(), q.a[0].begin() + n); f.r.assign (q.a[1].begin(), q.a[1].begin() + n);
            f.kind = q.kind; f.colour = q.colour; f.low = q.low; f.high = q.high; f.life = q.life; f.size = q.size; f.insideOut = q.insideOut; f.rate = q.tune * rate;
            if (gen == q.gen.load (std::memory_order_acquire) && n > 0) out.push_back (std::move (f));
        }
        return out;
    }
    void putIn (std::unique_ptr<Laundry> l) { tidyUp(); delete basket.exchange (l.release()); }
    bool waiting() const { return basket.load() != nullptr; }   // something was put in that the engine has not got round to
    ~WashEngine() { delete basket.exchange (nullptr); tidyUp(); delete unpacking; }
    double sampleRate() const { return rate; }

    void process (const float* inL, const float* inR, float* outL, float* outR, int n, const Controls& c, const Host& h)
    {
        ctl = c; host = h;
        const double perSample = h.bpm / 60.0 / rate; const bool locked = h.playing && h.hasPpq;
        if (gainSmooth < 0) { gainSmooth = 1; dryNow = dryOf (c.mix); wetNow = wetOf (c.mix); trimNow = programmes()[(size_t) std::clamp (c.programme, 0, kProgrammes - 1)].gain; levelNow = std::pow (10.0f, c.levelDb / 20); }
        for (int at = 0; at < n;)
        {
            if (stepPos == 0) { if (locked) freeBeat = h.ppq + at * perSample; tick (freeBeat); freeBeat += stepLen * perSample; }
            const int some = std::min (n - at, stepLen - stepPos);
            for (int i = 0; i < some; ++i)
            {
                const float l = clean (inL[at + i]), r = clean (inR[at + i]), m = 0.5f * (l + r);
                ring[0][(size_t) (now & mask)] = l; ring[1][(size_t) (now & mask)] = r; ++now;
                lpA += kLow * (m - lpA); lpB += kHigh * (m - lpB);
                const float lo = lpA, hi = m - lpB, mid = m - lo - hi, e = std::max (std::abs (l), std::abs (r));
                lowE += lo * lo; highE += 14 * hi * hi; midE += 4 * mid * mid;   // music has far more energy in the bass, so weigh it as an ear would
                 peakStep = std::max (peakStep, e); fragPeak = std::max (fragPeak, e);
                dryL[(size_t) i] = l; dryR[(size_t) i] = r;
            }
            render (outL + at, outR + at, some);
            stepPos += some; at += some; if (stepPos == stepLen) stepPos = 0;
        }
    }

private:
    // ---- where garments are kept: in the drum, on the washing line, or nowhere
    struct Slot
    {
        enum State { empty, drum, line } state = empty;
        std::array<std::vector<float>, 2> a; int len = 0; std::atomic<uint32_t> gen { 0 };
        int kind = 0, colour = 0, size = 0, stain = -1; uint32_t stainGen = 0; float stainAmt = 0, low = 0, high = 0, life = 1; bool insideOut = false; uint32_t born = 0; double tune = 1;
    };
    struct Voice
    {
        bool on = false; int slot = -1, body = -1, stain = -1; uint32_t gen = 0; float stainAmt = 0, follow = 0;
        double pos = 0, rate = 1; int dir = 1, stretch = 1, wait = 0; int64_t t = 0, len = 0; float attack = 1, release = 1, fade = 1, fadeBy = 0;
        float gain = 0, bright = 1, a = 1, da = 0, gl = 0, gr = 0, dgl = 0, dgr = 0, drive = 0, bend = 1; std::array<float, 4> z {}; bool fresh = true, bubble = false; float pan = 0;
    };
    struct Clink { bool on = false; int n = 0, type = 0; std::array<float, 4> phase {}, inc {}, amp {}, decay {}; float glide = 1, noise = 0, gl = 0, gr = 0; int t = 0; };

    static float clean (float v) { return std::isfinite (v) ? std::clamp (v, -8.0f, 8.0f) : 0.0f; }
    static float dryOf (float m) { return std::min (1.0f, 2 * (1 - m)); }
    static float wetOf (float m) { return std::min (1.0f, 2 * m); }
    static float smooth (float t) { t = std::clamp (t, 0.0f, 1.0f); return t * t * (3 - 2 * t); }

    // ---- 750 times a second
    void tick (double beat)
    {
        const auto& prog = programmes()[(size_t) std::clamp (ctl.programme, 0, kProgrammes - 1)];
        const double perBeat = 60.0 / std::max (20.0, host.bpm);
        const bool stopped = host.known && ! host.playing, paused = stopped && ctl.door;
        info.paused = paused;

        listen (beat, perBeat, stopped);
        chores();

        // ---- the whole cycle: fill, wash, rinse, spin, stop
        float speedMul = 1, waterMul = 1; info.phase = -1;
        if (ctl.cycleBars > 0)
        {
            const double whole = ctl.cycleBars * std::max (1.0, host.barBeats); const float u = (float) (beat / whole - std::floor (beat / whole)); info.phase = u;
            if (u < 0.125f) { waterMul = u / 0.125f; speedMul = 0.5f; }
            else if (u < 0.5f) {}
            else if (u < 0.75f) waterMul = 0.5f + 0.5f * std::cos (kTwoPi * (u - 0.5f) * 8);
            else if (u < 0.97f) { waterMul = std::max (0.0f, 1 - (u - 0.75f) * 12); speedMul = std::exp2 (std::min (4.0f, (u - 0.75f) / 0.055f + 0.5f)); }
            else { waterMul = 0; speedMul = 0; }
        }
        if (&prog == &programmes()[8]) waterMul *= 0.55f + 0.45f * std::cos (kTwoPi * (float) std::fmod (std::abs (beat), 8.0) / 8);
        const float wantWater = prog.water < 0 ? 0.0f : std::min (0.92f, (ctl.water > 0.005f ? ctl.water + prog.water * (1 - ctl.water) * 0.6f : 0.0f) * waterMul);
        water += (wantWater - water) * std::min (1.0f, dt * 3.0f);

        // ---- the motor. In time, the whole drum runs at the song's pace, so that things land in the same places at any tempo.
        const bool synced = ctl.turnBeats > 0; const float pace = synced ? (float) std::clamp (host.bpm / 120.0, 0.3, 2.5) : 1.0f;
        const float base = synced ? (float) (kTwoPi / (ctl.turnBeats * 0.5)) : ctl.rpm * kTwoPi / 60.0f;
        float want = base * prog.speed * speedMul * motion (prog.motion, beat, synced ? ctl.turnBeats : 60.0 / std::max (1.0f, ctl.rpm) / perBeat);
        if (paused) want = 0;
        want = std::clamp (want, -126.0f, 126.0f);
        omega += (want - omega) * std::min (1.0f, dt * (prog.motion == Motion::lurch ? 40.0f : paused ? 3.0f : 14.0f));

        Weather w; w.omega = omega; w.gravity = kEarth * ctl.gravity; w.water = water; w.bounce = 0.12f + prog.bounce * 0.95f * (1 - 0.7f * ctl.softener); w.cling = prog.cling * (1 - 0.8f * ctl.softener);
        w.boil = prog.boil * (paused ? 0.0f : 1.0f) + std::max (0.0f, (ctl.heat - 75) / 20) * 0.35f; w.current = prog.current; w.peg = ctl.peg;
        if (ctl.kick && ! lastKick) drum.kick();
        lastKick = ctl.kick;
        if (const int k = kicks.exchange (0); k > 0) drum.kick();
        hold();
        drum.step (dt * pace, w);

        if (! paused) for (int i = 0; i < drum.numHits; ++i) happened (drum.hits[(size_t) i], prog, beat, perBeat, pace);
        if (paused) foam *= 1 - dt; else lather();
        follow();
        pegGlow *= 1 - dt * 7;
        if (++sinceShown >= 8) { sinceShown = 0; show (pace); }
        peakStep = 0;
    }

    static float motion (Motion m, double beat, double turnBeats)
    {
        const auto wave = [&] (double every) { return std::sin (kTwoPi * (float) (beat / every - std::floor (beat / every))); };
        switch (m)
        {
            case Motion::rock:         return 1.25f * wave (std::max (1.0, turnBeats * 2));
            case Motion::swish:        { const float s = wave (std::max (2.0, turnBeats * 4)); return std::copysign (std::min (1.0f, std::abs (s) * 1.8f), s); }
            case Motion::still:        return 0;
            case Motion::backAndForth: return std::fmod (std::floor (beat / 2) + 1e6, 2.0) < 1 ? 1.0f : -1.0f;
            case Motion::climb:        { const float u = (float) (beat / 16 - std::floor (beat / 16)); return u < 0.94f ? std::exp2 (std::floor (u / 0.94f * 16) * 0.25f) : 0.25f; }   // four bars, then lets go
            case Motion::rumble:       return 0.85f + 0.3f * wave (1.0);
            case Motion::lurch:
            {
                Dice d; d.s = 0x9e3779b9u ^ ((uint32_t) (int64_t) std::floor (beat * 1.0 + 1e-6) * 2654435761u); if (d.s == 0) d.s = 1; d.next(); d.next();
                static constexpr float speeds[] { 1, 1, 2, 4, 0, -1, -2, 0.5f }; return speeds[std::min (7, (int) (d.next() * 8))];
            }
            case Motion::steady: default: return 1;
        }
    }

    // ---- cutting up what comes in
    void listen (double beat, double perBeat, bool stopped)
    {
        inPeak = std::max (peakStep, inPeak * (1 - dt * 5));
        slow += (peakStep - slow) * std::min (1.0f, dt * (peakStep > slow ? 25.0f : 9.0f));
        const int64_t length = now - fragStart; const double secs = (double) length / rate;
        bool cut = false; int64_t end = now;
        if (ctl.chopBeats > 0)
        {
            const auto which = (int64_t) std::floor ((beat + 0.002 / perBeat) / ctl.chopBeats + 1e-6);   // a hair early, so as not to clip the front of a drum
            cut = which != lastCut; lastCut = which;
        }
        else
        {
            const bool hit = peakStep > 0.012f && peakStep > lastPeak * 1.6f && peakStep > slow * 1.7f && secs > 0.07;
            cut = hit || secs > 1.0; if (hit) end = now - stepLen - (int64_t) (0.002 * rate);
        }
        lastPeak = std::max (peakStep, lastPeak * (1 - dt * 14));
        if (secs >= kMaxSeconds - 0.01 && ctl.chopBeats <= 0) cut = true;
        quiet = peakStep > 0.001f ? 0.0 : quiet + dt;
        if (cut)
        {
            const int len = (int) std::min<int64_t> (end - fragStart, maxLen);
            if (! ctl.door && fragPeak > 0.004f && len > (int) (0.02 * rate) && (count() < ctl.load || dice.next() < ctl.fresh)) wear (len);
            fragStart = end; lowE = midE = highE = 0; fragPeak = 0;
        }
        // Nothing coming in: the load is taken out piece by piece, unless the door is locked.
        if (! ctl.door && quiet > std::max (2.0, 8 * perBeat * (stopped ? 0.5 : 1.0)) && std::fmod (quiet, std::max (0.15, perBeat * 0.5)) < dt) takeOldest();
        while (count() > ctl.load) if (! takeOldest()) break;
    }
    int count() const { int n = 0; for (int i = 0; i < kMaxGarments; ++i) n += drum.bodies[(size_t) i].live; return n; }
    int freeSlot() const
    {
        for (int i = 0; i < kSlots; ++i)
        {
            if (slots[(size_t) i].state != Slot::empty) continue;
            bool used = false; for (const auto& v : voices) used |= v.on && (v.slot == i || v.stain == i);
            if (! used) return i;
        }
        return -1;
    }
    void wear (int len)   // makes a garment, and throws it in
    {
        const int s = freeSlot(); if (s < 0) return;
        auto& q = slots[(size_t) s]; q.gen.fetch_add (1, std::memory_order_acq_rel);
        for (size_t c = 0; c < 2; ++c) for (int i = 0; i < len; ++i) q.a[c][(size_t) i] = ring[c][(size_t) ((fragStart + i) & mask)];
        for (auto& c : q.a) std::fill (c.begin() + len, c.begin() + std::min (len + 4, maxLen + 4), 0.0f);
        const float total = lowE + midE + highE + 1e-9f; const double secs = len / rate;
        q.len = len; q.low = lowE / total; q.high = highE / total; q.life = 1; q.tune = 1; q.size = 0; q.stain = -1; q.stainAmt = 0; q.insideOut = false;
        // the sound decides: long is a towel, bass is denim, treble is a sock
        q.kind = secs > 0.45 ? towel : q.low > 0.55f ? (secs > 0.16 ? jeans : jumper) : q.high > 0.45f ? (secs > 0.2 ? undies : sock) : secs > 0.2 ? tee : undies;
        q.colour = colours++ % 8;
        dress (s, 0.35f * dice.both(), -0.45f);
    }
    void dress (int s, float x, float y)
    {
        while (count() >= std::min (kMaxGarments, std::max (1, ctl.load))) if (! takeOldest()) return;
        for (int i = 0; i < kMaxGarments; ++i)
        {
            auto& b = drum.bodies[(size_t) i]; if (b.live) continue;
            auto& q = slots[(size_t) s]; const float secs = (float) (q.len / rate);
            b = Body(); b.live = true; b.x = x; b.y = y; b.vx = -x; b.vy = 1; b.spin = 6 * dice.both(); b.angle = 3 * dice.both(); b.air = 0.1f;
            b.r = (0.13f + 0.13f * std::sqrt (std::min (1.0f, secs))) * (ctl.load > 9 ? std::sqrt (9.0f / (float) ctl.load) * 0.5f + 0.5f : 1.0f);
            b.mass = 0.45f + 2.4f * q.low + 0.5f * std::min (1.0f, secs); b.density = 0.82f + 0.75f * q.low;
            q.state = Slot::drum; q.born = ++born; pending[(size_t) i] = -1; lastVoice[(size_t) i] = 1e6f; glow[(size_t) i] = 0;
            inDrum[(size_t) i].store (s, std::memory_order_release); return;
        }
    }
    bool takeOldest()
    {
        int best = -1; for (int i = 0; i < kMaxGarments; ++i) if (drum.bodies[(size_t) i].live && (best < 0 || slotOf (i).born < slotOf (best).born)) best = i;
        if (best < 0) return false;
        hangUp (best); return true;
    }
    void hangUp (int b)   // out of the drum, on to the line. The last one on the line goes in a drawer
    {
        const int s = inDrum[(size_t) b].exchange (-1, std::memory_order_acq_rel); drum.bodies[(size_t) b].live = false;
        for (auto& v : voices) if (v.on && v.body == b) v.body = -1;
        if (s < 0) return;
        if (line[kLine - 1] >= 0) slots[(size_t) line[kLine - 1]].state = Slot::empty;
        for (size_t i = kLine - 1; i > 0; --i) line[i] = line[i - 1];
        line[0] = s; slots[(size_t) s].state = Slot::line;
    }
    Slot& slotOf (int b) { return slots[(size_t) std::max (0, inDrum[(size_t) b].load (std::memory_order_relaxed))]; }

    void chores()   // things asked for by the window or the project
    {
        if (const int i = throwBack.exchange (-1); i >= 0 && i < kLine && line[(size_t) i] >= 0)
        {
            const int s = line[(size_t) i]; for (size_t j = (size_t) i; j + 1 < kLine; ++j) line[j] = line[j + 1];
            line[kLine - 1] = -1; slots[(size_t) s].life = 1; dress (s, 0.2f * dice.both(), -0.5f);
        }
        if (unpacking == nullptr && spareHook() != nullptr)
            if (auto* l = basket.exchange (nullptr)) { unpacking = l; unpacked = 0; for (int i = 0; i < kMaxGarments; ++i) if (drum.bodies[(size_t) i].live) hangUp (i); for (auto& i : line) { if (i >= 0) slots[(size_t) i].state = Slot::empty; i = -1; } }
        if (unpacking != nullptr)   // one a step, to spread the copying out
        {
            if (unpacked < unpacking->size() && unpacked < (size_t) kMaxGarments)
            {
                const auto& f = (*unpacking)[unpacked];
                if (const int s = freeSlot(); s >= 0)
                {
                    auto& q = slots[(size_t) s]; q.gen.fetch_add (1); q.len = std::min ({ (int) f.l.size(), (int) f.r.size(), maxLen });
                    std::copy_n (f.l.begin(), q.len, q.a[0].begin()); std::copy_n (f.r.begin(), q.len, q.a[1].begin());
                    for (auto& c : q.a) std::fill (c.begin() + q.len, c.begin() + std::min (q.len + 4, maxLen + 4), 0.0f);
                    q.kind = std::clamp (f.kind, 0, numKinds - 1); q.colour = f.colour & 7; q.low = std::clamp (f.low, 0.0f, 1.0f); q.high = f.high; q.life = std::clamp (f.life, 0.1f, 1.0f); q.size = std::clamp (f.size, -3, 3); q.insideOut = f.insideOut; q.tune = f.rate > 0 ? f.rate / rate : 1; q.stain = -1; q.stainAmt = 0;
                    if (q.len > 64) { const float a = (float) unpacked * 2.4f; dress (s, 0.5f * std::sin (a), -0.5f * std::cos (a)); }
                }
                ++unpacked;
            }
            else if (auto* e = spareHook()) { e->store (unpacking); unpacking = nullptr; }
        }
        if (ctl.pocket != wasPocket)
        {
            wasPocket = ctl.pocket; for (int i = kMaxGarments; i < kMaxBodies; ++i) drum.bodies[(size_t) i].live = false;
            const int n = ctl.pocket == Pocket::change ? 4 : ctl.pocket == Pocket::nothing ? 0 : 1;
            for (int i = 0; i < n; ++i)
            {
                auto& b = drum.bodies[(size_t) (kMaxGarments + i)]; b = Body(); b.live = true; b.garment = false; b.y = -0.3f; b.x = -0.3f + 0.2f * (float) i;
                switch (ctl.pocket) { case Pocket::change: b.r = 0.055f; b.mass = 0.25f; b.density = 5; break; case Pocket::keys: b.r = 0.09f; b.mass = 0.5f; b.density = 4; break;
                                      case Pocket::duck: b.r = 0.15f; b.mass = 0.4f; b.density = 0.3f; break; default: b.r = 0.19f; b.mass = 9; b.density = 2.4f; break; }
            }
        }
    }
public:
    void tidyUp() { for (auto& e : emptied) delete e.exchange (nullptr); }   // message thread: throws away empty baskets
private:
    std::atomic<Laundry*>* spareHook() { for (auto& e : emptied) if (e.load() == nullptr) return &e; return nullptr; }
    void hold()
    {
        const int h = held.load (std::memory_order_relaxed); if (h < 0 || h >= kMaxBodies || ! drum.bodies[(size_t) h].live) return;
        auto& b = drum.bodies[(size_t) h]; float x = heldX.load(), y = heldY.load(); const float d = std::sqrt (x * x + y * y), room = 0.98f - b.r; if (d > room) { x *= room / d; y *= room / d; }
        b.vx = std::clamp ((x - b.x) * 18.0f, -22.0f, 22.0f); b.vy = std::clamp ((y - b.y) * 18.0f, -22.0f, 22.0f) - kEarth * ctl.gravity * dt; b.air = 0.06f;
    }

    // ---- something hit something
    void happened (const Hit& e, const Programme& prog, double beat, double perBeat, float pace)
    {
        const auto& body = drum.bodies[(size_t) e.a];
        if (! body.garment) { if (e.type == Hit::landed) clink (body, e.strength); return; }
        if (e.type == Hit::bumped)
        {
            const auto& other = drum.bodies[(size_t) e.b];
            if (! other.garment) { clink (other, e.strength * 0.7f); return; }
            if (ctl.colourRun > 0)   // the dye gets into both
                for (auto [me, you] : { std::pair { e.a, e.b }, std::pair { e.b, e.a } })
                    if (dice.next() < 0.25f + ctl.colourRun) { auto& q = slotOf (me); const int o = inDrum[(size_t) you].load(); if (o >= 0) { q.stain = o; q.stainGen = slots[(size_t) o].gen.load(); q.stainAmt = std::min (1.0f, q.stainAmt * 0.6f + 0.3f + e.strength); } }
        }
        const float how = e.type == Hit::landed ? prog.land : e.type == Hit::passedPeg ? prog.peg : e.type == Hit::bumped ? prog.bump : prog.bob;
        if (how <= 0) return;
        const float gravityEase = e.type == Hit::landed ? 1 / std::sqrt (std::clamp (ctl.gravity, 0.2f, 1.6f)) : 1.0f;   // on the Moon everything lands softly, but you can still hear it
        const float strength = std::min (1.0f, e.strength * gravityEase);
        auto& q = slotOf (e.a); const double turn = std::abs (omega) > 0.1f ? kTwoPi / std::abs (omega) / pace : 1e9;   // seconds

        // Once round again too soon to be worth ironing: past here it is a loop, and then a note.
        const bool fast = e.type == Hit::passedPeg && turn < ctl.ironBeats * perBeat * 2;
        if (lastVoice[(size_t) e.a] < (fast ? 0.002f : 0.055f)) return;
        if (e.type == Hit::bumped && lastVoice[(size_t) e.a] < 0.12f) return;

        double wait = std::clamp (e.when, 0.0f, 1.0f) * dt;
        if (ctl.iron > 0.001f && ! fast)
        {   // flat against the grid. One garment to a line, so that a heap falling over comes out as a run
            const double g = ctl.ironBeats, late = beat / g - std::floor (beat / g); auto line_ = (int64_t) std::floor (beat / g); double off = 0; bool found = false;
            if (late * g * perBeat > 0.018) ++line_;
            const int look_ = ctl.iron > 0.45f ? 4 : 1, room = ctl.iron > 0.45f ? 1 : 3;
            for (int k = 0; k < look_ && ! found; ++k)
            {
                auto& u = slotUse[(size_t) ((line_ + k) & 63)]; if (u.first != line_ + k) u = { line_ + k, 0 };
                if (u.second < room) { ++u.second; found = true; off = ((double) (line_ + k) * g - beat) * perBeat; }
            }
            if (! found) return;
            wait += (std::max (0.0, off) - wait) * std::min (1.0f, ctl.iron);
        }

        // ---- wear and tear
        const float hot = ctl.heat; const int want = hot < 5 ? -3 : hot < 12 ? -2 : hot < 20 ? -1 : hot <= 40 ? 0 : hot < 60 ? 1 : hot < 80 ? 2 : 3;
        if (want != q.size && dice.next() < 0.22f) q.size += want > q.size ? 1 : -1;
        if (e.type != Hit::passedPeg || turn > 0.3) if (dice.next() < ctl.insideOut * 0.5f * (0.6f + 0.4f * strength)) q.insideOut = ! q.insideOut;

        Voice v; v.slot = inDrum[(size_t) e.a].load(); v.gen = q.gen.load(); v.body = e.a;
        static constexpr double sizes[] { 0.5, 0.6674199, 0.7491535, 1, 1.3348399, 1.4983071, 2 };   // an octave, a fifth and a fourth, each way
        v.rate = sizes[q.size + 3] * prog.rate * q.tune; v.dir = q.insideOut ? -1 : 1; v.stretch = prog.stretch;
        const double whole = q.len / v.rate * prog.stretch;
        double len = std::max (0.012 * rate, whole * ctl.length * prog.length);
        if (e.type == Hit::passedPeg)
        {   // make room for whatever comes round next
            float gap = kTwoPi; const float mine = std::atan2 (body.x, -body.y), way = omega < 0 ? -1.0f : 1.0f;
            for (int i = 0; i < kMaxGarments; ++i) { const auto& o = drum.bodies[(size_t) i]; if (! o.live || i == e.a) continue; float a = (mine - std::atan2 (o.x, -o.y)) * way; while (a < 0) a += kTwoPi; if (a > 0.05f) gap = std::min (gap, a); }
            const double next = std::max (gap / kTwoPi * turn, fast ? 0.0 : ctl.ironBeats * perBeat);
            if (prog.stretch == 1) len = std::min (len, (next * 1.1 + 0.004) * rate);
            pegGlow = 1;
        }
        const float soft = ctl.softener * ctl.softener; v.attack = std::max (1.0f, (float) (rate * 0.001) * (prog.attackMs + soft * 160)); v.release = std::max (1.0f, (float) (rate * 0.001) * (prog.releaseMs + soft * 420));
        v.attack = std::min (v.attack, (float) len * 0.5f); v.len = (int64_t) len; v.release = std::min (v.release, (float) len * 0.6f);
        v.gain = how * q.life * (0.3f + 0.7f * std::sqrt (strength)) * (e.type == Hit::bobbed ? 0.8f : 1.0f);
        v.bright = std::min (1.0f, 0.35f + 0.8f * strength) * (1 - 0.25f * soft) * (0.4f + 0.6f * q.life); v.drive = prog.drive;
        v.stainAmt = ctl.colourRun * q.stainAmt; if (v.stainAmt > 0.01f && q.stain >= 0 && q.stain != v.slot && slots[(size_t) q.stain].gen.load() == q.stainGen) v.stain = q.stain; else v.stainAmt = 0;
        v.wait = (int) (wait * rate);
        start (v); lastVoice[(size_t) e.a] = -(float) wait; pending[(size_t) e.a] = v.wait;

        int again_ = prog.stutter; double gapB = ctl.ironBeats * 0.5; if (again_ == 7) { again_ = dice.next() < 0.3f ? 7 : 0; gapB = ctl.ironBeats * 0.25; } else if (again_ == 3 && strength < 0.25f) again_ = 1;
        for (int k = 1; k <= again_; ++k) { Voice r = v; r.wait += (int) (k * gapB * perBeat * rate); r.len = std::min<int64_t> (r.len, (int64_t) (gapB * perBeat * rate)); r.release = std::min (r.release, (float) r.len * 0.5f); r.attack = std::min (r.attack, (float) r.len * 0.4f); r.gain *= std::pow (0.72f, (float) k); start (r); }
        if (prog.cling > 0.5f && e.type == Hit::landed)
        {   // whatever is stuck to it goes off too
            int k = 0;
            for (int i = 0; i < kMaxGarments && k < 2; ++i)
            {
                const auto& o = drum.bodies[(size_t) i]; if (! o.live || i == e.a || lastVoice[(size_t) i] < 0.1f) continue;
                const float dx = o.x - body.x, dy = o.y - body.y; if (dx * dx + dy * dy > 0.2f) continue;
                Voice r = v; r.slot = inDrum[(size_t) i].load(); r.gen = slotOf (i).gen.load(); r.body = i; r.stain = -1; r.stainAmt = 0; r.dir = slotOf (i).insideOut ? -1 : 1; r.rate = sizes[slotOf (i).size + 3] * slotOf (i).tune;
                r.wait += (int) (++k * ctl.ironBeats * 0.5 * perBeat * rate); r.gain *= std::pow (0.7f, (float) k); r.len = std::min<int64_t> (r.len, (int64_t) (slotOf (i).len / r.rate)); r.release = std::min (r.release, (float) r.len * 0.6f); r.attack = std::min (r.attack, (float) r.len * 0.4f); start (r); lastVoice[(size_t) i] = 0; glow[(size_t) i] = 1;
            }
        }
        if (ctl.fade > 0 && ! ctl.kick) { q.life *= 1 - 0.55f * ctl.fade * ctl.fade * (fast ? (float) std::min (1.0, turn * 4) : 1.0f); if (q.life < 0.05f) { q.life = 0.05f; hangUp (e.a); } }
    }
    void start (const Voice& v)
    {   // the same garment does not play over itself, except where that is the point
        if (v.stretch == 1 && ! v.bubble) for (auto& o : voices) if (o.on && o.body == v.body && ! o.bubble && o.wait <= 0 && v.wait < stepLen) o.fadeBy = std::max (o.fadeBy, (float) (1 / (0.004 * rate)));
        Voice* best = nullptr; for (auto& o : voices) { if (! o.on) { best = &o; break; } }
        if (best == nullptr) return;
        *best = v; best->on = true; place (*best);
    }
    void place (Voice& v)   // where it is coming from and how muffled, from where the garment is now
    {
        float x = v.pan, under = 0, wet = 0;
        if (v.body >= 0)
        {
            const auto& b = drum.bodies[(size_t) v.body]; x = b.x; under = b.under; wet = b.wet;
            const float t = drum.time * 4.7f + (float) v.body; v.bend = 1 + ctl.wobble * ctl.wobble * std::clamp (0.018f * b.vx + 0.9f * drum.shakeX, -0.35f, 0.35f) + ctl.wobble * under * 0.014f * std::sin (kTwoPi * t * 0.8f);
        }
        const float hz = 19000 * std::exp2 (-3.2f * (1 - v.bright) - 3.6f * under - 1.3f * wet), a = 1 - std::exp (-kTwoPi * std::min (hz, (float) rate * 0.42f) / (float) rate);
        const float p = std::clamp (x * 1.1f, -1.0f, 1.0f) * ctl.width, gl = v.gain * std::cos ((p + 1) * kPi / 4) * 1.35f, gr = v.gain * std::sin ((p + 1) * kPi / 4) * 1.35f;
        if (v.fresh) { v.a = a; v.gl = gl; v.gr = gr; v.da = v.dgl = v.dgr = 0; v.fresh = false; }
        else { const float k = 1.0f / (float) stepLen; v.da = (a - v.a) * k; v.dgl = (gl - v.gl) * k; v.dgr = (gr - v.gr) * k; }
    }
    void follow()
    {
        for (int i = 0; i < kMaxGarments; ++i) { lastVoice[(size_t) i] += dt; glow[(size_t) i] *= 1 - dt * 6; if (pending[(size_t) i] >= 0 && (pending[(size_t) i] -= stepLen) < 0) glow[(size_t) i] = 1; }
        for (auto& v : voices) if (v.on) place (v);
    }

    // ---- suds
    void lather()
    {
        const float want = ctl.suds * (water > 0.02f ? 1.0f : 0.25f) * std::min (1.0f, 0.15f + drum.agitation * 0.14f);
        foam += (want - foam) * std::min (1.0f, dt * 0.9f);
        const float surface = 1 - 2 * water; const bool any = count() > 0;
        if (any && dice.next() < dt * foam * 22)
            for (auto& b : bubbles) if (! b.live) { b = { true, 0.7f * dice.both(), std::min (0.7f, surface + 0.1f), 0.025f + 0.05f * dice.next() * dice.next(), 0.5f + 1.8f * dice.next() }; break; }
        for (auto& b : bubbles)
        {
            if (! b.live) continue;
            b.y -= dt * (0.35f + b.r * 4); b.x += dt * 0.3f * std::sin (drum.time * 3 + b.r * 200); b.life -= dt;
            if (b.life > 0 && b.x * b.x + b.y * b.y < 0.9f) continue;
            b.live = false; if (! any) continue;
            // pop. A speck of somebody, an octave or two up. Small bubbles are higher
            int pick = (int) (dice.next() * (float) count()); for (int i = 0; i < kMaxGarments; ++i) if (drum.bodies[(size_t) i].live && pick-- == 0)
            {
                Voice v; v.bubble = true; v.slot = inDrum[(size_t) i].load(); v.gen = slotOf (i).gen.load(); v.body = -1; v.pan = b.x; v.rate = b.r > 0.045f ? 2 : b.r > 0.032f ? 3 : 4;
                v.len = (int64_t) (rate * (0.03 + b.r)); v.pos = 0; v.attack = v.release = (float) v.len * 0.5f; v.gain = 0.55f * ctl.suds * slotOf (i).life; v.bright = 0.9f; v.wait = (int) (dice.next() * (float) stepLen); start (v); break;
            }
        }
    }

    // ---- what was left in the pockets
    void clink (const Body& b, float strength)
    {
        if (strength < 0.04f || count() == 0) return;
        for (auto& c : clinks)
        {
            if (c.on) continue;
            c = Clink(); c.on = true; const float g = 0.5f * ctl.pocketLevel * std::sqrt (strength) * (1 - 0.6f * b.under), p = std::clamp (b.x, -1.0f, 1.0f) * ctl.width; c.gl = g * std::cos ((p + 1) * kPi / 4); c.gr = g * std::sin ((p + 1) * kPi / 4);
            const auto part = [&] (int i, float hz, float amp, float secs) { c.inc[(size_t) i] = std::min (0.45f, hz / (float) rate); c.amp[(size_t) i] = amp; c.decay[(size_t) i] = std::exp (-1.0f / (secs * (float) rate)); c.n = i + 1; };
            const float d = 0.94f + 0.12f * dice.next(), which = (float) (&b - &drum.bodies[kMaxGarments]);
            switch (ctl.pocket)
            {
                case Pocket::change: { const float f = (3900 + 640 * which) * d; part (0, f, 0.35f, 0.07f); part (1, f * 1.56f, 0.3f, 0.05f); part (2, f * 2.31f, 0.2f, 0.03f); c.noise = 0.12f; break; }
                case Pocket::keys:   part (0, 2650 * d, 0.3f, 0.12f); part (1, 4170 * d, 0.3f, 0.09f); part (2, 5480 / d, 0.25f, 0.07f); part (3, 7230 * d, 0.2f, 0.05f); c.noise = 0.2f; break;
                case Pocket::duck:   { const float f = (620 + 420 * strength) * d; part (0, f, 0.45f, 0.10f); part (1, f * 2, 0.35f, 0.09f); part (2, f * 3, 0.25f, 0.07f); part (3, f * 5, 0.10f, 0.05f); c.type = 1; break; }
                default:             part (0, 58 * d, 1.3f, 0.12f); part (1, 143 * d, 0.6f, 0.06f); part (2, 390 * d, 0.25f, 0.03f); c.noise = 0.35f; c.glide = 0.99994f; break;
            }
            return;
        }
    }

    // ---- audio
    float readAt (const std::vector<float>& a, int len, double p) const
    {
        if (p < 0 || p >= len - 1) return 0;
        const int i = (int) p; const float t = (float) (p - i), y1 = a[(size_t) i], y0 = i > 0 ? a[(size_t) i - 1] : y1, y2 = a[(size_t) i + 1], y3 = a[(size_t) i + 2];
        return y1 + 0.5f * t * (y2 - y0 + t * (2 * y0 - 5 * y1 + 4 * y2 - y3 + t * (3 * (y1 - y2) + y3 - y0)));
    }
    void render (float* outL, float* outR, int n)
    {
        float* wl = wetL.data(); float* wr = wetR.data(); std::fill_n (wl, n, 0.0f); std::fill_n (wr, n, 0.0f);
        for (auto& v : voices) if (v.on) sing (v, wl, wr, n);
        const auto& prog = programmes()[(size_t) std::clamp (ctl.programme, 0, kProgrammes - 1)];
        const float echoIn = prog.echo > 0 ? 1.0f : 0.0f, back = prog.echo; const double want = std::clamp (0.75 * 60 / std::max (20.0, host.bpm) * rate, 64.0, rate * 2.0); if (echoTime < 0) echoTime = want;
        const float foamGain = foam * 0.75f, foamBack = 0.62f + 0.3f * ctl.suds, lp = 0.35f + 0.4f * (1 - water);
        const float dryWant = dryOf (ctl.mix), wetWant = wetOf (ctl.mix), levelWant = std::pow (10.0f, ctl.levelDb / 20), ease = 1 - std::exp (-1.0f / (0.015f * (float) rate));
        for (auto& c : clinks) if (c.on) ring_ (c, wl, wr, n);
        const auto size = echoLine[0].size();
        for (int i = 0; i < n; ++i)
        {
            float l = wl[i], r = wr[i];
            {   // rinse and repeat: three sixteenths, and it changes sides
                echoTime += (want - echoTime) * 0.0004; const double at = (double) echoAt + (double) size - echoTime; const auto a0 = (size_t) at; const float t = (float) (at - (double) a0);
                const auto get = [&] (size_t c) { const auto& e = echoLine[c]; return e[a0 % size] + (e[(a0 + 1) % size] - e[a0 % size]) * t; };
                const float el = get (0), er = get (1); echoLp[0] += 0.45f * (el - echoLp[0]); echoLp[1] += 0.45f * (er - echoLp[1]);
                echoLine[0][echoAt] = l * echoIn * 0.8f + echoLp[1] * back; echoLine[1][echoAt] = r * echoIn * 0.8f + echoLp[0] * back; if (++echoAt >= size) echoAt = 0;
                l += el * back * 1.1f; r += er * back * 1.1f;
            }
            {   // foam: a small, soft, bright room full of bubbles
                std::array<float, 4> f; for (size_t k = 0; k < 4; ++k) { foamLp[k] += lp * (foamLine[k][foamAt[k]] - foamLp[k]); f[k] = foamLp[k]; }
                const float s = 0.5f * (f[0] + f[1] + f[2] + f[3]), send = foamGain;
                for (size_t k = 0; k < 4; ++k) { foamLine[k][foamAt[k]] = (f[k] - s) * -foamBack + (k & 1 ? r : l) * send; if (++foamAt[k] >= foamLine[k].size()) foamAt[k] = 0; }
                l += (f[0] + f[2]) * 0.6f; r += (f[1] + f[3]) * 0.6f;
            }
            const float m = 0.5f * (l + r), s = 0.5f * (l - r) * ctl.width; trimNow += ease * (prog.gain - trimNow); l = squash ((m + s) * trimNow); r = squash ((m - s) * trimNow);
            dryNow += ease * (dryWant - dryNow); wetNow += ease * (wetWant - wetNow); levelNow += ease * (levelWant - levelNow);
            l = (dryL[(size_t) i] * dryNow + l * wetNow) * levelNow; r = (dryR[(size_t) i] * dryNow + r * wetNow) * levelNow;
            outL[i] = l; outR[i] = r; outPeak = std::max (outPeak * 0.9998f, std::max (std::abs (l), std::abs (r)));
        }
    }
    static float squash (float v) { const float a = std::abs (v); return a < 0.7f ? v : std::copysign (0.7f + 0.3f * std::tanh ((a - 0.7f) / 0.3f), v); }
    void sing (Voice& v, float* wl, float* wr, int n)
    {
        const auto& q = slots[(size_t) v.slot]; const auto* p = v.stain >= 0 ? &slots[(size_t) v.stain] : nullptr;
        if (q.gen.load (std::memory_order_relaxed) != v.gen) { v.on = false; return; }
        const double r = v.rate * v.bend, grain = 0.11 * rate; const float sway = 1.0f / (float) (0.004 * rate);
        for (int i = 0; i < n; ++i)
        {
            if (v.wait > 0) { --v.wait; continue; }
            if (v.t >= v.len || v.fade <= 0) { v.on = false; return; }
            const float env = std::min ({ 1.0f, (float) (v.t + 1) / v.attack, (float) (v.len - v.t) / v.release }) * v.fade; v.fade -= v.fadeBy;
            float l, s;
            if (v.stretch <= 1) { const double at = v.dir > 0 ? v.pos : q.len - 2 - v.pos; l = readAt (q.a[0], q.len, at); s = readAt (q.a[1], q.len, at); }
            else
            {   // two overlapping windows, each playing at the right pitch from a slowly moving place
                l = s = 0;
                for (int w = 0; w < 2; ++w)
                {
                    const double g = (double) v.t / grain + 0.5 * w, k = std::floor (g), u = g - k, from = std::max (0.0, (k - 0.5 * w) * grain) * v.rate / v.stretch, jitter = std::fmod (k * 0.61803 + 0.3 * w, 1.0) * 0.012 * rate;
                    double at = std::fmod (from + jitter + u * grain * v.rate, (double) q.len); if (v.dir < 0) at = q.len - 2 - at;
                    const float h = 0.5f - 0.5f * std::cos (kTwoPi * (float) u); l += h * readAt (q.a[0], q.len, at); s += h * readAt (q.a[1], q.len, at);
                }
            }
            if (p != nullptr)
            {   // somebody else's colour, in this one's shape
                const float a = std::max (std::abs (l), std::abs (s)); v.follow += (a > v.follow ? 0.2f : sway) * (a - v.follow); const double at = std::fmod (v.pos, std::max (1.0, (double) p->len - 2)); const float k = v.stainAmt * std::min (1.0f, v.follow * 4);
                l += (readAt (p->a[0], p->len, at) - l * 0.35f) * k; s += (readAt (p->a[1], p->len, at) - s * 0.35f) * k;
            }
            if (v.drive > 0) { const float d = 1 + v.drive * 9, o = 1 / (1 + v.drive * 1.1f); l = std::tanh (l * d) * o; s = std::tanh (s * d) * o; }
            v.z[0] += v.a * (l - v.z[0]); v.z[1] += v.a * (v.z[0] - v.z[1]); v.z[2] += v.a * (s - v.z[2]); v.z[3] += v.a * (v.z[2] - v.z[3]);
            wl[i] += v.z[1] * env * v.gl; wr[i] += v.z[3] * env * v.gr;
            v.a += v.da; v.gl += v.dgl; v.gr += v.dgr; v.pos += r; ++v.t;
        }
    }
    void ring_ (Clink& c, float* wl, float* wr, int n)
    {
        for (int i = 0; i < n; ++i)
        {
            float s = 0, loud = 0; const float secs = (float) c.t / (float) rate;
            const float bend = c.type == 1 ? 1 + 0.55f * std::sin (std::min (1.0f, secs / 0.11f) * kPi) : 1.0f, gate = c.type == 1 ? std::min (1.0f, secs * 220) : std::min (1.0f, secs * 3000);
            for (int k = 0; k < c.n; ++k) { auto& ph = c.phase[(size_t) k]; ph += c.inc[(size_t) k] * bend; ph -= std::floor (ph); s += std::sin (kTwoPi * ph) * c.amp[(size_t) k]; c.amp[(size_t) k] *= c.decay[(size_t) k]; c.inc[(size_t) k] *= c.glide; loud += c.amp[(size_t) k]; }
            if (c.noise > 0.001f) { s += dice2.both() * c.noise; c.noise *= 1 - 260.0f / (float) rate; }
            wl[i] += s * c.gl * gate; wr[i] += s * c.gr * gate; ++c.t; if (loud < 0.002f) { c.on = false; return; }
        }
    }

    void show (float pace)
    {
        if (busy.test_and_set (std::memory_order_acquire)) return;   // the window is looking. It can have the next one
        auto& p = shown;
        const auto fill = [&] (Picture::Thing& t, int s) { const auto& q = slots[(size_t) s]; t.kind = q.kind; t.colour = q.colour; t.insideOut = q.insideOut; t.life = q.life; t.size = (float) q.size; t.id = q.gen.load() * 64u + (uint32_t) s; t.stain = ctl.colourRun > 0 && q.stainAmt > 0.2f && q.stain >= 0 ? slots[(size_t) q.stain].colour : -1; };
        for (int i = 0; i < kMaxBodies; ++i)
        {
            const auto& b = drum.bodies[(size_t) i]; auto& t = p.body[(size_t) i]; t.live = b.live; if (! b.live) continue;
            t.garment = b.garment; t.x = b.x; t.y = b.y; t.r = b.r; t.angle = b.angle; t.wet = b.wet; if (b.garment) { fill (t, std::max (0, inDrum[(size_t) i].load())); t.glow = glow[(size_t) i]; }
        }
        for (size_t i = 0; i < kLine; ++i) { p.line[i].live = line[i] >= 0; if (line[i] >= 0) fill (p.line[i], line[i]); }
        for (size_t i = 0; i < bubbles.size(); ++i) p.bubble[i] = { bubbles[i].live, bubbles[i].x, bubbles[i].y, bubbles[i].r };
        p.angle = drum.angle; p.omega = omega * pace; p.water = water; p.foam = foam; p.shakeX = drum.shakeX; p.shakeY = drum.shakeY; p.gees = Drum::gees (omega, kEarth * ctl.gravity); p.flung = Drum::flung (omega, kEarth * ctl.gravity);
        p.rpm = omega * pace * 60 / kTwoPi; p.pegGlow = pegGlow; p.phase = info.phase; p.paused = info.paused; p.garments = count(); p.in = inPeak; p.out = outPeak;
        busy.clear (std::memory_order_release);
    }

    static constexpr int kMaxStep = 640;
    Controls ctl; Host host; Drum drum; Dice dice, dice2;
    double rate = 48000, freeBeat = 0, quiet = 0, echoTime = -1; int stepLen = 64, stepPos = 0, maxLen = 96000, sinceShown = 0; float dt = 1 / 750.0f;
    std::array<std::vector<float>, 2> ring; int64_t mask = 0, now = 0, fragStart = 0, lastCut = -1;
    std::array<float, kMaxStep> dryL {}, dryR {}, wetL {}, wetR {};
    float kLow = 0.03f, kHigh = 0.3f, lpA = 0, lpB = 0, lowE = 0, midE = 0, highE = 0, peakStep = 0, lastPeak = 0, fragPeak = 0, slow = 0, inPeak = 0, outPeak = 0;
    std::array<Slot, kSlots> slots; std::array<Voice, kVoices> voices; std::array<Clink, 10> clinks;
    std::array<std::atomic<int>, kMaxGarments> inDrum { }; std::array<int, kLine> line {};
    std::array<float, kMaxGarments> lastVoice {}, glow {}; std::array<int, kMaxGarments> pending {};
    std::array<std::pair<int64_t, int>, 64> slotUse;
    struct Suds { bool live = false; float x = 0, y = 0, r = 0, life = 0; }; std::array<Suds, kMaxBubbles> bubbles {};
    float omega = 0, water = 0, foam = 0, pegGlow = 0, gainSmooth = -1, dryNow = 1, wetNow = 1, levelNow = 1, trimNow = 1; uint32_t born = 0; int colours = 0; bool lastKick = false; Pocket wasPocket = Pocket::nothing;
    std::array<std::vector<float>, 4> foamLine; std::array<size_t, 4> foamAt {}; std::array<float, 4> foamLp {};
    std::array<std::vector<float>, 2> echoLine; size_t echoAt = 0; std::array<float, 2> echoLp {};
    struct { float phase = -1; bool paused = false; } info;
    std::atomic<Laundry*> basket { nullptr }; std::array<std::atomic<Laundry*>, 4> emptied {}; Laundry* unpacking = nullptr; size_t unpacked = 0;
    std::atomic_flag busy = ATOMIC_FLAG_INIT; Picture shown;
};
} // namespace wash
