#define _CRT_SECURE_NO_WARNINGS
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <shellapi.h>
#include <ole2.h>
#include <shlobj.h>
#include <tchar.h>
#include <d3d11.h>
#include <dxgi.h>
#include "gui.h"
#include "imgui/imgui_impl_win32.h"
#include "imgui/imgui_impl_dx11.h"
#include "glass_effect.h"
#include "ui_theme.h"

class DropTarget : public IDropTarget
{
public:
    ULONG m_refCount = 1;
    HWND m_hwnd;

    DropTarget(HWND hwnd) : m_hwnd(hwnd) {}

    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID riid, void** ppvObject) override
    {
        if (riid == IID_IUnknown || riid == IID_IDropTarget)
        {
            *ppvObject = this;
            AddRef();
            return S_OK;
        }
        *ppvObject = nullptr;
        return E_NOINTERFACE;
    }

    ULONG STDMETHODCALLTYPE AddRef() override { return ++m_refCount; }
    ULONG STDMETHODCALLTYPE Release() override
    {
        if (--m_refCount == 0) { delete this; return 0; }
        return m_refCount;
    }

    HRESULT STDMETHODCALLTYPE DragEnter(IDataObject* pDataObj, DWORD grfKeyState, POINTL pt, DWORD* pdwEffect) override
    {
        GUI::SetDragHovering(true);
        *pdwEffect = DROPEFFECT_COPY;
        return S_OK;
    }

    HRESULT STDMETHODCALLTYPE DragOver(DWORD grfKeyState, POINTL pt, DWORD* pdwEffect) override
    {
        *pdwEffect = DROPEFFECT_COPY;
        return S_OK;
    }

    HRESULT STDMETHODCALLTYPE DragLeave() override
    {
        GUI::SetDragHovering(false);
        return S_OK;
    }

    HRESULT STDMETHODCALLTYPE Drop(IDataObject* pDataObj, DWORD grfKeyState, POINTL pt, DWORD* pdwEffect) override
    {
        GUI::SetDragHovering(false);

        FORMATETC fmt = { CF_HDROP, nullptr, DVASPECT_CONTENT, -1, TYMED_HGLOBAL };
        STGMEDIUM stg;
        if (SUCCEEDED(pDataObj->GetData(&fmt, &stg)))
        {
            HDROP hDrop = static_cast<HDROP>(stg.hGlobal);
            UINT fileCount = DragQueryFileW(hDrop, 0xFFFFFFFF, nullptr, 0);
            if (fileCount > 0)
            {
                wchar_t filePath[MAX_PATH];
                if (DragQueryFileW(hDrop, 0, filePath, MAX_PATH) > 0)
                {
                    int len = WideCharToMultiByte(CP_UTF8, 0, filePath, -1, nullptr, 0, nullptr, nullptr);
                    if (len > 0)
                    {
                        char* utf8Path = new char[len];
                        WideCharToMultiByte(CP_UTF8, 0, filePath, -1, utf8Path, len, nullptr, nullptr);
                        GUI::OnFileDrop(utf8Path);
                        delete[] utf8Path;
                    }
                }
            }
            ReleaseStgMedium(&stg);
        }

        *pdwEffect = DROPEFFECT_COPY;
        return S_OK;
    }
};

static DropTarget* g_dropTarget = nullptr;

static ID3D11Device* g_pd3dDevice = nullptr;
static ID3D11DeviceContext* g_pd3dDeviceContext = nullptr;
static IDXGISwapChain* g_pSwapChain = nullptr;
static ID3D11RenderTargetView* g_mainRenderTargetView = nullptr;
static int            g_Width = 1320;
static int            g_Height = 860;
static bool           g_IsResizing = false;
static UINT           g_ResizeWidth = 0;
static UINT           g_ResizeHeight = 0;
static bool           g_isWarpDevice = false;
static bool CreateDeviceD3D(HWND hWnd);
static void CleanupDeviceD3D();
static void CreateRenderTarget();
static void CleanupRenderTarget();
static bool ResetDevice();
static void DetectHardwareCapabilities();
static void UpdateBackBufferFromClient(HWND hWnd);
static LRESULT WINAPI WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

