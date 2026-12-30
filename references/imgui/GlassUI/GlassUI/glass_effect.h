#pragma once

#include <d3d11.h>
#include <d3dcompiler.h>
#include <dxgi.h>
#include "imgui/imgui.h"

#pragma comment(lib, "d3dcompiler.lib")

namespace GlassEffect {

namespace detail {

static const char* vsFullscreenTriangle = R"(
struct VS_OUT { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VS_OUT main(uint id : SV_VertexID) {
    VS_OUT o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0, 1);
    return o;
}
)";

static const char* psKawaseDown = R"(
cbuffer BlurParams : register(b0) { float2 texelSize; float offset; float padding; };
Texture2D tex : register(t0);
SamplerState samp : register(s0);
float4 main(float4 pos : SV_Position, float2 uv : TEXCOORD0) : SV_Target {
    float4 sum = tex.Sample(samp, uv) * 4.0;
    sum += tex.Sample(samp, uv + float2(-offset, -offset) * texelSize);
    sum += tex.Sample(samp, uv + float2( offset, -offset) * texelSize);
    sum += tex.Sample(samp, uv + float2(-offset,  offset) * texelSize);
    sum += tex.Sample(samp, uv + float2( offset,  offset) * texelSize);
    return sum / 8.0;
}
)";

static const char* psKawaseUp = R"(
cbuffer BlurParams : register(b0) { float2 texelSize; float offset; float padding; };
Texture2D tex : register(t0);
SamplerState samp : register(s0);
float4 main(float4 pos : SV_Position, float2 uv : TEXCOORD0) : SV_Target {
    float4 sum = 0;
    sum += tex.Sample(samp, uv + float2(-offset, -offset) * texelSize);
    sum += tex.Sample(samp, uv + float2( offset, -offset) * texelSize);
    sum += tex.Sample(samp, uv + float2(-offset,  offset) * texelSize);
    sum += tex.Sample(samp, uv + float2( offset,  offset) * texelSize);
    sum += tex.Sample(samp, uv + float2(-offset, 0) * texelSize) * 2.0;
    sum += tex.Sample(samp, uv + float2( offset, 0) * texelSize) * 2.0;
    sum += tex.Sample(samp, uv + float2(0, -offset) * texelSize) * 2.0;
    sum += tex.Sample(samp, uv + float2(0,  offset) * texelSize) * 2.0;
    return sum / 12.0;
}
)";

static const char* psEdgeDisplace = R"(
cbuffer DisplaceParams : register(b0) {
    float2 texelSize;
    float refractionScale;
    float rounding;
};
Texture2D tex : register(t0);
SamplerState samp : register(s0);
float4 main(float4 pos : SV_Position, float2 uv : TEXCOORD0) : SV_Target {
    float2 normUV = uv;
    float edgeL = normUV.x;
    float edgeR = 1.0 - normUV.x;
    float edgeT = normUV.y;
    float edgeB = 1.0 - normUV.y;
    float edgeDist = min(min(edgeL, edgeR), min(edgeT, edgeB));
    float falloff = saturate(1.0 - edgeDist * 8.0);
    falloff = falloff * falloff;
    float2 center = float2(0.5, 0.5);
    float2 dir = normalize(normUV - center + 0.0001);
    float2 offset = dir * falloff * refractionScale * texelSize;
    return tex.Sample(samp, uv + offset);
}
)";

struct BlurParams {
    float texelSizeX;
    float texelSizeY;
    float offset;
    float padding;
};

struct DisplaceParams {
    float texelSizeX;
    float texelSizeY;
    float refractionScale;
    float rounding;
};

static ID3D11Device*              g_device       = nullptr;
static IDXGISwapChain*            g_swapChain    = nullptr;
static ID3D11VertexShader*        g_vsFullscreen = nullptr;
static ID3D11PixelShader*         g_psDown       = nullptr;
static ID3D11PixelShader*         g_psUp         = nullptr;
static ID3D11SamplerState*        g_sampler      = nullptr;
static ID3D11Buffer*              g_cbBlurParams = nullptr;
static ID3D11PixelShader*         g_psDisplace   = nullptr;
static ID3D11Buffer*              g_cbDisplace   = nullptr;

