#include "Runtime.h"
#include "WorkshopOverlay.h"

#include <d3d11.h>
#include <dxgi.h>
#include <wrl/client.h>
#include <SpriteBatch.h>
#include <SimpleMath.h>

#include <algorithm>
#include <array>
#include <cctype>
#include <cstdint>
#include <format>
#include <memory>
#include <mutex>

namespace vf {
namespace {
using Microsoft::WRL::ComPtr;
using DirectX::XMFLOAT2;
using DirectX::XMVECTOR;

std::mutex overlayMutex;
OverlaySnapshot currentOverlay{};

using PresentFn = HRESULT(__stdcall*)(IDXGISwapChain*, UINT, UINT);
PresentFn originalPresent{};
bool hookInstalled{};
bool initFailed{};

ComPtr<ID3D11Device> gDevice;
ComPtr<ID3D11DeviceContext> gContext;
ComPtr<ID3D11ShaderResourceView> gWhiteSRV;
ComPtr<ID3D11ShaderResourceView> gFontSRV;
std::unique_ptr<DirectX::SpriteBatch> gBatch;

// Compact 5x7 uppercase/ASCII bitmap glyph lookup (32..95)
constexpr std::array<std::uint8_t, 7> glyphRows(char ch)
{
    const char c = (ch >= 'a' && ch <= 'z') ? static_cast<char>(ch - ('a' - 'A')) : ch;
    switch (c) {
    case 'A': return {0x0E,0x11,0x11,0x1F,0x11,0x11,0x11};
    case 'B': return {0x1E,0x11,0x11,0x1E,0x11,0x11,0x1E};
    case 'C': return {0x0E,0x11,0x10,0x10,0x10,0x11,0x0E};
    case 'D': return {0x1C,0x12,0x11,0x11,0x11,0x12,0x1C};
    case 'E': return {0x1F,0x10,0x10,0x1E,0x10,0x10,0x1F};
    case 'F': return {0x1F,0x10,0x10,0x1E,0x10,0x10,0x10};
    case 'G': return {0x0E,0x11,0x10,0x17,0x11,0x11,0x0F};
    case 'H': return {0x11,0x11,0x11,0x1F,0x11,0x11,0x11};
    case 'I': return {0x0E,0x04,0x04,0x04,0x04,0x04,0x0E};
    case 'J': return {0x07,0x02,0x02,0x02,0x12,0x12,0x0C};
    case 'K': return {0x11,0x12,0x14,0x18,0x14,0x12,0x11};
    case 'L': return {0x10,0x10,0x10,0x10,0x10,0x10,0x1F};
    case 'M': return {0x11,0x1B,0x15,0x15,0x11,0x11,0x11};
    case 'N': return {0x11,0x19,0x15,0x13,0x11,0x11,0x11};
    case 'O': return {0x0E,0x11,0x11,0x11,0x11,0x11,0x0E};
    case 'P': return {0x1E,0x11,0x11,0x1E,0x10,0x10,0x10};
    case 'Q': return {0x0E,0x11,0x11,0x11,0x15,0x12,0x0D};
    case 'R': return {0x1E,0x11,0x11,0x1E,0x14,0x12,0x11};
    case 'S': return {0x0F,0x10,0x10,0x0E,0x01,0x01,0x1E};
    case 'T': return {0x1F,0x04,0x04,0x04,0x04,0x04,0x04};
    case 'U': return {0x11,0x11,0x11,0x11,0x11,0x11,0x0E};
    case 'V': return {0x11,0x11,0x11,0x11,0x11,0x0A,0x04};
    case 'W': return {0x11,0x11,0x11,0x15,0x15,0x1B,0x11};
    case 'X': return {0x11,0x11,0x0A,0x04,0x0A,0x11,0x11};
    case 'Y': return {0x11,0x11,0x0A,0x04,0x04,0x04,0x04};
    case 'Z': return {0x1F,0x01,0x02,0x04,0x08,0x10,0x1F};
    case '0': return {0x0E,0x11,0x13,0x15,0x19,0x11,0x0E};
    case '1': return {0x04,0x0C,0x04,0x04,0x04,0x04,0x0E};
    case '2': return {0x0E,0x11,0x01,0x06,0x08,0x10,0x1F};
    case '3': return {0x1E,0x01,0x01,0x0E,0x01,0x01,0x1E};
    case '4': return {0x02,0x06,0x0A,0x12,0x1F,0x02,0x02};
    case '5': return {0x1F,0x10,0x1E,0x01,0x01,0x11,0x0E};
    case '6': return {0x06,0x08,0x10,0x1E,0x11,0x11,0x0E};
    case '7': return {0x1F,0x01,0x02,0x04,0x08,0x08,0x08};
    case '8': return {0x0E,0x11,0x11,0x0E,0x11,0x11,0x0E};
    case '9': return {0x0E,0x11,0x11,0x0F,0x01,0x02,0x0C};
    case ':': return {0x00,0x04,0x04,0x00,0x04,0x04,0x00};
    case '.': return {0x00,0x00,0x00,0x00,0x00,0x04,0x04};
    case ',': return {0x00,0x00,0x00,0x00,0x04,0x04,0x08};
    case '-': return {0x00,0x00,0x00,0x1F,0x00,0x00,0x00};
    case '+': return {0x00,0x04,0x04,0x1F,0x04,0x04,0x00};
    case '/': return {0x01,0x02,0x02,0x04,0x08,0x08,0x10};
    case '|': return {0x04,0x04,0x04,0x04,0x04,0x04,0x04};
    case '[': return {0x0E,0x08,0x08,0x08,0x08,0x08,0x0E};
    case ']': return {0x0E,0x02,0x02,0x02,0x02,0x02,0x0E};
    case '(': return {0x02,0x04,0x08,0x08,0x08,0x04,0x02};
    case ')': return {0x08,0x04,0x02,0x02,0x02,0x04,0x08};
    case '&': return {0x0C,0x12,0x14,0x08,0x15,0x12,0x0D};
    case '!': return {0x04,0x04,0x04,0x04,0x04,0x00,0x04};
    case '#': return {0x0A,0x1F,0x0A,0x0A,0x1F,0x0A,0x00};
    default:  return {0x00,0x00,0x00,0x00,0x00,0x00,0x00};
    }
}

bool ensureResources(IDXGISwapChain* swapChain)
{
    if (gBatch && gWhiteSRV && gFontSRV) return true;
    if (initFailed || !swapChain) return false;

    if (FAILED(swapChain->GetDevice(__uuidof(ID3D11Device), reinterpret_cast<void**>(gDevice.GetAddressOf()))) || !gDevice) {
        initFailed = true;
        return false;
    }
    gDevice->GetImmediateContext(gContext.GetAddressOf());
    if (!gContext) {
        initFailed = true;
        return false;
    }

    // 1x1 white pixel texture
    const std::uint32_t whitePixel = 0xFFFFFFFFu;
    D3D11_TEXTURE2D_DESC td{};
    td.Width = 1;
    td.Height = 1;
    td.MipLevels = 1;
    td.ArraySize = 1;
    td.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    td.SampleDesc.Count = 1;
    td.Usage = D3D11_USAGE_IMMUTABLE;
    td.BindFlags = D3D11_BIND_SHADER_RESOURCE;
    D3D11_SUBRESOURCE_DATA init{&whitePixel, 4, 0};
    ComPtr<ID3D11Texture2D> whiteTex;
    if (FAILED(gDevice->CreateTexture2D(&td, &init, whiteTex.GetAddressOf())) ||
        FAILED(gDevice->CreateShaderResourceView(whiteTex.Get(), nullptr, gWhiteSRV.GetAddressOf()))) {
        initFailed = true;
        return false;
    }

    // 96-char x 6x8 bitmap font atlas (576 x 8)
    constexpr int cellW = 6;
    constexpr int cellH = 8;
    constexpr int chars = 96;
    std::vector<std::uint32_t> pixels(chars * cellW * cellH, 0u);
    for (int ci = 0; ci < chars; ++ci) {
        const auto rows = glyphRows(static_cast<char>(32 + ci));
        for (int y = 0; y < 7; ++y) {
            for (int x = 0; x < 5; ++x) {
                if ((rows[static_cast<std::size_t>(y)] >> (4 - x)) & 1) {
                    pixels[static_cast<std::size_t>(y * (chars * cellW) + ci * cellW + x)] = 0xFFFFFFFFu;
                }
            }
        }
    }
    D3D11_TEXTURE2D_DESC fd{};
    fd.Width = chars * cellW;
    fd.Height = cellH;
    fd.MipLevels = 1;
    fd.ArraySize = 1;
    fd.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    fd.SampleDesc.Count = 1;
    fd.Usage = D3D11_USAGE_IMMUTABLE;
    fd.BindFlags = D3D11_BIND_SHADER_RESOURCE;
    D3D11_SUBRESOURCE_DATA finit{pixels.data(), static_cast<UINT>(chars * cellW * 4), 0};
    ComPtr<ID3D11Texture2D> fontTex;
    if (FAILED(gDevice->CreateTexture2D(&fd, &finit, fontTex.GetAddressOf())) ||
        FAILED(gDevice->CreateShaderResourceView(fontTex.Get(), nullptr, gFontSRV.GetAddressOf()))) {
        initFailed = true;
        return false;
    }

    try {
        gBatch = std::make_unique<DirectX::SpriteBatch>(gContext.Get());
    } catch (...) {
        initFailed = true;
        return false;
    }
    REX::INFO("[overlay] event=d3d11_bottom_bar_initialized");
    return true;
}

void drawRect(float x, float y, float w, float h, XMVECTOR color)
{
    RECT dst{
        static_cast<LONG>(x),
        static_cast<LONG>(y),
        static_cast<LONG>(x + w),
        static_cast<LONG>(y + h)
    };
    gBatch->Draw(gWhiteSRV.Get(), dst, color);
}

void drawBorder(float x, float y, float w, float h, float t, XMVECTOR color)
{
    drawRect(x, y, w, t, color);
    drawRect(x, y + h - t, w, t, color);
    drawRect(x, y, t, h, color);
    drawRect(x + w - t, y, t, h, color);
}

void drawText(std::string_view text, float x, float y, float scale, XMVECTOR color)
{
    float cx = x;
    for (char ch : text) {
        const unsigned char uc = static_cast<unsigned char>(std::toupper(static_cast<unsigned char>(ch)));
        const int idx = (uc >= 32 && uc < 128) ? (uc - 32) : 0;
        RECT src{idx * 6, 0, idx * 6 + 5, 7};
        RECT dst{
            static_cast<LONG>(cx),
            static_cast<LONG>(y),
            static_cast<LONG>(cx + 5.f * scale),
            static_cast<LONG>(y + 7.f * scale)
        };
        gBatch->Draw(gFontSRV.Get(), dst, &src, color);
        cx += 6.f * scale;
    }
}

void drawBlueprintIcon(float x, float y, float w, float h, Blueprint bp, XMVECTOR color)
{
    // Draw clean isometric/footprint 3D-style miniature box scaled to blueprint width x depth
    const auto& def = GetBlueprint(bp);
    const float maxDim = static_cast<float>(std::max<std::uint8_t>({def.width, def.depth, 2}));
    const float bw = (w * 0.56f) * (static_cast<float>(def.width) / maxDim);
    const float bd = (h * 0.44f) * (static_cast<float>(def.depth) / maxDim);
    const float bx = x + (w - bw) * 0.5f;
    const float by = y + (h - bd) * 0.5f + 5.f;
    // Roof / upper shadow offset for pseudo-3D depth
    drawBorder(bx + 5.f, by - 7.f, bw, bd, 1.5f, DirectX::XMVectorSet(0.45f, 0.85f, 0.65f, 0.7f));
    drawRect(bx, by, bw, bd, DirectX::XMVectorSet(0.18f, 0.32f, 0.24f, 0.65f));
    drawBorder(bx, by, bw, bd, 2.f, color);
    // Front door indicator bar
    drawRect(bx + bw * 0.35f, by + bd - 2.f, bw * 0.30f, 4.f, DirectX::XMVectorSet(0.95f, 0.82f, 0.35f, 1.f));
}

void renderBottomBar(IDXGISwapChain* swapChain, const OverlaySnapshot& snap)
{
    if (!ensureResources(swapChain)) return;

    ComPtr<ID3D11Texture2D> backBuffer;
    if (FAILED(swapChain->GetBuffer(0, __uuidof(ID3D11Texture2D), reinterpret_cast<void**>(backBuffer.GetAddressOf()))) || !backBuffer) {
        return;
    }
    D3D11_TEXTURE2D_DESC bbDesc{};
    backBuffer->GetDesc(&bbDesc);
    const float screenW = static_cast<float>(bbDesc.Width);
    const float screenH = static_cast<float>(bbDesc.Height);
    if (screenW < 320.f || screenH < 240.f) return;

    ComPtr<ID3D11RenderTargetView> rtv;
    if (FAILED(gDevice->CreateRenderTargetView(backBuffer.Get(), nullptr, rtv.GetAddressOf())) || !rtv) {
        return;
    }

    ID3D11RenderTargetView* prevRTV = nullptr;
    ID3D11DepthStencilView* prevDSV = nullptr;
    gContext->OMGetRenderTargets(1, &prevRTV, &prevDSV);
    UINT numVP = 1;
    D3D11_VIEWPORT prevVP{};
    gContext->RSGetViewports(&numVP, &prevVP);

    D3D11_VIEWPORT vp{0.f, 0.f, screenW, screenH, 0.f, 1.f};
    gContext->OMSetRenderTargets(1, rtv.GetAddressOf(), nullptr);
    gContext->RSSetViewports(1, &vp);

    const float barH = std::clamp(screenH * 0.25f, 185.f, 250.f);
    const float barY = screenH - barH;
    const float pad = 18.f;

    const XMVECTOR bgDark = DirectX::XMVectorSet(0.05f, 0.08f, 0.07f, 0.88f);
    const XMVECTOR cardBg = DirectX::XMVectorSet(0.09f, 0.14f, 0.12f, 0.92f);
    const XMVECTOR cardSel = DirectX::XMVectorSet(0.14f, 0.30f, 0.20f, 0.96f);
    const XMVECTOR accent = DirectX::XMVectorSet(0.32f, 0.92f, 0.56f, 1.0f);
    const XMVECTOR warnRed = DirectX::XMVectorSet(0.95f, 0.32f, 0.28f, 1.0f);
    const XMVECTOR textHi = DirectX::XMVectorSet(0.93f, 0.97f, 0.94f, 1.0f);
    const XMVECTOR textDim = DirectX::XMVectorSet(0.65f, 0.76f, 0.70f, 1.0f);
    const XMVECTOR goldCol = DirectX::XMVectorSet(0.96f, 0.82f, 0.38f, 1.0f);

    gBatch->Begin();

    // Main Fallout 4 workshop bottom panel
    drawRect(0.f, barY, screenW, barH, bgDark);
    drawRect(0.f, barY, screenW, 3.f, snap.valid ? accent : warnRed);

    // Row 1: Category ribbon tabs + Thane global stock on right
    float tabX = pad;
    const float tabY = barY + 10.f;
    for (std::size_t c = 0; c < kWorkshopCategories.size(); ++c) {
        const auto label = std::format("[{}] {}", c + 1, kWorkshopCategories[c].shortTag);
        const float tabW = static_cast<float>(label.size()) * 11.5f + 22.f;
        const bool selected = (c == snap.categoryIndex);
        drawRect(tabX, tabY, tabW, 26.f, selected ? cardSel : cardBg);
        drawBorder(tabX, tabY, tabW, 26.f, selected ? 2.f : 1.f, selected ? accent : textDim);
        drawText(label, tabX + 10.f, tabY + 7.f, 1.8f, selected ? accent : textDim);
        tabX += tabW + 8.f;
    }

    const auto stockLine = std::format("LV {}/5  |  TIMBER {}  |  STONE {}  |  GOLD {}",
        snap.villageLevel, snap.stockTimber, snap.stockStone, snap.treasury);
    const float stockW = static_cast<float>(stockLine.size()) * 10.5f;
    drawText(stockLine, std::max(tabX + 10.f, screenW - stockW - pad), tabY + 7.f, 1.7f, goldCol);

    // Row 2: Building cards in active category
    const auto& cat = kWorkshopCategories[std::min(snap.categoryIndex, kWorkshopCategories.size() - 1)];
    const float cardsY = tabY + 34.f;
    const float cardH = barH - 96.f;
    const float cardW = std::clamp((screenW - pad * 2.f - 12.f * 4.f) / 5.f, 195.f, 290.f);
    for (std::size_t i = 0; i < cat.count; ++i) {
        const Blueprint bp = cat.items[i];
        const auto& def = GetBlueprint(bp);
        const auto reqLv = RequiredLevel(bp);
        const bool sel = (i == snap.itemIndex);
        const bool lockedLv = reqLv > snap.villageLevel;
        const float cx = pad + static_cast<float>(i) * (cardW + 12.f);

        drawRect(cx, cardsY, cardW, cardH, sel ? cardSel : cardBg);
        const XMVECTOR borderCol = sel ? (snap.valid ? accent : warnRed) : (lockedLv ? warnRed : textDim);
        drawBorder(cx, cardsY, cardW, cardH, sel ? 2.5f : 1.f, borderCol);

        drawBlueprintIcon(cx + 8.f, cardsY + 8.f, 64.f, cardH - 16.f, bp, borderCol);
        drawText(def.name, cx + 78.f, cardsY + 12.f, 1.65f, sel ? textHi : textDim);
        const auto sizeLine = std::format("{}X{}   LV {}", def.width, def.depth, reqLv);
        drawText(sizeLine, cx + 78.f, cardsY + 32.f, 1.4f, lockedLv ? warnRed : goldCol);
        const auto cost = (snap.material == Material::Wood) ? def.wood : def.stone;
        const auto costLine = std::format("T:{}  S:{}", cost.timber, cost.stone);
        drawText(costLine, cx + 78.f, cardsY + 50.f, 1.4f, textHi);
    }

    // Row 3: Purpose description + live status + controls footer
    const float infoY = cardsY + cardH + 8.f;
    const auto statusLine = std::format("{}  |  {}  {} DEG  |  {}  |  {}",
        snap.purposeText,
        snap.freePlace ? "FREE BUILD" : "GRID SNAP",
        snap.rotation,
        snap.instantBuild ? "INSTANT" : "GHOST BUILD",
        snap.statusText);
    drawText(statusLine, pad, infoY, 1.55f, snap.valid ? accent : warnRed);

    const std::string_view controls =
        "[WASD] PAN  [Z] ZOOM  [Q/E] ROTATE  [1-5/ARROWS] SELECT  [G] FREE/GRID  [M] MAT  [ENTER] PLACE  [B/ESC] EXIT";
    drawText(controls, pad, infoY + 22.f, 1.35f, textDim);

    gBatch->End();

    gContext->OMSetRenderTargets(1, &prevRTV, prevDSV);
    if (prevRTV) prevRTV->Release();
    if (prevDSV) prevDSV->Release();
    if (numVP > 0) gContext->RSSetViewports(numVP, &prevVP);
}

HRESULT __stdcall hookedPresent(IDXGISwapChain* swapChain, UINT syncInterval, UINT flags)
{
    OverlaySnapshot snap{};
    {
        std::scoped_lock lock(overlayMutex);
        snap = currentOverlay;
    }
    if (snap.visible) {
        renderBottomBar(swapChain, snap);
    }
    return originalPresent(swapChain, syncInterval, flags);
}
} // namespace

void installWorkshopOverlay()
{
    if (hookInstalled) return;
    auto* renderer = RE::BSGraphics::Renderer::GetSingleton();
    if (!renderer) {
        REX::WARN("[overlay] event=hook_skipped reason=renderer_null");
        return;
    }
    auto* swapChain = reinterpret_cast<IDXGISwapChain*>(renderer->GetRuntimeData().renderWindows[0].swapChain);
    if (!swapChain) {
        REX::WARN("[overlay] event=hook_skipped reason=swapchain_null");
        return;
    }
    auto** vtable = *reinterpret_cast<void***>(swapChain);
    if (!vtable || !vtable[8]) {
        REX::WARN("[overlay] event=hook_skipped reason=vtable_invalid");
        return;
    }
    DWORD oldProtect{};
    if (!::VirtualProtect(&vtable[8], sizeof(void*), PAGE_EXECUTE_READWRITE, &oldProtect)) {
        REX::WARN("[overlay] event=hook_skipped reason=virtualprotect_failed");
        return;
    }
    originalPresent = reinterpret_cast<PresentFn>(vtable[8]);
    vtable[8] = reinterpret_cast<void*>(&hookedPresent);
    ::VirtualProtect(&vtable[8], sizeof(void*), oldProtect, &oldProtect);
    hookInstalled = true;
    REX::INFO("[overlay] event=present_hook_installed");
}

void setWorkshopOverlay(const OverlaySnapshot& snapshot)
{
    std::scoped_lock lock(overlayMutex);
    currentOverlay = snapshot;
}

void hideWorkshopOverlay()
{
    std::scoped_lock lock(overlayMutex);
    currentOverlay.visible = false;
}
} // namespace vf
