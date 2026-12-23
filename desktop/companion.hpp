#pragma once
#include "config.h"
#include "covers.h"

namespace sl::buddy {
    // The owner is the existing tray controller. The two transparent windows
    // and their single timer belong to its UI thread, even while Panel is closed.
    constexpr UINT_PTR timer=27;
    void configure(HWND owner, const Config& settings, bool animate);
    void tick(const RECT& frame, const Covers& occlusion, float dpi, bool hide, bool typing);
    void play(int index);
    void suspend();
    void close();
    bool receive(HWND sender,const COPYDATASTRUCT* packet);
}
