#include "glass_widgets.h"
#include <cmath>
#include <cstdio>
#include <cstring>

namespace GlassUI
{
    static const char* FindLabelEnd(const char* label)
    {
        const char* p = strstr(label, "##");
        return p ? p : label + strlen(label);
    }

    static float GetDisabledAlpha()
    {
        return ImGui::GetStyle().Alpha;
    }

    static ImU32 AccentCol(int alpha)
    {
        return IM_COL32(
            (int)(UIStyle::g_accent.x * 255),
            (int)(UIStyle::g_accent.y * 255),
            (int)(UIStyle::g_accent.z * 255),
            alpha);
    }
    // =========================================================================
    //  Button (migrated from GUI::GlassButton)
    // =========================================================================
    bool Button(const char* label, const ImVec2& size)
    {
        ImGuiIO& io = ImGui::GetIO();
        ImDrawList* dl = ImGui::GetWindowDrawList();
        float disAlpha = GetDisabledAlpha();

        const char* labelDispEnd = FindLabelEnd(label);
        ImVec2 textSize = ImGui::CalcTextSize(label, labelDispEnd);
        ImVec2 actualSize = size;
        if (actualSize.x <= 0) actualSize.x = textSize.x + 24.0f;
        if (actualSize.y <= 0) actualSize.y = textSize.y + 16.0f;

        ImVec2 pos = ImGui::GetCursorScreenPos();
        ImGui::InvisibleButton(label, actualSize);
        bool clicked = ImGui::IsItemClicked();
        bool hovered = ImGui::IsItemHovered();
        bool active = ImGui::IsItemActive();

        ImGuiID id = ImGui::GetID(label);
        ImGuiStorage* storage = ImGui::GetStateStorage();

        float hoverAnim = storage->GetFloat(id, 0.0f);
        float hoverTarget = hovered ? 1.0f : 0.0f;
        hoverAnim += (hoverTarget - hoverAnim) * ImClamp(io.DeltaTime * GlassTheme::g_hoverAnimSpeed, 0.0f, 1.0f);
        storage->SetFloat(id, hoverAnim);

        ImGuiID pressKey = id + 1;
        float pressAnim = storage->GetFloat(pressKey, 0.0f);
        float pressTarget = active ? 1.0f : 0.0f;
        pressAnim += (pressTarget - pressAnim) * ImClamp(io.DeltaTime * GlassTheme::g_pressAnimSpeed, 0.0f, 1.0f);
        storage->SetFloat(pressKey, pressAnim);

        float scale = 1.0f + (GlassTheme::g_hoverScale - 1.0f) * hoverAnim
                            + (GlassTheme::g_pressScale - 1.0f) * pressAnim;

        float rounding = 12.0f;
        float cx = pos.x + actualSize.x * 0.5f;
        float cy = pos.y + actualSize.y * 0.5f;
        float hw = actualSize.x * 0.5f * scale;
        float hh = actualSize.y * 0.5f * scale;
        ImVec2 mn = ImVec2(cx - hw, cy - hh);
        ImVec2 mx = ImVec2(cx + hw, cy + hh);

        dl->AddRectFilled(
            ImVec2(mn.x - 1, mn.y + 2),
            ImVec2(mx.x + 1, mx.y + 3),
            IM_COL32(0, 0, 0, 30), rounding);

        if (Internal::IsGlassEffect() && Internal::GetBlurredTexture() != ImTextureID_Invalid)
        {
            ImVec2 uv0(mn.x / io.DisplaySize.x, mn.y / io.DisplaySize.y);
            ImVec2 uv1(mx.x / io.DisplaySize.x, mx.y / io.DisplaySize.y);
            dl->AddImageRounded(Internal::GetBlurredTexture(), mn, mx, uv0, uv1,
                IM_COL32(255, 255, 255, (int)(GlassTheme::g_glassAlpha * 255.0f)), rounding);
        }

        ImVec4 styleBtn = ImGui::GetStyleColorVec4(ImGuiCol_Button);
        ImVec4 styleHov = ImGui::GetStyleColorVec4(ImGuiCol_ButtonHovered);
        ImVec4 styleAct = ImGui::GetStyleColorVec4(ImGuiCol_ButtonActive);

        const ImVec4 defBtn(0.14f, 0.14f, 0.15f, 1.00f);
        float cdiff = fabsf(styleBtn.x - defBtn.x) + fabsf(styleBtn.y - defBtn.y) + fabsf(styleBtn.z - defBtn.z);
        bool customCol = cdiff > 0.05f;

        ImVec4 bgCol, hoverCol, activeCol;
        if (customCol)
        {
            bgCol    = ImVec4(styleBtn.x, styleBtn.y, styleBtn.z, 0.35f);
            hoverCol = ImVec4(styleHov.x, styleHov.y, styleHov.z, 0.50f);
            activeCol= ImVec4(styleAct.x, styleAct.y, styleAct.z, 0.30f);
        }
        else
        {
            bgCol    = GlassTheme::g_glassButtonBg;
            hoverCol = GlassTheme::g_glassButtonHover;
            activeCol= GlassTheme::g_glassButtonActive;
        }

        ImVec4 blended;
        blended.x = bgCol.x + (hoverCol.x - bgCol.x) * hoverAnim;
        blended.y = bgCol.y + (hoverCol.y - bgCol.y) * hoverAnim;
        blended.z = bgCol.z + (hoverCol.z - bgCol.z) * hoverAnim;
        blended.w = bgCol.w + (hoverCol.w - bgCol.w) * hoverAnim;
        blended.x += (activeCol.x - blended.x) * pressAnim;
        blended.y += (activeCol.y - blended.y) * pressAnim;
        blended.z += (activeCol.z - blended.z) * pressAnim;
        blended.w += (activeCol.w - blended.w) * pressAnim;
        blended.w *= disAlpha;
        dl->AddRectFilled(mn, mx, GlassTheme::GlassCol(blended), rounding);

        float specAlpha = GlassTheme::g_highlightIntensity * hoverAnim;
        if (specAlpha > 0.001f && hovered)
        {
            float relX = ImClamp((io.MousePos.x - mn.x) / (mx.x - mn.x), 0.0f, 1.0f);
            float relY = ImClamp((io.MousePos.y - mn.y) / (mx.y - mn.y), 0.0f, 1.0f);

            float btnCx = (mn.x + mx.x) * 0.5f;
            float btnCy = (mn.y + mx.y) * 0.5f;
            float cursorX = mn.x + relX * (mx.x - mn.x);
            float cursorY = mn.y + relY * (mx.y - mn.y);

            const int rings = 14;
            float prevTarget = 0.0f;
            for (int si = rings; si >= 1; --si)
            {
                float frac = (float)si / (float)rings;
                float rcx = cursorX + (btnCx - cursorX) * frac;
                float rcy = cursorY + (btnCy - cursorY) * frac;
                float rhw = (mx.x - mn.x) * 0.5f * frac;
                float rhy = (mx.y - mn.y) * 0.5f * frac;

                ImVec2 rMn(ImMax(rcx - rhw, mn.x), ImMax(rcy - rhy, mn.y));
                ImVec2 rMx(ImMin(rcx + rhw, mx.x), ImMin(rcy + rhy, mx.y));
                if (rMn.x >= rMx.x || rMn.y >= rMx.y) continue;

                float target = specAlpha * (1.0f - frac * frac);
                float incr = target - prevTarget;
                int a = ImClamp((int)(incr * 255.0f), 0, 255);
                if (a < 1) { prevTarget = target; continue; }

                float rr = ImMin(rounding, ImMin(rMx.x - rMn.x, rMx.y - rMn.y) * 0.5f);
                dl->AddRectFilled(rMn, rMx, IM_COL32(255, 255, 255, a), rr);
                prevTarget = target;
            }
        }
        else
        {
            ImVec2 hlMax = ImVec2(mx.x, mn.y + (mx.y - mn.y) * 0.4f);
            dl->PushClipRect(mn, hlMax, true);
            int hlAlpha = 5 + (int)(5.0f * hoverAnim);
            dl->AddRectFilled(mn, mx, IM_COL32(255, 255, 255, hlAlpha), rounding);
            dl->PopClipRect();
        }

        float lineInset = rounding * 0.5f;
        int lineAlpha = 30 + (int)(20.0f * hoverAnim);
        dl->AddLine(
            ImVec2(mn.x + lineInset, mn.y + 1.0f),
            ImVec2(mx.x - lineInset, mn.y + 1.0f),
            IM_COL32(255, 255, 255, lineAlpha), 1.0f);

        int borderAlpha = (int)((GlassTheme::g_glassButtonBorder.w * 255.0f + 20.0f * hoverAnim) * disAlpha);
        dl->AddRect(mn, mx, IM_COL32(255, 255, 255, ImClamp(borderAlpha, 0, 255)), rounding, 0, 1.0f);

        ImVec2 textPos(
            mn.x + ((mx.x - mn.x) - textSize.x) * 0.5f,
            mn.y + ((mx.y - mn.y) - textSize.y) * 0.5f);
        int textAlpha = (int)(240.0f * disAlpha);
        dl->AddText(textPos, IM_COL32(255, 255, 255, textAlpha), label, labelDispEnd);

        return clicked;
    }

