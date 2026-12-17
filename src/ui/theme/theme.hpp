#pragma once
#include "imgui.h"
#include "imgui_internal.h"
#include <string>
#include <unordered_map>

inline float g_sw, g_sh;

namespace ui {

// ─────────────────────────────────────────────────────────
//  PREMIUM GOLD — Dark / Gold palette
//  Primary:  #D4AF37  (Gold)
//  Surface:  #121212  (Deep Dark)
//  Elevated: #1A1A1A  / #222222
// ─────────────────────────────────────────────────────────
namespace clr {
    // Surfaces
    inline ImVec4 bg        = ImVec4(0.07f, 0.07f, 0.07f, 1.f);  // #121212
    inline ImVec4 bg_two    = ImVec4(0.09f, 0.09f, 0.09f, 1.f);  // #171717
    inline ImVec4 sidebar   = ImVec4(0.06f, 0.06f, 0.06f, 1.f);  // #0F0F0F
    inline ImVec4 panel     = ImVec4(0.10f, 0.10f, 0.10f, 1.f);  // #1A1A1A
    inline ImVec4 widget    = ImVec4(0.13f, 0.13f, 0.13f, 1.f);  // #222222
    inline ImVec4 subtab_bg = ImVec4(0.08f, 0.08f, 0.08f, 1.f);  // #141414

    // Accent — Premium Gold
    inline ImVec4 accent       = ImVec4(0.85f, 0.70f, 0.25f, 1.f); // #D9B340
    inline ImVec4 accent_light = ImVec4(1.00f, 0.88f, 0.55f, 1.f); // #FFE08C
    inline ImVec4 accent_dark  = ImVec4(0.65f, 0.52f, 0.15f, 1.f); // #A68526

    // Text
    inline ImVec4 text        = ImVec4(0.95f, 0.95f, 0.95f, 1.f); // #F2F2F2
    inline ImVec4 text_light  = ImVec4(1.00f, 1.00f, 1.00f, 1.f); // #FFFFFF
    inline ImVec4 text_dim    = ImVec4(0.50f, 0.50f, 0.50f, 1.f); // #808080

    // Borders / dividers
    inline ImVec4 border       = ImVec4(1.f, 1.f, 1.f, 0.08f);
    inline ImVec4 border_light = ImVec4(1.f, 1.f, 1.f, 0.12f);
    inline ImVec4 border_dark  = ImVec4(0.f, 0.f, 0.f, 0.85f);
}

namespace style {
    inline std::unordered_map<std::string, float>  anims;
    inline std::unordered_map<std::string, ImVec4> anim_colors;
    inline float       content_w     = 0.f;
    inline float       content_alpha = 1.f;
    inline bool        popup_open    = false;
    inline std::string active_popup  = "";
    inline constexpr float S = 2.5f;

    void    tick();
    float   anim(const std::string& id, float tgt, float spd = 12.f);
    ImVec4  anim_col(const std::string& id, const ImVec4& tgt, float spd = 12.f);
    ImU32   col(const ImVec4& c, float a = 1.f);
    bool    popup();
    void    close();
    void    popups();
}

}
