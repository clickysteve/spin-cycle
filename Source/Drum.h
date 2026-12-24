// The physics. A drum of radius 1 with three paddles, some water, and things falling about in it. No audio in here:
// it only says what bumped into what, and how hard. Screen coordinates, so y points down and positive speeds are clockwise.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>

namespace wash
{
constexpr float kPi = 3.14159265f, kTwoPi = 6.2831853f;
// A drum 48 cm across: 9.81 / 0.24. Clothes stick to the wall from about 61 rpm, as they do at home.
constexpr float kEarth = 40.9f;
constexpr int kMaxGarments = 16, kMaxThings = 4, kMaxBodies = kMaxGarments + kMaxThings, kPaddles = 3;
constexpr float kPaddleRadius = 0.15f, kPaddleAt = 0.95f;

struct Dice   // small, fast, and the same every time
{
    uint32_t s = 0x5eed1234;
    float next() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return (float) (s >> 8) * (1.0f / 16777216.0f); }
    float both() { return next() * 2 - 1; }
};

struct Body
{
    bool live = false, garment = true;
    float x = 0, y = 0, vx = 0, vy = 0, angle = 0, spin = 0;
    float r = 0.2f, mass = 1, density = 1;
    float wet = 0, under = 0;      // soaked through; and how much of it is under the surface now
    float air = 0;                 // seconds since it last touched anything
    float rest = 1;                // seconds since it last made an event
    float rise = 0;                // the fastest it has gone up or down since it last turned round
    bool onWall = false;
    float lastVy = 0;
};

struct Hit
{
    enum Type { landed, passedPeg, bumped, bobbed } type;
    int a, b;           // b only for bumps
    float strength;     // 0 to 1
    float when;         // how far through the step
};

struct Weather   // what it is like in the drum
{
    float omega = 0, gravity = kEarth, water = 0, bounce = 0.2f, cling = 0, boil = 0, current = 0, peg = 0;
};

class Drum
{
public:
    std::array<Body, kMaxBodies> bodies;
    std::array<Hit, 64> hits; int numHits = 0;
    float angle = 0, spin = 0, time = 0, agitation = 0, swirl = 0;
    float shakeX = 0, shakeY = 0;     // the machine itself, on its springs
    Dice dice;

    void reset() { *this = Drum(); }

    // How many times its own weight something at the wall is pressed with.
    static float gees (float omega, float gravity) { return omega * omega / std::max (1.0f, gravity); }
    // 0: the water lies in the bottom. 1: it is flung round the wall.
    static float flung (float omega, float gravity) { const float t = std::clamp ((gees (omega, gravity) - 1.2f) / 3.0f, 0.0f, 1.0f); return t * t * (3 - 2 * t); }

