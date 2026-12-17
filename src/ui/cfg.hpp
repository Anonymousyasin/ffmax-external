#pragma once
#include "imgui.h"

namespace cfg {

namespace esp {
    inline bool box = false;
    inline bool name = false;
    inline bool health = false;
    inline bool distance = false;
    inline bool line = false;
    inline bool weapon = false;
    // Removed: box_type, box_rounding, and all color variables
}

namespace aim {
    inline bool aimbot = false;
    inline bool aimlock = false;
    inline bool silent = false;
    inline float fov = 100.0f;
    inline float range = 100.0f;
    inline int headshot_rate = 100;
}

}