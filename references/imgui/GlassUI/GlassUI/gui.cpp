#include "gui.h"
#include "glass_widgets.h"
#include "ui_style.h"
#include "ui_theme.h"
#include "glass_effect.h"
#include <windows.h>
#include <d3d11.h>

#include "imgui/imgui.h"
#include "imgui/imgui_internal.h"
#include "imgui/imgui_impl_win32.h"
#include "imgui/imgui_impl_dx11.h"
#include <ShellScalingApi.h>
#include <string>

#define STB_IMAGE_IMPLEMENTATION
#define STBI_ONLY_JPEG
#define STBI_ONLY_PNG
#define STBI_NO_STDIO
#include "stb_image.h"
#pragma comment(lib, "Shcore.lib")

static bool g_isDragHovering = false;
static bool g_glassEffect = false;
static ImTextureID g_blurredTexture = ImTextureID_Invalid;

namespace GlassUI { namespace Internal {
    bool IsGlassEffect() { return g_glassEffect; }
    ImTextureID GetBlurredTexture() { return g_blurredTexture; }
}}

namespace GUI
{
    static ID3D11Device* g_pd3dDevice = nullptr;
    static ID3D11DeviceContext* g_pd3dDeviceContext = nullptr;

    bool Init(void* hwnd, void* device, void* device_context)
    {
        if (!hwnd)
            return false;
        if (!device)
            return false;
        if (!device_context)
            return false;

        g_pd3dDevice = static_cast<ID3D11Device*>(device);
        g_pd3dDeviceContext = static_cast<ID3D11DeviceContext*>(device_context);

        IMGUI_CHECKVERSION();
        ImGui::CreateContext();

        ImGuiIO& io = ImGui::GetIO(); (void)io;
        io.IniFilename = nullptr;
        io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
        io.ConfigFlags |= ImGuiConfigFlags_NavEnableGamepad;

        static ImVector<ImWchar> glyphRanges;
        if (glyphRanges.empty()) {
            ImFontGlyphRangesBuilder builder;
            builder.AddRanges(io.Fonts->GetGlyphRangesDefault());
            builder.AddRanges(io.Fonts->GetGlyphRangesCyrillic());
            builder.AddRanges(io.Fonts->GetGlyphRangesGreek());
            builder.AddRanges(io.Fonts->GetGlyphRangesVietnamese());
            builder.AddRanges(io.Fonts->GetGlyphRangesThai());
            builder.BuildRanges(&glyphRanges);
        }

        ImFontConfig config;
        config.OversampleH = 2;
        config.OversampleV = 1;
        config.PixelSnapH = true;
        config.GlyphOffset = ImVec2(0.0f, 0.0f);
        config.GlyphRanges = glyphRanges.Data;
        io.Fonts->AddFontFromFileTTF("C:/Windows/Fonts/Arial.ttf", 14.0f, &config);

        ImGui::StyleColorsDark();
        UIStyle::Apply();

        if (!ImGui_ImplWin32_Init((HWND)hwnd))
            return false;

        if (!ImGui_ImplDX11_Init(g_pd3dDevice, g_pd3dDeviceContext))
            return false;

        return true;
    }

    void Shutdown()
    {
        ImGui_ImplDX11_Shutdown();
        ImGui_ImplWin32_Shutdown();
        ImGui::DestroyContext();
        g_pd3dDevice = nullptr;
        g_pd3dDeviceContext = nullptr;
    }

    void OnFileDrop(const char* filePath)
    {
        (void)filePath;
    }

    void SetDragHovering(bool hovering)
    {
        g_isDragHovering = hovering;
    }

    bool IsDragHovering()
    {
        return g_isDragHovering;
    }

    bool IsGlassEnabled()
    {
        return g_glassEffect;
    }

    void SetGlassEnabled(bool enabled)
    {
        g_glassEffect = enabled;
    }

    void SetBlurredTexture(void* srv)
    {
        g_blurredTexture = srv ? (ImTextureID)(intptr_t)srv : ImTextureID_Invalid;
    }

    // ---- Animated gradient background ----
    static void DrawAnimatedBackground()
    {
        ImGuiIO& io = ImGui::GetIO();
        ImDrawList* dl = ImGui::GetBackgroundDrawList();
        float t = (float)ImGui::GetTime();
        float w = io.DisplaySize.x;
        float h = io.DisplaySize.y;

        dl->AddRectFilled(ImVec2(0, 0), io.DisplaySize, IM_COL32(14, 14, 16, 255));

        struct Blob { float cx, cy, r; int cr, cg, cb, ca; };
        Blob blobs[] = {
            { w * (0.3f + 0.15f * sinf(t * 0.3f)),
              h * (0.2f + 0.10f * cosf(t * 0.4f)),
              h * 0.45f, 120, 40, 160, 35 },
            { w * (0.7f + 0.12f * cosf(t * 0.25f)),
              h * (0.6f + 0.15f * sinf(t * 0.35f)),
              h * 0.50f, 20, 80, 180, 30 },
            { w * (0.5f + 0.18f * sinf(t * 0.2f + 1.0f)),
              h * (0.8f + 0.10f * cosf(t * 0.3f)),
              h * 0.40f, 200, 80, 20, 25 },
            { w * (0.2f + 0.10f * cosf(t * 0.15f + 2.0f)),
              h * (0.5f + 0.12f * sinf(t * 0.25f)),
              h * 0.35f, 30, 140, 100, 22 },
        };

        for (int b = 0; b < 4; ++b)
        {
            const int steps = 32;
            float prevTarget = 0.0f;
            for (int i = steps; i >= 1; --i)
            {
                float frac = (float)i / (float)steps;
                float radius = blobs[b].r * frac;
                float target = (float)blobs[b].ca * (1.0f - frac * frac);
                float incr = target - prevTarget;
                int a = (int)incr;
                prevTarget = target;
                if (a < 1) continue;
                int segs = ImMax(72, (int)(radius * 0.4f));
                dl->AddCircleFilled(
                    ImVec2(blobs[b].cx, blobs[b].cy), radius,
                    IM_COL32(blobs[b].cr, blobs[b].cg, blobs[b].cb, a), segs);
            }
        }
    }

    // ---- Liquid Glass card helpers ----
    static float s_glassCardWidth = 0;

    static void DrawGlassCardBg(ImDrawList* dl, ImVec2 min, ImVec2 max, float rounding)
    {
        ImGuiIO& io = ImGui::GetIO();

        if (GlassTheme::g_lowPowerMode)
        {
            dl->AddRectFilled(min, max, IM_COL32(30, 30, 34, 220), rounding);
            dl->AddRect(min, max, IM_COL32(255, 255, 255, 18), rounding, 0, 1.0f);
            return;
        }

        int shadowLayers = (int)GlassTheme::g_shadowDepth;
        for (int i = shadowLayers; i >= 1; --i)
        {
            float f = (float)i;
            float spread = f * 1.2f;
            float normI = (float)i / (float)shadowLayers;
            float alpha = GlassTheme::g_shadowAlpha * 255.0f * normI * normI;
            dl->AddRectFilled(
                ImVec2(min.x - spread, min.y + f * 0.8f),
                ImVec2(max.x + spread, max.y + f * 1.2f),
                IM_COL32(0, 0, 0, (int)alpha),
                rounding + spread);
        }

        if (g_glassEffect && g_blurredTexture)
        {
            ImVec2 uv0(min.x / io.DisplaySize.x, min.y / io.DisplaySize.y);
            ImVec2 uv1(max.x / io.DisplaySize.x, max.y / io.DisplaySize.y);
            dl->AddImageRounded(g_blurredTexture, min, max, uv0, uv1,
                IM_COL32(255, 255, 255, (int)(GlassTheme::g_glassAlpha * 255.0f)), rounding);
        }

        dl->AddRectFilled(min, max, IM_COL32(255, 255, 255, 6), rounding);

        int bAlpha = ImClamp((int)(GlassTheme::g_borderAlpha * 255.0f), 0, 255);
        dl->AddRect(min, max, IM_COL32(255, 255, 255, bAlpha), rounding, 0, 1.0f);

        float hlInset = rounding * 0.5f;
        dl->AddLine(
            ImVec2(min.x + hlInset, min.y + 1.5f),
            ImVec2(max.x - hlInset, min.y + 1.5f),
            IM_COL32(255, 255, 255, (int)(GlassTheme::g_highlightIntensity * 80.0f)), 1.0f);
    }

    static ImGuiStorage s_cardAnimStorage;

    static void BeginGlassCard(const char* id)
    {
        const float pad = 16.0f;
        ImGui::PushID(id);
        s_glassCardWidth = ImGui::GetContentRegionAvail().x;

        ImDrawList* dl = ImGui::GetWindowDrawList();
        dl->ChannelsSplit(2);
        dl->ChannelsSetCurrent(1);

        GlassUI::BeginGroup();
        GlassUI::Dummy(ImVec2(0, pad));
        GlassUI::Indent(pad);
    }

    static void EndGlassCard()
    {
        const float pad = 16.0f;
        const float rounding = GlassTheme::g_glassRounding;

        GlassUI::Unindent(pad);
        GlassUI::Dummy(ImVec2(0, pad));
        GlassUI::EndGroup();

        ImVec2 gMin = ImGui::GetItemRectMin();
        ImVec2 gMax = ImGui::GetItemRectMax();
        gMax.x = gMin.x + s_glassCardWidth;

        ImGuiIO& io = ImGui::GetIO();
        ImGuiID cardId = ImGui::GetID("##cardmat");
        float matAnim = s_cardAnimStorage.GetFloat(cardId, 0.0f);
        bool visible = gMax.y > 0.0f && gMin.y < io.DisplaySize.y;
        float matTarget = visible ? 1.0f : 0.0f;
        matAnim += (matTarget - matAnim) * ImClamp(io.DeltaTime * GlassTheme::g_materializeSpeed, 0.0f, 1.0f);
        s_cardAnimStorage.SetFloat(cardId, matAnim);

        ImDrawList* dl = ImGui::GetWindowDrawList();
        dl->ChannelsSetCurrent(0);

        float savedAlpha = GlassTheme::g_glassAlpha;
        float savedShadow = GlassTheme::g_shadowAlpha;
        float savedBorder = GlassTheme::g_borderAlpha;
        GlassTheme::g_glassAlpha *= matAnim;
        GlassTheme::g_shadowAlpha *= matAnim;
        GlassTheme::g_borderAlpha *= matAnim;

        DrawGlassCardBg(dl, gMin, gMax, rounding);

        GlassTheme::g_glassAlpha = savedAlpha;
        GlassTheme::g_shadowAlpha = savedShadow;
        GlassTheme::g_borderAlpha = savedBorder;

        dl->ChannelsMerge();

        ImGui::PopID();
        GlassUI::Spacing();
        GlassUI::Spacing();
    }


