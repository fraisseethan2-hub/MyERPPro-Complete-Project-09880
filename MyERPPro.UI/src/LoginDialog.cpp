#include "MyERP/UI/LoginDialog.h"
#include "MyERP/Core/Utils.h"
#include <string>

namespace MyERP::UI {

namespace {
struct LoginCtx {
    Data::Database* db = nullptr;
    Security::SecurityManager* security = nullptr;
    HWND hwndUser = nullptr;
    HWND hwndPass = nullptr;
    HWND hwndError = nullptr;
    bool accepted = false;
    bool done = false;
    HFONT hFontTitle = nullptr;
    HFONT hFontBody = nullptr;
};

constexpr int IDC_LOGIN_USER = 2001;
constexpr int IDC_LOGIN_PASS = 2002;
constexpr int IDC_LOGIN_BTN  = 2003;
constexpr int IDC_CANCEL_BTN = 2004;

LRESULT CALLBACK LoginWndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    auto* ctx = reinterpret_cast<LoginCtx*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
    switch (msg) {
        case WM_CREATE: {
            auto* cs = reinterpret_cast<CREATESTRUCTW*>(lp);
            ctx = reinterpret_cast<LoginCtx*>(cs->lpCreateParams);
            SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(ctx));

            ctx->hFontTitle = CreateFontW(22, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
                OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH, L"Segoe UI");
            ctx->hFontBody = CreateFontW(15, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
                OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH, L"Segoe UI");

            HWND hT = CreateWindowW(L"STATIC", L"My ERP Pro", WS_CHILD | WS_VISIBLE, 36, 26, 320, 30, hwnd, nullptr, cs->hInstance, nullptr);
            SendMessageW(hT, WM_SETFONT, reinterpret_cast<WPARAM>(ctx->hFontTitle), TRUE);

            HWND hSub = CreateWindowW(L"STATIC", L"Connexion sécurisée — Progiciel de Gestion Intégré", WS_CHILD | WS_VISIBLE, 36, 58, 340, 22, hwnd, nullptr, cs->hInstance, nullptr);
            SendMessageW(hSub, WM_SETFONT, reinterpret_cast<WPARAM>(ctx->hFontBody), TRUE);

            HWND hL1 = CreateWindowW(L"STATIC", L"Identifiant", WS_CHILD | WS_VISIBLE, 36, 98, 200, 20, hwnd, nullptr, cs->hInstance, nullptr);
            SendMessageW(hL1, WM_SETFONT, reinterpret_cast<WPARAM>(ctx->hFontBody), TRUE);
            ctx->hwndUser = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"admin", WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_AUTOHSCROLL, 36, 120, 328, 30, hwnd, reinterpret_cast<HMENU>(IDC_LOGIN_USER), cs->hInstance, nullptr);
            SendMessageW(ctx->hwndUser, WM_SETFONT, reinterpret_cast<WPARAM>(ctx->hFontBody), TRUE);

            HWND hL2 = CreateWindowW(L"STATIC", L"Mot de passe", WS_CHILD | WS_VISIBLE, 36, 162, 200, 20, hwnd, nullptr, cs->hInstance, nullptr);
            SendMessageW(hL2, WM_SETFONT, reinterpret_cast<WPARAM>(ctx->hFontBody), TRUE);
            ctx->hwndPass = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"", WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_PASSWORD | ES_AUTOHSCROLL, 36, 184, 328, 30, hwnd, reinterpret_cast<HMENU>(IDC_LOGIN_PASS), cs->hInstance, nullptr);
            SendMessageW(ctx->hwndPass, WM_SETFONT, reinterpret_cast<WPARAM>(ctx->hFontBody), TRUE);

            ctx->hwndError = CreateWindowW(L"STATIC", L"Défaut : admin / Admin@2026!", WS_CHILD | WS_VISIBLE, 36, 222, 328, 22, hwnd, nullptr, cs->hInstance, nullptr);
            SendMessageW(ctx->hwndError, WM_SETFONT, reinterpret_cast<WPARAM>(ctx->hFontBody), TRUE);

