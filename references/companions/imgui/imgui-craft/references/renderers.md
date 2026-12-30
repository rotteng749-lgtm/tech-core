# Renderer routing

Identify the installed Dear ImGui tag, binding, platform backend and renderer separately. Read only the matching row and relevant local declarations. For an existing host reuse its window, frame loop, device, swap chain and context. Keep draw logic independent of API resources. Prefer an existing official backend. Do not create a second renderer just to theme a panel.

## Choose by capability

| Host | Binding and frame constraints | Material path and failure check |
| --- | --- | --- |
| Desktop GL 2.x compatibility | imgui_impl_opengl2 for legacy fixed pipeline. It cannot run on core-only or ES contexts. Restore host matrix, texture and program state. | Prefer matte or a baked texture. Check GL extensions before using FBOs or shaders. |
| Desktop GL with shaders | imgui_impl_opengl3. Make the context current first. Match GLSL to the actual profile, e.g. GL 3.2 core with #version 150 or 3.3 core with #version 330 core. Check loader and shader logs. | Resolve to a readable texture, ping-pong FBOs, restore framebuffer, viewport, scissor and sRGB state. Verify vertical origin. |
| GLES 2 / 3 | Use the OpenGL3 backend's matching ES build configuration. ES2 uses GLSL ES 100, ES3 uses 300 es. Check precision, texture formats and platform loader. | Verify renderable formats and filtering on device. Reduce texture passes on tile GPUs. Handle context loss. |
| Direct3D 9 | imgui_impl_dx9 with IDirect3DDevice9. Invalidate backend objects and release app default-pool resources before Reset. Recreate only after success. | Check StretchRect capabilities and format. No sampling from the active target. Test device loss and restore. |
| Direct3D 10 | imgui_impl_dx10 with ID3D10Device. Release all backbuffer references before resize and recreate views. | Use distinct render targets and shader resource views. Unbind aliases. Do not assume a separate D3D11 context. |
| Direct3D 11 | imgui_impl_dx11 takes device and immediate context. Bind the intended RTV before UI rendering. On resize unbind and release old views, resize and rebuild size-dependent surfaces. | Resolve multisampled color if required. Avoid SRV/RTV overlap. Check debug output and device removal. |
| Direct3D 12 | imgui_impl_dx12. Inspect the pinned InitInfo, queue, formats, frame count and descriptor allocation callbacks. Bind the correct shader-visible heap, record into the host command list. | Transition resources for resolve, sampling, target and present. Retain descriptors, textures and upload memory until the submitting fence completes. Test multiple frames in flight. |
| Vulkan | imgui_impl_vulkan. Match queue, image count, samples, render pass or dynamic rendering and descriptor allocation to the installed release. | Track image layouts, access masks, dependencies and lifetime through resize and swapchain recreation. |
| Metal | imgui_impl_metal with the host's device, pass descriptor and encoder. | Capture the scene in a readable texture before the UI pass. Verify load/store actions, drawable format and scale. |

For a language binding verify which backends it actually ships and its texture registration and ownership rules. Extension names in C++ are not guaranteed wrapper methods. Keep opaque texture IDs distinct from native handles. A GL name, DX11 shader resource view and DX12 GPU descriptor handle are not interchangeable. Never transplant texture setup across ImGui versions without checking the pinned header.

## Frame contract

Receive events → platform and renderer NewFrame as in the pinned example → ImGui NewFrame → submit widgets → Render → draw the host scene and material passes before sampling them in UI → RenderDrawData on the correct target → host present. If registering textures before submission, keep handles stable through draw execution. Release backend resources while the device or GL context is still valid. Recreate resized textures before use. Skip zero-sized targets. Match viewport DPI, clipping and input conversion.

Test the actual API and record version, profile and renderer. A compiled backend is not evidence that a compatible context was created. Fail clearly or disclose any fallback. Test focus, minimize, restore, scaling, resize where supported and shutdown. Consult [backend overview](https://github.com/ocornut/imgui/blob/v1.91.9b/docs/BACKENDS.md), [GLSL table](https://github.com/ocornut/imgui/blob/v1.91.9b/backends/imgui_impl_opengl3.cpp) and [DX12 declarations](https://github.com/ocornut/imgui/blob/v1.91.9b/backends/imgui_impl_dx12.h) for the example baseline. Switch to the actual project tag for implementation.