    // =========================================================================
    //  Toggle (migrated from GUI::GlassToggle)
    // =========================================================================
    bool Toggle(const char* label, bool* v)
    {
        ImGuiIO& io = ImGui::GetIO();
        ImDrawList* dl = ImGui::GetWindowDrawList();

        const float trackW = 52.0f;
        const float trackH = 28.0f;
        const float knobRadius = 11.0f;
        const float knobPad = 3.0f;
        const float trackRounding = trackH * 0.5f;

        ImVec2 pos = ImGui::GetCursorScreenPos();

        ImGui::PushID(label);
        ImGui::InvisibleButton("##toggle", ImVec2(trackW, trackH));
        bool clicked = ImGui::IsItemClicked();
        if (clicked)
            *v = !(*v);
        bool hovered = ImGui::IsItemHovered();
        ImGui::PopID();

        ImVec2 trackMin = pos;
        ImVec2 trackMax = ImVec2(pos.x + trackW, pos.y + trackH);

        ImGuiID id = ImGui::GetID(label);
        static ImGuiStorage storage;
        ImGuiID velKey = id + 100;
        float knobAnim = storage.GetFloat(id, *v ? 1.0f : 0.0f);
        float knobVel = storage.GetFloat(velKey, 0.0f);
        float target = *v ? 1.0f : 0.0f;
        float force = (target - knobAnim) * GlassTheme::g_springStiffness - knobVel * GlassTheme::g_springDamping;
        knobVel += force * io.DeltaTime;
        knobAnim += knobVel * io.DeltaTime;
        if (fabsf(knobAnim - target) < 0.001f && fabsf(knobVel) < 0.01f) {
            knobAnim = target;
            knobVel = 0.0f;
        }
        storage.SetFloat(id, knobAnim);
        storage.SetFloat(velKey, knobVel);

        dl->AddRectFilled(
            ImVec2(trackMin.x, trackMin.y + 2),
            ImVec2(trackMax.x, trackMax.y + 2),
            IM_COL32(0, 0, 0, 20), trackRounding);

        if (Internal::IsGlassEffect() && Internal::GetBlurredTexture() != ImTextureID_Invalid)
        {
            ImVec2 uv0(trackMin.x / io.DisplaySize.x, trackMin.y / io.DisplaySize.y);
            ImVec2 uv1(trackMax.x / io.DisplaySize.x, trackMax.y / io.DisplaySize.y);
            dl->AddImageRounded(Internal::GetBlurredTexture(), trackMin, trackMax, uv0, uv1,
                IM_COL32(255, 255, 255, (int)(GlassTheme::g_glassAlpha * 255.0f)), trackRounding);
        }

        ImVec4 trackCol;
        trackCol.x = GlassTheme::g_glassToggleTrack.x + (GlassTheme::g_glassToggleActive.x - GlassTheme::g_glassToggleTrack.x) * knobAnim;
        trackCol.y = GlassTheme::g_glassToggleTrack.y + (GlassTheme::g_glassToggleActive.y - GlassTheme::g_glassToggleTrack.y) * knobAnim;
        trackCol.z = GlassTheme::g_glassToggleTrack.z + (GlassTheme::g_glassToggleActive.z - GlassTheme::g_glassToggleTrack.z) * knobAnim;
        trackCol.w = GlassTheme::g_glassToggleTrack.w + (GlassTheme::g_glassToggleActive.w - GlassTheme::g_glassToggleTrack.w) * knobAnim;
        dl->AddRectFilled(trackMin, trackMax, GlassTheme::GlassCol(trackCol), trackRounding);

        dl->AddRect(trackMin, trackMax, IM_COL32(255, 255, 255, hovered ? 40 : 25), trackRounding, 0, 1.0f);

        float knobMinX = trackMin.x + knobPad + knobRadius;
        float knobMaxX = trackMax.x - knobPad - knobRadius;
        float knobX = knobMinX + (knobMaxX - knobMinX) * knobAnim;
        float knobY = trackMin.y + trackH * 0.5f;

        dl->AddCircleFilled(ImVec2(knobX, knobY + 1.5f), knobRadius, IM_COL32(0, 0, 0, 40));
        dl->AddCircleFilled(ImVec2(knobX, knobY), knobRadius, GlassTheme::GlassCol(GlassTheme::g_glassToggleKnob));

        dl->PushClipRect(ImVec2(knobX - knobRadius, knobY - knobRadius), ImVec2(knobX + knobRadius, knobY), true);
        dl->AddCircleFilled(ImVec2(knobX, knobY), knobRadius - 1.0f, IM_COL32(255, 255, 255, 30));
        dl->PopClipRect();

        dl->AddCircle(ImVec2(knobX, knobY), knobRadius, IM_COL32(0, 0, 0, 25), 0, 1.0f);

        ImGui::SameLine(0, 10.0f);
        ImGui::AlignTextToFramePadding();
        const char* tLabelEnd = FindLabelEnd(label);
        ImGui::TextUnformatted(label, tLabelEnd);

        return clicked;
    }

