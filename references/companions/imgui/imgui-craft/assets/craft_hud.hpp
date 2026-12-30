#pragma once
// ImGui Craft | passive HUD for a host-owned Dear ImGui frame.
// C++17, Dear ImGui 1.91.9b. Save as UTF-8. No backend or platform dependency.
#include "imgui.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstddef>

namespace craft {
struct Options {
    bool watermark = false;
    bool keys = false;
    bool spectators = false;
    bool onlyActive = false;
    bool left = false;
    bool showFps = false;
    ImU32 accent = IM_COL32(246, 191, 105, 255);
    bool enabled() const { return watermark || keys || spectators; }
};
struct Binding {
    const char* action;
    const char* chord;
    bool active;
};
struct Snapshot {
    const char* title = "ImGui";
    int fps = -1;                         // negative = no measurement
    const Binding* bindings = nullptr;
    int bindingCount = 0;
    const char* const* names = nullptr;    // prefiltered, display-safe UTF-8
    int spectatorCount = -1;               // -1 unknown, 0 connected but empty
    bool sample = false;
};
struct Area { ImVec2 min, max; };
struct Style {
    ImU32 background = IM_COL32(18, 21, 21, 247);
    ImU32 ink = IM_COL32(241, 243, 238, 255);
    ImU32 secondary = IM_COL32(181, 190, 185, 255);
    const char* keysTitle = "Shortcuts";
    const char* observersTitle = "Viewers";
    const char* sampleTag = "demo";
    const char* empty = "None yet";
    const char* missing = "No data";
    const char* more = "more";
    // Optional backdrop under the tint. Use an existing app texture, not a new blur per panel.
    void (*backdrop)(ImDrawList&, ImVec2, ImVec2, float) = nullptr;
    ImFont* heading = nullptr;  // same nominal size as the current font
    ImU32 edge = IM_COL32(255,255,255,29);
};

namespace detail {
inline float width(const char* s) {
    return s ? ImGui::CalcTextSize(s, nullptr, false).x : 0.f;
}
inline void label(ImDrawList& dl, float x, float centerY, float space,
                  ImU32 color, const char* text, bool right = false) {
    if (!text || !*text || space <= 0) return;
    auto* font = ImGui::GetFont();
    const float h = ImGui::GetFontSize();
    const float y = std::round(centerY - .5f * h);
    const char* end = nullptr;
    const float dx = font->CalcTextSizeA(h, space + 1.f, 0, text, nullptr, &end).x;
    if (end && *end) {
        const float dots = width("...");
        if (space < dots) return;
        const float used = font->CalcTextSizeA(h, space - dots, 0, text, nullptr, &end).x;
        if (end != text) dl.AddText({x, y}, color, text, end);
        dl.AddText({x + used, y}, color, "...");
    } else {
        dl.AddText({right ? x + space - dx : x, y}, color, text);
    }
}
} // namespace detail

// Call once between NewFrame and Render. WorkMin/Max are screen coordinates.
// Returns the occupied bounds. Pass a smaller area to reserve space for other UI.
inline Area drawHud(ImDrawList& dl, Area area, const Options& opt,
                    const Snapshot& snap, const Style& skin = {}) {
    using detail::label;
    using detail::width;
    Area none{area.min, area.min};
    if (!opt.enabled()) return none;
    const float h = ImGui::GetFontSize();
    const float w = (std::min)(area.max.x - area.min.x, 16.8f * h);
    const float x = opt.left ? area.min.x : area.max.x - w;
    const float gap = std::round(.55f * h), pad = std::round(.85f * h);
    const float row = std::round(1.7f * h), header = std::round(2.15f * h);
    const float right = x + w - pad, inset = x + pad;
    float y = area.min.y;
    if (w < h * 6 || y + header > area.max.y) return none;
    dl.PushClipRect(area.min, area.max, true);
    auto panel = [&](float height) {
        if (skin.backdrop) skin.backdrop(dl, {x,y}, {x+w,y+height}, h*.58f);
        dl.AddRectFilled({x, y}, {x + w, y + height}, skin.background, h * .58f);
        dl.AddRect({x, y}, {x + w, y + height}, skin.edge, h * .58f);
    };
    if (opt.watermark) {
        panel(header);
        const float cy = y + header * .5f;
        const float r = .23f * h;
        for (int i = 0; i < 3; ++i) {
            float px = inset + i * r * 1.25f;
            dl.AddLine({px, cy + r}, {px + r, cy - r}, opt.accent, .14f * h);
        }
        char value[32] = {};
        if (opt.showFps) {
            if (snap.fps > 0) std::snprintf(value, sizeof value, "%d FPS", snap.fps);
            else std::snprintf(value, sizeof value, "... FPS");
        }
        float metric = *value ? (std::max)(width("000 FPS"), width(value)) : 0;
        if (metric > w * .5f) metric = 0;
        const float first = inset + h * 1.28f;
        if (skin.heading) ImGui::PushFont(skin.heading);
        label(dl, first, cy, right - metric - first - (metric ? gap : 0.f), skin.ink, snap.title);
        if (skin.heading) ImGui::PopFont();
        if (metric) label(dl, right - metric, cy, metric, skin.secondary, value, true);
        y += header + gap;
    }
    // Callers should prefilter long lists. Only the first five rows are measured.
    const auto linear = [](int v) {
        const float u = (v & 255) / 255.f;
        return u <= .04045f ? u / 12.92f : std::pow((u + .055f) / 1.055f, 2.4f);
    };
    const float luma = .2126f * linear(opt.accent >> IM_COL32_R_SHIFT)
                     + .7152f * linear(opt.accent >> IM_COL32_G_SHIFT)
                     + .0722f * linear(opt.accent >> IM_COL32_B_SHIFT);
    const ImU32 keyInk = luma > .179f ? IM_COL32_BLACK : IM_COL32_WHITE;
    const Binding* visible[5]{};
    int keyCount = 0;
    if (opt.keys && snap.bindings) {
        for (int i = 0; i < snap.bindingCount; ++i) {
            const auto& b = snap.bindings[i];
            if (opt.onlyActive && !b.active) continue;
            if (keyCount < 5) visible[keyCount] = &b;
            ++keyCount;
        }
    }
    for (int which = 0; which < 2; ++which) {
        const bool list = which == 1;
        if (list ? !opt.spectators : !opt.keys) continue;
        const int n = list ? (snap.spectatorCount > 0 && !snap.names ? -1 : snap.spectatorCount)
                           : (snap.bindingCount > 0 && !snap.bindings ? -1 : keyCount);
        const float reserve = !list && opt.spectators ? header + 2 * gap + row : 0;
        int capacity = int(std::floor((area.max.y - y - header - gap - reserve) / row));
        if (capacity < 1 && reserve > 0)
            capacity = int(std::floor((area.max.y - y - header - gap) / row));
        if (capacity < 1) break;
        const int rows = (std::min)({(std::max)(1, n), capacity, 5});
        const float cy = y + header * .5f;
        const float height = header + rows * row + gap;
        panel(height);
        char count[64] = {};
        if (list && snap.sample) std::snprintf(count, sizeof count, "%s", skin.sampleTag);
        else if (n >= 0) std::snprintf(count, sizeof count, "%d", n);
        const float badge = (std::min)(width(count), w * .35f);
        if (skin.heading) ImGui::PushFont(skin.heading);
        label(dl, inset, cy, right - inset - gap - badge, skin.ink, list ? skin.observersTitle : skin.keysTitle);
        if (skin.heading) ImGui::PopFont();
        label(dl, right - badge, cy, badge, opt.accent, count, true);
        dl.AddLine({inset, y + header}, {right, y + header}, IM_COL32(255,255,255,24));
        for (int i = 0; i < rows; ++i) {
            const float ry = y + header + row * (i + .5f) + .18f * gap;
            if (n <= 0) {
                label(dl, inset, ry, right - inset, skin.secondary, n < 0 ? skin.missing : skin.empty);
            } else if (i == rows - 1 && n > rows) {
                char more[64];
                std::snprintf(more, sizeof more, "+%d %s", n - i, skin.more);
                label(dl, inset, ry, right - inset, skin.secondary, more);
            } else if (list) {
                dl.AddCircleFilled({inset + .18f*h, ry}, .13f*h, skin.secondary, 12);
                label(dl, inset + .8f*h, ry, right - inset - .8f*h, skin.ink, snap.names[i]);
            } else {
                const auto& bind = *visible[i];
                const char* key = bind.chord && *bind.chord ? bind.chord : "-";
                const float kw = (std::min)(w * .44f, (std::max)(1.65f*h, width(key) + .85f*h));
                label(dl, inset, ry, right - inset - kw - gap - .25f*h, skin.ink, bind.action);
                dl.AddRectFilled({right - kw, ry - h * .61f}, {right, ry + h * .61f},
                                 bind.active ? opt.accent : IM_COL32(255,255,255,22), .28f*h);
                const float tw = (std::min)(width(key), kw - .32f*h);
                label(dl, right - (kw + tw)*.5f, ry, tw,
                      bind.active ? keyInk : skin.ink, key);
                if (bind.active) dl.AddCircleFilled({right - kw - .39f*h, ry}, .075f*h, skin.ink, 8);
            }
        }
        y += height + gap;
    }
    dl.PopClipRect();
    if (y <= area.min.y) return none;
    return {{x, area.min.y}, {x + w, y - gap}};
}
} // namespace craft
