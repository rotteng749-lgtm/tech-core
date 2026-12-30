#pragma once
#include "imgui/imgui.h"
#include "imgui/imgui_internal.h"
#include "ui_theme.h"
#include "ui_style.h"
#include <cstdarg>
#include <cfloat>

namespace GlassUI
{
    namespace Internal
    {
        bool  IsGlassEffect();
        ImTextureID GetBlurredTexture();
    }

    // --- Fully custom-drawn glass widgets (implemented in glass_widgets.cpp) ---
    bool Button(const char* label, const ImVec2& size = ImVec2(0, 0));
    bool Toggle(const char* label, bool* v);
    bool Checkbox(const char* label, bool* v);
    bool RadioButton(const char* label, int* v, int v_button);
    bool SliderFloat(const char* label, float* v, float v_min, float v_max, const char* format = "%.3f");
    bool SliderInt(const char* label, int* v, int v_min, int v_max, const char* format = "%d");
    void ProgressBar(float fraction, const ImVec2& size = ImVec2(-FLT_MIN, 0), const char* overlay = nullptr);
    void TabBar(int* activeTab, const char* labels[], int count);

    // --- Glass frame style helpers ---
    inline void PushGlassFrameStyle()
    {
        ImGui::PushStyleColor(ImGuiCol_FrameBg, GlassTheme::g_glassFrameBg);
        ImGui::PushStyleColor(ImGuiCol_FrameBgHovered, GlassTheme::g_glassFrameHover);
        ImGui::PushStyleColor(ImGuiCol_FrameBgActive, GlassTheme::g_glassFrameActive);
        ImGui::PushStyleColor(ImGuiCol_Border, GlassTheme::g_glassFrameBorder);
        ImGui::PushStyleVar(ImGuiStyleVar_FrameBorderSize, 1.0f);
    }

    inline void PopGlassFrameStyle()
    {
        ImGui::PopStyleVar(1);
        ImGui::PopStyleColor(4);
    }

    // =========================================================================
    //  TEXT WRAPPERS
    // =========================================================================

    inline void Text(const char* fmt, ...)
    {
        va_list args;
        va_start(args, fmt);
        ImGui::TextV(fmt, args);
        va_end(args);
    }

    inline void TextDisabled(const char* fmt, ...)
    {
        va_list args;
        va_start(args, fmt);
        ImGui::TextDisabledV(fmt, args);
        va_end(args);
    }

    inline void TextColored(const ImVec4& col, const char* fmt, ...)
    {
        va_list args;
        va_start(args, fmt);
        ImGui::TextColoredV(col, fmt, args);
        va_end(args);
    }

    inline void TextWrapped(const char* fmt, ...)
    {
        va_list args;
        va_start(args, fmt);
        ImGui::TextWrappedV(fmt, args);
        va_end(args);
    }

    inline void BulletText(const char* fmt, ...)
    {
        va_list args;
        va_start(args, fmt);
        ImGui::BulletTextV(fmt, args);
        va_end(args);
    }

    inline void LabelText(const char* label, const char* fmt, ...)
    {
        va_list args;
        va_start(args, fmt);
        ImGui::LabelTextV(label, fmt, args);
        va_end(args);
    }

    inline void SeparatorText(const char* label)
    {
        ImGui::SeparatorText(label);
    }

    inline void TextUnformatted(const char* text, const char* text_end = nullptr)
    {
        ImGui::TextUnformatted(text, text_end);
    }

    // =========================================================================
    //  INPUT FIELD WRAPPERS (with glass frame styling)
    // =========================================================================

    inline bool InputText(const char* label, char* buf, size_t buf_size, ImGuiInputTextFlags flags = 0, ImGuiInputTextCallback callback = nullptr, void* user_data = nullptr)
    {
        PushGlassFrameStyle();
        bool r = ImGui::InputText(label, buf, buf_size, flags, callback, user_data);
        PopGlassFrameStyle();
        return r;
    }

    inline bool InputTextWithHint(const char* label, const char* hint, char* buf, size_t buf_size, ImGuiInputTextFlags flags = 0, ImGuiInputTextCallback callback = nullptr, void* user_data = nullptr)
    {
        PushGlassFrameStyle();
        bool r = ImGui::InputTextWithHint(label, hint, buf, buf_size, flags, callback, user_data);
        PopGlassFrameStyle();
        return r;
    }

    inline bool InputTextMultiline(const char* label, char* buf, size_t buf_size, const ImVec2& size = ImVec2(0, 0), ImGuiInputTextFlags flags = 0, ImGuiInputTextCallback callback = nullptr, void* user_data = nullptr)
    {
        PushGlassFrameStyle();
        bool r = ImGui::InputTextMultiline(label, buf, buf_size, size, flags, callback, user_data);
        PopGlassFrameStyle();
        return r;
    }