    // =========================================================================
    //  Checkbox (NEW - glass styled)
    // =========================================================================
    bool Checkbox(const char* label, bool* v)
    {
        ImGuiIO& io = ImGui::GetIO();
        ImDrawList* dl = ImGui::GetWindowDrawList();

        const float boxSize = 22.0f;
        const float rounding = 6.0f;

        ImVec2 pos = ImGui::GetCursorScreenPos();

        ImGui::PushID(label);
        ImGui::InvisibleButton("##chk", ImVec2(boxSize, boxSize));
        bool clicked = ImGui::IsItemClicked();
        if (clicked) *v = !(*v);
        bool hovered = ImGui::IsItemHovered();
        ImGui::PopID();

        ImGuiID id = ImGui::GetID(label);
        ImGuiStorage* storage = ImGui::GetStateStorage();
        float checkAnim = storage->GetFloat(id, *v ? 1.0f : 0.0f);
        float checkTarget = *v ? 1.0f : 0.0f;
        checkAnim += (checkTarget - checkAnim) * ImClamp(io.DeltaTime * GlassTheme::g_toggleAnimSpeed, 0.0f, 1.0f);
        storage->SetFloat(id, checkAnim);

        ImGuiID hoverKey = id + 1;
        float hoverAnim = storage->GetFloat(hoverKey, 0.0f);
        hoverAnim += ((hovered ? 1.0f : 0.0f) - hoverAnim) * ImClamp(io.DeltaTime * GlassTheme::g_hoverAnimSpeed, 0.0f, 1.0f);
        storage->SetFloat(hoverKey, hoverAnim);

        ImVec2 mn = pos;
        ImVec2 mx = ImVec2(pos.x + boxSize, pos.y + boxSize);

        dl->AddRectFilled(ImVec2(mn.x, mn.y + 1), ImVec2(mx.x, mx.y + 1), IM_COL32(0, 0, 0, 20), rounding);

        if (Internal::IsGlassEffect() && Internal::GetBlurredTexture() != ImTextureID_Invalid)
        {
            ImVec2 uv0(mn.x / io.DisplaySize.x, mn.y / io.DisplaySize.y);
            ImVec2 uv1(mx.x / io.DisplaySize.x, mx.y / io.DisplaySize.y);
            dl->AddImageRounded(Internal::GetBlurredTexture(), mn, mx, uv0, uv1,
                IM_COL32(255, 255, 255, (int)(GlassTheme::g_glassAlpha * 255.0f)), rounding);
        }

        float disAlpha = GetDisabledAlpha();

        ImVec4 bgCol = GlassTheme::g_glassCheckboxBg;
        bgCol.w += 0.05f * hoverAnim;
        ImVec4 accentFill(UIStyle::g_accent.x, UIStyle::g_accent.y, UIStyle::g_accent.z, 0.65f);
        ImVec4 fillCol;
        fillCol.x = bgCol.x + (accentFill.x - bgCol.x) * checkAnim;
        fillCol.y = bgCol.y + (accentFill.y - bgCol.y) * checkAnim;
        fillCol.z = bgCol.z + (accentFill.z - bgCol.z) * checkAnim;
        fillCol.w = (bgCol.w + (accentFill.w - bgCol.w) * checkAnim) * disAlpha;
        dl->AddRectFilled(mn, mx, GlassTheme::GlassCol(fillCol), rounding);

        int borderAlpha = (int)((GlassTheme::g_glassCheckboxBorder.w * 255.0f + 15.0f * hoverAnim) * disAlpha);
        dl->AddRect(mn, mx, IM_COL32(255, 255, 255, ImClamp(borderAlpha, 0, 255)), rounding, 0, 1.0f);

        if (checkAnim > 0.01f)
        {
            float pad = 5.0f;
            float cxm = mn.x + pad;
            float cym = mn.y + boxSize * 0.5f;
            float midX = mn.x + boxSize * 0.4f;
            float midY = mn.y + boxSize * 0.7f - pad * 0.5f;
            float endX = mx.x - pad;
            float endY = mn.y + pad + 2.0f;

            int alpha = (int)(checkAnim * 255.0f * disAlpha);
            dl->AddLine(ImVec2(cxm, cym), ImVec2(midX, midY), IM_COL32(255, 255, 255, alpha), 2.5f);
            dl->AddLine(ImVec2(midX, midY), ImVec2(endX, endY), IM_COL32(255, 255, 255, alpha), 2.5f);
        }

        ImGui::SameLine(0, 8.0f);
        ImGui::AlignTextToFramePadding();
        ImGui::TextUnformatted(label, FindLabelEnd(label));

        return clicked;
    }

