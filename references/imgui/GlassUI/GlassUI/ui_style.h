#pragma once
#include "imgui/imgui.h"
#include "ui_theme.h"

namespace UIStyle
{
    inline ImVec4 g_accent = ImVec4(0.98f, 0.55f, 0.05f, 1.00f);

    inline ImVec4 Brighten(const ImVec4& col, float amount)
    {
        float r = col.x + amount; if (r > 1.0f) r = 1.0f;
        float g = col.y + amount; if (g > 1.0f) g = 1.0f;
        float b = col.z + amount; if (b > 1.0f) b = 1.0f;
        return ImVec4(r, g, b, col.w);
    }

    inline ImVec4 Darken(const ImVec4& col, float amount)
    {
        float r = col.x - amount; if (r < 0.0f) r = 0.0f;
        float g = col.y - amount; if (g < 0.0f) g = 0.0f;
        float b = col.z - amount; if (b < 0.0f) b = 0.0f;
        return ImVec4(r, g, b, col.w);
    }

    inline void Apply()
    {
        ImGuiStyle& style = ImGui::GetStyle();
        ImVec4* c = style.Colors;
        c[ImGuiCol_WindowBg] = ImVec4(0.0f, 0.0f, 0.0f, 0.0f);
        c[ImGuiCol_ChildBg] = ImVec4(0.0f, 0.0f, 0.0f, 0.0f);
        c[ImGuiCol_PopupBg] = ImVec4(0.08f, 0.08f, 0.09f, 0.92f);

        c[ImGuiCol_Text] = ImVec4(0.93f, 0.93f, 0.95f, 1.00f);
        c[ImGuiCol_TextDisabled] = ImVec4(0.55f, 0.55f, 0.58f, 1.00f);

        c[ImGuiCol_Border] = ImVec4(0.18f, 0.18f, 0.20f, 1.00f);
        c[ImGuiCol_Separator] = ImVec4(0.18f, 0.18f, 0.20f, 1.00f);
        c[ImGuiCol_SeparatorHovered] = ImVec4(g_accent.x, g_accent.y, g_accent.z, 0.60f);
        c[ImGuiCol_SeparatorActive] = g_accent;

        c[ImGuiCol_FrameBg] = ImVec4(0.12f, 0.12f, 0.13f, 1.00f);
        c[ImGuiCol_FrameBgHovered] = ImVec4(0.16f, 0.16f, 0.18f, 1.00f);
        c[ImGuiCol_FrameBgActive] = ImVec4(0.18f, 0.18f, 0.21f, 1.00f);

        ImVec4 accentHover = Brighten(g_accent, 0.07f);
        ImVec4 accentActive = Darken(g_accent, 0.10f);

        c[ImGuiCol_CheckMark] = g_accent;
        c[ImGuiCol_SliderGrab] = g_accent;
        c[ImGuiCol_SliderGrabActive] = accentActive;

        c[ImGuiCol_Button] = ImVec4(0.14f, 0.14f, 0.15f, 1.00f);
        c[ImGuiCol_ButtonHovered] = ImVec4(0.18f, 0.18f, 0.20f, 1.00f);
        c[ImGuiCol_ButtonActive] = ImVec4(0.22f, 0.22f, 0.25f, 1.00f);

        c[ImGuiCol_Header] = ImVec4(0.16f, 0.16f, 0.18f, 1.00f);
        c[ImGuiCol_HeaderHovered] = ImVec4(0.22f, 0.22f, 0.25f, 1.00f);
        c[ImGuiCol_HeaderActive] = accentActive;

        c[ImGuiCol_TableHeaderBg] = ImVec4(0.11f, 0.11f, 0.13f, 1.00f);
        c[ImGuiCol_TableBorderStrong] = ImVec4(0.20f, 0.20f, 0.22f, 1.00f);
        c[ImGuiCol_TableBorderLight] = ImVec4(0.16f, 0.16f, 0.18f, 1.00f);
        c[ImGuiCol_TableRowBg] = ImVec4(0.00f, 0.00f, 0.00f, 0.00f);
        c[ImGuiCol_TableRowBgAlt] = ImVec4(0.08f, 0.08f, 0.09f, 1.00f);

        c[ImGuiCol_PlotHistogram] = g_accent;
        c[ImGuiCol_PlotHistogramHovered] = accentHover;

        c[ImGuiCol_Tab]                     = ImVec4(0.10f, 0.10f, 0.11f, 1.00f);
        c[ImGuiCol_TabHovered]              = ImVec4(0.20f, 0.20f, 0.22f, 1.00f);
        c[ImGuiCol_TabSelected]             = ImVec4(0.14f, 0.14f, 0.16f, 1.00f);
        c[ImGuiCol_TabSelectedOverline]     = g_accent;
        c[ImGuiCol_TabDimmed]               = ImVec4(0.08f, 0.08f, 0.09f, 1.00f);
        c[ImGuiCol_TabDimmedSelected]       = ImVec4(0.12f, 0.12f, 0.13f, 1.00f);
        c[ImGuiCol_TabDimmedSelectedOverline] = Darken(g_accent, 0.20f);

        c[ImGuiCol_ModalWindowDimBg] = ImVec4(0.0f, 0.0f, 0.0f, 0.40f);

        style.WindowRounding = 10.0f;
        style.ChildRounding = 8.0f;
        style.FrameRounding = 8.0f;
        style.PopupRounding = 12.0f;
        style.ScrollbarRounding = 10.0f;
        style.TabRounding = 8.0f;

        style.WindowPadding = ImVec2(14, 14);
        style.FramePadding = ImVec2(10, 6);
        style.ItemSpacing = ImVec2(10, 8);
        style.ItemInnerSpacing = ImVec2(8, 6);

        style.ScrollbarSize = 14.0f;
        style.GrabMinSize = 12.0f;

        style.WindowBorderSize = 1.0f;
        style.ChildBorderSize = 1.0f;
        style.PopupBorderSize = 1.0f;
        style.FrameBorderSize = 0.0f;
    }
}
