#pragma once
#include <d2d1.h>
#include <string>
#include <cstdint>

namespace MyERP::UI {

struct ThemePalette {
    bool dark = false;
    D2D1_COLOR_F accent{};
    D2D1_COLOR_F accentHover{};
    D2D1_COLOR_F appBg{};
    D2D1_COLOR_F sidebarBg{};
    D2D1_COLOR_F sidebarActiveBg{};
    D2D1_COLOR_F headerBg{};
    D2D1_COLOR_F cardBg{};
    D2D1_COLOR_F border{};
    D2D1_COLOR_F textPrimary{};
    D2D1_COLOR_F textSecondary{};
    D2D1_COLOR_F sidebarText{};
    D2D1_COLOR_F success{};
    D2D1_COLOR_F warning{};
    D2D1_COLOR_F danger{};
    COLORREF winBgColor = RGB(244, 246, 250);
    COLORREF winCardColor = RGB(255, 255, 255);
    COLORREF winTextColor = RGB(24, 34, 48);

    static D2D1_COLOR_F HexToColor(const std::string& hex, float alpha = 1.0f) {
        if (hex.size() == 7 && hex[0] == '#') {
            unsigned int v = 0;
            if (sscanf_s(hex.c_str() + 1, "%x", &v) == 1) {
                return D2D1::ColorF(((v >> 16) & 0xFF) / 255.0f,
                                    ((v >> 8) & 0xFF) / 255.0f,
                                    (v & 0xFF) / 255.0f, alpha);
            }
        }
        return D2D1::ColorF(0.06f, 0.30f, 0.61f, alpha);
    }

    static ThemePalette Light(const std::string& accentHex = "#0F4C9C") {
        ThemePalette p;
        p.dark = false;
        p.accent = HexToColor(accentHex);
        p.accentHover = D2D1::ColorF(p.accent.r * 0.85f, p.accent.g * 0.85f, p.accent.b * 0.85f, 1.0f);
        p.appBg = D2D1::ColorF(0.953f, 0.961f, 0.976f, 1.0f);
        p.sidebarBg = D2D1::ColorF(0.075f, 0.118f, 0.192f, 1.0f);
        p.sidebarActiveBg = D2D1::ColorF(p.accent.r, p.accent.g, p.accent.b, 0.92f);
        p.headerBg = D2D1::ColorF(1.0f, 1.0f, 1.0f, 1.0f);
        p.cardBg = D2D1::ColorF(1.0f, 1.0f, 1.0f, 1.0f);
        p.border = D2D1::ColorF(0.878f, 0.902f, 0.933f, 1.0f);
        p.textPrimary = D2D1::ColorF(0.094f, 0.133f, 0.188f, 1.0f);
        p.textSecondary = D2D1::ColorF(0.392f, 0.455f, 0.545f, 1.0f);
        p.sidebarText = D2D1::ColorF(0.89f, 0.92f, 0.96f, 1.0f);
        p.success = D2D1::ColorF(0.086f, 0.639f, 0.290f, 1.0f);
        p.warning = D2D1::ColorF(0.851f, 0.467f, 0.024f, 1.0f);
        p.danger = D2D1::ColorF(0.863f, 0.149f, 0.149f, 1.0f);
        p.winBgColor = RGB(243, 245, 249);
        p.winCardColor = RGB(255, 255, 255);
        p.winTextColor = RGB(24, 34, 48);
        return p;
    }

    static ThemePalette Dark(const std::string& accentHex = "#3B82F6") {
        ThemePalette p;
        p.dark = true;
        p.accent = HexToColor(accentHex);
        p.accentHover = D2D1::ColorF(p.accent.r, p.accent.g, p.accent.b, 0.85f);
        p.appBg = D2D1::ColorF(0.067f, 0.090f, 0.125f, 1.0f);
        p.sidebarBg = D2D1::ColorF(0.047f, 0.067f, 0.098f, 1.0f);
        p.sidebarActiveBg = D2D1::ColorF(p.accent.r, p.accent.g, p.accent.b, 0.85f);
        p.headerBg = D2D1::ColorF(0.102f, 0.133f, 0.180f, 1.0f);
        p.cardBg = D2D1::ColorF(0.118f, 0.153f, 0.208f, 1.0f);
        p.border = D2D1::ColorF(0.200f, 0.251f, 0.325f, 1.0f);
        p.textPrimary = D2D1::ColorF(0.945f, 0.961f, 0.976f, 1.0f);
        p.textSecondary = D2D1::ColorF(0.612f, 0.678f, 0.765f, 1.0f);
        p.sidebarText = D2D1::ColorF(0.88f, 0.92f, 0.97f, 1.0f);
        p.success = D2D1::ColorF(0.204f, 0.827f, 0.600f, 1.0f);
        p.warning = D2D1::ColorF(0.984f, 0.749f, 0.141f, 1.0f);
        p.danger = D2D1::ColorF(0.973f, 0.443f, 0.443f, 1.0f);
        p.winBgColor = RGB(17, 23, 32);
        p.winCardColor = RGB(30, 39, 53);
        p.winTextColor = RGB(241, 245, 249);
        return p;
    }
};

} // namespace MyERP::UI