    // =========================================================================
    //  RadioButton (NEW - glass styled)
    // =========================================================================
    bool RadioButton(const char* label, int* v, int v_button)
    {
        ImGuiIO& io = ImGui::GetIO();
        ImDrawList* dl = ImGui::GetWindowDrawList();

        const float radius = 11.0f;
        const float diameter = radius * 2.0f;

        ImVec2 pos = ImGui::GetCursorScreenPos();

        ImGui::PushID(label);
        ImGui::InvisibleButton("##radio", ImVec2(diameter, diameter));
        bool clicked = ImGui::IsItemClicked();
        if (clicked) *v = v_button;
        bool hovered = ImGui::IsItemHovered();
        ImGui::PopID();

        bool selected = (*v == v_button);

        ImGuiID id = ImGui::GetID(label);
        ImGuiStorage* storage = ImGui::GetStateStorage();
        float selAnim = storage->GetFloat(id, selected ? 1.0f : 0.0f);
        float selTarget = selected ? 1.0f : 0.0f;
        selAnim += (selTarget - selAnim) * ImClamp(io.DeltaTime * GlassTheme::g_toggleAnimSpeed, 0.0f, 1.0f);
        storage->SetFloat(id, selAnim);

        ImGuiID hoverKey = id + 1;
        float hoverAnim = storage->GetFloat(hoverKey, 0.0f);
        hoverAnim += ((hovered ? 1.0f : 0.0f) - hoverAnim) * ImClamp(io.DeltaTime * GlassTheme::g_hoverAnimSpeed, 0.0f, 1.0f);
        storage->SetFloat(hoverKey, hoverAnim);

        float centerX = pos.x + radius;
        float centerY = pos.y + radius;

        dl->AddCircleFilled(ImVec2(centerX, centerY + 1.0f), radius, IM_COL32(0, 0, 0, 20));

        if (Internal::IsGlassEffect() && Internal::GetBlurredTexture() != ImTextureID_Invalid)
        {
            ImVec2 mn(pos.x, pos.y);
            ImVec2 mx(pos.x + diameter, pos.y + diameter);
            ImVec2 uv0(mn.x / io.DisplaySize.x, mn.y / io.DisplaySize.y);
            ImVec2 uv1(mx.x / io.DisplaySize.x, mx.y / io.DisplaySize.y);
            dl->AddImageRounded(Internal::GetBlurredTexture(), mn, mx, uv0, uv1,
                IM_COL32(255, 255, 255, (int)(GlassTheme::g_glassAlpha * 255.0f)), radius);
        }

        ImVec4 bgCol = GlassTheme::g_glassRadioBg;
        bgCol.w += 0.04f * hoverAnim;
        dl->AddCircleFilled(ImVec2(centerX, centerY), radius, GlassTheme::GlassCol(bgCol));

        int borderAlpha = (int)(GlassTheme::g_glassRadioBorder.w * 255.0f + 15.0f * hoverAnim);
        dl->AddCircle(ImVec2(centerX, centerY), radius, IM_COL32(255, 255, 255, ImClamp(borderAlpha, 0, 255)), 0, 1.0f);

        float disAlpha = GetDisabledAlpha();

        if (selAnim > 0.01f)
        {
            float dotRadius = 5.0f * selAnim;
            int dotAlpha = (int)(selAnim * 255.0f * disAlpha);
            dl->AddCircleFilled(ImVec2(centerX, centerY), dotRadius, AccentCol(dotAlpha));
        }

        ImGui::SameLine(0, 8.0f);
        ImGui::AlignTextToFramePadding();
        ImGui::TextUnformatted(label, FindLabelEnd(label));

        return clicked;
    }