static ID3D11Texture2D*           g_stagingTex   = nullptr;
static ID3D11ShaderResourceView*  g_stagingSRV   = nullptr;

static ID3D11Texture2D*           g_pingTex      = nullptr;
static ID3D11RenderTargetView*    g_pingRTV      = nullptr;
static ID3D11ShaderResourceView*  g_pingSRV      = nullptr;

static ID3D11Texture2D*           g_pongTex      = nullptr;
static ID3D11RenderTargetView*    g_pongRTV      = nullptr;
static ID3D11ShaderResourceView*  g_pongSRV      = nullptr;

static ID3D11Texture2D*           g_resultTex    = nullptr;
static ID3D11RenderTargetView*    g_resultRTV    = nullptr;
static ID3D11ShaderResourceView*  g_resultSRV    = nullptr;

static UINT g_width  = 0;
static UINT g_height = 0;

template<typename T>
inline void SafeRelease(T*& ptr) {
    if (ptr) { ptr->Release(); ptr = nullptr; }
}

inline void ReleaseTextures() {
    SafeRelease(g_stagingSRV);
    SafeRelease(g_stagingTex);
    SafeRelease(g_pingSRV);
    SafeRelease(g_pingRTV);
    SafeRelease(g_pingTex);
    SafeRelease(g_pongSRV);
    SafeRelease(g_pongRTV);
    SafeRelease(g_pongTex);
    SafeRelease(g_resultSRV);
    SafeRelease(g_resultRTV);
    SafeRelease(g_resultTex);
}

inline bool CreateTextures(UINT width, UINT height) {
    g_width  = width;
    g_height = height;

    UINT halfW = (width  > 1) ? width  / 2 : 1;
    UINT halfH = (height > 1) ? height / 2 : 1;

    D3D11_TEXTURE2D_DESC desc = {};
    desc.Width              = width;
    desc.Height             = height;
    desc.MipLevels          = 1;
    desc.ArraySize          = 1;
    desc.Format             = DXGI_FORMAT_R8G8B8A8_UNORM;
    desc.SampleDesc.Count   = 1;
    desc.SampleDesc.Quality = 0;
    desc.Usage              = D3D11_USAGE_DEFAULT;
    desc.BindFlags          = D3D11_BIND_SHADER_RESOURCE;

    HRESULT hr = g_device->CreateTexture2D(&desc, nullptr, &g_stagingTex);
    if (FAILED(hr)) return false;

    hr = g_device->CreateShaderResourceView(g_stagingTex, nullptr, &g_stagingSRV);
    if (FAILED(hr)) return false;

    desc.Width     = halfW;
    desc.Height    = halfH;
    desc.BindFlags = D3D11_BIND_SHADER_RESOURCE | D3D11_BIND_RENDER_TARGET;

    hr = g_device->CreateTexture2D(&desc, nullptr, &g_pingTex);
    if (FAILED(hr)) return false;
    hr = g_device->CreateRenderTargetView(g_pingTex, nullptr, &g_pingRTV);
    if (FAILED(hr)) return false;
    hr = g_device->CreateShaderResourceView(g_pingTex, nullptr, &g_pingSRV);
    if (FAILED(hr)) return false;

    hr = g_device->CreateTexture2D(&desc, nullptr, &g_pongTex);
    if (FAILED(hr)) return false;
    hr = g_device->CreateRenderTargetView(g_pongTex, nullptr, &g_pongRTV);
    if (FAILED(hr)) return false;
    hr = g_device->CreateShaderResourceView(g_pongTex, nullptr, &g_pongSRV);
    if (FAILED(hr)) return false;

    desc.Width  = width;
    desc.Height = height;
    hr = g_device->CreateTexture2D(&desc, nullptr, &g_resultTex);
    if (FAILED(hr)) return false;
    hr = g_device->CreateRenderTargetView(g_resultTex, nullptr, &g_resultRTV);
    if (FAILED(hr)) return false;
    hr = g_device->CreateShaderResourceView(g_resultTex, nullptr, &g_resultSRV);
    if (FAILED(hr)) return false;

    return true;
}