int WINAPI wWinMain(HINSTANCE hInstance, HINSTANCE, PWSTR, int)
{
    _putenv("OPENSSL_CONF=nul");

    OleInitialize(nullptr);

    HICON hIcon = nullptr;

    WNDCLASSEXW wc = {};
    wc.cbSize = sizeof(wc);
    wc.style = CS_OWNDC;
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInstance;
    wc.hIcon = hIcon;
    wc.hIconSm = hIcon;
    wc.lpszClassName = L"GlassUI";

    ::RegisterClassExW(&wc);

    HWND hwnd = ::CreateWindowW(
        wc.lpszClassName,
        L"GlassUI",
        WS_OVERLAPPEDWINDOW,
        100, 100, g_Width, g_Height,
        nullptr, nullptr, wc.hInstance, nullptr);

    if (!hwnd)
    {
        ::UnregisterClassW(wc.lpszClassName, wc.hInstance);
        return 1;
    }

    if (!CreateDeviceD3D(hwnd))
    {
        CleanupDeviceD3D();
        ::DestroyWindow(hwnd);
        ::UnregisterClassW(wc.lpszClassName, wc.hInstance);
        return 1;
    }

    ::ShowWindow(hwnd, SW_SHOWDEFAULT);
    ::UpdateWindow(hwnd);

    g_dropTarget = new DropTarget(hwnd);
    RegisterDragDrop(hwnd, g_dropTarget);

    if (!GUI::Init(hwnd, g_pd3dDevice, g_pd3dDeviceContext))
    {
        GUI::Shutdown();
        CleanupDeviceD3D();
        ::DestroyWindow(hwnd);
        ::UnregisterClassW(wc.lpszClassName, wc.hInstance);
        return 1;
    }

    GlassEffect::Init(g_pd3dDevice, g_pSwapChain);
    DetectHardwareCapabilities();

    LARGE_INTEGER perfFreq, lastFrameTime;
    QueryPerformanceFrequency(&perfFreq);
    QueryPerformanceCounter(&lastFrameTime);
    float idleTimer = 0.0f;
    bool isIdle = false;

    bool done = false;
    while (!done)
    {
        MSG msg;
        while (PeekMessageW(&msg, nullptr, 0U, 0U, PM_REMOVE))
        {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
            if (msg.message == WM_QUIT)
                done = true;
        }
        if (done)
            break;

        if (::IsIconic(hwnd))
        {
            ::Sleep(10);
            continue;
        }

        if (!g_IsResizing && g_ResizeWidth != 0 && g_ResizeHeight != 0 && g_pSwapChain)
        {
            if (ResetDevice())
            {
                g_ResizeWidth = 0;
                g_ResizeHeight = 0;
            }
        }

        ImGui_ImplDX11_NewFrame();
        ImGui_ImplWin32_NewFrame();
        ImGui::NewFrame();

        {
            ImGuiIO& io = ImGui::GetIO();
            bool inputActive =
                (fabsf(io.MouseDelta.x) > 0.5f || fabsf(io.MouseDelta.y) > 0.5f) ||
                (io.MouseWheel != 0.0f || io.MouseWheelH != 0.0f) ||
                io.MouseDown[0] || io.MouseDown[1] || io.MouseDown[2] ||
                (io.InputQueueCharacters.Size > 0);

            if (inputActive)
                idleTimer = 0.0f;
            else
                idleTimer += io.DeltaTime;

            isIdle = (idleTimer > GlassTheme::g_idleTimeout);
        }

        if (isIdle && GlassTheme::g_lowPowerMode)
        {
            ImGui::EndFrame();
            MsgWaitForMultipleObjects(0, nullptr, FALSE, 2000, QS_ALLINPUT);
            continue;
        }

        GUI::BuildUI();

        ImGui::EndFrame();
        ImGui::Render();

        if (g_pd3dDevice && g_pd3dDeviceContext && g_mainRenderTargetView)
        {
            bool useGlass = GlassTheme::g_glassEnabled && !GlassTheme::g_lowPowerMode;

            if (useGlass)
            {
                GlassEffect::CaptureAndBlur(g_pd3dDeviceContext,
                    GlassTheme::g_blurIterations, GlassTheme::g_blurOffset);
                if (GlassTheme::g_refractionEnabled)
                    GlassEffect::ApplyEdgeRefraction(g_pd3dDeviceContext, GlassTheme::g_refractionScale);
                GUI::SetGlassEnabled(true);
                GUI::SetBlurredTexture(GlassEffect::GetBlurredSRV());
            }
            else
            {
                GUI::SetGlassEnabled(false);
                GUI::SetBlurredTexture(nullptr);
            }

            const float clear_color[4] = { 0.0f, 0.0f, 0.0f, 1.0f };
            g_pd3dDeviceContext->OMSetRenderTargets(1, &g_mainRenderTargetView, nullptr);
            g_pd3dDeviceContext->ClearRenderTargetView(g_mainRenderTargetView, clear_color);
            g_pd3dDeviceContext->OMSetRenderTargets(1, &g_mainRenderTargetView, nullptr);
            ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());

            UINT syncInterval = (GlassTheme::g_lowPowerMode && GlassTheme::g_targetFPS > 0) ? 0 : 1;
            g_pSwapChain->Present(syncInterval, 0);
        }

        {
            int fps = isIdle ? GlassTheme::g_idleFPS : GlassTheme::g_targetFPS;
            if (fps > 0)
            {
                LARGE_INTEGER now;
                QueryPerformanceCounter(&now);
                double elapsed = (double)(now.QuadPart - lastFrameTime.QuadPart) / (double)perfFreq.QuadPart;
                double target = 1.0 / (double)fps;
                if (elapsed < target)
                {
                    DWORD sleepMs = (DWORD)((target - elapsed) * 1000.0);
                    if (sleepMs > 0)
                        ::Sleep(sleepMs);
                }
            }
            QueryPerformanceCounter(&lastFrameTime);
        }
    }

    GlassEffect::Shutdown();
    GUI::Shutdown();

    RevokeDragDrop(hwnd);
    if (g_dropTarget) { g_dropTarget->Release(); g_dropTarget = nullptr; }

    CleanupDeviceD3D();

    ::DestroyWindow(hwnd);
    ::UnregisterClassW(wc.lpszClassName, wc.hInstance);

    OleUninitialize();
    return 0;
}