    // =========================================================================
    //  SliderFloat (NEW - glass styled)
    // =========================================================================
    bool SliderFloat(const char* label, float* v, float v_min, float v_max, const char* format)
    {
        ImGuiIO& io = ImGui::GetIO();
        ImDrawList* dl = ImGui::GetWindowDrawList();

        const float trackH = 8.0f;
        const float knobRadius = 10.0f;
        const float totalH = knobRadius * 2.0f + 4.0f;
        float sliderW = ImGui::CalcItemWidth();

        ImVec2 pos = ImGui::GetCursorScreenPos();

        ImGui::PushID(label);
        ImGui::InvisibleButton("##slider", ImVec2(sliderW, totalH));
        ImGuiID id = ImGui::GetID("##slider");
        bool hovered = ImGui::IsItemHovered();
        bool active = ImGui::IsItemActive();

        if (active)
        {
            float t = ImClamp((io.MousePos.x - pos.x - knobRadius) / (sliderW - knobRadius * 2.0f), 0.0f, 1.0f);
            *v = v_min + t * (v_max - v_min);
        }
        ImGui::PopID();

        ImGuiStorage* storage = ImGui::GetStateStorage();
        ImGuiID hoverKey = id + 1;
        float hoverAnim = storage->GetFloat(hoverKey, 0.0f);
        hoverAnim += (((hovered || active) ? 1.0f : 0.0f) - hoverAnim) * ImClamp(io.DeltaTime * GlassTheme::g_hoverAnimSpeed, 0.0f, 1.0f);
        storage->SetFloat(hoverKey, hoverAnim);

        float frac = ImClamp((*v - v_min) / (v_max - v_min), 0.0f, 1.0f);
        float trackRounding = trackH * 0.5f;

        float trackY = pos.y + (totalH - trackH) * 0.5f;
        ImVec2 trackMin(pos.x + knobRadius, trackY);
        ImVec2 trackMax(pos.x + sliderW - knobRadius, trackY + trackH);

        dl->AddRectFilled(ImVec2(trackMin.x, trackMin.y + 1), ImVec2(trackMax.x, trackMax.y + 1), IM_COL32(0, 0, 0, 15), trackRounding);

        if (Internal::IsGlassEffect() && Internal::GetBlurredTexture() != ImTextureID_Invalid)
        {
            ImVec2 uv0(trackMin.x / io.DisplaySize.x, trackMin.y / io.DisplaySize.y);
            ImVec2 uv1(trackMax.x / io.DisplaySize.x, trackMax.y / io.DisplaySize.y);
            dl->AddImageRounded(Internal::GetBlurredTexture(), trackMin, trackMax, uv0, uv1,
                IM_COL32(255, 255, 255, (int)(GlassTheme::g_glassAlpha * 255.0f * 0.7f)), trackRounding);
        }

        dl->AddRectFilled(trackMin, trackMax, GlassTheme::GlassCol(GlassTheme::g_glassSliderTrack), trackRounding);

        float fillX = trackMin.x + (trackMax.x - trackMin.x) * frac;
        if (frac > 0.0f)
        {
            ImVec2 fillMax(fillX, trackMax.y);
            dl->AddRectFilled(trackMin, fillMax, AccentCol((int)(180.0f * GetDisabledAlpha())), trackRounding);
        }

        dl->AddRect(trackMin, trackMax, IM_COL32(255, 255, 255, 15), trackRounding, 0, 1.0f);

        float knobX = trackMin.x + (trackMax.x - trackMin.x) * frac;
        float knobY = pos.y + totalH * 0.5f;
        float knobR = knobRadius + 1.5f * hoverAnim;

        dl->AddCircleFilled(ImVec2(knobX, knobY + 1.5f), knobR, IM_COL32(0, 0, 0, 35));
        dl->AddCircleFilled(ImVec2(knobX, knobY), knobR, GlassTheme::GlassCol(GlassTheme::g_glassSliderKnob));

        dl->PushClipRect(ImVec2(knobX - knobR, knobY - knobR), ImVec2(knobX + knobR, knobY), true);
        dl->AddCircleFilled(ImVec2(knobX, knobY), knobR - 1.0f, IM_COL32(255, 255, 255, 25));
        dl->PopClipRect();

        int borderAlpha = (int)(GlassTheme::g_glassSliderBorder.w * 255.0f + 15.0f * hoverAnim);
        dl->AddCircle(ImVec2(knobX, knobY), knobR, IM_COL32(0, 0, 0, ImClamp(borderAlpha, 0, 255)), 0, 1.0f);

        char valueBuf[64];
        snprintf(valueBuf, sizeof(valueBuf), format, *v);
        ImVec2 valueSize = ImGui::CalcTextSize(valueBuf);
        float valueX = pos.x + sliderW + 8.0f;
        float valueY = pos.y + (totalH - valueSize.y) * 0.5f;

        ImGui::SameLine(0, 8.0f);
        ImGui::AlignTextToFramePadding();
        ImGui::Text("%s", valueBuf);

        const char* slLabelEnd = FindLabelEnd(label);
        if (slLabelEnd != label)
        {
            ImGui::SameLine(0, 8.0f);
            ImGui::TextUnformatted(label, slLabelEnd);
        }

        return active;
    }

