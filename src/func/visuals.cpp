#include "visuals.hpp"
#include "../game/data.hpp"
#include "../game/math.hpp"
#include "../ui/theme/theme.hpp"
#include "../ui/cfg.hpp"
#include "imgui.h"
#include <mutex>
#include <algorithm>
#include <cstdio>

extern ImFont* espFont;

namespace visuals {

void draw_text_outlined(ImDrawList* dl, ImFont* font, float size, const ImVec2& pos, ImU32 color, const char* text);
void dbox(const ImVec2& t, const ImVec2& b, float a);
void dhp(int hp, const ImVec2& t, const ImVec2& b, float box_h, float dist, float a);
void dnick(const char* name, const ImVec2& box_min, float cx, float sz, float a);
void ddist(float dist, const ImVec2& box_max, float cx, float sz, float a);
void dline(const ImVec2& from, const ImVec2& to, float a);

// Hardcoded colors
static const ImU32 boxColor = IM_COL32(255, 255, 255, 255);      // White
static const ImU32 nameColor = IM_COL32(255, 255, 255, 255);     // White
static const ImU32 distanceColor = IM_COL32(255, 255, 255, 255); // White
static const ImU32 lineColor = IM_COL32(255, 255, 255, 255);     // White

void draw() {
    bool any = cfg::esp::box || cfg::esp::name || cfg::esp::health || cfg::esp::distance || cfg::esp::line || cfg::aim::silent;
    if (!any) return;

    if (cfg::aim::silent && cfg::aim::fov > 0.f) {
        ImDrawList* dl = ImGui::GetBackgroundDrawList();
        float radius = (cfg::aim::fov / 180.0f) * (g_sh / 2.0f);
        dl->AddCircle(ImVec2(g_sw / 2.f, g_sh / 2.f), radius, IM_COL32(255, 255, 255, 255), 100, 1.5f);
    }

    std::vector<PlayerData> currentPlayers;
    {
        std::lock_guard<std::mutex> lock(data::players_mutex);
        currentPlayers = data::players;
    }

    for (const auto& p : currentPlayers) {
        float x1 = roundf(p.Head.X);
        float y1 = roundf(p.Head.Y);
        float x2 = roundf(p.Toe.X);
        float y2 = roundf(p.Toe.Y);

        float topY = fminf(y1, y2);
        float botY = fmaxf(y1, y2);
        
        float bh = fabsf(botY - topY);
        float bw = roundf(bh * 0.5f);
        float cx = roundf((x1 + x2) * 0.5f);

        ImVec2 BoxMin(cx - bw * 0.5f, topY);
        ImVec2 BoxMax(cx + bw * 0.5f, botY);

        float inv_dist = 1.f / (p.Distance + 0.1f);
        float font_sz = std::clamp(400.f * inv_dist, 10.f, 18.f);

        // Calculate name position for line ending
        ImVec2 namePos;
        float nameHeight = 0.f;
        if (cfg::esp::name && espFont) {
            ImVec2 ts = espFont->CalcTextSizeA(font_sz, FLT_MAX, 0.f, p.PlayerName);
            namePos = ImVec2(roundf(cx - ts.x * 0.5f), roundf(BoxMin.y - ts.y - 5.f));
            nameHeight = ts.y;
        }

        if (cfg::esp::line) {
            // Line from top of screen to top of name (or top of box if no name)
            float lineEndY = (cfg::esp::name && espFont) ? namePos.y : BoxMin.y;
            dline(ImVec2(g_sw / 2.f, 0.f), ImVec2(cx, lineEndY - 2.f), 1.f);
        }

        if (cfg::esp::box) {
            dbox(BoxMin, BoxMax, 1.f);
        }

        if (cfg::esp::health) {
            dhp(p.Health, BoxMin, BoxMax, bh, p.Distance, 1.f);
        }

        if (cfg::esp::name) {
            dnick(p.PlayerName, BoxMin, cx, font_sz, 1.f);
        }

        if (cfg::esp::distance) {
            ddist(p.Distance, BoxMax, cx, font_sz, 1.f);
        }
    }
}

void dbox(const ImVec2& t, const ImVec2& b, float a) {
    if (a < 0.01f) return;

    ImDrawList* dl = ImGui::GetBackgroundDrawList();

    float x1 = t.x, y1 = t.y, x2 = b.x, y2 = b.y;

    // Shadow only
    dl->AddRect(ImVec2(x1 + 1.5f, y1 + 1.5f), ImVec2(x2 + 1.5f, y2 + 1.5f), IM_COL32(0, 0, 0, (int)(100 * a)), 0.f, 0, 1.5f);
    
    // Main box
    dl->AddRect(ImVec2(x1, y1), ImVec2(x2, y2), boxColor, 0.f, 0, 1.5f);
}

void dhp(int hp, const ImVec2& t, const ImVec2& b, float box_h, float dist, float a) {
    if (a < 0.01f) return;

    ImDrawList* dl = ImGui::GetBackgroundDrawList();

    hp = std::clamp(hp, 0, 200);
    float pct = hp / 200.f;

    // Dynamic width based on distance (closer = wider, further = thinner)
    // When near: width increases, when far: width decreases
    float distFactor = std::clamp(100.f / (dist + 20.f), 0.4f, 1.0f);
    float bw = 5.f * distFactor;  // Base width 5f, scales down with distance
    
    float bx = roundf(t.x - bw - 4.f);  // Position based on width
    float bh = roundf(b.y - t.y);
    float fh = bh * pct;

    float top_y = t.y;
    float bot_y = b.y;
    float fill_top = roundf(bot_y - fh);

    // Simple shadow only (no outline/border)
    dl->AddRectFilled(ImVec2(bx - 2.f, top_y - 2.f), ImVec2(bx + bw + 2.f, bot_y + 2.f), IM_COL32(0, 0, 0, (int)(80 * a)), 3.f);
    
    // Dark background (no border)
    dl->AddRectFilled(ImVec2(bx, top_y), ImVec2(bx + bw, bot_y), IM_COL32(10, 10, 10, (int)(180 * a)), 0.f);

    // Health colors - exact #3af518 green and others
    ImU32 healthColorTop, healthColorBot;
    if (pct > 0.6f) {
        // Exact #3af518 Green (58, 245, 24) for 60-100%
        healthColorTop = IM_COL32(58, 245, 24, (int)(255 * a));
        healthColorBot = IM_COL32(58, 245, 24, (int)(255 * a));
    } else if (pct > 0.3f) {
        // Yellow for 30-60%
        healthColorTop = IM_COL32(255, 255, 80, (int)(255 * a));
        healthColorBot = IM_COL32(255, 255, 80, (int)(255 * a));
    } else {
        // Light Red for 0-30%
        healthColorTop = IM_COL32(255, 80, 80, (int)(255 * a));
        healthColorBot = IM_COL32(255, 80, 80, (int)(255 * a));
    }

    // Health fill (no border)
    if (fh > 1.f) {
        dl->AddRectFilledMultiColor(ImVec2(bx, fill_top), ImVec2(bx + bw, bot_y), healthColorTop, healthColorTop, healthColorBot, healthColorBot);
    }
}

void dnick(const char* name, const ImVec2& box_min, float cx, float sz, float a) {
    if (!espFont || a < 0.01f || !name) return;

    ImDrawList* dl = ImGui::GetBackgroundDrawList();

    ImVec2 ts = espFont->CalcTextSizeA(sz, FLT_MAX, 0.f, name);
    ImVec2 tp(roundf(cx - ts.x * 0.5f), roundf(box_min.y - ts.y - 5.f));

    draw_text_outlined(dl, espFont, sz, tp, nameColor, name);
}

void ddist(float dist, const ImVec2& box_max, float cx, float sz, float a) {
    if (!espFont || a < 0.01f) return;

    ImDrawList* dl = ImGui::GetBackgroundDrawList();

    char txt[16];
    snprintf(txt, sizeof(txt), "%dm", static_cast<int>(dist));

    ImVec2 ts = espFont->CalcTextSizeA(sz, FLT_MAX, 0.f, txt);
    ImVec2 tp(roundf(cx - ts.x * 0.5f), roundf(box_max.y + 4.f));

    draw_text_outlined(dl, espFont, sz, tp, distanceColor, txt);
}

void dline(const ImVec2& from, const ImVec2& to, float a) {
    if (a < 0.01f) return;

    ImDrawList* dl = ImGui::GetBackgroundDrawList();

    // Line with shadow
    dl->AddLine(ImVec2(from.x + 1.f, from.y + 1.f), ImVec2(to.x + 1.f, to.y + 1.f), IM_COL32(0, 0, 0, (int)(150 * a)), 1.5f);
    dl->AddLine(from, to, lineColor, 1.5f);
}

void draw_text_outlined(ImDrawList* dl, ImFont* font, float size, const ImVec2& pos, ImU32 color, const char* text) {
    if (!font || !dl) return;

    int a = (color >> IM_COL32_A_SHIFT) & 0xFF;
    int s1 = static_cast<int>(a * 0.4f);
    int s2 = static_cast<int>(a * 0.7f);

    // Outline shadow
    dl->AddText(font, size, ImVec2(pos.x + 1.5f, pos.y + 1.5f), IM_COL32(0, 0, 0, s1), text);
    dl->AddText(font, size, ImVec2(pos.x + 1.f, pos.y + 1.f), IM_COL32(0, 0, 0, s2), text);
    dl->AddText(font, size, pos, color, text);
}

}