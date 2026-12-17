#define IMGUI_DEFINE_MATH_OPERATORS
#include "widgets.hpp"
#include "Android_draw/draw.h"
#include <cmath>
#include <algorithm>
#include <functional>

// ═══════════════════════════════════════════════════════════════
//  PREMIUM GOLD UI WIDGETS  —  Gold / Dark
// ═══════════════════════════════════════════════════════════════

namespace ui {

namespace style {
    static float dt      = 0.016f;
    static bool  clicked = false;

    static float  lrp(float a, float b, float t) { return a + (b - a) * t; }
    static ImVec4 lrp_col(const ImVec4& a, const ImVec4& b, float t) {
        return { lrp(a.x,b.x,t), lrp(a.y,b.y,t), lrp(a.z,b.z,t), lrp(a.w,b.w,t) };
    }

    void tick() {
        clicked = false;
        static float lt = 0.f;
        float ct = ImGui::GetTime();
        if (lt > 0.f) { dt = ImClamp(ct - lt, 0.001f, 0.1f); }
        lt = ct;
    }

    float anim(const std::string& id, float tgt, float spd) {
        auto it = anims.find(id);
        if (it == anims.end()) { anims[id] = tgt; return tgt; }
        float t = ImClamp(spd * dt, 0.f, 1.f);
        it->second = lrp(it->second, tgt, t);
        if (fabsf(it->second - tgt) < 0.001f) it->second = tgt;
        return it->second;
    }

    ImVec4 anim_col(const std::string& id, const ImVec4& tgt, float spd) {
        auto it = anim_colors.find(id);
        if (it == anim_colors.end()) { anim_colors[id] = tgt; return tgt; }
        float t = ImClamp(spd * dt, 0.f, 1.f);
        it->second = lrp_col(it->second, tgt, t);
        return it->second;
    }

    ImU32 col(const ImVec4& c, float a) {
        return IM_COL32(
            (int)(c.x * 255), (int)(c.y * 255),
            (int)(c.z * 255), (int)(c.w * 255 * a * content_alpha)
        );
    }

    bool popup() { return popup_open || !active_popup.empty(); }
    void close() { active_popup = ""; popup_open = false; }

    void popups() {
        if (active_popup.empty()) return;
        float pa = anim(active_popup + "_pa", 1.f, 18.f);
        if (pa < 0.01f) { active_popup = ""; return; }
        if (pa > 0.15f && ImGui::IsMouseClicked(0) && !clicked) {
            active_popup = "";
            popup_open   = false;
        }
    }
}

namespace widgets {
    using namespace style;

    static void fill_pill(ImDrawList* dl, ImVec2 mn, ImVec2 mx, ImU32 c) {
        float r = (mx.y - mn.y) * 0.5f;
        dl->AddRectFilled(mn, mx, c, r);
    }

    static void outline_pill(ImDrawList* dl, ImVec2 mn, ImVec2 mx, ImU32 c, float t = 1.5f) {
        float r = (mx.y - mn.y) * 0.5f;
        dl->AddRect(mn, mx, c, r, 0, t);
    }

    void separator(float a) {
        if (a < 0.01f) return;
        ImGuiWindow* w  = ImGui::GetCurrentWindow();
        ImVec2       pos = w->DC.CursorPos;
        float        ww  = content_w > 0 ? content_w : ImGui::GetContentRegionAvail().x;
        ImDrawList*  dl  = w->DrawList;

        float y = pos.y + 5.f * S;
        float cx = pos.x + ww * 0.5f;
        
        // Gold center diamond
        ImVec2 p[4] = {
            { cx, y - 2.f * S },
            { cx + 2.f * S, y },
            { cx, y + 2.f * S },
            { cx - 2.f * S, y }
        };
        dl->AddConvexPolyFilled(p, 4, col(clr::accent, a * 0.8f));

        dl->AddRectFilledMultiColor(
            { pos.x, y }, { cx - 6.f * S, y + 1.f },
            col(clr::accent, 0.f), col(clr::accent, a * 0.4f),
            col(clr::accent, a * 0.4f), col(clr::accent, 0.f)
        );
        dl->AddRectFilledMultiColor(
            { cx + 6.f * S, y }, { pos.x + ww, y + 1.f },
            col(clr::accent, a * 0.4f), col(clr::accent, 0.f),
            col(clr::accent, 0.f), col(clr::accent, a * 0.4f)
        );

        ImGui::Dummy({ 0, 10.f * S });
    }