    // =========================================================================
    //  SliderInt (NEW - delegates to SliderFloat)
    // =========================================================================
    bool SliderInt(const char* label, int* v, int v_min, int v_max, const char* format)
    {
        float fv = (float)*v;
        bool changed = SliderFloat(label, &fv, (float)v_min, (float)v_max, format);
        *v = (int)fv;
        return changed;
    }

    // =========================================================================
    //  ProgressBar (migrated from GUI::GlassProgressBar)
    // =========================================================================
    void ProgressBar(float fraction, const ImVec2& size, const char* overlay)
    {
        ImGuiIO& io = ImGui::GetIO();
        ImDrawList* dl = ImGui::GetWindowDrawList();

        ImVec2 pos = ImGui::GetCursorScreenPos();
        float barW = (size.x > 0) ? size.x : ImGui::GetContentRegionAvail().x;
        float barH = (size.y > 0) ? size.y : ImGui::GetFrameHeight();
        float rounding = barH * 0.5f;

        ImGui::Dummy(ImVec2(barW, barH));

        ImVec2 mn = pos;
        ImVec2 mx = ImVec2(pos.x + barW, pos.y + barH);

        dl->AddRectFilled(
            ImVec2(mn.x, mn.y + 2),
            ImVec2(mx.x, mx.y + 2),
            IM_COL32(0, 0, 0, 20), rounding);

        if (Internal::IsGlassEffect() && Internal::GetBlurredTexture() != ImTextureID_Invalid)
        {
            ImVec2 uv0(mn.x / io.DisplaySize.x, mn.y / io.DisplaySize.y);
            ImVec2 uv1(mx.x / io.DisplaySize.x, mx.y / io.DisplaySize.y);
            dl->AddImageRounded(Internal::GetBlurredTexture(), mn, mx, uv0, uv1,
                IM_COL32(255, 255, 255, (int)(GlassTheme::g_glassAlpha * 255.0f)), rounding);
        }

        dl->AddRectFilled(mn, mx, GlassTheme::GlassCol(GlassTheme::g_glassBg), rounding);
        dl->AddRect(mn, mx, IM_COL32(255, 255, 255, 20), rounding, 0, 1.0f);

        ImGuiID progId = ImGui::GetID(overlay ? overlay : "##prog");
        ImGuiStorage* progStorage = ImGui::GetStateStorage();
        float animFrac = progStorage->GetFloat(progId, fraction);
        float fracTarget = ImClamp(fraction, 0.0f, 1.0f);
        animFrac += (fracTarget - animFrac) * ImClamp(io.DeltaTime * 8.0f, 0.0f, 1.0f);
        progStorage->SetFloat(progId, animFrac);
        float frac = animFrac;

        if (frac > 0.0f)
        {
            float fillW = barW * frac;
            if (fillW < rounding * 2.0f) fillW = rounding * 2.0f;
            ImVec2 fillMax = ImVec2(mn.x + fillW, mx.y);

            if (Internal::IsGlassEffect() && Internal::GetBlurredTexture() != ImTextureID_Invalid)
            {
                ImVec2 fuv0(mn.x / io.DisplaySize.x, mn.y / io.DisplaySize.y);
                ImVec2 fuv1(fillMax.x / io.DisplaySize.x, fillMax.y / io.DisplaySize.y);
                dl->AddImageRounded(Internal::GetBlurredTexture(), mn, fillMax, fuv0, fuv1,
                    IM_COL32(255, 255, 255, (int)(GlassTheme::g_glassAlpha * 255.0f * 1.2f)), rounding);
            }

            ImU32 accentCol = IM_COL32(
                (int)(UIStyle::g_accent.x * 255),
                (int)(UIStyle::g_accent.y * 255),
                (int)(UIStyle::g_accent.z * 255),
                160);
            dl->AddRectFilled(mn, fillMax, accentCol, rounding);

            ImVec2 fillHlMax = ImVec2(fillMax.x, mn.y + barH * 0.4f);
            dl->PushClipRect(mn, fillHlMax, true);
            dl->AddRectFilled(mn, fillMax, IM_COL32(255, 255, 255, 20), rounding);
            dl->PopClipRect();

            float lineInset = rounding * 0.5f;
            dl->AddLine(
                ImVec2(mn.x + lineInset, mn.y + 1.0f),
                ImVec2(mn.x + fillW - lineInset, mn.y + 1.0f),
                IM_COL32(255, 255, 255, 30), 1.0f);
        }

        if (overlay && overlay[0])
        {
            ImVec2 textSize = ImGui::CalcTextSize(overlay);
            ImVec2 textPos(
                mn.x + (barW - textSize.x) * 0.5f,
                mn.y + (barH - textSize.y) * 0.5f);
            dl->AddText(textPos, IM_COL32(255, 255, 255, 230), overlay);
        }
    }