    void step (float dt, const Weather& w)
    {
        numHits = 0; time += dt;
        spin = w.omega;
        angle = std::remainder (angle + w.omega * dt, kTwoPi);
        swirl += (w.omega * 0.35f - swirl) * std::min (1.0f, dt * 2.5f);
        const float surface = 1 - 2 * w.water, ring = flung (w.omega, w.gravity), thick = 1 - std::sqrt (std::max (0.0f, 1 - w.water));
        float busy = 0, mx = 0, my = 0; int count = 0;

        for (auto& b : bodies)
        {
            if (! b.live) continue;
            b.air += dt; b.rest += dt; b.onWall = false;
            const float d = std::sqrt (b.x * b.x + b.y * b.y);
            float under = 0;
            if (w.water > 0.001f)
            {
                const float flat = (b.y + b.r - surface) / (2 * b.r), round = (d + b.r - (1 - thick)) / (2 * b.r);
                under = std::clamp (flat + (round - flat) * ring, 0.0f, 1.0f);
            }
            b.under = under;
            // soaks in about a second, and is wrung out by going round fast
            b.wet += (under > 0.05f ? (1 - b.wet) * under * 1.2f : -b.wet * (0.08f + 0.5f * std::min (4.0f, gees (w.omega, w.gravity)))) * dt;

            const float lift = under * (1 - ring) / b.density;
            b.vy += w.gravity * (1 - lift) * dt;
            if (under > 0)
            {   // the water goes round more slowly than the drum, and drags things with it
                const float k = 1 - std::exp (-dt * under * (5.0f + 2.0f / b.mass)), t = time * 0.7f;
                const float cx = w.current * std::sin (t * 1.3f + b.y * 2.6f + b.mass * 9), cy = w.current * std::sin (t * 1.9f + b.x * 3.1f + b.r * 40);
                b.vx += (-swirl * b.y + cx - b.vx) * k; b.vy += (swirl * b.x + cy - b.vy) * k;
                if (w.boil > 0 && dice.next() < dt * 5.0f * w.boil) { b.vy -= 5.5f + 5 * dice.next(); b.vx += 3.5f * dice.both(); b.spin += 8 * dice.both(); }
            }
            const float drag = 1 - 0.12f * dt; b.vx *= drag; b.vy *= drag;
            b.spin *= 1 - 0.8f * dt;
            const float v2 = b.vx * b.vx + b.vy * b.vy;
            if (v2 > 300.0f * 300.0f || ! std::isfinite (v2)) { b.vx = b.vy = 0; if (! std::isfinite (b.x + b.y)) b.x = b.y = 0; }

            // bobbing: floating, and just stopped going up
            const float vyBefore = b.vy; b.rise = std::max (b.rise, std::abs (b.vy));
            const float ax = b.x, ay = b.y;
            b.x += b.vx * dt; b.y += b.vy * dt; b.angle += b.spin * dt;
            if (under > 0.25f && ring < 0.5f && b.garment && b.lastVy < 0 && vyBefore >= 0 && b.rise > 0.12f) { add (Hit::bobbed, b, nullptr, b.rise * 0.7f, 1); b.rise = 0; }
            b.lastVy = vyBefore;

            wall (b, dt, w);
            for (int p = 0; p < kPaddles; ++p) paddle (b, angle + kTwoPi * (float) p / kPaddles, w);
            if (b.garment) pastPeg (b, ax, ay, w.peg);
            busy += std::sqrt (v2); mx += b.mass * b.x; my += b.mass * b.y; ++count;
        }
        pairs (w, dt);
        agitation += ((count > 0 ? busy / (float) count : 0.0f) - agitation) * std::min (1.0f, dt * 6);

        // An uneven load throws the machine about, worst where its springs like it: near 270 rpm, on the way up to a fast spin.
        constexpr float k = 800, c = 7;
        const float push = 0.010f * std::min (w.omega * w.omega, 2500.0f);
        svx += (push * mx - k * shakeX - c * svx) * dt; svy += (push * my - k * shakeY - c * svy) * dt;
        shakeX = std::clamp (shakeX + svx * dt, -1.0f, 1.0f); shakeY = std::clamp (shakeY + svy * dt, -1.0f, 1.0f);
    }