    bool checkbox(const char* name, bool* v, float a) {
        if (a < 0.01f) return false;

        ImGuiWindow* w = ImGui::GetCurrentWindow();
        if (w->SkipItems) return false;

        std::string ids = std::string("cb_") + name;
        ImGuiID     id  = w->GetID(ids.c_str());

        float ww  = content_w > 0 ? content_w : ImGui::GetContentRegionAvail().x;
        float h   = 36.f * S;
        float pad = 12.f * S;

        float sw_w  = 32.f * S;
        float sw_h  = 18.f * S;
        float sw_r  = sw_h * 0.5f;
        float th_r  = sw_r - 2.f * S;

        ImVec2 pos = w->DC.CursorPos;
        ImRect r(pos, { pos.x + ww, pos.y + h });

        ImGui::ItemSize(r);
        if (!ImGui::ItemAdd(r, id)) return false;

        bool hov   = ImGui::IsMouseHoveringRect(r.Min, r.Max) && !popup();
        bool press = hov && ImGui::IsMouseClicked(0) && !clicked;
        if (press) { *v = !*v; clicked = true; }

        float ca  = anim(ids + "_c", *v ? 1.f : 0.f, 18.f);
        float hoa = anim(ids + "_h", hov ? 1.f : 0.f, 16.f);

        ImDrawList* dl = w->DrawList;

        // Row background
        dl->AddRectFilled(r.Min, r.Max, col(clr::panel, a * (0.3f + 0.2f * hoa)), 6.f);
        
        // Gold left bar
        dl->AddRectFilled({ r.Min.x + 4.f, r.Min.y + 8.f }, { r.Min.x + 6.f, r.Max.y - 8.f }, col(clr::accent, a), 1.f);

        // Switch track
        float sx   = r.Max.x - sw_w - pad;
        float sy   = r.GetCenter().y - sw_h * 0.5f;
        ImVec2 smn = { sx, sy };
        ImVec2 smx = { sx + sw_w, sy + sw_h };

        ImVec4 track_off = { 0.15f, 0.15f, 0.15f, 1.f };
        ImVec4 track_col = lrp_col(track_off, clr::accent, ca);
        fill_pill(dl, smn, smx, col(track_col, a));
        outline_pill(dl, smn, smx, col(clr::border, a), 1.f);

        float thumb_travel = sw_w - sw_h;
        float tx = sx + sw_r + thumb_travel * ca;
        float ty = sy + sw_r;
        
        // Thumb
        dl->AddCircleFilled({ tx, ty }, th_r, col(clr::text_light, a));
        if (ca > 0.01f) {
            dl->AddCircle({ tx, ty }, th_r + 2.f, col(clr::accent, ca * a), 0, 1.5f);
        }

        // Label
        ImGui::PushFont(fontMedium);
        float label_y = r.GetCenter().y - fontMedium->FontSize * 0.5f;
        dl->AddText({ r.Min.x + pad + 8.f, label_y }, col(clr::text, a), name);
        ImGui::PopFont();

        return press;
    }

    bool slider(const char* name, float* v, float mn, float mx, float a, const char* fmt) {
        if (a < 0.01f) return false;

        ImGuiWindow* w = ImGui::GetCurrentWindow();
        if (w->SkipItems) return false;

        std::string ids = std::string("sl_") + name;
        ImGuiID     id  = w->GetID(ids.c_str());

        float ww  = content_w > 0 ? content_w : ImGui::GetContentRegionAvail().x;
        float h   = 50.f * S;
        float pad = 12.f * S;

        ImVec2 pos = w->DC.CursorPos;
        ImRect r(pos, { pos.x + ww, pos.y + h });

        ImGui::ItemSize(r);
        if (!ImGui::ItemAdd(r, id)) return false;

        // Label and Value
        ImGui::PushFont(fontMedium);
        w->DrawList->AddText({ r.Min.x + pad, r.Min.y + 6.f * S }, col(clr::text, a), name);
        char val_buf[32];
        snprintf(val_buf, sizeof(val_buf), fmt, *v);
        ImVec2 val_sz = ImGui::CalcTextSize(val_buf);
        w->DrawList->AddText({ r.Max.x - pad - val_sz.x, r.Min.y + 6.f * S }, col(clr::accent, a), val_buf);
        ImGui::PopFont();

        // Slider track
        float track_w = ww - pad * 2.f;
        float track_h = 4.f * S;
        float track_x = r.Min.x + pad;
        float track_y = r.Max.y - 12.f * S;
        
        ImRect track_rect({ track_x, track_y - track_h * 0.5f }, { track_x + track_w, track_y + track_h * 0.5f });
        
        bool hov = false, held = false;
        ImGui::ButtonBehavior(track_rect, id, &hov, &held);
        
        if (held) {
            float mouse_x = ImGui::GetIO().MousePos.x;
            float clicked_v = mn + (mouse_x - track_x) / track_w * (mx - mn);
            *v = ImClamp(clicked_v, mn, mx);
        }

        float fraction = (*v - mn) / (mx - mn);
        
        // Draw track
        w->DrawList->AddRectFilled(track_rect.Min, track_rect.Max, col(clr::widget, a), 2.f);
        w->DrawList->AddRectFilled(track_rect.Min, { track_x + track_w * fraction, track_rect.Max.y }, col(clr::accent, a), 2.f);
        
        // Thumb
        w->DrawList->AddCircleFilled({ track_x + track_w * fraction, track_y }, 6.f * S, col(clr::accent, a));
        w->DrawList->AddCircleFilled({ track_x + track_w * fraction, track_y }, 3.f * S, col(clr::text_light, a));

        return held;
    }

    bool button(const char* name, float a, std::function<void()> cb) {
        if (a < 0.01f) return false;
        ImGuiWindow* w = ImGui::GetCurrentWindow();
        ImGuiID id = w->GetID(name);
        float ww = content_w > 0 ? content_w : ImGui::GetContentRegionAvail().x;
        float h = 40.f * S;
        ImVec2 pos = w->DC.CursorPos;
        ImRect r(pos, { pos.x + ww, pos.y + h });
        ImGui::ItemSize(r);
        if (!ImGui::ItemAdd(r, id)) return false;
        bool hov = ImGui::IsMouseHoveringRect(r.Min, r.Max) && !popup();
        bool press = hov && ImGui::IsMouseClicked(0) && !clicked;
        if (press) { if(cb) cb(); clicked = true; }
        float ha = anim(std::string(name) + "_h", hov ? 1.f : 0.f, 16.f);
        w->DrawList->AddRectFilled(r.Min, r.Max, col(clr::accent, a * (0.8f + 0.2f * ha)), 4.f);
        ImGui::PushFont(fontBold);
        ImVec2 tsz = ImGui::CalcTextSize(name);
        w->DrawList->AddText({ r.GetCenter().x - tsz.x * 0.5f, r.GetCenter().y - tsz.y * 0.5f }, col(clr::text_light, a), name);
        ImGui::PopFont();
        return press;
    }
}
}
