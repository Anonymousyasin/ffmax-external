#include "bar.hpp"
#include "theme/theme.hpp"
#include "imgui.h"
#include "imgui_internal.h"
#include <cmath>

namespace ui::bar {
    static float lrp(float a, float b, float t) { return a + (b - a) * t; }
    static float ease(float t) { return -(cosf(3.14159265f * t) - 1.f) / 2.f; }

    void set_game_alpha(float a) { g_game_alpha = a; }
    float game_alpha() { return g_game_alpha; }

    void render() {
        // The bar should always be visible if the game is running
        if (g_game_alpha < 0.001f) return;

        ImGuiIO& io = ImGui::GetIO();
        static bool state = false; // false = menu closed, true = menu open
        static float prog = 0.f;
        static float lt = 0.f;

        float ct = ImGui::GetTime();

        // Scale based on screen width
        float sc = g_sw / 1920.f;
        float bw = 400.f * sc; // Longer line as requested
        float bh = 8.f * sc;

        // Position at the very bottom center
        ImRect r(
            ImVec2((g_sw * 0.5f) - (bw * 0.5f), g_sh - bh - 15.f * sc),
            ImVec2((g_sw * 0.5f) + (bw * 0.5f), g_sh - 15.f * sc)
        );

        // Interaction area (invisible button)
        ImVec2 wp(r.Min.x - 50.f * sc, r.Min.y - 30.f * sc);
        ImVec2 ws(bw + 100.f * sc, bh + 60.f * sc);

        ImGui::PushStyleVar(ImGuiStyleVar_Alpha, 1.f);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0, 0));
        ImGui::SetNextWindowPos(wp);
        ImGui::SetNextWindowSize(ws);
        ImGui::Begin("##bar_toggle", nullptr, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoInputs);
        
        // We use a manual check for clicks to avoid ImGui focus issues
        if (ImGui::IsMouseClicked(0)) {
            ImVec2 mp = ImGui::GetIO().MousePos;
            if (mp.x >= wp.x && mp.x <= wp.x + ws.x && mp.y >= wp.y && mp.y <= wp.y + ws.y) {
                if (ct - lt >= 0.2f) {
                    state = !state;
                    lt = ct;
                }
            }
        }
        ImGui::End();
        ImGui::PopStyleVar(2);

        // Animation logic
        float tgt = state ? 1.f : 0.f;
        float spd = 10.f * io.DeltaTime;
        if (prog < tgt) prog = ImMin(prog + spd, tgt);
        else if (prog > tgt) prog = ImMax(prog - spd, tgt);
        prog = ImClamp(prog, 0.f, 1.f);

        g_alpha = ease(prog);
        g_open = state; // Directly use state for menu visibility

        // Draw the actual white line
        ImDrawList* dl = ImGui::GetForegroundDrawList();
        
        // Glow effect for the bar
        dl->AddRectFilled(r.Min, r.Max, IM_COL32(255, 255, 255, (int)(40 * g_game_alpha)), 10.f);
        // Main white line
        dl->AddRectFilled(r.Min, r.Max, IM_COL32(255, 255, 255, (int)(200 * g_game_alpha)), 10.f);
    }
}
