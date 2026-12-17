#define IMGUI_DEFINE_MATH_OPERATORS
#include "menu.hpp"
#include "bar.hpp"
#include "cfg.hpp"
#include "theme/theme.hpp"
#include "widgets/widgets.hpp"
#include "imgui.h"
#include "imgui_internal.h"
#include "Android_draw/draw.h"
#include <cmath>
#include <ctime>
#include <cstdlib>

namespace ui::menu {
    using namespace style;
    using namespace widgets;

    static float ma = 0.f;
    static int tab = 0;
    static int stab = 0;
    static bool drag = false;
    static ImVec2 doff = ImVec2(0, 0);
    static float scr_tgt = 0.f;
    static float scr_cur = 0.f;
    static float ta = 1.f;
    static bool tsw = false;
    static int ttab = 0;
    static int tstab = 0;

    // Reduced UI Size
    static float mw = 650.f;
    static float mh = 850.f;
    static float hh = 150.f;
    static float thh = 50.f;
    static float fh = 35.f;

    static const char* tabs_names[]  = { "FEATURES", "ESP", "MISC" };
    static constexpr int tc    = sizeof(tabs_names) / sizeof(tabs_names[0]);

    static float lrp(float a, float b, float t) { return a + (b - a) * t; }

    static void shadow(ImVec2 p, ImVec2 s, float a) {
        if (a < 0.01f) return;
        ImDrawList* bg = ImGui::GetBackgroundDrawList();
        bg->AddRectFilled({ p.x - 10, p.y - 10 }, { p.x + s.x + 10, p.y + s.y + 10 }, IM_COL32(0, 0, 0, (int)(100 * a)), 12.f);
    }

    static void esp_tab(float a) {
        checkbox("Box ESP",    &cfg::esp::box,      a);
        checkbox("Name",       &cfg::esp::name,     a);
        checkbox("Health Bar", &cfg::esp::health,   a);
        checkbox("Distance",   &cfg::esp::distance, a);
        checkbox("Snap Line",  &cfg::esp::line,     a);
    }

    static void aim_tab(float a) {
        ImGui::PushFont(fontBold);
        ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(col(clr::accent, a)), "♦ MEMORY MENU");
        ImGui::PopFont();
        ImGui::Separator();
        ImGui::Dummy({0, 10});

        checkbox("Aim Lock",   &cfg::aim::aimlock, a);
        checkbox("Silent Aim", &cfg::aim::silent,  a);
        
