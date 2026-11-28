#include "tray.h"
#include "drr.h"
#include "power.h"

NOTIFYICONDATAW nid = {};
HICON drrOnIcon = NULL;
HICON drrOffIcon = NULL;

void updateTrayIcon() {
    nid.uFlags = NIF_ICON | NIF_TIP;
    nid.hIcon = isDRROn ? drrOnIcon : drrOffIcon;

    wcscpy_s(nid.szTip, isDRROn ? L"DRR Tool - DRR on" : L"DRR Tool - DRR off");

    Shell_NotifyIconW(NIM_MODIFY, &nid);
}

// draw filled circle of color color as a small tray icon
HICON createDotIcon(COLORREF color) {
    int size = GetSystemMetrics(SM_CXSMICON);

    HDC screenDC = GetDC(NULL);
    HDC memDC = CreateCompatibleDC(screenDC);
    HBITMAP colorBmp = CreateCompatibleBitmap(screenDC, size, size);
    HBITMAP maskBmp = CreateBitmap(size, size, 1, 1, NULL);

    // mask: white = transparent, black = opaque
    HGDIOBJ oldBmp = SelectObject(memDC, maskBmp);
    HGDIOBJ oldBrush = SelectObject(memDC, GetStockObject(BLACK_BRUSH));
    HGDIOBJ oldPen = SelectObject(memDC, GetStockObject(BLACK_PEN));
    PatBlt(memDC, 0, 0, size, size, WHITENESS);
    Ellipse(memDC, 1, 1, size - 1, size - 1);

    // color is black outside the circle so the transparent area stays untouched
    HBRUSH brush = CreateSolidBrush(color);
    HPEN pen = CreatePen(PS_SOLID, 1, color);
    SelectObject(memDC, colorBmp);
    SelectObject(memDC, brush);
    SelectObject(memDC, pen);
    PatBlt(memDC, 0, 0, size, size, BLACKNESS);
    Ellipse(memDC, 1, 1, size - 1, size - 1);

    SelectObject(memDC, oldPen);
    SelectObject(memDC, oldBrush);
    SelectObject(memDC, oldBmp);

    ICONINFO iconInfo = {};
    iconInfo.fIcon = TRUE;
    iconInfo.hbmMask = maskBmp;
    iconInfo.hbmColor = colorBmp;
    HICON icon = CreateIconIndirect(&iconInfo);

    DeleteObject(pen);
    DeleteObject(brush);
    DeleteObject(maskBmp);
    DeleteObject(colorBmp);
    DeleteDC(memDC);
    ReleaseDC(NULL, screenDC);

    return icon;
}

void initTrayIcon(HWND hwnd) {
    drrOnIcon = createDotIcon(RGB(40, 200, 80));
    drrOffIcon = createDotIcon(RGB(220, 50, 50));

    nid.cbSize = sizeof(NOTIFYICONDATAW);
    nid.hWnd = hwnd;
    nid.uID = 1;
    nid.uFlags = NIF_ICON | NIF_MESSAGE | NIF_TIP;
    nid.uCallbackMessage = WM_TRAYICON;
    nid.hIcon = isDRROn ? drrOnIcon : drrOffIcon;

    wcscpy_s(nid.szTip, L"DRR Tool");

    Shell_NotifyIconW(NIM_ADD, &nid);
}

void showContextMenu(HWND hwnd) {
    POINT point;
    GetCursorPos(&point);

    HMENU hMenu = CreatePopupMenu();

    AppendMenuW(hMenu, MF_STRING, IDM_TOGGLE_DRR, isDRROn ? L"Turn DRR off" : L"Turn DRR on");
    AppendMenuW(hMenu, MF_STRING | (isAutoSwitchOn ? MF_CHECKED : MF_UNCHECKED), IDM_TOGGLE_AUTO_SWITCH, L"Auto-switch DRR");
    // grayed out on Windows versions without Energy Saver notifications (plug/unplug only there)
    AppendMenuW(hMenu, MF_STRING | (isFollowEnergySaverOn ? MF_CHECKED : MF_UNCHECKED) | (isEnergySaverSupported() ? 0 : MF_GRAYED),
                IDM_TOGGLE_FOLLOW_ENERGY_SAVER, L"Follow Energy Saver");
    AppendMenuW(hMenu, MF_SEPARATOR, 0, NULL);
    AppendMenuW(hMenu, MF_STRING, IDM_EXIT, L"Exit");

    SetForegroundWindow(hwnd);
    TrackPopupMenu(hMenu, TPM_RIGHTBUTTON | TPM_BOTTOMALIGN, point.x, point.y, 0, hwnd, NULL);
    // without this the menu sometimes doesn't close when clicking outside of it
    // (documented TrackPopupMenu quirk for notification icon menus)
    PostMessageW(hwnd, WM_NULL, 0, 0);
    DestroyMenu(hMenu);
}
