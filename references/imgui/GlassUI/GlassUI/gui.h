#pragma once
#include "imgui/imgui.h"
#include "glass_widgets.h"

namespace GUI
{
    bool Init(void* hwnd, void* device, void* device_context);
    void Shutdown();

    void BuildUI();

    void OnFileDrop(const char* filePath);
    void SetDragHovering(bool hovering);
    bool IsDragHovering();

    bool IsGlassEnabled();
    void SetGlassEnabled(bool enabled);
    void SetBlurredTexture(void* srv);
}