    void BuildUI()
    {
        if (GlassTheme::g_showBackground)
        {
            if (GlassTheme::g_lowPowerMode)
                ImGui::GetBackgroundDrawList()->AddRectFilled(ImVec2(0, 0), ImGui::GetIO().DisplaySize, IM_COL32(14, 14, 16, 255));
            else
                DrawAnimatedBackground();
        }

        ImGuiIO& io = ImGui::GetIO();

        ImGuiWindowFlags window_flags =
            ImGuiWindowFlags_NoTitleBar |
            ImGuiWindowFlags_NoResize |
            ImGuiWindowFlags_NoMove |
            ImGuiWindowFlags_NoCollapse;

        ImGui::SetNextWindowPos(ImVec2(0, 0), ImGuiCond_Always);
        ImGui::SetNextWindowSize(io.DisplaySize, ImGuiCond_Always);
        ImGui::Begin("##MainFullscreen", nullptr, window_flags);

        static int activeTab = 0;
        const char* tabLabels[] = { "Main", "Music", "Settings" };
        const int tabCount = 3;

        GlassUI::Spacing();
        GlassUI::TabBar(&activeTab, tabLabels, tabCount);

        // Content area - scrollable for Main/Settings, no scroll for Music
        ImGuiWindowFlags childFlags = (activeTab == 1) ? ImGuiWindowFlags_NoScrollbar : ImGuiWindowFlags_AlwaysVerticalScrollbar;
        GlassUI::BeginChild("##TabContent", ImVec2(0, 0), false, childFlags);

        if (activeTab == 0)
        {
            float w = ImGui::GetContentRegionAvail().x;

            // --- Text ---
            BeginGlassCard("glass_text");
            GlassUI::Text("Text");
            GlassUI::Spacing();
            GlassUI::Separator();
            GlassUI::Spacing();

            GlassUI::Text("Regular text");
            GlassUI::TextDisabled("Disabled text");
            GlassUI::TextColored(ImVec4(0.40f, 0.90f, 0.40f, 1.0f), "Colored text (green)");
            GlassUI::TextColored(ImVec4(0.90f, 0.30f, 0.30f, 1.0f), "Colored text (red)");
            GlassUI::TextColored(ImVec4(0.98f, 0.55f, 0.05f, 1.0f), "Colored text (accent)");
            GlassUI::TextWrapped("Wrapped text that will wrap to the next line if it exceeds the available width of the content region.");
            GlassUI::BulletText("Bullet text item");
            GlassUI::LabelText("Label", "Value");
            EndGlassCard();

            // --- Buttons ---
            BeginGlassCard("glass_buttons");
            GlassUI::Text("Buttons");
            GlassUI::Spacing();
            GlassUI::Separator();
            GlassUI::Spacing();

            GlassUI::Button("Button", ImVec2(120, 0));
            GlassUI::Spacing();
            GlassUI::Button("Wide Button", ImVec2(w * 0.5f, 36));
            GlassUI::Spacing();
            ImGui::SmallButton("SmallButton");
            GlassUI::Spacing();
            static bool toggle = false;
            ImGui::PushStyleColor(ImGuiCol_Button, toggle ? ImVec4(0.92f, 0.47f, 0.20f, 1.0f) : ImVec4(0.14f, 0.14f, 0.15f, 1.0f));
            if (GlassUI::Button(toggle ? "ON" : "OFF", ImVec2(80, 30)))
                toggle = !toggle;
            ImGui::PopStyleColor();
            GlassUI::Spacing();
            ImGui::ArrowButton("##arrow_left", ImGuiDir_Left);
            GlassUI::SameLine();
            ImGui::ArrowButton("##arrow_right", ImGuiDir_Right);
            GlassUI::SameLine();
            ImGui::ArrowButton("##arrow_up", ImGuiDir_Up);
            GlassUI::SameLine();
            ImGui::ArrowButton("##arrow_down", ImGuiDir_Down);

            GlassUI::Spacing();
            GlassUI::Text("Glass Buttons");
            GlassUI::Spacing();
            GlassUI::Button("Glass Button", ImVec2(140, 0));
            GlassUI::Spacing();
            GlassUI::Button("Wide Glass", ImVec2(w * 0.4f, 38));
            EndGlassCard();

            // --- Inputs ---
            BeginGlassCard("glass_inputs");
            GlassUI::Text("Input Fields");
            GlassUI::Spacing();
            GlassUI::Separator();
            GlassUI::Spacing();

            static char textBuf[256] = "";
            GlassUI::TextDisabled("InputText");
            ImGui::SetNextItemWidth(300);
            GlassUI::InputText("##inputtext", textBuf, IM_ARRAYSIZE(textBuf));
            GlassUI::Spacing();

            static char hintBuf[256] = "";
            GlassUI::TextDisabled("InputTextWithHint");
            ImGui::SetNextItemWidth(300);
            GlassUI::InputTextWithHint("##inputhint", "Placeholder...", hintBuf, IM_ARRAYSIZE(hintBuf));
            GlassUI::Spacing();

            static char passBuf[128] = "";
            GlassUI::TextDisabled("InputText (password)");
            ImGui::SetNextItemWidth(300);
            GlassUI::InputText("##inputpass", passBuf, IM_ARRAYSIZE(passBuf), ImGuiInputTextFlags_Password);
            GlassUI::Spacing();

            static char multiBuf[1024] = "";
            GlassUI::TextDisabled("InputTextMultiline");
            GlassUI::InputTextMultiline("##inputmulti", multiBuf, IM_ARRAYSIZE(multiBuf), ImVec2(400, 80));
            GlassUI::Spacing();

            static int intVal = 0;
            GlassUI::TextDisabled("InputInt");
            ImGui::SetNextItemWidth(200);
            GlassUI::InputInt("##inputint", &intVal);
            GlassUI::Spacing();

            static float floatVal = 0.0f;
            GlassUI::TextDisabled("InputFloat");
            ImGui::SetNextItemWidth(200);
            GlassUI::InputFloat("##inputfloat", &floatVal, 0.1f, 1.0f, "%.3f");
            GlassUI::Spacing();

            static double doubleVal = 0.0;
            GlassUI::TextDisabled("InputDouble");
            ImGui::SetNextItemWidth(200);
            GlassUI::InputDouble("##inputdouble", &doubleVal, 0.01, 0.1, "%.6f");
            GlassUI::Spacing();

            static float float3[3] = { 0.0f, 0.0f, 0.0f };
            GlassUI::TextDisabled("InputFloat3");
            ImGui::SetNextItemWidth(300);
            GlassUI::InputFloat3("##inputfloat3", float3);
            EndGlassCard();

            // --- Checkboxes & Radio ---
            BeginGlassCard("glass_checks");
            GlassUI::Text("Checkboxes & Radio Buttons");
            GlassUI::Spacing();
            GlassUI::Separator();
            GlassUI::Spacing();

            static bool chk1 = true;
            static bool chk2 = false;
            static bool chk3 = true;
            GlassUI::Checkbox("Checkbox A", &chk1);
            GlassUI::Checkbox("Checkbox B", &chk2);
            GlassUI::Checkbox("Checkbox C", &chk3);
            GlassUI::Spacing();

            static int radio = 0;
            GlassUI::RadioButton("Radio A", &radio, 0);
            GlassUI::RadioButton("Radio B", &radio, 1);
            GlassUI::RadioButton("Radio C", &radio, 2);

            GlassUI::Spacing();
            GlassUI::Text("Glass Toggle");
            static bool glassToggle1 = false;
            static bool glassToggle2 = true;
            GlassUI::Toggle("Glass Toggle Off", &glassToggle1);
            GlassUI::Toggle("Glass Toggle On", &glassToggle2);
            EndGlassCard();

            // --- Sliders ---
            BeginGlassCard("glass_sliders");
            GlassUI::Text("Sliders");
            GlassUI::Spacing();
            GlassUI::Separator();
            GlassUI::Spacing();

            static float sl1 = 0.5f;
            GlassUI::TextDisabled("SliderFloat");
            ImGui::SetNextItemWidth(300);
            GlassUI::SliderFloat("##slider1", &sl1, 0.0f, 1.0f, "%.2f");
            GlassUI::Spacing();

            static int sl2 = 50;
            GlassUI::TextDisabled("SliderInt");
            ImGui::SetNextItemWidth(300);
            GlassUI::SliderInt("##slider2", &sl2, 0, 100);
            GlassUI::Spacing();

            static float angle = 0.0f;
            GlassUI::TextDisabled("SliderAngle");
            ImGui::SetNextItemWidth(300);
            GlassUI::SliderAngle("##angle", &angle);
            GlassUI::Spacing();

            static float vsl = 0.5f;
            GlassUI::TextDisabled("VSliderFloat");
            GlassUI::VSliderFloat("##vslider", ImVec2(30, 120), &vsl, 0.0f, 1.0f, "%.1f");
            EndGlassCard();

            // --- Drags ---
            BeginGlassCard("glass_drags");
            GlassUI::Text("Drag Controls");
            GlassUI::Spacing();
            GlassUI::Separator();
            GlassUI::Spacing();

            static float drag1 = 0.5f;
            GlassUI::TextDisabled("DragFloat");
            ImGui::SetNextItemWidth(200);
            GlassUI::DragFloat("##drag1", &drag1, 0.01f, 0.0f, 10.0f, "%.2f");
            GlassUI::Spacing();

            static int drag2 = 50;
            GlassUI::TextDisabled("DragInt");
            ImGui::SetNextItemWidth(200);
            GlassUI::DragInt("##drag2", &drag2, 1, 0, 100);
            GlassUI::Spacing();

            static float dragRange1 = 0.0f, dragRange2 = 1.0f;
            GlassUI::TextDisabled("DragFloatRange2");
            ImGui::SetNextItemWidth(300);
            GlassUI::DragFloatRange2("##dragrange", &dragRange1, &dragRange2, 0.01f, 0.0f, 10.0f);
            EndGlassCard();

            // --- Combo & Listbox ---
            BeginGlassCard("glass_combo");
            GlassUI::Text("Combo & Listbox");
            GlassUI::Spacing();
            GlassUI::Separator();
            GlassUI::Spacing();

            static int combo1 = 0;
            GlassUI::TextDisabled("Combo");
            ImGui::SetNextItemWidth(200);
            static const char* comboItems[] = { "Item 1", "Item 2", "Item 3", "Item 4", "Item 5" };
            GlassUI::Combo("##combo1", &combo1, comboItems, 5);
            GlassUI::Spacing();

            static int listbox1 = 0;
            GlassUI::TextDisabled("ListBox");
            ImGui::SetNextItemWidth(200);
            GlassUI::ListBox("##listbox1", &listbox1, comboItems, 5, 4);
            EndGlassCard();

            // --- Color ---
            BeginGlassCard("glass_color");
            GlassUI::Text("Color Pickers");
            GlassUI::Spacing();
            GlassUI::Separator();
            GlassUI::Spacing();

            static ImVec4 col3 = ImVec4(0.98f, 0.55f, 0.05f, 1.0f);
            GlassUI::TextDisabled("ColorEdit3");
            ImGui::SetNextItemWidth(300);
            GlassUI::ColorEdit3("##color3", (float*)&col3);
            GlassUI::Spacing();

            static ImVec4 col4 = ImVec4(0.20f, 0.60f, 0.90f, 0.75f);
            GlassUI::TextDisabled("ColorEdit4");
            ImGui::SetNextItemWidth(300);
            GlassUI::ColorEdit4("##color4", (float*)&col4);
            GlassUI::Spacing();

            static ImVec4 colPick = ImVec4(0.40f, 0.90f, 0.40f, 1.0f);
            GlassUI::TextDisabled("ColorPicker3");
            GlassUI::ColorPicker3("##colorpick", (float*)&colPick);
            EndGlassCard();

            // --- Progress ---
            BeginGlassCard("glass_progress");
            GlassUI::Text("Progress Bars");
            GlassUI::Spacing();
            GlassUI::Separator();
            GlassUI::Spacing();

            GlassUI::ProgressBar(0.0f, ImVec2(300, 0), "0%");
            GlassUI::Spacing();
            GlassUI::ProgressBar(0.35f, ImVec2(300, 0), "35%");
            GlassUI::Spacing();
            GlassUI::ProgressBar(0.70f, ImVec2(300, 0), "70%");
            GlassUI::Spacing();
            GlassUI::ProgressBar(1.0f, ImVec2(300, 0), "100%");

            GlassUI::Spacing();
            GlassUI::Text("Glass Progress Bars");
            GlassUI::Spacing();
            GlassUI::ProgressBar(0.45f, ImVec2(300, 0), "45%");
            GlassUI::Spacing();
            GlassUI::ProgressBar(0.85f, ImVec2(300, 0), "85%");
            EndGlassCard();

            // --- Separators & Spacing ---
            BeginGlassCard("glass_separators");
            GlassUI::Text("Separators & Spacing");
            GlassUI::Spacing();
            GlassUI::Separator();
            GlassUI::Spacing();

            GlassUI::Text("Above separator");
            GlassUI::Separator();
            GlassUI::Text("Below separator");
            GlassUI::Spacing();
            GlassUI::Text("After spacing");
            GlassUI::Dummy(ImVec2(0, 20));
            GlassUI::Text("After Dummy(0, 20)");
            EndGlassCard();

            // --- Tooltips ---
            BeginGlassCard("glass_tooltips");
            GlassUI::Text("Tooltips");
            GlassUI::Spacing();
            GlassUI::Separator();
            GlassUI::Spacing();

            GlassUI::Button("Hover me");
            if (ImGui::IsItemHovered())
                ImGui::SetTooltip("This is a tooltip");
            GlassUI::Spacing();

            GlassUI::Button("Hover for rich tooltip");
            if (ImGui::IsItemHovered())
            {
                ImGui::BeginTooltip();
                GlassUI::Text("Rich tooltip");
                GlassUI::Separator();
                GlassUI::TextDisabled("With multiple lines");
                ImGui::EndTooltip();
            }
            EndGlassCard();

            // --- Trees ---
            BeginGlassCard("glass_trees");
            GlassUI::Text("Tree Nodes");
            GlassUI::Spacing();
            GlassUI::Separator();
            GlassUI::Spacing();

            if (GlassUI::TreeNode("Tree Node A"))
            {
                GlassUI::Text("Content of A");
                if (GlassUI::TreeNode("Nested Node"))
                {
                    GlassUI::Text("Nested content");
                    GlassUI::TreePop();
                }
                GlassUI::TreePop();
            }
            if (GlassUI::TreeNode("Tree Node B"))
            {
                GlassUI::Text("Content of B");
                GlassUI::TreePop();
            }
            EndGlassCard();

            // --- Collapsing Headers ---
            BeginGlassCard("glass_headers");
            GlassUI::Text("Collapsing Headers");
            GlassUI::Spacing();
            GlassUI::Separator();
            GlassUI::Spacing();

            if (GlassUI::CollapsingHeader("Header A"))
            {
                GlassUI::Text("Content inside header A");
            }
            if (GlassUI::CollapsingHeader("Header B", ImGuiTreeNodeFlags_DefaultOpen))
            {
                GlassUI::Text("Content inside header B (default open)");
            }
            EndGlassCard();

            // --- Selectable ---
            BeginGlassCard("glass_selectable");
            GlassUI::Text("Selectables");
            GlassUI::Spacing();
            GlassUI::Separator();
            GlassUI::Spacing();

            static bool sel[4] = { false, true, false, false };
            GlassUI::Selectable("Selectable 1", &sel[0]);
            GlassUI::Selectable("Selectable 2", &sel[1]);
            GlassUI::Selectable("Selectable 3", &sel[2]);
            GlassUI::Selectable("Selectable 4", &sel[3]);
            EndGlassCard();

            // --- Table ---
            BeginGlassCard("glass_table");
            GlassUI::Text("Table");
            GlassUI::Spacing();
            GlassUI::Separator();
            GlassUI::Spacing();

            if (GlassUI::BeginTable("##DemoTable", 3, ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg))
            {
                GlassUI::TableSetupColumn("ID");
                GlassUI::TableSetupColumn("Name");
                GlassUI::TableSetupColumn("Value");
                GlassUI::TableHeadersRow();

                for (int r = 0; r < 5; r++)
                {
                    GlassUI::TableNextRow();
                    GlassUI::TableNextColumn(); GlassUI::Text("%d", r + 1);
                    GlassUI::TableNextColumn(); GlassUI::Text("Item %d", r + 1);
                    GlassUI::TableNextColumn(); GlassUI::Text("%.1f", (r + 1) * 1.5f);
                }
                GlassUI::EndTable();
            }
            EndGlassCard();

            // --- Popup ---
            BeginGlassCard("glass_popup");
            GlassUI::Text("Popup");
            GlassUI::Spacing();
            GlassUI::Separator();
            GlassUI::Spacing();

            if (GlassUI::Button("Open Popup"))
                GlassUI::OpenPopup("##DemoPopup");

            if (GlassUI::BeginPopup("##DemoPopup"))
            {
                GlassUI::Text("Popup content");
                GlassUI::Separator();
                if (GlassUI::Selectable("Option A")) {}
                if (GlassUI::Selectable("Option B")) {}
                if (GlassUI::Selectable("Option C")) {}
                GlassUI::EndPopup();
            }

            GlassUI::Spacing();

            if (GlassUI::Button("Open Modal"))
                GlassUI::OpenPopup("Modal##demo");

            ImGui::SetNextWindowPos(ImVec2(io.DisplaySize.x * 0.5f, io.DisplaySize.y * 0.5f), ImGuiCond_Always, ImVec2(0.5f, 0.5f));
            if (GlassUI::BeginPopupModal("Modal##demo", nullptr, ImGuiWindowFlags_AlwaysAutoResize))
            {
                GlassUI::Text("This is a modal dialog.");
                GlassUI::Spacing();
                if (GlassUI::Button("Close", ImVec2(120, 0)))
                    GlassUI::CloseCurrentPopup();
                GlassUI::EndPopup();
            }
            EndGlassCard();

            // --- Tab Bar ---
            BeginGlassCard("glass_tabbar");
            GlassUI::Text("Tab Bar");
            GlassUI::Spacing();
            GlassUI::Separator();
            GlassUI::Spacing();

            if (GlassUI::BeginTabBar("##DemoTabBar"))
            {
                if (GlassUI::BeginTabItem("Tab 1"))
                {
                    GlassUI::Text("Content of Tab 1");
                    GlassUI::EndTabItem();
                }
                if (GlassUI::BeginTabItem("Tab 2"))
                {
                    GlassUI::Text("Content of Tab 2");
                    GlassUI::EndTabItem();
                }
                if (GlassUI::BeginTabItem("Tab 3"))
                {
                    GlassUI::Text("Content of Tab 3");
                    GlassUI::EndTabItem();
                }
                GlassUI::EndTabBar();
            }
            EndGlassCard();

            // --- Child Window ---
            BeginGlassCard("glass_child");
            GlassUI::Text("Child Window");
            GlassUI::Spacing();
            GlassUI::Separator();
            GlassUI::Spacing();

            GlassUI::BeginChild("##DemoChild", ImVec2(400, 100), true);
            GlassUI::Text("This is inside a child window.");
            GlassUI::Text("It has its own borders and can scroll.");
            for (int i = 0; i < 10; i++)
                GlassUI::Text("Line %d", i + 1);
            GlassUI::EndChild();
            EndGlassCard();

            // --- Group ---
            BeginGlassCard("glass_groups");
            GlassUI::Text("Groups (side by side)");
            GlassUI::Spacing();
            GlassUI::Separator();
            GlassUI::Spacing();

            GlassUI::BeginGroup();
            GlassUI::Text("Group A");
            GlassUI::Button("Btn A1", ImVec2(100, 30));
            GlassUI::Button("Btn A2", ImVec2(100, 30));
            GlassUI::EndGroup();

            GlassUI::SameLine(0, 40);

            GlassUI::BeginGroup();
            GlassUI::Text("Group B");
            GlassUI::Button("Btn B1", ImVec2(100, 30));
            GlassUI::Button("Btn B2", ImVec2(100, 30));
            GlassUI::EndGroup();
            EndGlassCard();

            // --- Indent ---
            BeginGlassCard("glass_indent");
            GlassUI::Text("Indentation");
            GlassUI::Spacing();
            GlassUI::Separator();
            GlassUI::Spacing();

            GlassUI::Text("Level 0");
            GlassUI::Indent();
            GlassUI::Text("Level 1");
            GlassUI::Indent();
            GlassUI::Text("Level 2");
            GlassUI::Unindent();
            GlassUI::Unindent();
            EndGlassCard();

            // --- Disabled ---
            BeginGlassCard("glass_disabled");
            GlassUI::Text("Disabled State");
            GlassUI::Spacing();
            GlassUI::Separator();
            GlassUI::Spacing();

            GlassUI::BeginDisabled(true);
            GlassUI::Button("Disabled Button", ImVec2(150, 0));
            static bool disChk = true;
            GlassUI::Checkbox("Disabled Checkbox", &disChk);
            static float disSl = 0.5f;
            ImGui::SetNextItemWidth(200);
            GlassUI::SliderFloat("##disslider", &disSl, 0.0f, 1.0f);
            GlassUI::EndDisabled();
            EndGlassCard();

            // --- Columns (legacy) ---
            BeginGlassCard("glass_columns");
            GlassUI::Text("Columns");
            GlassUI::Spacing();
            GlassUI::Separator();
            GlassUI::Spacing();

            ImGui::Columns(3, "##democolumns", true);
            GlassUI::Text("Col 1"); ImGui::NextColumn();
            GlassUI::Text("Col 2"); ImGui::NextColumn();
            GlassUI::Text("Col 3"); ImGui::NextColumn();
            GlassUI::Separator();
            GlassUI::Text("A"); ImGui::NextColumn();
            GlassUI::Text("B"); ImGui::NextColumn();
            GlassUI::Text("C"); ImGui::NextColumn();
            ImGui::Columns(1);
            EndGlassCard();

            // --- PlotLines ---
            BeginGlassCard("glass_plotlines");
            GlassUI::Text("PlotLines");
            GlassUI::Spacing();
            GlassUI::Separator();
            GlassUI::Spacing();

            static float plotValues[64];
            static bool plotInit = false;
            if (!plotInit) {
                for (int i = 0; i < 64; i++)
                    plotValues[i] = sinf((float)i * 0.2f) * 0.5f + 0.5f;
                plotInit = true;
            }
            GlassUI::PlotLines("##plotlines", plotValues, 64, 0, "Sin wave", 0.0f, 1.0f, ImVec2(400, 80));
            EndGlassCard();

            // --- PlotHistogram ---
            BeginGlassCard("glass_histogram");
            GlassUI::Text("PlotHistogram");
            GlassUI::Spacing();
            GlassUI::Separator();
            GlassUI::Spacing();

            static float histValues[16] = { 0.2f, 0.5f, 0.8f, 0.4f, 0.9f, 0.3f, 0.7f, 0.6f, 0.1f, 0.55f, 0.85f, 0.35f, 0.65f, 0.45f, 0.75f, 0.95f };
            GlassUI::PlotHistogram("##plothistogram", histValues, 16, 0, "Distribution", 0.0f, 1.0f, ImVec2(400, 80));
            EndGlassCard();

            // --- ColorButton ---
            BeginGlassCard("glass_colorbtn");
            GlassUI::Text("ColorButton");
            GlassUI::Spacing();
            GlassUI::Separator();
            GlassUI::Spacing();

            static ImVec4 cbCol1 = ImVec4(0.98f, 0.55f, 0.05f, 1.0f);
            static ImVec4 cbCol2 = ImVec4(0.20f, 0.60f, 0.90f, 1.0f);
            static ImVec4 cbCol3 = ImVec4(0.40f, 0.90f, 0.40f, 1.0f);
            GlassUI::ColorButton("##colbtn1", cbCol1, 0, ImVec2(30, 30));
            GlassUI::SameLine();
            GlassUI::ColorButton("##colbtn2", cbCol2, 0, ImVec2(30, 30));
            GlassUI::SameLine();
            GlassUI::ColorButton("##colbtn3", cbCol3, 0, ImVec2(30, 30));
            EndGlassCard();

            // --- Menu Bar ---
            BeginGlassCard("glass_menubar");
            GlassUI::Text("Menu Bar (inside child window)");
            GlassUI::Spacing();
            GlassUI::Separator();
            GlassUI::Spacing();

            GlassUI::BeginChild("##MenuChild", ImVec2(400, 120), true, ImGuiWindowFlags_MenuBar);
            if (GlassUI::BeginMenuBar())
            {
                if (GlassUI::BeginMenu("File"))
                {
                    GlassUI::MenuItem("New");
                    GlassUI::MenuItem("Open");
                    GlassUI::MenuItem("Save");
                    GlassUI::Separator();
                    GlassUI::MenuItem("Exit");
                    GlassUI::EndMenu();
                }
                if (GlassUI::BeginMenu("Edit"))
                {
                    GlassUI::MenuItem("Undo");
                    GlassUI::MenuItem("Redo");
                    GlassUI::Separator();
                    GlassUI::MenuItem("Cut");
                    GlassUI::MenuItem("Copy");
                    GlassUI::MenuItem("Paste");
                    GlassUI::EndMenu();
                }
                if (GlassUI::BeginMenu("Help"))
                {
                    GlassUI::MenuItem("About");
                    GlassUI::EndMenu();
                }
                GlassUI::EndMenuBar();
            }
            GlassUI::Text("Child window with menu bar");
            GlassUI::EndChild();
            EndGlassCard();

            // --- Context Menu ---
            BeginGlassCard("glass_context");
            GlassUI::Text("Context Menu (right-click)");
            GlassUI::Spacing();
            GlassUI::Separator();
            GlassUI::Spacing();

            GlassUI::Button("Right-click me##ctx", ImVec2(200, 36));
            if (GlassUI::BeginPopupContextItem("##ContextMenu"))
            {
                if (GlassUI::Selectable("Action 1")) {}
                if (GlassUI::Selectable("Action 2")) {}
                if (GlassUI::Selectable("Action 3")) {}
                GlassUI::EndPopup();
            }
            EndGlassCard();

            // --- BeginCombo (manual) ---
            BeginGlassCard("glass_begincombo");
            GlassUI::Text("BeginCombo (manual)");
            GlassUI::Spacing();
            GlassUI::Separator();
            GlassUI::Spacing();

            static int manualCombo = 0;
            static const char* manualItems[] = { "Apple", "Banana", "Cherry", "Date", "Elderberry" };
            ImGui::SetNextItemWidth(200);
            if (GlassUI::BeginCombo("##manualcombo", manualItems[manualCombo]))
            {
                for (int i = 0; i < 5; i++)
                {
                    bool selected = (manualCombo == i);
                    if (GlassUI::Selectable(manualItems[i], selected))
                        manualCombo = i;
                    if (selected)
                        ImGui::SetItemDefaultFocus();
                }
                GlassUI::EndCombo();
            }
            EndGlassCard();

            // --- BeginListBox (manual) ---
            BeginGlassCard("glass_beginlistbox");
            GlassUI::Text("BeginListBox (manual)");
            GlassUI::Spacing();
            GlassUI::Separator();
            GlassUI::Spacing();

            static int manualList = 0;
            if (GlassUI::BeginListBox("##manuallistbox", ImVec2(200, 100)))
            {
                for (int i = 0; i < 5; i++)
                {
                    bool selected = (manualList == i);
                    if (GlassUI::Selectable(manualItems[i], selected))
                        manualList = i;
                    if (selected)
                        ImGui::SetItemDefaultFocus();
                }
                GlassUI::EndListBox();
            }
            EndGlassCard();

            // --- InputScalar ---
            BeginGlassCard("glass_inputscalar");
            GlassUI::Text("InputScalar");
            GlassUI::Spacing();
            GlassUI::Separator();
            GlassUI::Spacing();

            static ImU8 u8val = 128;
            GlassUI::TextDisabled("InputScalar (u8)");
            ImGui::SetNextItemWidth(200);
            ImU8 u8step = 1;
            GlassUI::InputScalar("##inputu8", ImGuiDataType_U8, &u8val, &u8step);
            GlassUI::Spacing();

            static ImS32 s32val = 0;
            GlassUI::TextDisabled("InputScalar (s32)");
            ImGui::SetNextItemWidth(200);
            ImS32 s32step = 1;
            GlassUI::InputScalar("##inputs32", ImGuiDataType_S32, &s32val, &s32step);
            GlassUI::Spacing();

            static ImU64 u64val = 0;
            GlassUI::TextDisabled("InputScalar (u64)");
            ImGui::SetNextItemWidth(200);
            ImU64 u64step = 1;
            GlassUI::InputScalar("##inputu64", ImGuiDataType_U64, &u64val, &u64step);
            EndGlassCard();

            // --- DragScalar ---
            BeginGlassCard("glass_dragscalar");
            GlassUI::Text("DragScalar");
            GlassUI::Spacing();
            GlassUI::Separator();
            GlassUI::Spacing();

            static ImS32 dragS32 = 50;
            GlassUI::TextDisabled("DragScalar (s32)");
            ImGui::SetNextItemWidth(200);
            ImS32 dragS32Speed = 1;
            GlassUI::DragScalar("##drags32", ImGuiDataType_S32, &dragS32, (float)dragS32Speed, nullptr, nullptr);
            GlassUI::Spacing();

            static float dragScalarF = 1.5f;
            GlassUI::TextDisabled("DragScalar (float)");
            ImGui::SetNextItemWidth(200);
            GlassUI::DragScalar("##dragscalarf", ImGuiDataType_Float, &dragScalarF, 0.01f);
            EndGlassCard();

            // --- SliderScalar ---
            BeginGlassCard("glass_sliderscalar");
            GlassUI::Text("SliderScalar");
            GlassUI::Spacing();
            GlassUI::Separator();
            GlassUI::Spacing();

            static ImS32 sliderS32 = 50;
            ImS32 sliderMin32 = 0, sliderMax32 = 100;
            GlassUI::TextDisabled("SliderScalar (s32)");
            ImGui::SetNextItemWidth(300);
            GlassUI::SliderScalar("##sliderscalars32", ImGuiDataType_S32, &sliderS32, &sliderMin32, &sliderMax32);
            GlassUI::Spacing();

            static float sliderScalarF = 0.5f;
            float sliderMinF = 0.0f, sliderMaxF = 1.0f;
            GlassUI::TextDisabled("SliderScalar (float)");
            ImGui::SetNextItemWidth(300);
            GlassUI::SliderScalar("##sliderscalarf", ImGuiDataType_Float, &sliderScalarF, &sliderMinF, &sliderMaxF);
            EndGlassCard();

            // --- SeparatorText ---
            BeginGlassCard("glass_septext");
            GlassUI::Text("SeparatorText");
            GlassUI::Spacing();
            GlassUI::Separator();
            GlassUI::Spacing();

            GlassUI::SeparatorText("Section A");
            GlassUI::Text("Content under section A");
            GlassUI::SeparatorText("Section B");
            GlassUI::Text("Content under section B");
            EndGlassCard();

            // --- PushStyleVar ---
            BeginGlassCard("glass_stylevar");
            GlassUI::Text("PushStyleVar");
            GlassUI::Spacing();
            GlassUI::Separator();
            GlassUI::Spacing();

            ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 20.0f);
            GlassUI::Button("Rounded Button (rounding=20)", ImVec2(250, 36));
            ImGui::PopStyleVar();
            GlassUI::Spacing();

            ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(20, 10));
            GlassUI::Button("Extra Padding Button");
            ImGui::PopStyleVar();
            GlassUI::Spacing();

            ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(0, 0));
            GlassUI::Button("A##no_space"); GlassUI::SameLine();
            GlassUI::Button("B##no_space"); GlassUI::SameLine();
            GlassUI::Button("C##no_space");
            ImGui::PopStyleVar();
            EndGlassCard();

            // --- PushStyleColor ---
            BeginGlassCard("glass_stylecol");
            GlassUI::Text("PushStyleColor");
            GlassUI::Spacing();
            GlassUI::Separator();
            GlassUI::Spacing();

            ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.90f, 0.20f, 0.20f, 1.0f));
            ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(1.00f, 0.30f, 0.30f, 1.0f));
            ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0.80f, 0.10f, 0.10f, 1.0f));
            GlassUI::Button("Red Button", ImVec2(120, 0));
            ImGui::PopStyleColor(3);

            GlassUI::SameLine();

            ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.20f, 0.60f, 0.90f, 1.0f));
            ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.30f, 0.70f, 1.00f, 1.0f));
            ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0.10f, 0.50f, 0.80f, 1.0f));
            GlassUI::Button("Blue Button", ImVec2(120, 0));
            ImGui::PopStyleColor(3);

            GlassUI::SameLine();

            ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.20f, 0.80f, 0.30f, 1.0f));
            ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.30f, 0.90f, 0.40f, 1.0f));
            ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0.10f, 0.70f, 0.20f, 1.0f));
            GlassUI::Button("Green Button", ImVec2(120, 0));
            ImGui::PopStyleColor(3);
            EndGlassCard();

            // --- NewLine ---
            BeginGlassCard("glass_newline");
            GlassUI::Text("NewLine");
            GlassUI::Spacing();
            GlassUI::Separator();
            GlassUI::Spacing();

            GlassUI::Text("Before NewLine");
            GlassUI::NewLine();
            GlassUI::Text("After NewLine");
            EndGlassCard();

            // --- AlignTextToFramePadding ---
            BeginGlassCard("glass_aligntext");
            GlassUI::Text("AlignTextToFramePadding");
            GlassUI::Spacing();
            GlassUI::Separator();
            GlassUI::Spacing();

            ImGui::AlignTextToFramePadding();
            GlassUI::Text("Aligned label:");
            GlassUI::SameLine();
            GlassUI::Button("Next to text");
            EndGlassCard();

            // --- InvisibleButton ---
            BeginGlassCard("glass_invisiblebtn");
            GlassUI::Text("InvisibleButton");
            GlassUI::Spacing();
            GlassUI::Separator();
            GlassUI::Spacing();

            ImVec2 ibPos = ImGui::GetCursorScreenPos();
            ImGui::InvisibleButton("##invisiblebtn", ImVec2(200, 40));
            bool ibHovered = ImGui::IsItemHovered();
            bool ibActive = ImGui::IsItemActive();
            ImU32 ibCol = ibActive ? ImGui::ColorConvertFloat4ToU32(UIStyle::g_accent) : (ibHovered ? IM_COL32(200, 200, 200, 255) : IM_COL32(100, 100, 100, 255));
            ImGui::GetWindowDrawList()->AddRectFilled(ibPos, ImVec2(ibPos.x + 200, ibPos.y + 40), ibCol, 6.0f);
            ImGui::GetWindowDrawList()->AddText(ImVec2(ibPos.x + 20, ibPos.y + 12), IM_COL32(0, 0, 0, 255), "Custom drawn button");
            EndGlassCard();

            // --- PushID / PopID ---
            BeginGlassCard("glass_pushid");
            GlassUI::Text("PushID / PopID");
            GlassUI::Spacing();
            GlassUI::Separator();
            GlassUI::Spacing();

            for (int i = 0; i < 3; i++)
            {
                ImGui::PushID(i);
                GlassUI::Button("Same Label");
                GlassUI::SameLine();
                GlassUI::Text("(ID scope: %d)", i);
                ImGui::PopID();
            }
            EndGlassCard();

            // --- Cursor Positioning ---
            BeginGlassCard("glass_cursor");
            GlassUI::Text("SetCursorPos");
            GlassUI::Spacing();
            GlassUI::Separator();
            GlassUI::Spacing();

            ImVec2 savedPos = ImGui::GetCursorPos();
            ImGui::SetCursorPos(ImVec2(savedPos.x + 50, savedPos.y));
            GlassUI::Text("Offset +50px X");
            ImGui::SetCursorPos(ImVec2(savedPos.x + 100, ImGui::GetCursorPosY()));
            GlassUI::Text("Offset +100px X");
            ImGui::SetCursorPosX(savedPos.x);
            EndGlassCard();

            // --- GetItemRect ---
            BeginGlassCard("glass_itemrect");
            GlassUI::Text("Item Rect Overlay");
            GlassUI::Spacing();
            GlassUI::Separator();
            GlassUI::Spacing();

            GlassUI::Button("Hover to see rect", ImVec2(200, 36));
            if (ImGui::IsItemHovered())
            {
                ImVec2 rmin = ImGui::GetItemRectMin();
                ImVec2 rmax = ImGui::GetItemRectMax();
                ImGui::GetWindowDrawList()->AddRect(rmin, rmax, ImGui::ColorConvertFloat4ToU32(UIStyle::g_accent), 0.0f, 0, 2.0f);
            }
            EndGlassCard();

            // --- IsItemHovered / IsItemActive / IsItemClicked ---
            BeginGlassCard("glass_itemstate");
            GlassUI::Text("Item State Queries");
            GlassUI::Spacing();
            GlassUI::Separator();
            GlassUI::Spacing();

            GlassUI::Button("Interact with me##state", ImVec2(200, 36));
            GlassUI::Text("Hovered: %s", ImGui::IsItemHovered() ? "true" : "false");
            GlassUI::Text("Active: %s", ImGui::IsItemActive() ? "true" : "false");
            GlassUI::Text("Clicked: %s", ImGui::IsItemClicked() ? "true" : "false");
            GlassUI::Text("Focused: %s", ImGui::IsItemFocused() ? "true" : "false");
            EndGlassCard();

            // --- DrawList primitives ---
            BeginGlassCard("glass_drawlist");
            GlassUI::Text("DrawList Primitives");
            GlassUI::Spacing();
            GlassUI::Separator();
            GlassUI::Spacing();

            ImVec2 canvasPos = ImGui::GetCursorScreenPos();
            ImGui::InvisibleButton("##canvas", ImVec2(400, 150));
            ImDrawList* cdl = ImGui::GetWindowDrawList();
            float cx = canvasPos.x;
            float cy = canvasPos.y;

            cdl->AddRectFilled(ImVec2(cx, cy), ImVec2(cx + 400, cy + 150), IM_COL32(20, 20, 24, 255), 6.0f);
            cdl->AddLine(ImVec2(cx + 10, cy + 10), ImVec2(cx + 80, cy + 50), IM_COL32(255, 255, 255, 255), 2.0f);
            cdl->AddRect(ImVec2(cx + 90, cy + 10), ImVec2(cx + 160, cy + 50), ImGui::ColorConvertFloat4ToU32(UIStyle::g_accent), 0.0f, 0, 2.0f);
            cdl->AddRectFilled(ImVec2(cx + 170, cy + 10), ImVec2(cx + 240, cy + 50), IM_COL32(90, 200, 90, 255), 4.0f);
            cdl->AddCircle(ImVec2(cx + 280, cy + 30), 20.0f, IM_COL32(90, 150, 250, 255), 0, 2.0f);
            cdl->AddCircleFilled(ImVec2(cx + 340, cy + 30), 20.0f, IM_COL32(250, 90, 90, 255));
            cdl->AddTriangle(ImVec2(cx + 30, cy + 70), ImVec2(cx + 10, cy + 110), ImVec2(cx + 50, cy + 110), IM_COL32(200, 200, 50, 255), 2.0f);
            cdl->AddTriangleFilled(ImVec2(cx + 100, cy + 70), ImVec2(cx + 80, cy + 110), ImVec2(cx + 120, cy + 110), IM_COL32(200, 100, 255, 255));
            cdl->AddBezierCubic(ImVec2(cx + 140, cy + 110), ImVec2(cx + 180, cy + 60), ImVec2(cx + 220, cy + 140), ImVec2(cx + 260, cy + 70), IM_COL32(255, 200, 100, 255), 2.0f);
            cdl->AddNgon(ImVec2(cx + 310, cy + 90), 20.0f, IM_COL32(100, 200, 255, 255), 6, 2.0f);
            cdl->AddNgonFilled(ImVec2(cx + 370, cy + 90), 20.0f, IM_COL32(255, 150, 50, 255), 5);
            cdl->AddText(ImVec2(cx + 140, cy + 120), IM_COL32(255, 255, 255, 200), "DrawList Text");
            EndGlassCard();

            // --- Misc Info ---
            BeginGlassCard("glass_misc");
            GlassUI::Text("Misc Info");
            GlassUI::Spacing();
            GlassUI::Separator();
            GlassUI::Spacing();

            GlassUI::Text("FPS: %.1f", io.Framerate);
            GlassUI::Text("Display Size: %.0f x %.0f", io.DisplaySize.x, io.DisplaySize.y);
            GlassUI::Text("Mouse Pos: %.0f, %.0f", io.MousePos.x, io.MousePos.y);
            GlassUI::Text("ImGui Version: %s", IMGUI_VERSION);
            GlassUI::Text("Font Size: %.0f", ImGui::GetFontSize());
            GlassUI::Text("TextLineHeight: %.1f", ImGui::GetTextLineHeight());
            GlassUI::Text("TextLineHeightWithSpacing: %.1f", ImGui::GetTextLineHeightWithSpacing());
            GlassUI::Text("FrameHeight: %.1f", ImGui::GetFrameHeight());
            GlassUI::Text("FrameHeightWithSpacing: %.1f", ImGui::GetFrameHeightWithSpacing());
            EndGlassCard();
        }
        else if (activeTab == 1)
        {
            // ---- Apple Music-style tab ----
            float w = ImGui::GetContentRegionAvail().x;
            ImDrawList* mdl = ImGui::GetWindowDrawList();
            ImGuiIO& mio = ImGui::GetIO();

            // Scroll-based tab bar scale (shrink on scroll down, expand on scroll up)
            static float tabBarScaleAnim = 1.0f;
            static float prevScrollY = 0.0f;
            float currentScrollY = ImGui::GetScrollY();
            float scrollDelta = currentScrollY - prevScrollY;
            prevScrollY = currentScrollY;
            float scaleTarget = tabBarScaleAnim;
            if (scrollDelta > 1.0f) scaleTarget = 0.85f;
            else if (scrollDelta < -1.0f) scaleTarget = 1.0f;
            tabBarScaleAnim += (scaleTarget - tabBarScaleAnim) * ImClamp(mio.DeltaTime * 6.0f, 0.0f, 1.0f);

            // "Home" title + profile circle
            GlassUI::Spacing();
            {
                ImVec2 titlePos = ImGui::GetCursorScreenPos();
                ImGui::SetCursorPosX(ImGui::GetCursorPosX() + 4.0f);
                ImGui::PushStyleColor(ImGuiCol_Text, IM_COL32(255, 255, 255, 255));
                float origScale = ImGui::GetFont()->Scale;
                ImGui::GetFont()->Scale = 2.0f;
                ImGui::PushFont(ImGui::GetFont());
                GlassUI::Text("Home");
                ImGui::PopFont();
                ImGui::GetFont()->Scale = origScale;
                ImGui::PopStyleColor();

                float circleR = 18.0f;
                float circleX = titlePos.x + w - 30.0f;
                float circleY = titlePos.y + 14.0f;

                // Shadow
                mdl->AddCircleFilled(ImVec2(circleX + 1, circleY + 2), circleR + 2, IM_COL32(0, 0, 0, 40));

                // Blurred glass background
                if (g_glassEffect && g_blurredTexture) {
                    ImVec2 cMin(circleX - circleR, circleY - circleR);
                    ImVec2 cMax(circleX + circleR, circleY + circleR);
                    ImVec2 uv0(cMin.x / mio.DisplaySize.x, cMin.y / mio.DisplaySize.y);
                    ImVec2 uv1(cMax.x / mio.DisplaySize.x, cMax.y / mio.DisplaySize.y);
                    mdl->AddImageRounded(g_blurredTexture, cMin, cMax, uv0, uv1,
                        IM_COL32(255, 255, 255, (int)(GlassTheme::g_glassAlpha * 200.0f)), circleR);
                }

                // Tinted fill
                mdl->AddCircleFilled(ImVec2(circleX, circleY), circleR, IM_COL32(255, 255, 255, 10));

                // Border
                mdl->AddCircle(ImVec2(circleX, circleY), circleR, IM_COL32(255, 255, 255, 30), 0, 1.2f);

                // Specular highlight dot (top-left)
                mdl->AddCircleFilled(ImVec2(circleX - circleR * 0.3f, circleY - circleR * 0.4f),
                    circleR * 0.25f, IM_COL32(255, 255, 255, 25));

                // Letter
                ImVec2 initSize = ImGui::CalcTextSize("U");
                mdl->AddText(ImVec2(circleX - initSize.x * 0.5f, circleY - initSize.y * 0.5f),
                    IM_COL32(220, 220, 230, 240), "U");
            }

            GlassUI::Spacing();
            GlassUI::Spacing();

            // "Top Picks for You"
            {
                float origScale = ImGui::GetFont()->Scale;
                ImGui::GetFont()->Scale = 1.15f;
                ImGui::PushFont(ImGui::GetFont());
                ImGui::PushStyleColor(ImGuiCol_Text, IM_COL32(255, 255, 255, 200));
                GlassUI::Text("Top Picks for You");
                ImGui::PopStyleColor();
                ImGui::PopFont();
                ImGui::GetFont()->Scale = origScale;
            }
            GlassUI::Spacing();

            // Two large side-by-side cards
            {
                float cardGap = 10.0f;
                float cardW = (w - cardGap) * 0.5f;
                float cardH = 220.0f;
                float rounding = 16.0f;
                ImVec2 cursor = ImGui::GetCursorScreenPos();

                // Left card - pink/red gradient with heart
                ImVec2 lMin = cursor;
                ImVec2 lMax(cursor.x + cardW, cursor.y + cardH);

                // Shadow
                mdl->AddRectFilled(ImVec2(lMin.x + 2, lMin.y + 4), ImVec2(lMax.x + 2, lMax.y + 6),
                    IM_COL32(0, 0, 0, 40), rounding);

                // Gradient fill
                mdl->AddRectFilledMultiColor(lMin, lMax,
                    IM_COL32(180, 40, 80, 255), IM_COL32(200, 60, 100, 255),
                    IM_COL32(220, 80, 120, 255), IM_COL32(160, 30, 70, 255));
                // Rounded mask overlay for corners
                mdl->AddRect(lMin, lMax, IM_COL32(255, 255, 255, 15), rounding, 0, 1.0f);
                mdl->AddLine(ImVec2(lMin.x + rounding, lMin.y + 1.0f),
                    ImVec2(lMax.x - rounding, lMin.y + 1.0f),
                    IM_COL32(255, 255, 255, 35), 1.0f);

                // Heart shape (simplified with circles + triangle)
                float hx = lMin.x + cardW * 0.5f;
                float hy = lMin.y + cardH * 0.35f;
                float hr = 28.0f;
                mdl->AddCircleFilled(ImVec2(hx - hr * 0.55f, hy - hr * 0.1f), hr * 0.65f, IM_COL32(240, 140, 170, 120));
                mdl->AddCircleFilled(ImVec2(hx + hr * 0.55f, hy - hr * 0.1f), hr * 0.65f, IM_COL32(240, 140, 170, 120));
                mdl->AddTriangleFilled(
                    ImVec2(hx - hr * 1.1f, hy + hr * 0.1f),
                    ImVec2(hx + hr * 1.1f, hy + hr * 0.1f),
                    ImVec2(hx, hy + hr * 1.2f),
                    IM_COL32(240, 140, 170, 120));

                // Frosted glass text area at bottom
                float glassTop = lMin.y + cardH * 0.60f;
                ImVec2 glassMin(lMin.x, glassTop);
                // Dark gradient fade
                mdl->AddRectFilledMultiColor(glassMin, lMax,
                    IM_COL32(0, 0, 0, 0), IM_COL32(0, 0, 0, 0),
                    IM_COL32(0, 0, 0, 140), IM_COL32(0, 0, 0, 140));
                // Top edge highlight on the glass strip
                mdl->AddLine(ImVec2(lMin.x + rounding, glassTop),
                    ImVec2(lMax.x - rounding, glassTop),
                    IM_COL32(255, 255, 255, 20), 1.0f);

                // Text on left card
                mdl->AddText(ImVec2(lMin.x + 14, lMax.y - 80), IM_COL32(255, 255, 255, 180), "Mood for You");
                mdl->AddText(ImVec2(lMin.x + 14, lMax.y - 62), IM_COL32(255, 255, 255, 255), "Love");
                mdl->AddText(ImVec2(lMin.x + 14, lMax.y - 40), IM_COL32(255, 255, 255, 160), "Romantic music that");
                mdl->AddText(ImVec2(lMin.x + 14, lMax.y - 24), IM_COL32(255, 255, 255, 160), "captures the mood.");

                // "Apple Music" badge
                mdl->AddText(ImVec2(lMin.x + cardW - 80, lMin.y + 12), IM_COL32(255, 255, 255, 180), "Music");

                // Right card - album art style
                ImVec2 rMin(cursor.x + cardW + cardGap, cursor.y);
                ImVec2 rMax(rMin.x + cardW, cursor.y + cardH);

                mdl->AddRectFilled(ImVec2(rMin.x + 2, rMin.y + 4), ImVec2(rMax.x + 2, rMax.y + 6),
                    IM_COL32(0, 0, 0, 40), rounding);

                // Yellow/orange gradient
                mdl->AddRectFilledMultiColor(rMin, rMax,
                    IM_COL32(200, 170, 40, 255), IM_COL32(180, 140, 30, 255),
                    IM_COL32(160, 120, 20, 255), IM_COL32(220, 190, 60, 255));
                mdl->AddRect(rMin, rMax, IM_COL32(255, 255, 255, 15), rounding, 0, 1.0f);
                mdl->AddLine(ImVec2(rMin.x + rounding, rMin.y + 1.0f),
                    ImVec2(rMax.x - rounding, rMin.y + 1.0f),
                    IM_COL32(255, 255, 255, 35), 1.0f);

                // Frosted glass text area at bottom
                float rGlassTop = rMin.y + cardH * 0.60f;
                ImVec2 rGlassMin(rMin.x, rGlassTop);
                mdl->AddRectFilledMultiColor(rGlassMin, rMax,
                    IM_COL32(0, 0, 0, 0), IM_COL32(0, 0, 0, 0),
                    IM_COL32(0, 0, 0, 140), IM_COL32(0, 0, 0, 140));
                mdl->AddLine(ImVec2(rMin.x + rounding, rGlassTop),
                    ImVec2(rMax.x - rounding, rGlassTop),
                    IM_COL32(255, 255, 255, 20), 1.0f);

                // Bold text overlay
                mdl->AddText(ImVec2(rMin.x + 14, rMin.y + 14), IM_COL32(30, 30, 30, 255), "ALBUM");
                mdl->AddText(ImVec2(rMin.x + 14, rMax.y - 62), IM_COL32(255, 255, 255, 170), "More from Artist");
                mdl->AddText(ImVec2(rMin.x + 14, rMax.y - 42), IM_COL32(255, 255, 255, 255), "Salary Man - Single");
                mdl->AddText(ImVec2(rMin.x + 14, rMax.y - 24), IM_COL32(255, 255, 255, 180), "Manu Chao");

                GlassUI::Dummy(ImVec2(w, cardH + 8));
            }

            GlassUI::Spacing();
            GlassUI::Spacing();

            // "Recently Played >"
            {
                float origScale = ImGui::GetFont()->Scale;
                ImGui::GetFont()->Scale = 1.15f;
                ImGui::PushFont(ImGui::GetFont());
                ImGui::PushStyleColor(ImGuiCol_Text, IM_COL32(255, 255, 255, 200));
                GlassUI::Text("Recently Played");
                ImGui::PopStyleColor();
                ImGui::PopFont();
                ImGui::GetFont()->Scale = origScale;
                GlassUI::SameLine();
                ImGui::PushStyleColor(ImGuiCol_Text, IM_COL32(255, 255, 255, 100));
                GlassUI::Text("  \xC2\xBB");
                ImGui::PopStyleColor();
            }
            GlassUI::Spacing();

            // Horizontal album cards row
            {
                float albumSize = 120.0f;
                float albumGap = 10.0f;
                float albumRounding = 10.0f;
                ImVec2 cursor = ImGui::GetCursorScreenPos();

                struct AlbumCard { int r, g, b; const char* title; const char* artist; };
                AlbumCard albums[] = {
                    { 220, 40, 80,  "Station",      "Radio Station" },
                    { 80, 80, 90,   "Blood N Roll", "CLONNEX" },
                    { 40, 50, 70,   "8 Miles",      "madk1d & VILLIAN" },
                    { 140, 60, 180, "Dreaming",     "Various" },
                };

                for (int i = 0; i < 4; ++i)
                {
                    float ax = cursor.x + i * (albumSize + albumGap);
                    float ay = cursor.y;
                    ImVec2 aMin(ax, ay);
                    ImVec2 aMax(ax + albumSize, ay + albumSize);

                    // Layered album shadow
                    for (int s = 3; s >= 1; --s) {
                        float sf = (float)s;
                        mdl->AddRectFilled(
                            ImVec2(aMin.x + sf * 0.5f, aMin.y + sf * 2.0f),
                            ImVec2(aMax.x + sf * 0.5f, aMax.y + sf * 2.0f),
                            IM_COL32(0, 0, 0, (int)(15.0f * sf)), albumRounding + sf);
                    }

                    // Album art (colored square)
                    mdl->AddRectFilled(aMin, aMax,
                        IM_COL32(albums[i].r, albums[i].g, albums[i].b, 255), albumRounding);

                    // Subtle gradient overlay
                    ImVec2 gradTop(aMin.x, aMin.y + albumSize * 0.6f);
                    mdl->AddRectFilledMultiColor(gradTop, aMax,
                        IM_COL32(0, 0, 0, 0), IM_COL32(0, 0, 0, 0),
                        IM_COL32(0, 0, 0, 100), IM_COL32(0, 0, 0, 100));

                    mdl->AddRect(aMin, aMax, IM_COL32(255, 255, 255, 12), albumRounding, 0, 1.0f);

                    // Top inset highlight
                    mdl->AddLine(ImVec2(aMin.x + albumRounding, aMin.y + 1.0f),
                        ImVec2(aMax.x - albumRounding, aMin.y + 1.0f),
                        IM_COL32(255, 255, 255, 35), 1.0f);

                    // Hover detection
                    ImGui::SetCursorScreenPos(aMin);
                    char albumBtnId[32];
                    snprintf(albumBtnId, sizeof(albumBtnId), "##album%d", i);
                    ImGui::InvisibleButton(albumBtnId, ImVec2(albumSize, albumSize));
                    bool albumHovered = ImGui::IsItemHovered();

                    // Spring-physics hover animation
                    ImGuiID albumAnimId = ImGui::GetID(albumBtnId);
                    ImGuiID albumVelId = albumAnimId + 10000;
                    ImGuiStorage* albumStore = ImGui::GetStateStorage();
                    float albumHoverAnim = albumStore->GetFloat(albumAnimId, 0.0f);
                    float albumHoverVel = albumStore->GetFloat(albumVelId, 0.0f);
                    float albumHoverTarget = albumHovered ? 1.0f : 0.0f;
                    float springForce = (albumHoverTarget - albumHoverAnim) * GlassTheme::g_springStiffness
                                      - albumHoverVel * GlassTheme::g_springDamping;
                    albumHoverVel += springForce * mio.DeltaTime;
                    albumHoverAnim += albumHoverVel * mio.DeltaTime;
                    if (fabsf(albumHoverAnim - albumHoverTarget) < 0.001f && fabsf(albumHoverVel) < 0.01f) {
                        albumHoverAnim = albumHoverTarget;
                        albumHoverVel = 0.0f;
                    }
                    albumStore->SetFloat(albumAnimId, albumHoverAnim);
                    albumStore->SetFloat(albumVelId, albumHoverVel);

                    (void)albumHoverAnim;

                    // Title + artist below
                    mdl->AddText(ImVec2(ax + 2, ay + albumSize + 4),
                        IM_COL32(255, 255, 255, 220), albums[i].title);
                    mdl->AddText(ImVec2(ax + 2, ay + albumSize + 20),
                        IM_COL32(150, 150, 160, 200), albums[i].artist);
                }

                GlassUI::Dummy(ImVec2(w, albumSize + 6));
            }

            // "Now Playing" section
            {
                float origScale = ImGui::GetFont()->Scale;
                ImGui::GetFont()->Scale = 1.15f;
                ImGui::PushFont(ImGui::GetFont());
                ImGui::PushStyleColor(ImGuiCol_Text, IM_COL32(255, 255, 255, 200));
                GlassUI::Text("Now Playing");
                ImGui::PopStyleColor();
                ImGui::PopFont();
                ImGui::GetFont()->Scale = origScale;
            }
            GlassUI::Spacing();

            // Now Playing glass bar
            {
                float barH = 56.0f;
                float barRounding = 16.0f;
                ImVec2 barMin = ImGui::GetCursorScreenPos();
                ImVec2 barMax(barMin.x + w, barMin.y + barH);

                // Materialization animation
                ImGuiID npMatId = ImGui::GetID("##npBarMat");
                ImGuiStorage* npStore = ImGui::GetStateStorage();
                float npMatAnim = npStore->GetFloat(npMatId, 0.0f);
                bool npVisible = barMax.y > 0.0f && barMin.y < mio.DisplaySize.y;
                float npMatTarget = npVisible ? 1.0f : 0.0f;
                npMatAnim += (npMatTarget - npMatAnim) * ImClamp(mio.DeltaTime * GlassTheme::g_materializeSpeed, 0.0f, 1.0f);
                npStore->SetFloat(npMatId, npMatAnim);

                // Shadow
                for (int s = 3; s >= 1; --s)
                {
                    float sf = (float)s;
                    mdl->AddRectFilled(
                        ImVec2(barMin.x - sf, barMin.y + sf * 1.5f),
                        ImVec2(barMax.x + sf, barMax.y + sf * 2.0f),
                        IM_COL32(0, 0, 0, (int)(10.0f * sf)), barRounding + sf);
                }

                // Blurred glass background (materialized)
                if (g_glassEffect && g_blurredTexture)
                {
                    ImVec2 uv0(barMin.x / mio.DisplaySize.x, barMin.y / mio.DisplaySize.y);
                    ImVec2 uv1(barMax.x / mio.DisplaySize.x, barMax.y / mio.DisplaySize.y);
                    mdl->AddImageRounded(g_blurredTexture, barMin, barMax, uv0, uv1,
                        IM_COL32(255, 255, 255, (int)(GlassTheme::g_glassAlpha * 255.0f * npMatAnim)), barRounding);
                }
                mdl->AddRectFilled(barMin, barMax, IM_COL32(255, 255, 255, (int)(8.0f * npMatAnim)), barRounding);

                // Border
                mdl->AddRect(barMin, barMax, IM_COL32(255, 255, 255, (int)(14.0f * npMatAnim)), barRounding, 0, 1.0f);

                // Top inset highlight (Liquid Glass signature)
                float barHlInset = barRounding * 0.5f;
                mdl->AddLine(
                    ImVec2(barMin.x + barHlInset, barMin.y + 1.5f),
                    ImVec2(barMax.x - barHlInset, barMin.y + 1.5f),
                    IM_COL32(255, 255, 255, (int)(25.0f * npMatAnim)), 1.0f);
                
                static float npProgress = 0.0f;
                npProgress += mio.DeltaTime * 0.015f;
                if (npProgress > 1.0f) npProgress -= 1.0f;
                float progressW = (barMax.x - barMin.x - barRounding * 2.0f) * npProgress;
                float progY = barMax.y - 3.0f;
                mdl->AddRectFilled(
                    ImVec2(barMin.x + barRounding, progY),
                    ImVec2(barMin.x + barRounding + progressW, progY + 2.0f),
                    IM_COL32((int)(UIStyle::g_accent.x * 255), (int)(UIStyle::g_accent.y * 255),
                             (int)(UIStyle::g_accent.z * 255), 200), 1.0f);
                // Glow at progress tip
                if (progressW > 2.0f) {
                    float tipX = barMin.x + barRounding + progressW;
                    float tipY = progY + 1.0f;
                    mdl->AddCircleFilled(ImVec2(tipX, tipY), 4.0f,
                        IM_COL32((int)(UIStyle::g_accent.x * 255), (int)(UIStyle::g_accent.y * 255),
                                 (int)(UIStyle::g_accent.z * 255), 60));
                }

                // Album thumbnail
                float thumbSize = 40.0f;
                float thumbRounding = 8.0f;
                ImVec2 tMin(barMin.x + 8, barMin.y + (barH - thumbSize) * 0.5f);
                ImVec2 tMax(tMin.x + thumbSize, tMin.y + thumbSize);
                // Album art gradient
                mdl->AddRectFilledMultiColor(tMin, tMax,
                    IM_COL32(55, 35, 65, 255), IM_COL32(45, 45, 55, 255),
                    IM_COL32(35, 50, 60, 255), IM_COL32(50, 40, 55, 255));
                // Vinyl circle detail
                mdl->AddCircle(ImVec2(tMin.x + thumbSize * 0.5f, tMin.y + thumbSize * 0.5f),
                    10.0f, IM_COL32(100, 100, 115, 120), 0, 1.5f);
                mdl->AddCircleFilled(ImVec2(tMin.x + thumbSize * 0.5f, tMin.y + thumbSize * 0.5f),
                    3.0f, IM_COL32(140, 140, 155, 150));
                // Top inset highlight
                mdl->AddLine(ImVec2(tMin.x + thumbRounding, tMin.y + 1.0f),
                    ImVec2(tMax.x - thumbRounding, tMin.y + 1.0f),
                    IM_COL32(255, 255, 255, 25), 1.0f);

                // Hover specular highlight on now-playing bar
                {
                    bool npHovered = (mio.MousePos.x >= barMin.x && mio.MousePos.x <= barMax.x &&
                                      mio.MousePos.y >= barMin.y && mio.MousePos.y <= barMax.y);
                    static float npHoverAnim = 0.0f;
                    float npHoverTarget = npHovered ? 1.0f : 0.0f;
                    npHoverAnim += (npHoverTarget - npHoverAnim) * ImClamp(mio.DeltaTime * GlassTheme::g_hoverAnimSpeed, 0.0f, 1.0f);

                    if (npHoverAnim > 0.01f) {
                        float relX = ImClamp((mio.MousePos.x - barMin.x) / (barMax.x - barMin.x), 0.0f, 1.0f);
                        float relY = ImClamp((mio.MousePos.y - barMin.y) / (barMax.y - barMin.y), 0.0f, 1.0f);
                        float specX = barMin.x + relX * (barMax.x - barMin.x);
                        float specY = barMin.y + relY * (barMax.y - barMin.y);
                        int specA = (int)(GlassTheme::g_highlightIntensity * 30.0f * npHoverAnim);
                        mdl->PushClipRect(barMin, barMax, true);
                        mdl->AddCircleFilled(ImVec2(specX, specY), 50.0f, IM_COL32(255, 255, 255, specA));
                        mdl->AddCircleFilled(ImVec2(specX, specY), 25.0f, IM_COL32(255, 255, 255, specA));
                        mdl->PopClipRect();
                    }
                }

                // Song info
                mdl->AddText(ImVec2(tMax.x + 10, barMin.y + 12),
                    IM_COL32(255, 255, 255, 240), "Just The Way You Are");
                mdl->AddText(ImVec2(tMax.x + 10, barMin.y + 30),
                    IM_COL32(180, 180, 190, 200), "Milky & Mall Grab");

                // Play/Pause + Forward buttons
                float btnX = barMax.x - 80;
                float btnY = barMin.y + barH * 0.5f;

                // Pause icon (two bars)
                mdl->AddRectFilled(ImVec2(btnX, btnY - 9), ImVec2(btnX + 4, btnY + 9),
                    IM_COL32(255, 255, 255, 220), 1.0f);
                mdl->AddRectFilled(ImVec2(btnX + 8, btnY - 9), ImVec2(btnX + 12, btnY + 9),
                    IM_COL32(255, 255, 255, 220), 1.0f);

                // Forward icon (two triangles)
                float fwdX = btnX + 30;
                mdl->AddTriangleFilled(
                    ImVec2(fwdX, btnY - 8), ImVec2(fwdX, btnY + 8), ImVec2(fwdX + 10, btnY),
                    IM_COL32(255, 255, 255, 220));
                mdl->AddTriangleFilled(
                    ImVec2(fwdX + 10, btnY - 8), ImVec2(fwdX + 10, btnY + 8), ImVec2(fwdX + 20, btnY),
                    IM_COL32(255, 255, 255, 220));

                GlassUI::Dummy(ImVec2(w, barH + 4));
            }

            GlassUI::Spacing();
            GlassUI::Spacing();

            // Bottom tab bar
            {
                // Materialization
                ImGuiID tbMatId = ImGui::GetID("##bottomTabMat");
                ImGuiStorage* tbMatStore = ImGui::GetStateStorage();
                float tbMatAnim = tbMatStore->GetFloat(tbMatId, 0.0f);
                tbMatAnim += (1.0f - tbMatAnim) * ImClamp(mio.DeltaTime * GlassTheme::g_materializeSpeed, 0.0f, 1.0f);
                tbMatStore->SetFloat(tbMatId, tbMatAnim);

                float tabBarHBase = 56.0f;
                float tabBarH = tabBarHBase * tabBarScaleAnim;
                float tabBarRounding = 22.0f + (1.0f - tabBarScaleAnim) * 6.0f;
                float barTotalW = w * tabBarScaleAnim;
                float barOffsetX = (w - barTotalW) * 0.5f;
                ImVec2 tbMin(ImGui::GetCursorScreenPos().x + barOffsetX, ImGui::GetCursorScreenPos().y);
                ImVec2 tbMax(tbMin.x + barTotalW, tbMin.y + tabBarH);

                // Glass background shadow layers
                for (int s = 3; s >= 1; --s)
                {
                    float sf = (float)s;
                    mdl->AddRectFilled(
                        ImVec2(tbMin.x - sf, tbMin.y + sf),
                        ImVec2(tbMax.x + sf, tbMax.y + sf * 1.5f),
                        IM_COL32(0, 0, 0, (int)(8.0f * sf)), tabBarRounding + sf);
                }

                if (g_glassEffect && g_blurredTexture)
                {
                    ImVec2 uv0(tbMin.x / mio.DisplaySize.x, tbMin.y / mio.DisplaySize.y);
                    ImVec2 uv1(tbMax.x / mio.DisplaySize.x, tbMax.y / mio.DisplaySize.y);
                    mdl->AddImageRounded(g_blurredTexture, tbMin, tbMax, uv0, uv1,
                        IM_COL32(255, 255, 255, (int)(GlassTheme::g_glassAlpha * 255.0f * 0.8f * tbMatAnim)), tabBarRounding);
                }
                mdl->AddRectFilled(tbMin, tbMax, IM_COL32(255, 255, 255, (int)(12.0f * tbMatAnim)), tabBarRounding);
                mdl->AddRect(tbMin, tbMax, IM_COL32(255, 255, 255, (int)(15.0f * tbMatAnim)), tabBarRounding, 0, 1.0f);

                // Top inset highlight on glass
                float hlInset = tabBarRounding * 0.4f;
                mdl->AddLine(
                    ImVec2(tbMin.x + hlInset, tbMin.y + 1.5f),
                    ImVec2(tbMax.x - hlInset, tbMin.y + 1.5f),
                    IM_COL32(255, 255, 255, (int)(25.0f * tbMatAnim)), 1.0f);

                const char* tabNames[] = { "Home", "New", "Radio", "Library", "Search" };
                int iosTabCount = 5;
                float tabW = barTotalW / iosTabCount;
                static int iosActiveTab = 0;

                // Animated sliding glass pill
                static float animBottomPillX = -1.0f;
                static float animBottomPillW = 0.0f;

                float targetPillX = tbMin.x + iosActiveTab * tabW;
                float targetPillW = tabW;
                float pillAnimSpeed = ImClamp(mio.DeltaTime * 10.0f, 0.0f, 1.0f);

                if (animBottomPillX < 0.0f) {
                    animBottomPillX = targetPillX;
                    animBottomPillW = targetPillW;
                } else {
                    animBottomPillX += (targetPillX - animBottomPillX) * pillAnimSpeed;
                    animBottomPillW += (targetPillW - animBottomPillW) * pillAnimSpeed;
                }

                float pillH = 44.0f;
                float pillY = tbMin.y + (tabBarH - pillH) * 0.5f;
                float pillRounding = pillH * 0.5f;
                ImVec2 pillMin(animBottomPillX + 4.0f, pillY);
                ImVec2 pillMax(animBottomPillX + animBottomPillW - 4.0f, pillY + pillH);

                if (g_glassEffect && g_blurredTexture)
                {
                    ImVec2 puv0(pillMin.x / mio.DisplaySize.x, pillMin.y / mio.DisplaySize.y);
                    ImVec2 puv1(pillMax.x / mio.DisplaySize.x, pillMax.y / mio.DisplaySize.y);
                    mdl->AddImageRounded(g_blurredTexture, pillMin, pillMax, puv0, puv1,
                        IM_COL32(255, 255, 255, 40), pillRounding);
                }
                mdl->AddRectFilled(pillMin, pillMax, IM_COL32(255, 255, 255, 18), pillRounding);

                // Icon drawing helpers
                auto drawHomeIcon = [&](float cx, float cy, float sz, ImU32 col) {
                    float half = sz * 0.5f;
                    float roofTop = cy - half;
                    float roofBase = cy - half * 0.15f;
                    float bodyTop = roofBase;
                    float bodyBot = cy + half;
                    float bodyHalf = half * 0.55f;
                    mdl->AddTriangle(
                        ImVec2(cx, roofTop),
                        ImVec2(cx - half, roofBase),
                        ImVec2(cx + half, roofBase),
                        col, 1.6f);
                    mdl->AddRect(
                        ImVec2(cx - bodyHalf, bodyTop),
                        ImVec2(cx + bodyHalf, bodyBot),
                        col, 1.0f, 0, 1.6f);
                };

                auto drawStarIcon = [&](float cx, float cy, float sz, ImU32 col) {
                    float outer = sz * 0.5f;
                    float inner = outer * 0.38f;
                    ImVec2 pts[10];
                    for (int p = 0; p < 10; ++p) {
                        float angle = -IM_PI * 0.5f + p * IM_PI * 0.2f;
                        float r = (p % 2 == 0) ? outer : inner;
                        pts[p] = ImVec2(cx + cosf(angle) * r, cy + sinf(angle) * r);
                    }
                    for (int p = 0; p < 10; ++p)
                        mdl->AddLine(pts[p], pts[(p + 1) % 10], col, 1.6f);
                };

                auto drawRadioIcon = [&](float cx, float cy, float sz, ImU32 col) {
                    float dotR = sz * 0.12f;
                    float baseY = cy + sz * 0.25f;
                    mdl->AddCircleFilled(ImVec2(cx, baseY), dotR, col);
                    mdl->AddLine(ImVec2(cx, baseY - dotR), ImVec2(cx, cy - sz * 0.35f), col, 1.6f);
                    for (int a = 1; a <= 3; ++a) {
                        float radius = sz * (0.18f + a * 0.12f);
                        float arcCy = cy - sz * 0.35f;
                        mdl->PathArcTo(ImVec2(cx, arcCy), radius, -IM_PI * 0.75f, -IM_PI * 0.25f, 12);
                        mdl->PathStroke(col, 0, 1.6f);
                    }
                };

                auto drawLibraryIcon = [&](float cx, float cy, float sz, ImU32 col) {
                    float lineW = sz * 0.55f;
                    float gap = sz * 0.22f;
                    for (int li = -1; li <= 1; ++li) {
                        float ly = cy + li * gap;
                        mdl->AddLine(ImVec2(cx - lineW, ly), ImVec2(cx + lineW, ly), col, 2.0f);
                    }
                };

                auto drawSearchIcon = [&](float cx, float cy, float sz, ImU32 col) {
                    float circR = sz * 0.32f;
                    float circCx = cx - sz * 0.08f;
                    float circCy = cy - sz * 0.08f;
                    mdl->AddCircle(ImVec2(circCx, circCy), circR, col, 0, 1.8f);
                    float handleLen = sz * 0.28f;
                    float dx = 0.707f * handleLen;
                    mdl->AddLine(
                        ImVec2(circCx + circR * 0.707f, circCy + circR * 0.707f),
                        ImVec2(circCx + circR * 0.707f + dx, circCy + circR * 0.707f + dx),
                        col, 2.0f);
                };

                for (int i = 0; i < iosTabCount; ++i)
                {
                    float tx = tbMin.x + i * tabW + tabW * 0.5f;
                    float iconCy = tbMin.y + tabBarH * 0.35f;
                    float labelY = tbMin.y + tabBarH * 0.58f;
                    bool isActive = (i == iosActiveTab);

                    ImU32 iconCol = isActive
                        ? ImGui::ColorConvertFloat4ToU32(UIStyle::g_accent)
                        : IM_COL32(140, 140, 150, 200);

                    float iconSz = 14.0f;
                    switch (i) {
                        case 0: drawHomeIcon(tx, iconCy, iconSz, iconCol); break;
                        case 1: drawStarIcon(tx, iconCy, iconSz, iconCol); break;
                        case 2: drawRadioIcon(tx, iconCy, iconSz, iconCol); break;
                        case 3: drawLibraryIcon(tx, iconCy, iconSz, iconCol); break;
                        case 4: drawSearchIcon(tx, iconCy, iconSz, iconCol); break;
                    }

                    ImVec2 labelSize = ImGui::CalcTextSize(tabNames[i]);
                    ImU32 labelCol = isActive
                        ? ImGui::ColorConvertFloat4ToU32(UIStyle::g_accent)
                        : IM_COL32(140, 140, 150, 160);
                    mdl->AddText(ImVec2(tx - labelSize.x * 0.5f, labelY), labelCol, tabNames[i]);
                }

                for (int i = 0; i < iosTabCount; ++i)
                {
                    ImGui::SetCursorScreenPos(ImVec2(tbMin.x + i * tabW, tbMin.y));
                    char id[16];
                    snprintf(id, sizeof(id), "##iosTab%d", i);
                    if (ImGui::InvisibleButton(id, ImVec2(tabW, tabBarH)))
                        iosActiveTab = i;
                }

                ImGui::SetCursorScreenPos(ImVec2(tbMin.x, tbMax.y + 4));
                GlassUI::Dummy(ImVec2(w, 4));
            }
        }
        else if (activeTab == 2)
        {
            BeginGlassCard("glass_settings");
            GlassUI::Text("Settings");
            GlassUI::Spacing();
            GlassUI::Separator();
            GlassUI::Spacing();

            float col[3] = { UIStyle::g_accent.x, UIStyle::g_accent.y, UIStyle::g_accent.z };
            if (GlassUI::ColorEdit3("Accent Color", col))
            {
                UIStyle::g_accent = ImVec4(col[0], col[1], col[2], 1.0f);
                UIStyle::Apply();
            }

            GlassUI::Spacing();
            GlassUI::Checkbox("Glass Effect", &GlassTheme::g_glassEnabled);
            GlassUI::Checkbox("Animated Background", &GlassTheme::g_showBackground);
            GlassUI::SliderInt("Blur Iterations", &GlassTheme::g_blurIterations, 1, 8);
            GlassUI::SliderFloat("Blur Offset", &GlassTheme::g_blurOffset, 0.5f, 4.0f, "%.1f");
            GlassUI::SliderFloat("Glass Rounding", &GlassTheme::g_glassRounding, 4.0f, 30.0f, "%.0f");
            GlassUI::SliderFloat("Glass Alpha", &GlassTheme::g_glassAlpha, 0.0f, 1.0f, "%.2f");
            GlassUI::SliderFloat("Highlight Intensity", &GlassTheme::g_highlightIntensity, 0.0f, 1.0f, "%.2f");
            GlassUI::SliderFloat("Shadow Alpha", &GlassTheme::g_shadowAlpha, 0.0f, 0.5f, "%.2f");
            GlassUI::SliderFloat("Border Alpha", &GlassTheme::g_borderAlpha, 0.0f, 0.5f, "%.2f");

            GlassUI::Spacing();
            GlassUI::SeparatorText("Animations");
            GlassUI::SliderFloat("Hover Anim Speed", &GlassTheme::g_hoverAnimSpeed, 1.0f, 20.0f, "%.1f");
            GlassUI::SliderFloat("Press Anim Speed", &GlassTheme::g_pressAnimSpeed, 1.0f, 20.0f, "%.1f");
            GlassUI::SliderFloat("Toggle Anim Speed", &GlassTheme::g_toggleAnimSpeed, 1.0f, 20.0f, "%.1f");
            GlassUI::SliderFloat("Tab Anim Speed", &GlassTheme::g_tabAnimSpeed, 1.0f, 20.0f, "%.1f");
            GlassUI::SliderFloat("Materialize Speed", &GlassTheme::g_materializeSpeed, 1.0f, 20.0f, "%.1f");

            GlassUI::Spacing();
            GlassUI::SeparatorText("Scale Effects");
            GlassUI::SliderFloat("Hover Scale", &GlassTheme::g_hoverScale, 1.0f, 1.08f, "%.3f");
            GlassUI::SliderFloat("Press Scale", &GlassTheme::g_pressScale, 0.90f, 1.0f, "%.3f");

            GlassUI::Spacing();
            GlassUI::SeparatorText("Spring Physics");
            GlassUI::SliderFloat("Spring Stiffness", &GlassTheme::g_springStiffness, 50.0f, 400.0f, "%.0f");
            GlassUI::SliderFloat("Spring Damping", &GlassTheme::g_springDamping, 4.0f, 40.0f, "%.1f");

            GlassUI::Spacing();
            GlassUI::SeparatorText("Edge Refraction");
            GlassUI::Checkbox("Enable Refraction", &GlassTheme::g_refractionEnabled);
            if (GlassTheme::g_refractionEnabled)
                GlassUI::SliderFloat("Refraction Scale", &GlassTheme::g_refractionScale, 1.0f, 20.0f, "%.1f");

            GlassUI::Spacing();
            GlassUI::SeparatorText("Performance");
            GlassUI::Checkbox("Low Power Mode", &GlassTheme::g_lowPowerMode);
            if (GlassTheme::g_lowPowerMode)
                GlassUI::TextDisabled("Glass blur & animated background disabled");
            GlassUI::SliderInt("Target FPS", &GlassTheme::g_targetFPS, 0, 120, "%d");
            if (GlassTheme::g_targetFPS == 0)
                GlassUI::TextDisabled("VSync only (no manual cap)");
            GlassUI::SliderInt("Idle FPS", &GlassTheme::g_idleFPS, 1, 30);
            GlassUI::SliderFloat("Idle Timeout (sec)", &GlassTheme::g_idleTimeout, 0.5f, 10.0f, "%.1f");
            EndGlassCard();
        }

        GlassUI::EndChild();

        ImGui::End();
    }

    void Render(int width, int height)
    {
        (void)width;
        (void)height;
        ImGui::Render();
        if (!g_pd3dDevice || !g_pd3dDeviceContext)
            return;
        ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());
    }
}
