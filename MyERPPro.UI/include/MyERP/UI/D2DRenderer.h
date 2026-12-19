#pragma once
#include "MyERP/UI/Export.h"
#include "MyERP/UI/Theme.h"
#include "MyERP/Core/Types.h"
#include <windows.h>
#include <d2d1.h>
#include <dwrite.h>
#include <string>
#include <vector>

namespace MyERP::UI {

class MYERP_UI_API D2DRenderer {
public:
    D2DRenderer();
    ~D2DRenderer();

    bool Initialize(HWND hwnd);
    void Resize(UINT width, UINT height);
    void BeginDraw();
    HRESULT EndDraw();
    bool Ready() const { return m_rt != nullptr; }

    ID2D1HwndRenderTarget* RT() const { return m_rt; }
    IDWriteTextFormat* FontSmall() const { return m_fontSmall; }
    IDWriteTextFormat* FontBody() const { return m_fontBody; }
    IDWriteTextFormat* FontBold() const { return m_fontBold; }
    IDWriteTextFormat* FontTitle() const { return m_fontTitle; }
    IDWriteTextFormat* FontKPI() const { return m_fontKPI; }

    void FillRoundRect(D2D1_RECT_F rc, float r, D2D1_COLOR_F color);
    void StrokeRoundRect(D2D1_RECT_F rc, float r, D2D1_COLOR_F color, float width = 1.0f);
    void DrawTextStr(const std::string& utf8, D2D1_RECT_F rc, IDWriteTextFormat* fmt,
                     D2D1_COLOR_F color, DWRITE_TEXT_ALIGNMENT align = DWRITE_TEXT_ALIGNMENT_LEADING);

    void DrawKpiCard(D2D1_RECT_F rc, const std::string& title, const std::string& value,
                     const std::string& subtitle, D2D1_COLOR_F accent, const ThemePalette& theme);

    void DrawBarChart(D2D1_RECT_F rc, const std::string& title,
                      const std::vector<Core::MonthlyMetric>& series, const ThemePalette& theme);

    void DrawExpenseChart(D2D1_RECT_F rc, const std::string& title,
                          const std::vector<Core::CategoryAmount>& items, const ThemePalette& theme);

private:
    void CreateDeviceResources();
    void DiscardDeviceResources();

    HWND m_hwnd = nullptr;
    ID2D1Factory* m_d2dFactory = nullptr;
    IDWriteFactory* m_dwriteFactory = nullptr;
    ID2D1HwndRenderTarget* m_rt = nullptr;
    ID2D1SolidColorBrush* m_brush = nullptr;

    IDWriteTextFormat* m_fontSmall = nullptr;
    IDWriteTextFormat* m_fontBody = nullptr;
    IDWriteTextFormat* m_fontBold = nullptr;
    IDWriteTextFormat* m_fontTitle = nullptr;
    IDWriteTextFormat* m_fontKPI = nullptr;
};

} // namespace MyERP::UI