        ImGui::Dummy({0, 10});
        slider("Aim Fov", &cfg::aim::fov, 0.f, 360.f, a, "%.0f");
        static float hr = (float)cfg::aim::headshot_rate;
        if (slider("Headshot %", &hr, 0.f, 100.f, a, "%.0f")) {
            cfg::aim::headshot_rate = (int)hr;
        }
    }

    static void other_tab(float a) {
        button("Exit", a, []() { exit(0); });
    }

    void draw() {
        style::tick();
        float dt = ImGui::GetIO().DeltaTime;
        if (dt <= 0.f || dt > 0.1f) dt = 0.016f;

        // Use the global alpha from the bar toggle
        ma = ui::bar::g_alpha;
        if (ma < 0.001f) return;

        if (tsw) {
            ta = lrp(ta, 0.f, ImClamp(20.f * dt, 0.f, 1.f));
            if (ta < 0.05f) {
                tab   = ttab;
                tsw   = false;
            }
        } else {
            ta = lrp(ta, 1.f, ImClamp(16.f * dt, 0.f, 1.f));
        }

        float ca = ma * ta;
        content_alpha = ca;

        ImGui::PushStyleVar(ImGuiStyleVar_Alpha, ma);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 12.f);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0, 0));
        ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.f);
        ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(0, 0, 0, 0));

        ImVec2 wsz(mw, mh);
        ImGui::SetNextWindowSize(wsz, ImGuiCond_Always);
        ImGui::SetNextWindowPos({ (g_sw - mw) * 0.5f, (g_sh - mh) * 0.5f }, ImGuiCond_Once);

        if (ImGui::Begin("##m", nullptr, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoScrollbar)) {
            ImVec2 wp = ImGui::GetWindowPos();
            ImDrawList* dl = ImGui::GetWindowDrawList();

            shadow(wp, wsz, ma);

            // Main Background
            dl->AddRectFilled(wp, { wp.x + wsz.x, wp.y + wsz.y }, col(clr::bg, ma), 12.f);

            // Header
            ImVec2 hmn = wp;
            ImVec2 hmx = { wp.x + wsz.x, wp.y + hh };
            dl->AddRectFilled(hmn, hmx, col(clr::bg_two, ma), 12.f);
            dl->AddLine({ wp.x, wp.y + hh }, { wp.x + wsz.x, wp.y + hh }, col(clr::accent, ma * 0.5f), 2.f);

            // Premium Logo
            ImVec2 lp = { wp.x + 65.f, wp.y + 75.f };
            float ls = 35.f;
            dl->AddCircleFilled(lp, ls + 5.f, IM_COL32(30, 30, 30, (int)(255 * ma)));
            dl->AddCircle(lp, ls + 5.f, col(clr::accent, ma), 0, 2.f);
            dl->AddTriangleFilled({lp.x, lp.y - ls}, {lp.x - ls, lp.y + ls*0.5f}, {lp.x + ls, lp.y + ls*0.5f}, IM_COL32(200, 40, 40, (int)(255 * ma)));
            dl->AddTriangleFilled({lp.x, lp.y + ls}, {lp.x - ls*0.7f, lp.y - ls*0.2f}, {lp.x + ls*0.7f, lp.y - ls*0.2f}, IM_COL32(255, 255, 255, (int)(200 * ma)));
            
            // Title
            ImGui::PushFont(fontBold);
            dl->AddText({ wp.x + 130.f, wp.y + 45.f }, col(clr::accent, ma), "ELITE MOD");
            ImGui::PopFont();
            
            ImGui::PushFont(fontDesc);
            dl->AddText({ wp.x + 130.f, wp.y + 85.f }, col(clr::text_dim, ma), "v1.0 • Premium Edition");
            ImGui::PopFont();

            // Online Status
            float swx = wp.x + wsz.x - 160.f;
            float swy = wp.y + 55.f;
            dl->AddRectFilled({ swx, swy }, { swx + 120.f, swy + 40.f }, IM_COL32(20, 20, 20, (int)(180 * ma)), 20.f);
            dl->AddRect({ swx, swy }, { swx + 120.f, swy + 40.f }, col(clr::accent, ma * 0.3f), 20.f);
            
            dl->AddCircleFilled({ swx + 20.f, swy + 20.f }, 5.f, IM_COL32(50, 255, 50, (int)(255 * ma)));
            dl->AddCircle({ swx + 20.f, swy + 20.f }, 7.f, IM_COL32(50, 255, 50, (int)(80 * ma)), 0, 2.f);
            
            ImGui::PushFont(fontDesc);
            dl->AddText({ swx + 35.f, swy + 8.f }, IM_COL32(50, 255, 50, (int)(255 * ma)), "ONLINE");
            ImGui::PopFont();

            // Tabs
            float ty = wp.y + hh - thh;
            float tw = wsz.x / tc;
            for (int i = 0; i < tc; i++) {
                ImVec2 tmn = { wp.x + i * tw, ty };
                ImVec2 tmx = { wp.x + (i + 1) * tw, ty + thh };
                bool sel = (tab == i);
                bool hov = ImGui::IsMouseHoveringRect(tmn, tmx);
                
                if (sel) {
                    dl->AddRectFilled(tmn, tmx, col(clr::panel, ma));
                    dl->AddRectFilled({ tmn.x + 15.f, tmx.y - 3.f }, { tmx.x - 15.f, tmx.y }, col(clr::accent, ma), 2.f);
                }
                
                ImGui::PushFont(sel ? fontBold : fontMedium);
                ImVec2 tsz = ImGui::CalcTextSize(tabs_names[i]);
                dl->AddText({ tmn.x + (tw - tsz.x) * 0.5f, tmn.y + (thh - tsz.y) * 0.5f }, 
                            sel ? col(clr::accent, ma) : col(clr::text_dim, ma), tabs_names[i]);
                ImGui::PopFont();

                if (hov && ImGui::IsMouseClicked(0) && !tsw && tab != i) {
                    ttab = i;
                    tsw = true;
                }
            }

            // Content
            ImGui::SetCursorPos({ 30.f, hh + 30.f });
            ImGui::BeginChild("##c", { wsz.x - 60.f, wsz.y - hh - 60.f }, false, ImGuiWindowFlags_NoScrollbar);
            content_w = ImGui::GetContentRegionAvail().x;
            
            if (tab == 0) aim_tab(ca);
            else if (tab == 1) esp_tab(ca);
            else if (tab == 2) other_tab(ca);
            
            ImGui::EndChild();
        }
        ImGui::End();
        ImGui::PopStyleColor();
        ImGui::PopStyleVar(4);
    }

    void render() {
        draw();
    }
}
