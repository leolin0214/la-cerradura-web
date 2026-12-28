// Tween: one number that glides to a target over time, the way a CSS transition does.
// Easing: the timing curves CSS uses (cubic-bezier).
#pragma once
#include <algorithm>
#include <cmath>

namespace lc {

// A CSS cubic-bezier(x1, y1, x2, y2) timing function.
struct Easing {
    float x1, y1, x2, y2;

    // Progress of the animation (0..1) after the share t (0..1) of its duration.
    float at(float t) const {
        if (t <= 0) return 0;
        if (t >= 1) return 1;
        // Find the curve parameter u whose x is t (bisection), then return its y.
        float lo = 0, hi = 1, u = t;
        for (int i = 0; i < 24; i++) {
            u = (lo + hi) / 2;
            if (bezier(x1, x2, u) < t) lo = u; else hi = u;
        }
        return bezier(y1, y2, u);
    }
    static Easing ease() { return { 0.25f, 0.1f, 0.25f, 1.0f }; }      // CSS "ease"
    static Easing linear() { return { 0, 0, 1, 1 }; }
    static Easing tileIn() { return { 0.2f, 0.8f, 0.3f, 1.0f }; }      // the curve tiles arrive with

private:
    static float bezier(float p1, float p2, float u) {
        float v = 1 - u;
        return 3 * v * v * u * p1 + 3 * v * u * u * p2 + u * u * u;
    }
};

class Tween {
public:
    Tween(float value = 0) : from_(value), to_(value) {}

    // Jump to a value with no animation.
    void snap(float value) { from_ = to_ = value; duration_ = 0; }

    // Glide from the current value to target. Like a CSS transition, a new target starts from wherever the
    // value is right now. Times are in seconds.
    void go(float target, double now, double delay, double duration, Easing easing = Easing::ease()) {
        if (target == to_) return;
        from_ = value(now); to_ = target; start_ = now + delay; duration_ = duration; easing_ = easing;
    }

    float value(double now) const {
        if (duration_ <= 0 || now >= start_ + duration_) return to_;
        if (now <= start_) return from_;
        return from_ + (to_ - from_) * easing_.at(float((now - start_) / duration_));
    }
    float target() const { return to_; }
    bool running(double now) const { return duration_ > 0 && now < start_ + duration_; }

private:
    float from_, to_;
    double start_ = 0, duration_ = 0;
    Easing easing_ = Easing::ease();
};

// A one-shot animation (a keyframe animation in CSS): it only knows when it started and how long it lasts.
class Pulse {
public:
    void play(double now, double delay, double duration) { start_ = now + delay; duration_ = duration; }
    void stop() { duration_ = 0; }
    // Share of the animation that has played: below 0 before it starts, 1 or more once it is over.
    float progress(double now) const { return duration_ <= 0 ? 1.f : float((now - start_) / duration_); }
    bool running(double now) const { return duration_ > 0 && now < start_ + duration_; }

private:
    double start_ = 0, duration_ = 0;
};

}  // namespace lc