static bool CreateDeviceD3D(HWND hWnd)
{
    DXGI_SWAP_CHAIN_DESC sd = {};
    sd.BufferCount = 2;
    sd.BufferDesc.Width = g_Width;
    sd.BufferDesc.Height = g_Height;
    sd.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    sd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    sd.OutputWindow = hWnd;
    sd.SampleDesc.Count = 1;
    sd.SampleDesc.Quality = 0;
    sd.Windowed = TRUE;
    sd.SwapEffect = DXGI_SWAP_EFFECT_DISCARD;

    UINT createFlags = 0;
    D3D_FEATURE_LEVEL featureLevel;
    const D3D_FEATURE_LEVEL featureLevelArray[2] = { D3D_FEATURE_LEVEL_11_0, D3D_FEATURE_LEVEL_10_0 };
    HRESULT hr = D3D11CreateDeviceAndSwapChain(
        nullptr,
        D3D_DRIVER_TYPE_HARDWARE,
        nullptr,
        createFlags,
        featureLevelArray,
        2,
        D3D11_SDK_VERSION,
        &sd,
        &g_pSwapChain,
        &g_pd3dDevice,
        &featureLevel,
        &g_pd3dDeviceContext);

    if (FAILED(hr))
    {
        hr = D3D11CreateDeviceAndSwapChain(
            nullptr,
            D3D_DRIVER_TYPE_WARP,
            nullptr,
            createFlags,
            featureLevelArray,
            2,
            D3D11_SDK_VERSION,
            &sd,
            &g_pSwapChain,
            &g_pd3dDevice,
            &featureLevel,
            &g_pd3dDeviceContext);
        if (SUCCEEDED(hr))
            g_isWarpDevice = true;
    }

    if (FAILED(hr))
        return false;

    CreateRenderTarget();
    return true;
}

static void DetectHardwareCapabilities()
{
    if (g_isWarpDevice)
    {
        GlassTheme::g_lowPowerMode = true;
        GlassTheme::g_targetFPS = 20;
        GlassTheme::g_glassEnabled = false;
        GlassTheme::g_showBackground = false;
        return;
    }

    if (!g_pd3dDevice) return;

    IDXGIDevice* dxgiDevice = nullptr;
    if (SUCCEEDED(g_pd3dDevice->QueryInterface(__uuidof(IDXGIDevice), (void**)&dxgiDevice)))
    {
        IDXGIAdapter* adapter = nullptr;
        if (SUCCEEDED(dxgiDevice->GetAdapter(&adapter)))
        {
            DXGI_ADAPTER_DESC desc;
            if (SUCCEEDED(adapter->GetDesc(&desc)))
            {
                // Microsoft Basic Render Driver (VendorId 0x1414) with no dedicated VRAM
                if (desc.VendorId == 0x1414 && desc.DedicatedVideoMemory == 0)
                {
                    GlassTheme::g_lowPowerMode = true;
                    GlassTheme::g_targetFPS = 20;
                    GlassTheme::g_glassEnabled = false;
                    GlassTheme::g_showBackground = false;
                }
            }
            adapter->Release();
        }
        dxgiDevice->Release();
    }
}