    // =========================================================================
    //  TabBar (migrated from DrawFloatingGlassTabBar)
    // =========================================================================
    void TabBar(int* activeTab, const char* tabLabels[], int tabCount)
    {
        ImGuiIO& io = ImGui::GetIO();
        ImDrawList* dl = ImGui::GetWindowDrawList();

        const float tabPadX = 22.0f;
        const float tabH = 36.0f;
        const float tabGap = 2.0f;
        const float barPadX = 6.0f;
        const float barPadY = 4.0f;
        const float indicatorH = 2.5f;

        float totalTabsW = 0.0f;
        for (int i = 0; i < tabCount; ++i)
        {
            ImVec2 ts = ImGui::CalcTextSize(tabLabels[i]);
            totalTabsW += ts.x + tabPadX * 2.0f;
            if (i < tabCount - 1) totalTabsW += tabGap;
        }
        float barW = totalTabsW + barPadX * 2.0f;
        float barH = tabH + barPadY * 2.0f;
        float barRounding = barH * 0.5f;

        float contentW = ImGui::GetContentRegionAvail().x;
        float barX = ImGui::GetCursorScreenPos().x + (contentW - barW) * 0.5f;
        float barY = ImGui::GetCursorScreenPos().y;

        ImVec2 barMin(barX, barY);
        ImVec2 barMax(barX + barW, barY + barH);

        for (int i = 3; i >= 1; --i)
        {
            float f = (float)i;
            float spread = f * 2.0f;
            dl->AddRectFilled(
                ImVec2(barMin.x - spread, barMin.y + f * 1.5f),
                ImVec2(barMax.x + spread, barMax.y + f * 2.0f),
                IM_COL32(0, 0, 0, (int)(8.0f * f)),
                barRounding + f);
        }

        if (Internal::IsGlassEffect() && Internal::GetBlurredTexture() != ImTextureID_Invalid)
        {
            ImVec2 uv0(barMin.x / io.DisplaySize.x, barMin.y / io.DisplaySize.y);
            ImVec2 uv1(barMax.x / io.DisplaySize.x, barMax.y / io.DisplaySize.y);
            dl->AddImageRounded(Internal::GetBlurredTexture(), barMin, barMax, uv0, uv1,
                IM_COL32(255, 255, 255, (int)(GlassTheme::g_glassAlpha * 255.0f)), barRounding);
        }

        dl->AddRectFilled(barMin, barMax, IM_COL32(255, 255, 255, 12), barRounding);
        dl->AddRect(barMin, barMax, IM_COL32(255, 255, 255, 14), barRounding, 0, 1.0f);

        // Top inset highlight
        float hlInset = barRounding * 0.4f;
        dl->AddLine(
            ImVec2(barMin.x + hlInset, barMin.y + 1.5f),
            ImVec2(barMax.x - hlInset, barMin.y + 1.5f),
            IM_COL32(255, 255, 255, (int)(GlassTheme::g_highlightIntensity * 60.0f)), 1.0f);

        static float animPillX = -1.0f;
        static float animPillW = 0.0f;

        float cursorX = barMin.x + barPadX;
        float tabY = barMin.y + barPadY;
        ImU32 accentU32 = ImGui::ColorConvertFloat4ToU32(UIStyle::g_accent);

        float targetPillX = cursorX;
        float targetPillW = 0.0f;
        {
            float scanX = cursorX;
            for (int i = 0; i < tabCount; ++i)
            {
                ImVec2 ts = ImGui::CalcTextSize(tabLabels[i]);
                float btnW = ts.x + tabPadX * 2.0f;
                if (i == *activeTab) {
                    targetPillX = scanX;
                    targetPillW = btnW;
                    break;
                }
                scanX += btnW + tabGap;
            }
        }

        float animSpeed = ImClamp(io.DeltaTime * GlassTheme::g_tabAnimSpeed, 0.0f, 1.0f);
        if (animPillX < 0.0f) {
            animPillX = targetPillX;
            animPillW = targetPillW;
        } else {
            animPillX += (targetPillX - animPillX) * animSpeed;
            animPillW += (targetPillW - animPillW) * animSpeed;
        }

        {
            float tabRoundingPill = tabH * 0.5f;
            ImVec2 pillMin(animPillX, tabY);
            ImVec2 pillMax(animPillX + animPillW, tabY + tabH);

            dl->AddRectFilled(pillMin, pillMax, GlassTheme::GlassCol(GlassTheme::g_glassTabActive), tabRoundingPill);

            ImVec2 pillHlMax(pillMax.x, pillMin.y + tabH * 0.4f);
            dl->PushClipRect(pillMin, pillHlMax, true);
            dl->AddRectFilled(pillMin, pillMax, IM_COL32(255, 255, 255, 10), tabRoundingPill);
            dl->PopClipRect();

            float underY = pillMax.y - indicatorH - 2.0f;
            float underInset = tabPadX * 0.5f;
            dl->AddRectFilled(
                ImVec2(pillMin.x + underInset, underY),
                ImVec2(pillMax.x - underInset, underY + indicatorH),
                accentU32, indicatorH * 0.5f);
        }

        for (int i = 0; i < tabCount; ++i)
        {
            ImVec2 textSize = ImGui::CalcTextSize(tabLabels[i]);
            float btnW = textSize.x + tabPadX * 2.0f;
            float tabRounding = tabH * 0.5f;

            ImVec2 tabMin(cursorX, tabY);
            ImVec2 tabMax(cursorX + btnW, tabY + tabH);

            ImGui::SetCursorScreenPos(tabMin);
            char btnId[32];
            snprintf(btnId, sizeof(btnId), "##gtab%d", i);
            ImGui::InvisibleButton(btnId, ImVec2(btnW, tabH));
            bool tabHovered = ImGui::IsItemHovered();

            if (ImGui::IsItemClicked())
                *activeTab = i;

            if (tabHovered && *activeTab != i)
                dl->AddRectFilled(tabMin, tabMax, GlassTheme::GlassCol(GlassTheme::g_glassTabHover), tabRounding);

            ImU32 textCol;
            if (*activeTab == i)
                textCol = accentU32;
            else if (tabHovered)
                textCol = IM_COL32(220, 220, 225, 255);
            else
                textCol = IM_COL32(130, 130, 138, 255);

            ImVec2 textPos(
                tabMin.x + (btnW - textSize.x) * 0.5f,
                tabMin.y + (tabH - textSize.y) * 0.5f);
            dl->AddText(textPos, textCol, tabLabels[i]);

            cursorX += btnW + tabGap;
        }

        ImGui::SetCursorScreenPos(ImVec2(barMin.x, barMax.y + 8.0f));
    }