    inline bool InputInt(const char* label, int* v, int step = 1, int step_fast = 100, ImGuiInputTextFlags flags = 0)
    {
        PushGlassFrameStyle();
        bool r = ImGui::InputInt(label, v, step, step_fast, flags);
        PopGlassFrameStyle();
        return r;
    }

    inline bool InputFloat(const char* label, float* v, float step = 0.0f, float step_fast = 0.0f, const char* format = "%.3f", ImGuiInputTextFlags flags = 0)
    {
        PushGlassFrameStyle();
        bool r = ImGui::InputFloat(label, v, step, step_fast, format, flags);
        PopGlassFrameStyle();
        return r;
    }

    inline bool InputDouble(const char* label, double* v, double step = 0.0, double step_fast = 0.0, const char* format = "%.6f", ImGuiInputTextFlags flags = 0)
    {
        PushGlassFrameStyle();
        bool r = ImGui::InputDouble(label, v, step, step_fast, format, flags);
        PopGlassFrameStyle();
        return r;
    }

    inline bool InputFloat3(const char* label, float v[3], const char* format = "%.3f", ImGuiInputTextFlags flags = 0)
    {
        PushGlassFrameStyle();
        bool r = ImGui::InputFloat3(label, v, format, flags);
        PopGlassFrameStyle();
        return r;
    }

    inline bool InputScalar(const char* label, ImGuiDataType data_type, void* p_data, const void* p_step = nullptr, const void* p_step_fast = nullptr, const char* format = nullptr, ImGuiInputTextFlags flags = 0)
    {
        PushGlassFrameStyle();
        bool r = ImGui::InputScalar(label, data_type, p_data, p_step, p_step_fast, format, flags);
        PopGlassFrameStyle();
        return r;
    }

    // =========================================================================
    //  DRAG WRAPPERS (with glass frame styling)
    // =========================================================================

    inline bool DragFloat(const char* label, float* v, float v_speed = 1.0f, float v_min = 0.0f, float v_max = 0.0f, const char* format = "%.3f", ImGuiSliderFlags flags = 0)
    {
        PushGlassFrameStyle();
        bool r = ImGui::DragFloat(label, v, v_speed, v_min, v_max, format, flags);
        PopGlassFrameStyle();
        return r;
    }

    inline bool DragInt(const char* label, int* v, float v_speed = 1.0f, int v_min = 0, int v_max = 0, const char* format = "%d", ImGuiSliderFlags flags = 0)
    {
        PushGlassFrameStyle();
        bool r = ImGui::DragInt(label, v, v_speed, v_min, v_max, format, flags);
        PopGlassFrameStyle();
        return r;
    }

    inline bool DragFloatRange2(const char* label, float* v_current_min, float* v_current_max, float v_speed = 1.0f, float v_min = 0.0f, float v_max = 0.0f, const char* format = "%.3f", const char* format_max = nullptr, ImGuiSliderFlags flags = 0)
    {
        PushGlassFrameStyle();
        bool r = ImGui::DragFloatRange2(label, v_current_min, v_current_max, v_speed, v_min, v_max, format, format_max, flags);
        PopGlassFrameStyle();
        return r;
    }

    inline bool DragScalar(const char* label, ImGuiDataType data_type, void* p_data, float v_speed = 1.0f, const void* p_min = nullptr, const void* p_max = nullptr, const char* format = nullptr, ImGuiSliderFlags flags = 0)
    {
        PushGlassFrameStyle();
        bool r = ImGui::DragScalar(label, data_type, p_data, v_speed, p_min, p_max, format, flags);
        PopGlassFrameStyle();
        return r;
    }

    // =========================================================================
    //  EXTRA SLIDER WRAPPERS (with glass frame styling)
    // =========================================================================

    inline bool SliderAngle(const char* label, float* v_rad, float v_degrees_min = -360.0f, float v_degrees_max = +360.0f, const char* format = "%.0f deg", ImGuiSliderFlags flags = 0)
    {
        PushGlassFrameStyle();
        bool r = ImGui::SliderAngle(label, v_rad, v_degrees_min, v_degrees_max, format, flags);
        PopGlassFrameStyle();
        return r;
    }

    inline bool VSliderFloat(const char* label, const ImVec2& size, float* v, float v_min, float v_max, const char* format = "%.3f", ImGuiSliderFlags flags = 0)
    {
        PushGlassFrameStyle();
        bool r = ImGui::VSliderFloat(label, size, v, v_min, v_max, format, flags);
        PopGlassFrameStyle();
        return r;
    }

    inline bool SliderScalar(const char* label, ImGuiDataType data_type, void* p_data, const void* p_min, const void* p_max, const char* format = nullptr, ImGuiSliderFlags flags = 0)
    {
        PushGlassFrameStyle();
        bool r = ImGui::SliderScalar(label, data_type, p_data, p_min, p_max, format, flags);
        PopGlassFrameStyle();
        return r;
    }