static void CreateRenderTarget()
{
    ID3D11Texture2D* backBuffer = nullptr;
    if (g_pSwapChain && SUCCEEDED(g_pSwapChain->GetBuffer(0, IID_PPV_ARGS(&backBuffer))))
    {
        g_pd3dDevice->CreateRenderTargetView(backBuffer, nullptr, &g_mainRenderTargetView);
        backBuffer->Release();
    }
}

static void CleanupRenderTarget()
{
    if (g_mainRenderTargetView)
    {
        g_mainRenderTargetView->Release();
        g_mainRenderTargetView = nullptr;
    }
}

static void CleanupDeviceD3D()
{
    CleanupRenderTarget();
    if (g_pSwapChain)
    {
        g_pSwapChain->Release();
        g_pSwapChain = nullptr;
    }
    if (g_pd3dDeviceContext)
    {
        g_pd3dDeviceContext->Release();
        g_pd3dDeviceContext = nullptr;
    }
    if (g_pd3dDevice)
    {
        g_pd3dDevice->Release();
        g_pd3dDevice = nullptr;
    }
}
static bool ResetDevice()
{
    if (!g_pSwapChain)
        return false;

    CleanupRenderTarget();
    HRESULT hr = g_pSwapChain->ResizeBuffers(0, g_ResizeWidth, g_ResizeHeight, DXGI_FORMAT_UNKNOWN, 0);
    if (FAILED(hr))
        return false;

    CreateRenderTarget();
    GlassEffect::OnResize(g_ResizeWidth, g_ResizeHeight);
    return true;
}
static void UpdateBackBufferFromClient(HWND hWnd)
{
    RECT rc = {};
    if (!::GetClientRect(hWnd, &rc))
        return;

    const int width = rc.right - rc.left;
    const int height = rc.bottom - rc.top;
    if (width <= 0 || height <= 0)
        return;

    g_Width = width;
    g_Height = height;
    g_ResizeWidth = static_cast<UINT>(g_Width);
    g_ResizeHeight = static_cast<UINT>(g_Height);
}

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

static LRESULT WINAPI WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    if (ImGui_ImplWin32_WndProcHandler(hWnd, msg, wParam, lParam))
        return true;

    switch (msg)
    {
    case WM_SIZE:
        if (wParam == SIZE_MINIMIZED)
        {
            g_ResizeWidth = 0;
            g_ResizeHeight = 0;
            return 0;
        }

        g_Width = LOWORD(lParam);
        g_Height = HIWORD(lParam);

        if (g_Width > 0 && g_Height > 0)
        {
            g_ResizeWidth = static_cast<UINT>(g_Width);
            g_ResizeHeight = static_cast<UINT>(g_Height);
        }
        return 0;
    case WM_DISPLAYCHANGE:
        if (g_pd3dDevice && !::IsIconic(hWnd))
        {
            UpdateBackBufferFromClient(hWnd);
        }
        return 0;

    case WM_ENTERSIZEMOVE:
        g_IsResizing = true;
        return 0;

    case WM_EXITSIZEMOVE:
        g_IsResizing = false;
        UpdateBackBufferFromClient(hWnd);
        return 0;
    case WM_DPICHANGED:
        if (g_pd3dDevice && !::IsIconic(hWnd))
        {
            RECT* suggested = reinterpret_cast<RECT*>(lParam);
            if (suggested)
                ::SetWindowPos(hWnd, nullptr, suggested->left, suggested->top,
                    suggested->right - suggested->left, suggested->bottom - suggested->top,
                    SWP_NOZORDER | SWP_NOACTIVATE);
            UpdateBackBufferFromClient(hWnd);
        }
        return 0;

    case WM_SYSCOMMAND:
        if ((wParam & 0xfff0) == SC_KEYMENU)
            return 0;
        break;

    case WM_DESTROY:
        ::PostQuitMessage(0);
        return 0;
    }

    return ::DefWindowProcW(hWnd, msg, wParam, lParam);
}