    void kick()
    {
        for (auto& b : bodies)
            if (b.live) { b.vy = -(6 + 6 * dice.next()) / std::sqrt (std::max (0.6f, b.mass * 0.6f)); b.vx += 5 * dice.both(); b.spin += 14 * dice.both(); }
        svx += 5; svy -= 3;
    }

private:
    float svx = 0, svy = 0;
    void add (typename Hit::Type t, Body& a, const Body* b, float strength, float when)
    {
        if (numHits < (int) hits.size()) hits[(size_t) numHits++] = { t, (int) (&a - bodies.data()), b ? (int) (b - bodies.data()) : -1, std::clamp (strength, 0.0f, 1.0f), when };
    }
    void land (Body& b, float speed)
    {
        if (speed > (b.garment ? 0.9f : 0.6f) && b.air > (b.garment ? 0.045f : 0.012f)) add (Hit::landed, b, nullptr, speed / 8.0f, 1);
        if (b.mass > 5 && speed > 1.5f && b.air > 0.012f) { svx += 0.5f * speed * b.x; svy += 0.5f * speed * b.y; }   // a brick
        b.air = 0;
    }
    void wall (Body& b, float dt, const Weather& w)
    {
        const float d = std::sqrt (b.x * b.x + b.y * b.y), room = 1 - b.r * 0.9f;
        if (d <= room || d < 1e-5f) return;
        const float nx = b.x / d, ny = b.y / d, out = b.vx * nx + b.vy * ny;
        b.x = nx * room; b.y = ny * room; b.onWall = true;
        float press = 0;
        if (out > 0) { land (b, out); press = out * (1 + (out > 0.8f ? w.bounce : 0.0f)); b.vx -= press * nx; b.vy -= press * ny; } else b.air = 0;
        // friction: the wall tries to take it along, and can only pull as hard as it is pressed
        const float tx = -ny, ty = nx, slip = w.omega * room - (b.vx * tx + b.vy * ty);
        const float grip = std::max (press, w.gravity * dt * 0.25f) * (b.garment ? 1.15f : 0.35f), pull = std::clamp (slip, -grip, grip);
        b.vx += pull * tx; b.vy += pull * ty;
        b.spin += (w.omega - pull * 2.0f - b.spin) * std::min (1.0f, dt * 14);
    }
    void paddle (Body& b, float at, const Weather& w)
    {
        const float px = std::sin (at) * kPaddleAt, py = -std::cos (at) * kPaddleAt, dx = b.x - px, dy = b.y - py;
        const float reach = kPaddleRadius + b.r * 0.85f, d2 = dx * dx + dy * dy;
        if (d2 >= reach * reach || d2 < 1e-8f) return;
        const float d = std::sqrt (d2), nx = dx / d, ny = dy / d;
        const float rvx = b.vx + w.omega * py, rvy = b.vy - w.omega * px, in = rvx * nx + rvy * ny;
        b.x += nx * (reach - d) * 0.5f; b.y += ny * (reach - d) * 0.5f;
        if (in < 0) { land (b, -in); b.vx -= in * nx * (1 + w.bounce * 0.5f); b.vy -= in * ny * (1 + w.bounce * 0.5f); b.vx -= 0.03f * rvx; b.vy -= 0.03f * rvy; } else b.air = 0;
    }
    void pastPeg (Body& b, float ax, float ay, float peg)
    {
        if (b.x * b.x + b.y * b.y < 0.12f) return;
        const float before = std::remainder (std::atan2 (ax, -ay) - peg, kTwoPi), after = std::remainder (std::atan2 (b.x, -b.y) - peg, kTwoPi);
        if (before * after > 0 || std::abs (before) > 1.2f || std::abs (after) > 1.2f || std::abs (after - before) < 1e-6f) return;
        const float speed = std::sqrt (b.vx * b.vx + b.vy * b.vy);
        if (speed > 0.8f) add (Hit::passedPeg, b, nullptr, 0.45f + speed * 0.06f, std::clamp (before / (before - after), 0.0f, 1.0f));
    }
    void pairs (const Weather& w, float dt)
    {
        for (int i = 0; i < kMaxBodies; ++i)
        {
            auto& a = bodies[(size_t) i]; if (! a.live) continue;
            for (int j = i + 1; j < kMaxBodies; ++j)
            {
                auto& b = bodies[(size_t) j]; if (! b.live) continue;
                const float dx = b.x - a.x, dy = b.y - a.y, d2 = dx * dx + dy * dy, reach = (a.r + b.r) * 0.84f;
                if (w.cling > 0 && a.garment && b.garment && d2 < 0.5f && d2 > 1e-4f)
                {   // static: clothes pull at each other
                    const float d = std::sqrt (d2), f = w.cling * 22.0f * (0.72f - d) * dt; a.vx += f * dx / d; a.vy += f * dy / d; b.vx -= f * dx / d; b.vy -= f * dy / d;
                }
                if (d2 >= reach * reach) continue;
                const float d = std::sqrt (std::max (d2, 1e-6f)), nx = d2 > 1e-6f ? dx / d : 1.0f, ny = d2 > 1e-6f ? dy / d : 0.0f;
                const float ia = 1 / a.mass, ib = 1 / b.mass, share = 0.22f * (reach - d) / (ia + ib);
                a.x -= nx * share * ia; a.y -= ny * share * ia; b.x += nx * share * ib; b.y += ny * share * ib;
                const float rx = b.vx - a.vx, ry = b.vy - a.vy, in = rx * nx + ry * ny;
                if (in < 0)
                {
                    const float p = -(1 + w.bounce * 0.7f) * in / (ia + ib);
                    a.vx -= p * nx * ia; a.vy -= p * ny * ia; b.vx += p * nx * ib; b.vy += p * ny * ib;
                    const float rub = 0.06f / (ia + ib), tx = rx - in * nx, ty = ry - in * ny;
                    a.vx += tx * rub * ia; a.vy += ty * rub * ia; b.vx -= tx * rub * ib; b.vy -= ty * rub * ib;
                    const float twist = (tx * -ny + ty * nx) * 0.4f; a.spin += twist * ia; b.spin += twist * ib;
                    if (in < -1.2f) add (Hit::bumped, a, &b, -in / 9.0f, 1);
                    if (a.air > b.air) land (a, -in * 0.8f); else land (b, -in * 0.8f);
                }
                a.air = b.air = 0;
            }
        }
    }
};
} // namespace wash