inline ID3D11VertexShader* CompileVS(const char* src) {
    ID3DBlob* blob  = nullptr;
    ID3DBlob* error = nullptr;
    HRESULT hr = D3DCompile(src, strlen(src), nullptr, nullptr, nullptr,
                            "main", "vs_5_0", D3DCOMPILE_OPTIMIZATION_LEVEL3, 0,
                            &blob, &error);
    if (error) error->Release();
    if (FAILED(hr) || !blob) return nullptr;

    ID3D11VertexShader* vs = nullptr;
    hr = g_device->CreateVertexShader(blob->GetBufferPointer(), blob->GetBufferSize(), nullptr, &vs);
    blob->Release();
    return SUCCEEDED(hr) ? vs : nullptr;
}

inline ID3D11PixelShader* CompilePS(const char* src) {
    ID3DBlob* blob  = nullptr;
    ID3DBlob* error = nullptr;
    HRESULT hr = D3DCompile(src, strlen(src), nullptr, nullptr, nullptr,
                            "main", "ps_5_0", D3DCOMPILE_OPTIMIZATION_LEVEL3, 0,
                            &blob, &error);
    if (error) error->Release();
    if (FAILED(hr) || !blob) return nullptr;

    ID3D11PixelShader* ps = nullptr;
    hr = g_device->CreatePixelShader(blob->GetBufferPointer(), blob->GetBufferSize(), nullptr, &ps);
    blob->Release();
    return SUCCEEDED(hr) ? ps : nullptr;
}

inline void UpdateCB(ID3D11DeviceContext* ctx, float texelW, float texelH, float offset) {
    D3D11_MAPPED_SUBRESOURCE mapped;
    if (SUCCEEDED(ctx->Map(g_cbBlurParams, 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped))) {
        BlurParams* p = static_cast<BlurParams*>(mapped.pData);
        p->texelSizeX = texelW;
        p->texelSizeY = texelH;
        p->offset     = offset;
        p->padding    = 0.0f;
        ctx->Unmap(g_cbBlurParams, 0);
    }
}

} // namespace detail

inline bool Init(ID3D11Device* device, IDXGISwapChain* swapChain) {
    if (!device || !swapChain) return false;

    detail::g_device    = device;
    detail::g_swapChain = swapChain;

    DXGI_SWAP_CHAIN_DESC scDesc;
    if (FAILED(swapChain->GetDesc(&scDesc))) return false;

    detail::g_vsFullscreen = detail::CompileVS(detail::vsFullscreenTriangle);
    if (!detail::g_vsFullscreen) return false;

    detail::g_psDown = detail::CompilePS(detail::psKawaseDown);
    if (!detail::g_psDown) return false;

    detail::g_psUp = detail::CompilePS(detail::psKawaseUp);
    if (!detail::g_psUp) return false;

    detail::g_psDisplace = detail::CompilePS(detail::psEdgeDisplace);

    D3D11_SAMPLER_DESC sampDesc = {};
    sampDesc.Filter         = D3D11_FILTER_MIN_MAG_MIP_LINEAR;
    sampDesc.AddressU       = D3D11_TEXTURE_ADDRESS_CLAMP;
    sampDesc.AddressV       = D3D11_TEXTURE_ADDRESS_CLAMP;
    sampDesc.AddressW       = D3D11_TEXTURE_ADDRESS_CLAMP;
    sampDesc.ComparisonFunc = D3D11_COMPARISON_NEVER;
    sampDesc.MinLOD         = 0;
    sampDesc.MaxLOD         = D3D11_FLOAT32_MAX;
    if (FAILED(device->CreateSamplerState(&sampDesc, &detail::g_sampler)))
        return false;

    D3D11_BUFFER_DESC cbDesc = {};
    cbDesc.ByteWidth      = sizeof(detail::BlurParams);
    cbDesc.Usage           = D3D11_USAGE_DYNAMIC;
    cbDesc.BindFlags       = D3D11_BIND_CONSTANT_BUFFER;
    cbDesc.CPUAccessFlags  = D3D11_CPU_ACCESS_WRITE;
    if (FAILED(device->CreateBuffer(&cbDesc, nullptr, &detail::g_cbBlurParams)))
        return false;

    cbDesc.ByteWidth = sizeof(detail::DisplaceParams);
    if (FAILED(device->CreateBuffer(&cbDesc, nullptr, &detail::g_cbDisplace)))
        return false;

    if (!detail::CreateTextures(scDesc.BufferDesc.Width, scDesc.BufferDesc.Height))
        return false;

    return true;
}

