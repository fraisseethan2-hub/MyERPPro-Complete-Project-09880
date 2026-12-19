#include "MyERP/UI/D2DRenderer.h"
#include "MyERP/Core/Utils.h"
#include <algorithm>

namespace MyERP::UI {

namespace {
template<typename T> void SafeRelease(T*& p) { if (p) { p->Release(); p = nullptr; } }
}

D2DRenderer::D2DRenderer() = default;

D2DRenderer::~D2DRenderer() {
    DiscardDeviceResources();
    SafeRelease(m_fontSmall);
    SafeRelease(m_fontBody);
    SafeRelease(m_fontBold);
    SafeRelease(m_fontTitle);
    SafeRelease(m_fontKPI);
    SafeRelease(m_dwriteFactory);
    SafeRelease(m_d2dFactory);
}

bool D2DRenderer::Initialize(HWND hwnd) {
    m_hwnd = hwnd;
    if (FAILED(D2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED, &m_d2dFactory))) return false;
    if (FAILED(DWriteCreateFactory(DWRITE_FACTORY_TYPE_SHARED, __uuidof(IDWriteFactory), reinterpret_cast<IUnknown**>(&m_dwriteFactory)))) return false;

    auto mkFont = [&](float size, DWRITE_FONT_WEIGHT weight, IDWriteTextFormat** out) {
        m_dwriteFactory->CreateTextFormat(L"Segoe UI", nullptr, weight,
            DWRITE_FONT_STYLE_NORMAL, DWRITE_FONT_STRETCH_NORMAL, size, L"fr-FR", out);
        if (*out) (*out)->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
    };
    mkFont(11.5f, DWRITE_FONT_WEIGHT_NORMAL, &m_fontSmall);
    mkFont(13.0f, DWRITE_FONT_WEIGHT_NORMAL, &m_fontBody);
    mkFont(13.5f, DWRITE_FONT_WEIGHT_SEMI_BOLD, &m_fontBold);
    mkFont(20.0f, DWRITE_FONT_WEIGHT_BOLD, &m_fontTitle);
    mkFont(24.0f, DWRITE_FONT_WEIGHT_BOLD, &m_fontKPI);

    CreateDeviceResources();
    return m_rt != nullptr;
}

void D2DRenderer::CreateDeviceResources() {
    if (m_rt || !m_hwnd) return;
    RECT rc{};
    GetClientRect(m_hwnd, &rc);
    D2D1_SIZE_U sz = D2D1::SizeU(std::max<LONG>(1, rc.right - rc.left), std::max<LONG>(1, rc.bottom - rc.top));
    HRESULT hr = m_d2dFactory->CreateHwndRenderTarget(
        D2D1::RenderTargetProperties(),
        D2D1::HwndRenderTargetProperties(m_hwnd, sz),
        &m_rt);
    if (SUCCEEDED(hr)) {
        m_rt->CreateSolidColorBrush(D2D1::ColorF(D2D1::ColorF::Black), &m_brush);
    }
}

void D2DRenderer::DiscardDeviceResources() {
    SafeRelease(m_brush);
    SafeRelease(m_rt);
}

void D2DRenderer::Resize(UINT width, UINT height) {
    if (m_rt) {
        m_rt->Resize(D2D1::SizeU(std::max<UINT>(1, width), std::max<UINT>(1, height)));
    }
}

void D2DRenderer::BeginDraw() {
    CreateDeviceResources();
    if (m_rt) m_rt->BeginDraw();
}

HRESULT D2DRenderer::EndDraw() {
    if (!m_rt) return E_FAIL;
    HRESULT hr = m_rt->EndDraw();
    if (hr == D2DERR_RECREATE_TARGET) DiscardDeviceResources();
    return hr;
}

void D2DRenderer::FillRoundRect(D2D1_RECT_F rc, float r, D2D1_COLOR_F color) {
    if (!m_rt || !m_brush) return;
    m_brush->SetColor(color);
    m_rt->FillRoundedRectangle(D2D1::RoundedRect(rc, r, r), m_brush);
}

void D2DRenderer::StrokeRoundRect(D2D1_RECT_F rc, float r, D2D1_COLOR_F color, float width) {
    if (!m_rt || !m_brush) return;
    m_brush->SetColor(color);
    m_rt->DrawRoundedRectangle(D2D1::RoundedRect(rc, r, r), m_brush, width);
}

void D2DRenderer::DrawTextStr(const std::string& utf8, D2D1_RECT_F rc, IDWriteTextFormat* fmt,
                              D2D1_COLOR_F color, DWRITE_TEXT_ALIGNMENT align) {
    if (!m_rt || !m_brush || !fmt) return;
    m_brush->SetColor(color);
    fmt->SetTextAlignment(align);
    std::wstring wide = Core::Utils::Utf8ToWide(utf8);
    m_rt->DrawText(wide.c_str(), static_cast<UINT32>(wide.size()), fmt, rc, m_brush,
                   D2D1_DRAW_TEXT_OPTIONS_CLIP);
}

