#pragma once
namespace scene {
    // Furniture, crops and timestamps are local settings. No editor data is passed here.
    enum Feature { Edges=1, Touch=2, Outside=4, NoVisitors=8, Pasture=16, Night=32, Calm=64 };
    constexpr int margin=12, foot=16;
}
// Unit = device independent pixel. Origin = upper left of the input, negative y is above it.
// Each frame is a compact sequence of [op, pointCount, rgb, opacity, width, xy...].
extern "C" {
    const float* sh_data();
    int sh_scene(int theme, float w, float h, float radius, float time, float density,
                 float strength, float pointerX, float pointerY, int features, unsigned color);
    void sh_reset();
    void sh_touch(float x, float time, float force);
    void sh_life(float storyClock, float ageHours, float sinceFed, int seed, int prop, int reverse);
}