    // =========================================================================
    //  COMBO / LISTBOX WRAPPERS (with glass frame styling)
    // =========================================================================

    inline bool Combo(const char* label, int* current_item, const char* const items[], int items_count, int popup_max_height_in_items = -1)
    {
        PushGlassFrameStyle();
        bool r = ImGui::Combo(label, current_item, items, items_count, popup_max_height_in_items);
        PopGlassFrameStyle();
        return r;
    }

    inline bool BeginCombo(const char* label, const char* preview_value, ImGuiComboFlags flags = 0)
    {
        PushGlassFrameStyle();
        bool r = ImGui::BeginCombo(label, preview_value, flags);
        if (!r) PopGlassFrameStyle();
        return r;
    }

    inline void EndCombo()
    {
        ImGui::EndCombo();
        PopGlassFrameStyle();
    }

    inline bool ListBox(const char* label, int* current_item, const char* const items[], int items_count, int height_in_items = -1)
    {
        PushGlassFrameStyle();
        bool r = ImGui::ListBox(label, current_item, items, items_count, height_in_items);
        PopGlassFrameStyle();
        return r;
    }

    inline bool BeginListBox(const char* label, const ImVec2& size = ImVec2(0, 0))
    {
        PushGlassFrameStyle();
        bool r = ImGui::BeginListBox(label, size);
        if (!r) PopGlassFrameStyle();
        return r;
    }

    inline void EndListBox()
    {
        ImGui::EndListBox();
        PopGlassFrameStyle();
    }

    // =========================================================================
    //  COLOR WRAPPERS (with glass frame styling)
    // =========================================================================

    inline bool ColorEdit3(const char* label, float col[3], ImGuiColorEditFlags flags = 0)
    {
        PushGlassFrameStyle();
        bool r = ImGui::ColorEdit3(label, col, flags);
        PopGlassFrameStyle();
        return r;
    }

    inline bool ColorEdit4(const char* label, float col[4], ImGuiColorEditFlags flags = 0)
    {
        PushGlassFrameStyle();
        bool r = ImGui::ColorEdit4(label, col, flags);
        PopGlassFrameStyle();
        return r;
    }

    inline bool ColorPicker3(const char* label, float col[3], ImGuiColorEditFlags flags = 0)
    {
        PushGlassFrameStyle();
        bool r = ImGui::ColorPicker3(label, col, flags);
        PopGlassFrameStyle();
        return r;
    }

    inline bool ColorButton(const char* desc_id, const ImVec4& col, ImGuiColorEditFlags flags = 0, const ImVec2& size = ImVec2(0, 0))
    {
        return ImGui::ColorButton(desc_id, col, flags, size);
    }

    // =========================================================================
    //  TREE / COLLAPSING HEADER WRAPPERS
    // =========================================================================

    inline bool TreeNode(const char* label)
    {
        return ImGui::TreeNode(label);
    }

    inline bool TreeNode(const char* str_id, const char* fmt, ...)
    {
        va_list args;
        va_start(args, fmt);
        bool r = ImGui::TreeNodeV(str_id, fmt, args);
        va_end(args);
        return r;
    }

    inline void TreePop()
    {
        ImGui::TreePop();
    }

    inline bool CollapsingHeader(const char* label, ImGuiTreeNodeFlags flags = 0)
    {
        return ImGui::CollapsingHeader(label, flags);
    }

    // =========================================================================
    //  SELECTABLE WRAPPER
    // =========================================================================

    inline bool Selectable(const char* label, bool selected = false, ImGuiSelectableFlags flags = 0, const ImVec2& size = ImVec2(0, 0))
    {
        return ImGui::Selectable(label, selected, flags, size);
    }

    inline bool Selectable(const char* label, bool* p_selected, ImGuiSelectableFlags flags = 0, const ImVec2& size = ImVec2(0, 0))
    {
        return ImGui::Selectable(label, p_selected, flags, size);
    }

    // =========================================================================
    //  TABLE WRAPPERS
    // =========================================================================

    inline bool BeginTable(const char* str_id, int column, ImGuiTableFlags flags = 0, const ImVec2& outer_size = ImVec2(0.0f, 0.0f), float inner_width = 0.0f)
    {
        return ImGui::BeginTable(str_id, column, flags, outer_size, inner_width);
    }

    inline void EndTable() { ImGui::EndTable(); }

    inline void TableSetupColumn(const char* label, ImGuiTableColumnFlags flags = 0, float init_width_or_weight = 0.0f, ImGuiID user_id = 0)
    {
        ImGui::TableSetupColumn(label, flags, init_width_or_weight, user_id);
    }