void D2DRenderer::DrawKpiCard(D2D1_RECT_F rc, const std::string& title, const std::string& value,
                              const std::string& subtitle, D2D1_COLOR_F accent, const ThemePalette& theme) {
    FillRoundRect(rc, 10.0f, theme.cardBg);
    StrokeRoundRect(rc, 10.0f, theme.border, 1.0f);
    // Accent left pill
    D2D1_RECT_F pill{rc.left, rc.top + 14.0f, rc.left + 4.5f, rc.bottom - 14.0f};
    FillRoundRect(pill, 2.5f, accent);

    DrawTextStr(title, {rc.left + 18, rc.top + 12, rc.right - 12, rc.top + 32}, m_fontSmall, theme.textSecondary);
    DrawTextStr(value, {rc.left + 18, rc.top + 34, rc.right - 12, rc.top + 70}, m_fontKPI, theme.textPrimary);
    DrawTextStr(subtitle, {rc.left + 18, rc.bottom - 28, rc.right - 12, rc.bottom - 8}, m_fontSmall, accent);
}

void D2DRenderer::DrawBarChart(D2D1_RECT_F rc, const std::string& title,
                               const std::vector<Core::MonthlyMetric>& series, const ThemePalette& theme) {
    FillRoundRect(rc, 10.0f, theme.cardBg);
    StrokeRoundRect(rc, 10.0f, theme.border, 1.0f);
    DrawTextStr(title, {rc.left + 18, rc.top + 12, rc.right - 18, rc.top + 36}, m_fontBold, theme.textPrimary);

    if (series.empty()) return;
    double maxVal = 100.0;
    for (const auto& m : series) {
        maxVal = std::max({maxVal, m.revenue, m.expenses});
    }

    float plotLeft = rc.left + 24.0f;
    float plotRight = rc.right - 24.0f;
    float plotTop = rc.top + 52.0f;
    float plotBottom = rc.bottom - 38.0f;
    float plotW = std::max(10.0f, plotRight - plotLeft);
    float plotH = std::max(10.0f, plotBottom - plotTop);

    // Grid lines
    m_brush->SetColor(theme.border);
    for (int i = 0; i <= 3; ++i) {
        float y = plotTop + (plotH * i / 3.0f);
        m_rt->DrawLine({plotLeft, y}, {plotRight, y}, m_brush, 0.7f);
    }

    float groupW = plotW / static_cast<float>(series.size());
    float barW = std::min(28.0f, groupW * 0.30f);

    for (size_t i = 0; i < series.size(); ++i) {
        float cx = plotLeft + groupW * (i + 0.5f);
        float revH = static_cast<float>((series[i].revenue / maxVal) * plotH);
        float expH = static_cast<float>((series[i].expenses / maxVal) * plotH);

        FillRoundRect({cx - barW - 2, plotBottom - std::max(2.0f, revH), cx - 2, plotBottom}, 4.0f, theme.accent);
        FillRoundRect({cx + 2, plotBottom - std::max(2.0f, expH), cx + barW + 2, plotBottom}, 4.0f, theme.warning);
        DrawTextStr(series[i].monthLabel, {cx - groupW * 0.5f, plotBottom + 6, cx + groupW * 0.5f, plotBottom + 28},
                    m_fontSmall, theme.textSecondary, DWRITE_TEXT_ALIGNMENT_CENTER);
    }

    // Legend
    DrawTextStr("■ CA HT", {rc.right - 160, rc.top + 14, rc.right - 90, rc.top + 34}, m_fontSmall, theme.accent, DWRITE_TEXT_ALIGNMENT_TRAILING);
    DrawTextStr("■ Charges", {rc.right - 88, rc.top + 14, rc.right - 18, rc.top + 34}, m_fontSmall, theme.warning, DWRITE_TEXT_ALIGNMENT_TRAILING);
}

void D2DRenderer::DrawExpenseChart(D2D1_RECT_F rc, const std::string& title,
                                   const std::vector<Core::CategoryAmount>& items, const ThemePalette& theme) {
    FillRoundRect(rc, 10.0f, theme.cardBg);
    StrokeRoundRect(rc, 10.0f, theme.border, 1.0f);
    DrawTextStr(title, {rc.left + 18, rc.top + 12, rc.right - 18, rc.top + 36}, m_fontBold, theme.textPrimary);

    if (items.empty()) {
        DrawTextStr("Aucune charge enregistrée", {rc.left + 18, rc.top + 60, rc.right - 18, rc.top + 90}, m_fontBody, theme.textSecondary);
        return;
    }
    double total = 0.0;
    for (const auto& it : items) total += it.amount;
    if (total <= 0.0) total = 1.0;

    const D2D1_COLOR_F colors[] = {
        theme.accent, theme.warning, theme.success, theme.danger,
        D2D1::ColorF(0.49f, 0.35f, 0.85f, 1.0f)
    };

    float y = rc.top + 54.0f;
    float barMaxW = std::max(40.0f, (rc.right - rc.left) - 40.0f);
    for (size_t i = 0; i < items.size() && y + 40.0f < rc.bottom; ++i) {
        double pct = items[i].amount / total;
        std::string label = items[i].label.size() > 30 ? items[i].label.substr(0, 30) + "…" : items[i].label;
        DrawTextStr(label, {rc.left + 20, y, rc.right - 110, y + 20}, m_fontSmall, theme.textPrimary);
        DrawTextStr(Core::Utils::FormatMoney(items[i].amount), {rc.right - 115, y, rc.right - 20, y + 20},
                    m_fontSmall, theme.textSecondary, DWRITE_TEXT_ALIGNMENT_TRAILING);
        FillRoundRect({rc.left + 20, y + 22, rc.left + 20 + barMaxW, y + 32}, 4.0f, theme.border);
        FillRoundRect({rc.left + 20, y + 22, rc.left + 20 + static_cast<float>(barMaxW * pct), y + 32}, 4.0f, colors[i % 5]);
        y += 44.0f;
    }
}

} // namespace MyERP::UI