            HWND hBtn = CreateWindowW(L"BUTTON", L"Se connecter", WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_DEFPUSHBUTTON, 174, 258, 190, 36, hwnd, reinterpret_cast<HMENU>(IDC_LOGIN_BTN), cs->hInstance, nullptr);
            SendMessageW(hBtn, WM_SETFONT, reinterpret_cast<WPARAM>(ctx->hFontBody), TRUE);

            HWND hCancel = CreateWindowW(L"BUTTON", L"Quitter", WS_CHILD | WS_VISIBLE | WS_TABSTOP, 36, 258, 120, 36, hwnd, reinterpret_cast<HMENU>(IDC_CANCEL_BTN), cs->hInstance, nullptr);
            SendMessageW(hCancel, WM_SETFONT, reinterpret_cast<WPARAM>(ctx->hFontBody), TRUE);
            SetFocus(ctx->hwndPass);
            return 0;
        }
        case WM_COMMAND: {
            int id = LOWORD(wp);
            if (id == IDC_LOGIN_BTN && ctx) {
                wchar_t uBuf[128]{}, pBuf[128]{};
                GetWindowTextW(ctx->hwndUser, uBuf, 128);
                GetWindowTextW(ctx->hwndPass, pBuf, 128);
                auto res = ctx->db->AuthenticateUser(Core::Utils::WideToUtf8(uBuf), Core::Utils::WideToUtf8(pBuf));
                if (res.ok) {
                    ctx->security->StartSession(res.value);
                    ctx->accepted = true;
                    ctx->done = true;
                    DestroyWindow(hwnd);
                } else {
                    SetWindowTextW(ctx->hwndError, Core::Utils::Utf8ToWide(res.error).c_str());
                }
                return 0;
            }
            if (id == IDC_CANCEL_BTN && ctx) {
                ctx->accepted = false;
                ctx->done = true;
                DestroyWindow(hwnd);
                return 0;
            }
            break;
        }
        case WM_CTLCOLORSTATIC: {
            HDC hdc = reinterpret_cast<HDC>(wp);
            SetBkMode(hdc, TRANSPARENT);
            SetTextColor(hdc, RGB(30, 41, 59));
            return reinterpret_cast<LRESULT>(GetStockObject(WHITE_BRUSH));
        }
        case WM_DESTROY: {
            if (ctx) {
                if (ctx->hFontTitle) DeleteObject(ctx->hFontTitle);
                if (ctx->hFontBody) DeleteObject(ctx->hFontBody);
                ctx->done = true;
            }
            return 0;
        }
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}
} // namespace

bool LoginDialog::Show(HINSTANCE hInstance, Data::Database& db, Security::SecurityManager& security) {
    WNDCLASSEXW wc{};
    wc.cbSize = sizeof(wc);
    wc.lpfnWndProc = LoginWndProc;
    wc.hInstance = hInstance;
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.hbrBackground = reinterpret_cast<HBRUSH>(GetStockObject(WHITE_BRUSH));
    wc.lpszClassName = L"MyERPPro_LoginClass";
    RegisterClassExW(&wc);

    LoginCtx ctx;
    ctx.db = &db;
    ctx.security = &security;

    int w = 416, h = 355;
    int sx = (GetSystemMetrics(SM_CXSCREEN) - w) / 2;
    int sy = (GetSystemMetrics(SM_CYSCREEN) - h) / 2;

    HWND hwnd = CreateWindowExW(WS_EX_DLGMODALFRAME, wc.lpszClassName, L"My ERP Pro — Authentification",
        WS_CAPTION | WS_SYSMENU, sx, sy, w, h, nullptr, nullptr, hInstance, &ctx);
    if (!hwnd) return false;
    ShowWindow(hwnd, SW_SHOW);
    UpdateWindow(hwnd);

    MSG msg{};
    while (!ctx.done && GetMessageW(&msg, nullptr, 0, 0) > 0) {
        if (!IsDialogMessageW(hwnd, &msg)) {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
    }
    return ctx.accepted;
}

} // namespace MyERP::UI
