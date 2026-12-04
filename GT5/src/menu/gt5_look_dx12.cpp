// gt5_look_dx12.cpp - [look] the colour look (gt5_look_dx12.h): the back buffer is copied to a texture of
// its own size and drawn back through a small pixel shader. One copy and one triangle a frame, and only
// while a look is chosen. UTF-8.
#include "gt5_look_dx12.h"

#include <d3dcompiler.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

namespace gt5look {
namespace {

// A copy of an earlier size is let go six frames later: the caller's lists are at most four deep. One new
// size a frame (a window being dragged) then never runs out of places.
enum { OLD_SLOTS = 8, OLD_FRAMES = 6 };

struct Look {
    ID3D12Device* dev = nullptr;
    ID3D12DescriptorHeap* heap = nullptr;     // one SRV: the copy
    ID3D12RootSignature* rs = nullptr;
    ID3DBlob* vs = nullptr;
    ID3DBlob* ps = nullptr;
    ID3D12PipelineState* pso = nullptr;
    DXGI_FORMAT pso_fmt = DXGI_FORMAT_UNKNOWN;
    ID3D12Resource* copy = nullptr;
    UINT64 copy_w = 0;
    UINT copy_h = 0;
    DXGI_FORMAT copy_fmt = DXGI_FORMAT_UNKNOWN;    // the back buffer's own format
    DXGI_FORMAT copy_view = DXGI_FORMAT_UNKNOWN;   // the format the copy is read in: the target view's
    ID3D12Resource* old[OLD_SLOTS] = {};           // copies of an earlier size: a list in flight may still read one
    unsigned old_age[OLD_SLOTS] = {};
    bool failed = false;
};
Look s;

// The picture is read and written in the same format, so whatever curve that format has cancels out and
// the arithmetic below is on the values the screen gets.
const char k_vs[] =
    "float4 main(uint id : SV_VertexID) : SV_Position {\n"
    "    float2 p = float2((id << 1) & 2, id & 2);\n"
    "    return float4(p * float2(2.0, -2.0) + float2(-1.0, 1.0), 0.0, 1.0);\n"
    "}\n";
// g.w is the old-console picture's block size in pixels (0 = off): the block's middle pixel gives the colour,
// which is then cut to 32 steps a channel with a 4x4 ordered dither that follows the blocks.
// (With an sRGB view the steps would be even in linear light, not to the eye; the game's window is plain.)
const char k_ps[] =
    "Texture2D<float4> Src : register(t0);\n"
    "cbuffer P : register(b0) { float4 a; float4 g; };\n"
    "static const float k_bayer[16] = { 0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5 };\n"
    "float4 main(float4 pos : SV_Position) : SV_Target {\n"
    "    uint2 px = uint2(pos.xy);\n"
    "    uint block = (uint)g.w;\n"
    "    uint2 cell = uint2(0, 0);\n"
    "    if (block > 0) {\n"
    "        uint w, h;\n"
    "        Src.GetDimensions(w, h);\n"
    "        cell = px / block;\n"
    "        px = min(cell * block + block / 2, uint2(w - 1, h - 1));\n"
    "    }\n"
    "    float3 c = Src.Load(int3(px, 0)).rgb * g.rgb;\n"
    "    float l = dot(c, float3(0.2126, 0.7152, 0.0722));\n"
    "    c = lerp(float3(l, l, l), c, a.z);\n"
    "    c = (c - 0.5) * a.y + 0.5 + a.x;\n"
    "    c = pow(saturate(c), a.w);\n"
    "    if (block > 0) {\n"
    "        float d = (k_bayer[(cell.y & 3) * 4 + (cell.x & 3)] + 0.5) / 16.0 - 0.5;\n"
    "        c = saturate(floor(c * 31.0 + 0.5 + d) / 31.0);\n"
    "    }\n"
    "    return float4(c, 1.0);\n"
    "}\n";
const float k_bayer[16] = { 0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5 };

DXGI_FORMAT typeless_of(DXGI_FORMAT f)
{
    switch (f) {
    case DXGI_FORMAT_R8G8B8A8_UNORM: case DXGI_FORMAT_R8G8B8A8_UNORM_SRGB: case DXGI_FORMAT_R8G8B8A8_TYPELESS:
        return DXGI_FORMAT_R8G8B8A8_TYPELESS;
    case DXGI_FORMAT_B8G8R8A8_UNORM: case DXGI_FORMAT_B8G8R8A8_UNORM_SRGB: case DXGI_FORMAT_B8G8R8A8_TYPELESS:
        return DXGI_FORMAT_B8G8R8A8_TYPELESS;
    case DXGI_FORMAT_R10G10B10A2_UNORM: case DXGI_FORMAT_R10G10B10A2_TYPELESS:
        return DXGI_FORMAT_R10G10B10A2_TYPELESS;
    default:
        return DXGI_FORMAT_UNKNOWN;
    }
}

void fail(const char* why)
{
    if (!s.failed) fprintf(stderr, "[look] the colour look is off in this run: %s\n", why);
    s.failed = true;
}

void trans(D3D12_RESOURCE_BARRIER* b, ID3D12Resource* r, D3D12_RESOURCE_STATES from, D3D12_RESOURCE_STATES to)
{
    memset(b, 0, sizeof *b);
    b->Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
    b->Transition.pResource = r;
    b->Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
    b->Transition.StateBefore = from;
    b->Transition.StateAfter = to;
}

bool pso_for(DXGI_FORMAT fmt)
{
    if (s.pso && s.pso_fmt == fmt) return true;
    // A new target format in the same run does not happen today; if it ever does, the old pipeline may
    // still be on a list in flight, so it is kept (one object, once) and not released here.
    s.pso = nullptr;
    D3D12_GRAPHICS_PIPELINE_STATE_DESC pd = {};
    pd.pRootSignature = s.rs;
    pd.VS = { s.vs->GetBufferPointer(), s.vs->GetBufferSize() };
    pd.PS = { s.ps->GetBufferPointer(), s.ps->GetBufferSize() };
    pd.BlendState.RenderTarget[0].RenderTargetWriteMask = D3D12_COLOR_WRITE_ENABLE_ALL;
    pd.SampleMask = UINT_MAX;
    pd.RasterizerState.FillMode = D3D12_FILL_MODE_SOLID;
    pd.RasterizerState.CullMode = D3D12_CULL_MODE_NONE;
    pd.RasterizerState.DepthClipEnable = TRUE;
    pd.PrimitiveTopologyType = D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE;
    pd.NumRenderTargets = 1;
    pd.RTVFormats[0] = fmt;
    pd.SampleDesc.Count = 1;
    if (FAILED(s.dev->CreateGraphicsPipelineState(&pd, IID_PPV_ARGS(&s.pso)))) { s.pso = nullptr; return false; }
    s.pso_fmt = fmt;
    return true;
}

void old_tick()
{
    for (int i = 0; i < OLD_SLOTS; i++)
        if (s.old[i] && ++s.old_age[i] > OLD_FRAMES) { s.old[i]->Release(); s.old[i] = nullptr; }
}

// False with nothing said: try again next frame. False after fail(): never in this run.
bool copy_for(const D3D12_RESOURCE_DESC& bb, DXGI_FORMAT view)
{
    if (s.copy && s.copy_w == bb.Width && s.copy_h == bb.Height && s.copy_fmt == bb.Format && s.copy_view == view)
        return true;
    const DXGI_FORMAT tl = typeless_of(bb.Format);
    if (tl == DXGI_FORMAT_UNKNOWN || tl != typeless_of(view) || view == tl ||
        bb.Dimension != D3D12_RESOURCE_DIMENSION_TEXTURE2D || bb.SampleDesc.Count != 1 || bb.DepthOrArraySize != 1 ||
        bb.MipLevels != 1) { fail("not with this display format (HDR)"); return false; }
    if (s.copy) {                              // the window has a new size: the old copy waits a few frames
        int k = 0;
        for (int i = 0; i < OLD_SLOTS; i++) if (!s.old[i]) { k = i; break; }
        if (s.old[k]) return false;            // no place free: try again next frame
        s.old[k] = s.copy; s.old_age[k] = 0;
        s.copy = nullptr;
    }
    D3D12_HEAP_PROPERTIES hp = {};
    hp.Type = D3D12_HEAP_TYPE_DEFAULT;
    D3D12_RESOURCE_DESC rd = {};
    rd.Dimension = D3D12_RESOURCE_DIMENSION_TEXTURE2D;
    rd.Width = bb.Width; rd.Height = bb.Height; rd.DepthOrArraySize = 1; rd.MipLevels = 1;
    rd.Format = tl; rd.SampleDesc.Count = 1;
    if (FAILED(s.dev->CreateCommittedResource(&hp, D3D12_HEAP_FLAG_NONE, &rd, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE,
                                              nullptr, IID_PPV_ARGS(&s.copy)))) {
        s.copy = nullptr;
        fail("no memory for a copy of the picture");
        return false;
    }
    s.copy->SetName(L"gt5-look-copy");
    D3D12_SHADER_RESOURCE_VIEW_DESC sd = {};
    sd.Format = view;
    sd.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2D;
    sd.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
    sd.Texture2D.MipLevels = 1;
    s.dev->CreateShaderResourceView(s.copy, &sd, s.heap->GetCPUDescriptorHandleForHeapStart());
    s.copy_w = bb.Width; s.copy_h = bb.Height; s.copy_fmt = bb.Format; s.copy_view = view;
    return true;
}

}  // namespace

bool init(ID3D12Device* dev)
{
    if (s.dev) return !s.failed;
    if (!dev) return false;
    s.dev = dev;
    ID3DBlob *err = nullptr, *sig = nullptr;
    bool ok = SUCCEEDED(D3DCompile(k_vs, sizeof k_vs - 1, "gt5_look_vs", nullptr, nullptr, "main", "vs_5_0", 0, 0, &s.vs, &err)) &&
              SUCCEEDED(D3DCompile(k_ps, sizeof k_ps - 1, "gt5_look_ps", nullptr, nullptr, "main", "ps_5_0", 0, 0, &s.ps, &err));
    if (ok) {
        D3D12_DESCRIPTOR_RANGE range = {};
        range.RangeType = D3D12_DESCRIPTOR_RANGE_TYPE_SRV;
        range.NumDescriptors = 1;
        D3D12_ROOT_PARAMETER param[2] = {};
        param[0].ParameterType = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;
        param[0].DescriptorTable.NumDescriptorRanges = 1;
        param[0].DescriptorTable.pDescriptorRanges = &range;
        param[0].ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;
        param[1].ParameterType = D3D12_ROOT_PARAMETER_TYPE_32BIT_CONSTANTS;
        param[1].Constants.ShaderRegister = 0;
        param[1].Constants.Num32BitValues = 8;
        param[1].ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;
        D3D12_ROOT_SIGNATURE_DESC rsd = {};
        rsd.NumParameters = 2;
        rsd.pParameters = param;
        ok = SUCCEEDED(D3D12SerializeRootSignature(&rsd, D3D_ROOT_SIGNATURE_VERSION_1, &sig, &err)) &&
             SUCCEEDED(s.dev->CreateRootSignature(0, sig->GetBufferPointer(), sig->GetBufferSize(), IID_PPV_ARGS(&s.rs)));
    }
    if (ok) {
        D3D12_DESCRIPTOR_HEAP_DESC hd = {};
        hd.Type = D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV;
        hd.NumDescriptors = 1;
        hd.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE;
        ok = SUCCEEDED(s.dev->CreateDescriptorHeap(&hd, IID_PPV_ARGS(&s.heap)));
    }
    if (!ok) {
        char why[400];
        snprintf(why, sizeof why, "its shaders could not be made%s%.300s", err ? ": " : "",
                 err ? (const char*)err->GetBufferPointer() : "");
        fail(why);
    }
    if (sig) sig->Release();
    if (err) err->Release();
    return ok;
}

void shutdown()
{
    for (int i = 0; i < OLD_SLOTS; i++) if (s.old[i]) s.old[i]->Release();
    if (s.copy) s.copy->Release();
    if (s.pso) s.pso->Release();
    if (s.rs) s.rs->Release();
    if (s.heap) s.heap->Release();
    if (s.vs) s.vs->Release();
    if (s.ps) s.ps->Release();
    s = Look();
}

bool record(ID3D12GraphicsCommandList* l, ID3D12Resource* back_buffer, D3D12_CPU_DESCRIPTOR_HANDLE rtv,
            DXGI_FORMAT view_format, const Params& p)
{
    if (!s.dev || s.failed || !l || !back_buffer) return false;
    old_tick();
    const D3D12_RESOURCE_DESC bb = back_buffer->GetDesc();
    if (!pso_for(view_format)) { fail("its pipeline could not be made"); return false; }
    if (!copy_for(bb, view_format)) return false;
    D3D12_RESOURCE_BARRIER b[2];
    trans(&b[0], back_buffer, D3D12_RESOURCE_STATE_PRESENT, D3D12_RESOURCE_STATE_COPY_SOURCE);
    trans(&b[1], s.copy, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE, D3D12_RESOURCE_STATE_COPY_DEST);
    l->ResourceBarrier(2, b);
    l->CopyResource(s.copy, back_buffer);
    trans(&b[0], back_buffer, D3D12_RESOURCE_STATE_COPY_SOURCE, D3D12_RESOURCE_STATE_RENDER_TARGET);
    trans(&b[1], s.copy, D3D12_RESOURCE_STATE_COPY_DEST, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);
    l->ResourceBarrier(2, b);
    const D3D12_VIEWPORT vp = { 0.0f, 0.0f, (float)bb.Width, (float)bb.Height, 0.0f, 1.0f };
    const D3D12_RECT sc = { 0, 0, (LONG)bb.Width, (LONG)bb.Height };
    l->SetDescriptorHeaps(1, &s.heap);
    l->SetGraphicsRootSignature(s.rs);
    l->SetPipelineState(s.pso);
    l->RSSetViewports(1, &vp);
    l->RSSetScissorRects(1, &sc);
    l->OMSetRenderTargets(1, &rtv, FALSE, nullptr);
    l->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    l->SetGraphicsRootDescriptorTable(0, s.heap->GetGPUDescriptorHandleForHeapStart());
    Params q = p;
    q.rows = p.rows > 0.0f ? (float)block_size(p, bb.Height) : 0.0f;   // the shader gets the block size
    l->SetGraphicsRoot32BitConstants(1, 8, &q, 0);
    l->DrawInstanced(3, 1, 0, 0);
    return true;
}

bool from_settings(const char* look, double colour_pct, double contrast_pct, double bright, double warmth, Params* out)
{
    float sat = 1.0f, con = 1.0f, bri = 0.0f, warm = 0.0f;
    if (!look) look = "";
    if (!_stricmp(look, "vivid"))     { sat = 1.25f; con = 1.08f; }
    else if (!_stricmp(look, "warm")) { sat = 1.05f; warm = 0.07f; }
    else if (!_stricmp(look, "cool")) { warm = -0.07f; }
    else if (!_stricmp(look, "soft")) { sat = 0.82f; con = 0.92f; bri = 0.015f; }
    else if (!_stricmp(look, "mono")) { sat = 0.0f; con = 1.05f; }
    const auto clampd = [](double v, double lo, double hi) { return v < lo ? lo : v > hi ? hi : v; };
    sat *= (float)(clampd(colour_pct, 0.0, 200.0) / 100.0);
    con *= (float)(clampd(contrast_pct, 50.0, 150.0) / 100.0);
    bri += (float)(clampd(bright, -20.0, 20.0) / 100.0);
    warm += (float)(clampd(warmth, -20.0, 20.0) / 100.0);
    if (out) {
        out->bright = bri; out->contrast = con; out->sat = sat; out->gamma = 1.0f;
        out->gain[0] = 1.0f + warm; out->gain[1] = 1.0f; out->gain[2] = 1.0f - warm;
        out->rows = 0.0f;
    }
    return fabsf(sat - 1.0f) > 0.001f || fabsf(con - 1.0f) > 0.001f || fabsf(bri) > 0.001f || fabsf(warm) > 0.001f;
}

void model(const Params& p, const float in[3], float out[3])
{
    float c[3];
    for (int i = 0; i < 3; i++) c[i] = in[i] * p.gain[i];
    const float l = c[0] * 0.2126f + c[1] * 0.7152f + c[2] * 0.0722f;
    for (int i = 0; i < 3; i++) {
        float v = l + (c[i] - l) * p.sat;
        v = (v - 0.5f) * p.contrast + 0.5f + p.bright;
        v = v < 0.0f ? 0.0f : v > 1.0f ? 1.0f : v;
        out[i] = powf(v, p.gamma);
    }
}

bool pixels_from_setting(const char* rows, Params* p)
{
    const int n = rows ? atoi(rows) : 0;
    const bool on = n == 480 || n == 360 || n == 240 || n == 144;
    if (p) p->rows = on ? (float)n : 0.0f;
    return on;
}

unsigned block_size(const Params& p, unsigned height)
{
    if (!(p.rows > 0.0f)) return 0;
    const unsigned b = (unsigned)((float)height / p.rows + 0.5f);
    return b < 1 ? 1 : b;
}

void block_source(unsigned block, unsigned x, unsigned y, unsigned w, unsigned h, unsigned* sx, unsigned* sy)
{
    if (!block) { *sx = x; *sy = y; return; }
    const unsigned qx = x / block * block + block / 2, qy = y / block * block + block / 2;
    *sx = qx < w - 1 ? qx : w - 1;
    *sy = qy < h - 1 ? qy : h - 1;
}

void block_colour(unsigned block, unsigned x, unsigned y, const float c[3], float out[3])
{
    if (!block) { for (int i = 0; i < 3; i++) out[i] = c[i]; return; }
    const float d = (k_bayer[(y / block & 3) * 4 + (x / block & 3)] + 0.5f) / 16.0f - 0.5f;
    for (int i = 0; i < 3; i++) {
        const float v = floorf(c[i] * 31.0f + 0.5f + d) / 31.0f;
        out[i] = v < 0.0f ? 0.0f : v > 1.0f ? 1.0f : v;
    }
}

}  // namespace gt5look