inline void Shutdown() {
    detail::ReleaseTextures();
    detail::SafeRelease(detail::g_vsFullscreen);
    detail::SafeRelease(detail::g_psDown);
    detail::SafeRelease(detail::g_psUp);
    detail::SafeRelease(detail::g_psDisplace);
    detail::SafeRelease(detail::g_cbDisplace);
    detail::SafeRelease(detail::g_sampler);
    detail::SafeRelease(detail::g_cbBlurParams);
    detail::g_device    = nullptr;
    detail::g_swapChain = nullptr;
}

inline void OnResize(UINT width, UINT height) {
    if (width == 0 || height == 0) return;
    if (width == detail::g_width && height == detail::g_height) return;
    detail::ReleaseTextures();
    detail::CreateTextures(width, height);
}

inline void CaptureAndBlur(ID3D11DeviceContext* ctx, int iterations = 4, float offset = 1.5f) {
    if (!ctx || !detail::g_swapChain || !detail::g_device) return;
    if (iterations < 1) iterations = 1;

    // --- Save pipeline state ---
    ID3D11RenderTargetView* oldRTV   = nullptr;
    ID3D11DepthStencilView* oldDSV   = nullptr;
    UINT                    oldVPCount = 1;
    D3D11_VIEWPORT          oldVP     = {};
    ID3D11VertexShader*     oldVS     = nullptr;
    ID3D11PixelShader*      oldPS     = nullptr;
    ID3D11SamplerState*     oldSamp   = nullptr;
    ID3D11ShaderResourceView* oldSRV  = nullptr;
    ID3D11Buffer*           oldPSCB   = nullptr;
    ID3D11InputLayout*      oldIL     = nullptr;
    D3D11_PRIMITIVE_TOPOLOGY oldTopo  = D3D11_PRIMITIVE_TOPOLOGY_UNDEFINED;

    ctx->OMGetRenderTargets(1, &oldRTV, &oldDSV);
    ctx->RSGetViewports(&oldVPCount, &oldVP);
    ctx->VSGetShader(&oldVS, nullptr, nullptr);
    ctx->PSGetShader(&oldPS, nullptr, nullptr);
    ctx->PSGetSamplers(0, 1, &oldSamp);
    ctx->PSGetShaderResources(0, 1, &oldSRV);
    ctx->PSGetConstantBuffers(0, 1, &oldPSCB);
    ctx->IAGetInputLayout(&oldIL);
    ctx->IAGetPrimitiveTopology(&oldTopo);

    // --- Capture backbuffer ---
    ID3D11Texture2D* backbuffer = nullptr;
    HRESULT hr = detail::g_swapChain->GetBuffer(0, __uuidof(ID3D11Texture2D),
                                                 reinterpret_cast<void**>(&backbuffer));
    if (FAILED(hr) || !backbuffer) goto restore;

    ctx->CopyResource(detail::g_stagingTex, backbuffer);
    backbuffer->Release();
    backbuffer = nullptr;

    // --- Setup shared state ---
    ctx->IASetInputLayout(nullptr);
    ctx->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    ctx->VSSetShader(detail::g_vsFullscreen, nullptr, 0);
    ctx->PSSetSamplers(0, 1, &detail::g_sampler);
    ctx->PSSetConstantBuffers(0, 1, &detail::g_cbBlurParams);

    {
        UINT halfW = (detail::g_width  > 1) ? detail::g_width  / 2 : 1;
        UINT halfH = (detail::g_height > 1) ? detail::g_height / 2 : 1;

        D3D11_VIEWPORT vpHalf = {};
        vpHalf.Width    = static_cast<float>(halfW);
        vpHalf.Height   = static_cast<float>(halfH);
        vpHalf.MinDepth = 0.0f;
        vpHalf.MaxDepth = 1.0f;

        // Ping-pong pointers for iteration
        ID3D11ShaderResourceView*  srcSRV = detail::g_stagingSRV;
        ID3D11RenderTargetView*    dstRTV = detail::g_pingRTV;
        ID3D11ShaderResourceView*  dstSRV = detail::g_pingSRV;
        ID3D11RenderTargetView*    altRTV = detail::g_pongRTV;
        ID3D11ShaderResourceView*  altSRV = detail::g_pongSRV;

        // --- Downsample passes at half resolution ---
        ctx->PSSetShader(detail::g_psDown, nullptr, 0);
        ctx->RSSetViewports(1, &vpHalf);

        for (int i = 0; i < iterations; ++i) {
            // Texel size is relative to the source dimensions
            float srcW, srcH;
            if (i == 0) {
                srcW = static_cast<float>(detail::g_width);
                srcH = static_cast<float>(detail::g_height);
            } else {
                srcW = static_cast<float>(halfW);
                srcH = static_cast<float>(halfH);
            }
            detail::UpdateCB(ctx, 1.0f / srcW, 1.0f / srcH, offset);

            ID3D11ShaderResourceView* nullSRV = nullptr;
            ctx->PSSetShaderResources(0, 1, &nullSRV);
            ctx->OMSetRenderTargets(1, &dstRTV, nullptr);
            ctx->PSSetShaderResources(0, 1, &srcSRV);
            ctx->Draw(3, 0);

            // After first pass, ping-pong between the two half-res buffers
            srcSRV = dstSRV;
            ID3D11RenderTargetView*   tmpRTV = dstRTV;
            ID3D11ShaderResourceView* tmpSRV = dstSRV;
            dstRTV = altRTV;
            dstSRV = altSRV;
            altRTV = tmpRTV;
            altSRV = tmpSRV;
        }

        // srcSRV now points to the last written half-res buffer

        // --- Upsample pass to full resolution ---
        D3D11_VIEWPORT vpFull = {};
        vpFull.Width    = static_cast<float>(detail::g_width);
        vpFull.Height   = static_cast<float>(detail::g_height);
        vpFull.MinDepth = 0.0f;
        vpFull.MaxDepth = 1.0f;

        ctx->RSSetViewports(1, &vpFull);
        ctx->PSSetShader(detail::g_psUp, nullptr, 0);
        detail::UpdateCB(ctx, 1.0f / static_cast<float>(halfW),
                               1.0f / static_cast<float>(halfH), offset);

        ID3D11ShaderResourceView* nullSRV = nullptr;
        ctx->PSSetShaderResources(0, 1, &nullSRV);
        ctx->OMSetRenderTargets(1, &detail::g_resultRTV, nullptr);
        ctx->PSSetShaderResources(0, 1, &srcSRV);
        ctx->Draw(3, 0);

        // Unbind to prevent DX11 warnings
        ctx->PSSetShaderResources(0, 1, &nullSRV);
        ctx->OMSetRenderTargets(0, nullptr, nullptr);
    }

restore:
    // --- Restore pipeline state ---
    ctx->OMSetRenderTargets(1, &oldRTV, oldDSV);
    ctx->RSSetViewports(1, &oldVP);
    ctx->VSSetShader(oldVS, nullptr, 0);
    ctx->PSSetShader(oldPS, nullptr, 0);
    ctx->PSSetSamplers(0, 1, &oldSamp);
    ctx->PSSetShaderResources(0, 1, &oldSRV);
    ctx->PSSetConstantBuffers(0, 1, &oldPSCB);
    ctx->IASetInputLayout(oldIL);
    ctx->IASetPrimitiveTopology(oldTopo);

    detail::SafeRelease(oldRTV);
    detail::SafeRelease(oldDSV);
    detail::SafeRelease(oldVS);
    detail::SafeRelease(oldPS);
    detail::SafeRelease(oldSamp);
    detail::SafeRelease(oldSRV);
    detail::SafeRelease(oldPSCB);
    detail::SafeRelease(oldIL);
}

