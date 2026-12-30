#pragma once
#include "imgui/imgui.h"

namespace GlassTheme
{
    // --- Glass blur parameters ---
    inline int   g_blurIterations  = 4;
    inline float g_blurOffset      = 1.5f;
    inline bool  g_glassEnabled    = true;
    inline bool  g_showBackground  = true;

    // --- Glass visual parameters ---
    inline float g_glassRounding      = 18.0f;
    inline float g_glassAlpha         = 0.30f;  // how much of the blurred bg shows through
    inline float g_glassTintAlpha     = 0.04f;  // white tint overlay alpha (0-1, maps to 0-255)
    inline float g_highlightIntensity = 0.18f;  // specular highlight max alpha
    inline float g_shadowDepth        = 4.0f;   // number of shadow layers
    inline float g_shadowAlpha        = 0.12f;  // base shadow alpha per layer
    inline float g_borderAlpha        = 0.12f;  // border opacity (0-1)
    inline float g_edgeHighlightAlpha = 0.12f;  // top inset line alpha

    // --- Dark mode glass color tokens ---
    inline ImVec4 g_glassBg         = ImVec4(1.0f, 1.0f, 1.0f, 0.06f);
    inline ImVec4 g_glassBorder     = ImVec4(1.0f, 1.0f, 1.0f, 0.12f);
    inline ImVec4 g_glassHighlight  = ImVec4(1.0f, 1.0f, 1.0f, 0.35f);
    inline ImVec4 g_glassShadow     = ImVec4(0.0f, 0.0f, 0.0f, 0.35f);
    inline ImVec4 g_glassText       = ImVec4(1.0f, 1.0f, 1.0f, 0.93f);

    // --- Button glass tokens ---
    inline ImVec4 g_glassButtonBg       = ImVec4(1.0f, 1.0f, 1.0f, 0.10f);
    inline ImVec4 g_glassButtonHover    = ImVec4(1.0f, 1.0f, 1.0f, 0.18f);
    inline ImVec4 g_glassButtonActive   = ImVec4(1.0f, 1.0f, 1.0f, 0.08f);
    inline ImVec4 g_glassButtonBorder   = ImVec4(1.0f, 1.0f, 1.0f, 0.20f);

    // --- Toggle glass tokens ---
    inline ImVec4 g_glassToggleTrack    = ImVec4(1.0f, 1.0f, 1.0f, 0.10f);
    inline ImVec4 g_glassToggleActive   = ImVec4(0.20f, 0.78f, 0.35f, 0.50f);  // iOS green through glass
    inline ImVec4 g_glassToggleKnob     = ImVec4(1.0f, 1.0f, 1.0f, 0.90f);

    // --- Tab bar glass tokens ---
    inline ImVec4 g_glassTabBarBg       = ImVec4(1.0f, 1.0f, 1.0f, 0.08f);
    inline ImVec4 g_glassTabActive      = ImVec4(1.0f, 1.0f, 1.0f, 0.15f);
    inline ImVec4 g_glassTabHover       = ImVec4(1.0f, 1.0f, 1.0f, 0.10f);

    // --- Checkbox glass tokens ---
    inline ImVec4 g_glassCheckboxBg     = ImVec4(1.0f, 1.0f, 1.0f, 0.10f);
    inline ImVec4 g_glassCheckboxCheck  = ImVec4(0.98f, 0.55f, 0.05f, 1.0f);
    inline ImVec4 g_glassCheckboxBorder = ImVec4(1.0f, 1.0f, 1.0f, 0.20f);

    // --- RadioButton glass tokens ---
    inline ImVec4 g_glassRadioBg     = ImVec4(1.0f, 1.0f, 1.0f, 0.10f);
    inline ImVec4 g_glassRadioDot    = ImVec4(0.98f, 0.55f, 0.05f, 1.0f);
    inline ImVec4 g_glassRadioBorder = ImVec4(1.0f, 1.0f, 1.0f, 0.20f);

    // --- Slider glass tokens ---
    inline ImVec4 g_glassSliderTrack  = ImVec4(1.0f, 1.0f, 1.0f, 0.10f);
    inline ImVec4 g_glassSliderFill   = ImVec4(0.98f, 0.55f, 0.05f, 0.70f);
    inline ImVec4 g_glassSliderKnob   = ImVec4(1.0f, 1.0f, 1.0f, 0.90f);
    inline ImVec4 g_glassSliderBorder = ImVec4(1.0f, 1.0f, 1.0f, 0.20f);

    // --- Frame glass tokens (inputs, combos, etc.) ---
    inline ImVec4 g_glassFrameBg      = ImVec4(1.0f, 1.0f, 1.0f, 0.06f);
    inline ImVec4 g_glassFrameHover   = ImVec4(1.0f, 1.0f, 1.0f, 0.10f);
    inline ImVec4 g_glassFrameActive  = ImVec4(1.0f, 1.0f, 1.0f, 0.08f);
    inline ImVec4 g_glassFrameBorder  = ImVec4(1.0f, 1.0f, 1.0f, 0.14f);

    // --- Animation speeds (seconds) ---
    inline float g_hoverAnimSpeed    = 8.0f;   // lerp speed for hover transitions
    inline float g_pressAnimSpeed    = 12.0f;  // lerp speed for press transitions
    inline float g_toggleAnimSpeed   = 10.0f;  // lerp speed for toggle knob

    // --- Spring physics ---
    inline float g_springStiffness   = 180.0f;
    inline float g_springDamping     = 16.0f;

    // --- Materialization ---
    inline float g_materializeSpeed  = 6.0f;

    // --- Hover/Press scale ---
    inline float g_hoverScale        = 1.02f;
    inline float g_pressScale        = 0.97f;

    // --- Edge refraction ---
    inline float g_refractionScale   = 6.0f;
    inline bool  g_refractionEnabled = false;

    // --- Tab animation ---
    inline float g_tabAnimSpeed      = 10.0f;

    // --- Performance ---
    inline int   g_targetFPS        = 0;      // Active FPS cap (0 = vsync only)
    inline int   g_idleFPS          = 10;     // FPS when no user input
    inline float g_idleTimeout      = 1.5f;   // Seconds of inactivity before idle mode
    inline bool  g_lowPowerMode     = false;   // Auto-detected on weak/virtual GPUs

    // --- Specular highlight ---
    inline float g_specularRadius    = 0.6f;   // radius of specular highlight (0-1 of element size)
    inline float g_specularFalloff   = 2.0f;   // falloff exponent

    // Helper: convert ImVec4 alpha to IM_COL32 alpha byte
    inline ImU32 GlassCol(const ImVec4& col) {
        return IM_COL32(
            (int)(col.x * 255.0f),
            (int)(col.y * 255.0f),
            (int)(col.z * 255.0f),
            (int)(col.w * 255.0f)
        );
    }

    inline ImU32 GlassColAlpha(const ImVec4& col, float alphaOverride) {
        return IM_COL32(
            (int)(col.x * 255.0f),
            (int)(col.y * 255.0f),
            (int)(col.z * 255.0f),
            (int)(alphaOverride * 255.0f)
        );
    }
}