    inline void TableHeadersRow() { ImGui::TableHeadersRow(); }
    inline void TableNextRow(ImGuiTableRowFlags row_flags = 0, float min_row_height = 0.0f) { ImGui::TableNextRow(row_flags, min_row_height); }
    inline bool TableNextColumn() { return ImGui::TableNextColumn(); }

    // =========================================================================
    //  POPUP / MODAL WRAPPERS (glass-styled, implemented in glass_widgets.cpp)
    // =========================================================================

    inline void OpenPopup(const char* str_id, ImGuiPopupFlags popup_flags = 0)
    {
        ImGui::OpenPopup(str_id, popup_flags);
    }

    bool BeginPopup(const char* str_id, ImGuiWindowFlags flags = 0);
    bool BeginPopupModal(const char* name, bool* p_open = nullptr, ImGuiWindowFlags flags = 0);
    void EndPopup();

    inline void CloseCurrentPopup() { ImGui::CloseCurrentPopup(); }

    bool BeginPopupContextItem(const char* str_id = nullptr, ImGuiPopupFlags popup_flags = 1);

    // =========================================================================
    //  MENU WRAPPERS
    // =========================================================================

    inline bool BeginMenuBar() { return ImGui::BeginMenuBar(); }
    inline void EndMenuBar() { ImGui::EndMenuBar(); }

    inline bool BeginMenu(const char* label, bool enabled = true)
    {
        return ImGui::BeginMenu(label, enabled);
    }

    inline void EndMenu() { ImGui::EndMenu(); }

    inline bool MenuItem(const char* label, const char* shortcut = nullptr, bool selected = false, bool enabled = true)
    {
        return ImGui::MenuItem(label, shortcut, selected, enabled);
    }

    inline bool MenuItem(const char* label, const char* shortcut, bool* p_selected, bool enabled = true)
    {
        return ImGui::MenuItem(label, shortcut, p_selected, enabled);
    }

    // =========================================================================
    //  TAB BAR WRAPPERS (standard ImGui tabs)
    // =========================================================================

    inline bool BeginTabBar(const char* str_id, ImGuiTabBarFlags flags = 0)
    {
        return ImGui::BeginTabBar(str_id, flags);
    }

    inline void EndTabBar() { ImGui::EndTabBar(); }

    inline bool BeginTabItem(const char* label, bool* p_open = nullptr, ImGuiTabItemFlags flags = 0)
    {
        return ImGui::BeginTabItem(label, p_open, flags);
    }

    inline void EndTabItem() { ImGui::EndTabItem(); }

    // =========================================================================
    //  LAYOUT WRAPPERS
    // =========================================================================

    inline void Separator() { ImGui::Separator(); }
    inline void Spacing() { ImGui::Spacing(); }
    inline void Dummy(const ImVec2& size) { ImGui::Dummy(size); }
    inline void NewLine() { ImGui::NewLine(); }
    inline void SameLine(float offset_from_start_x = 0.0f, float spacing = -1.0f) { ImGui::SameLine(offset_from_start_x, spacing); }
    inline void Indent(float indent_w = 0.0f) { ImGui::Indent(indent_w); }
    inline void Unindent(float indent_w = 0.0f) { ImGui::Unindent(indent_w); }

    inline bool BeginChild(const char* str_id, const ImVec2& size = ImVec2(0, 0), bool border = false, ImGuiWindowFlags flags = 0)
    {
        return ImGui::BeginChild(str_id, size, border, flags);
    }

    inline void EndChild() { ImGui::EndChild(); }

    inline void BeginGroup() { ImGui::BeginGroup(); }
    inline void EndGroup() { ImGui::EndGroup(); }

    inline void BeginDisabled(bool disabled = true) { ImGui::BeginDisabled(disabled); }
    inline void EndDisabled() { ImGui::EndDisabled(); }

    // =========================================================================
    //  PLOT WRAPPERS
    // =========================================================================

    inline void PlotLines(const char* label, const float* values, int values_count, int values_offset = 0, const char* overlay_text = nullptr, float scale_min = FLT_MAX, float scale_max = FLT_MAX, ImVec2 graph_size = ImVec2(0, 0), int stride = sizeof(float))
    {
        PushGlassFrameStyle();
        ImGui::PlotLines(label, values, values_count, values_offset, overlay_text, scale_min, scale_max, graph_size, stride);
        PopGlassFrameStyle();
    }

    inline void PlotHistogram(const char* label, const float* values, int values_count, int values_offset = 0, const char* overlay_text = nullptr, float scale_min = FLT_MAX, float scale_max = FLT_MAX, ImVec2 graph_size = ImVec2(0, 0), int stride = sizeof(float))
    {
        PushGlassFrameStyle();
        ImGui::PlotHistogram(label, values, values_count, values_offset, overlay_text, scale_min, scale_max, graph_size, stride);
        PopGlassFrameStyle();
    }
}