inline ID3D11ShaderResourceView* GetBlurredSRV() {
    return detail::g_resultSRV;
}

inline ImTextureID GetBlurredTextureID() {
    auto* srv = GetBlurredSRV();
    return srv ? (ImTextureID)(intptr_t)srv : ImTextureID_Invalid;
}

inline void ApplyEdgeRefraction(ID3D11DeviceContext* ctx, float refractionScale) {
    if (!ctx || !detail::g_psDisplace || !detail::g_resultSRV || refractionScale <= 0.0f)
        return;

    ID3D11RenderTargetView* oldRTV = nullptr;
    ID3D11DepthStencilView* oldDSV = nullptr;
    ctx->OMGetRenderTargets(1, &oldRTV, &oldDSV);

    D3D11_VIEWPORT vpFull = {};
    vpFull.Width    = static_cast<float>(detail::g_width);
    vpFull.Height   = static_cast<float>(detail::g_height);
    vpFull.MinDepth = 0.0f;
    vpFull.MaxDepth = 1.0f;

    ctx->CopyResource(detail::g_stagingTex, detail::g_resultTex);

    ctx->IASetInputLayout(nullptr);
    ctx->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    ctx->VSSetShader(detail::g_vsFullscreen, nullptr, 0);
    ctx->PSSetShader(detail::g_psDisplace, nullptr, 0);
    ctx->PSSetSamplers(0, 1, &detail::g_sampler);
    ctx->RSSetViewports(1, &vpFull);

    D3D11_MAPPED_SUBRESOURCE mapped;
    if (SUCCEEDED(ctx->Map(detail::g_cbDisplace, 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped))) {
        detail::DisplaceParams* p = static_cast<detail::DisplaceParams*>(mapped.pData);
        p->texelSizeX = 1.0f / static_cast<float>(detail::g_width);
        p->texelSizeY = 1.0f / static_cast<float>(detail::g_height);
        p->refractionScale = refractionScale;
        p->rounding = 0.0f;
        ctx->Unmap(detail::g_cbDisplace, 0);
    }

    ctx->PSSetConstantBuffers(0, 1, &detail::g_cbDisplace);
    ID3D11ShaderResourceView* nullSRV = nullptr;
    ctx->PSSetShaderResources(0, 1, &nullSRV);
    ctx->OMSetRenderTargets(1, &detail::g_resultRTV, nullptr);
    ctx->PSSetShaderResources(0, 1, &detail::g_stagingSRV);
    ctx->Draw(3, 0);

    ctx->PSSetShaderResources(0, 1, &nullSRV);
    ctx->OMSetRenderTargets(1, &oldRTV, oldDSV);
    detail::SafeRelease(oldRTV);
    detail::SafeRelease(oldDSV);
}

using DisplaceParams = detail::DisplaceParams;

} // namespace GlassEffect