    // =========================================================================
    //  Glass panel background (shared by popup/modal)
    // =========================================================================
    static void DrawGlassPanel(ImDrawList* dl, ImVec2 mn, ImVec2 mx, float rounding)
    {
        ImGuiIO& io = ImGui::GetIO();

        for (int i = 4; i >= 1; --i)
        {
            float f = (float)i;
            float spread = f * 2.0f;
            float normI = f / 4.0f;
            int alpha = (int)(0.14f * 255.0f * normI * normI);
            dl->AddRectFilled(
                ImVec2(mn.x - spread, mn.y + f * 1.0f),
                ImVec2(mx.x + spread, mx.y + f * 1.5f),
                IM_COL32(0, 0, 0, alpha),
                rounding + spread);
        }

        if (Internal::IsGlassEffect() && Internal::GetBlurredTexture() != ImTextureID_Invalid)
        {
            ImVec2 uv0(mn.x / io.DisplaySize.x, mn.y / io.DisplaySize.y);
            ImVec2 uv1(mx.x / io.DisplaySize.x, mx.y / io.DisplaySize.y);
            dl->AddImageRounded(Internal::GetBlurredTexture(), mn, mx, uv0, uv1,
                IM_COL32(255, 255, 255, (int)(GlassTheme::g_glassAlpha * 255.0f)), rounding);
        }

        dl->AddRectFilled(mn, mx, IM_COL32(255, 255, 255, 8), rounding);

        int bAlpha = ImClamp((int)(GlassTheme::g_borderAlpha * 255.0f), 0, 255);
        dl->AddRect(mn, mx, IM_COL32(255, 255, 255, bAlpha), rounding, 0, 1.0f);

        float lineInset = rounding * 0.5f;
        dl->AddLine(
            ImVec2(mn.x + lineInset, mn.y + 1.0f),
            ImVec2(mx.x - lineInset, mn.y + 1.0f),
            IM_COL32(255, 255, 255, 18), 1.0f);
    }

    // =========================================================================
    //  Popup / Modal (glass-styled)
    // =========================================================================
    static int s_glassPopupDepth = 0;

    static void PushGlassPopupStyle()
    {
        ImGui::PushStyleColor(ImGuiCol_PopupBg, ImVec4(0, 0, 0, 0));
        ImGui::PushStyleColor(ImGuiCol_Border, ImVec4(0, 0, 0, 0));
        ImGui::PushStyleVar(ImGuiStyleVar_PopupRounding, GlassTheme::g_glassRounding);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(20, 16));
    }

    static void PopGlassPopupStyle()
    {
        ImGui::PopStyleVar(2);
        ImGui::PopStyleColor(2);
    }

    static void DrawPopupGlass()
    {
        ImVec2 wPos = ImGui::GetWindowPos();
        ImVec2 wSize = ImGui::GetWindowSize();
        ImDrawList* dl = ImGui::GetWindowDrawList();
        DrawGlassPanel(dl, wPos, ImVec2(wPos.x + wSize.x, wPos.y + wSize.y),
                        GlassTheme::g_glassRounding);
    }

    bool BeginPopup(const char* str_id, ImGuiWindowFlags flags)
    {
        PushGlassPopupStyle();
        bool open = ImGui::BeginPopup(str_id, flags);
        if (open)
        {
            DrawPopupGlass();
            s_glassPopupDepth++;
        }
        else
        {
            PopGlassPopupStyle();
        }
        return open;
    }

    bool BeginPopupModal(const char* name, bool* p_open, ImGuiWindowFlags flags)
    {
        PushGlassPopupStyle();
        bool open = ImGui::BeginPopupModal(name, p_open, flags);
        if (open)
        {
            DrawPopupGlass();
            s_glassPopupDepth++;
        }
        else
        {
            PopGlassPopupStyle();
        }
        return open;
    }

    bool BeginPopupContextItem(const char* str_id, ImGuiPopupFlags popup_flags)
    {
        PushGlassPopupStyle();
        bool open = ImGui::BeginPopupContextItem(str_id, popup_flags);
        if (open)
        {
            DrawPopupGlass();
            s_glassPopupDepth++;
        }
        else
        {
            PopGlassPopupStyle();
        }
        return open;
    }

    void EndPopup()
    {
        ImGui::EndPopup();
        if (s_glassPopupDepth > 0)
        {
            s_glassPopupDepth--;
            PopGlassPopupStyle();
        }
    }
}
