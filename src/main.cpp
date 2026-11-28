#include <windows.h>
#include <fstream>
#include <filesystem>
#include <string>
#include <vector>
#include <string_view>

#define WM_TRAYICON (WM_APP + 1)
#define IDM_EXIT 1001
#define IDM_TOGGLE_DRR 1002
#define IDM_TOGGLE_AUTO_SWITCH 1003

NOTIFYICONDATA nid = {};
HICON drrOnIcon = NULL;
HICON drrOffIcon = NULL;
HPOWERNOTIFY powerSourceNotify = NULL;
HPOWERNOTIFY energySaverNotify = NULL;

bool isPluggedIn = false;
bool isEnergySaverOn = false;
bool isDRROn = false;
bool isAutoSwitchOn = true;

std::ofstream logFile;

void logMessage(std::string_view message) {
    if (!logFile.is_open())
        return;

    SYSTEMTIME time;
    GetLocalTime(&time);

    char timestamp[32];
    sprintf_s(timestamp, "%04d-%02d-%02d %02d:%02d:%02d",
        time.wYear, time.wMonth, time.wDay, time.wHour, time.wMinute, time.wSecond);

    logFile << "[" << timestamp << "] " << message << std::endl;
}

void logErrorMessage(std::string_view functionName, long errorCode) {
    logMessage("Error " + std::to_string(errorCode) + ": " + std::string(functionName) + " call failed!");
}

void initLogFile() {
    char exePath[MAX_PATH];
    DWORD len = GetModuleFileNameA(NULL, exePath, MAX_PATH);
    if (len == 0 || len == MAX_PATH)
        return;

    // log lives next to the executable
    std::filesystem::path logPath(exePath);
    logPath.replace_extension(".log");

    logFile.open(logPath, std::ios::app);
}

bool isInternalDisplay(const DISPLAYCONFIG_PATH_INFO& path) {
    auto tech = path.targetInfo.outputTechnology;
    return tech == DISPLAYCONFIG_OUTPUT_TECHNOLOGY_INTERNAL ||
           tech == DISPLAYCONFIG_OUTPUT_TECHNOLOGY_DISPLAYPORT_EMBEDDED;
}

void updateTrayIcon() {
    nid.uFlags = NIF_ICON | NIF_TIP;
    nid.hIcon = isDRROn ? drrOnIcon : drrOffIcon;

    strcpy_s(nid.szTip, isDRROn ? "DRR Tool - DRR on" : "DRR Tool - DRR off");

    Shell_NotifyIcon(NIM_MODIFY, &nid);
}

bool setDRR(bool enable) {
    UINT32 queryFlags = QDC_ONLY_ACTIVE_PATHS | QDC_VIRTUAL_MODE_AWARE | QDC_VIRTUAL_REFRESH_RATE_AWARE;
    UINT32 setFlags = SDC_APPLY | SDC_VIRTUAL_MODE_AWARE | SDC_VIRTUAL_REFRESH_RATE_AWARE | SDC_USE_SUPPLIED_DISPLAY_CONFIG;

    UINT32 pathArrSize, modeArrSize;

    auto gdc_res = GetDisplayConfigBufferSizes(queryFlags, &pathArrSize, &modeArrSize);
    if (gdc_res != ERROR_SUCCESS) {
        logErrorMessage("GetDisplayConfigBufferSizes", gdc_res);
        return false;
    }

    std::vector<DISPLAYCONFIG_PATH_INFO> PathArr(pathArrSize);
    std::vector<DISPLAYCONFIG_MODE_INFO> modeInfoArr(modeArrSize);
    // DISPLAYCONFIG_TOPOLOGY_ID displayTopId; // only needed when querying non-ONLY_ACTIVE_PATHS

    // TODO: do loop in case config changes and ERROR_INSUFFICIENT_BUFFER is caught
    auto qdc_res = QueryDisplayConfig(queryFlags, &pathArrSize, PathArr.data(), &modeArrSize, modeInfoArr.data(), NULL);
    if (qdc_res != ERROR_SUCCESS) {
        logErrorMessage("QueryDisplayConfig", qdc_res);
        return false;
    }

    logMessage(enable ? "[log] Turning DRR on." : "[log] Turning DRR off.");

    for (UINT32 i = 0; i < pathArrSize; i++) {
        if (!isInternalDisplay(PathArr[i]))
            continue;

        if (enable) {
            PathArr[i].flags |= DISPLAYCONFIG_PATH_BOOST_REFRESH_RATE;

            // TODO: remove 60hz hardcode somehow
            DISPLAYCONFIG_RATIONAL virtualBaseRefresh;
            virtualBaseRefresh.Numerator = static_cast<UINT32>(60);
            virtualBaseRefresh.Denominator = static_cast<UINT32>(1);
            PathArr[i].targetInfo.refreshRate = virtualBaseRefresh;
        } else {
            PathArr[i].flags &= ~DISPLAYCONFIG_PATH_BOOST_REFRESH_RATE;

            // set virtual refresh rate to physical
            auto modeIdx = PathArr[i].targetInfo.targetModeInfoIdx;
            if (modeIdx == DISPLAYCONFIG_PATH_MODE_IDX_INVALID) continue;

            PathArr[i].targetInfo.refreshRate = modeInfoArr[modeIdx].targetMode.targetVideoSignalInfo.vSyncFreq;
        }
    }

    auto sdc_res = SetDisplayConfig(pathArrSize, PathArr.data(), modeArrSize, modeInfoArr.data(), setFlags);
    if (sdc_res != ERROR_SUCCESS) {
        logErrorMessage("SetDisplayConfig", sdc_res);
        return false;
    }

    isDRROn = enable;
    updateTrayIcon();

    return true;
}

// DRR is on while on battery or with Energy Saver on, off only when plugged in with Energy Saver off.
// with auto-switching off the power state is still tracked, but DRR is left alone.
void applyAutoSwitch() {
    if (!isAutoSwitchOn)
        return;

    setDRR(!isPluggedIn || isEnergySaverOn);
}

// handles GUID_ACDC_POWER_SOURCE notifications, which only fire on actual power source changes
// (plus once right after registering)
void onPowerSourceChange(bool pluggedIn) {
    isPluggedIn = pluggedIn;
    logMessage(isPluggedIn ? "[log] Plugged in." : "[log] Unplugged.");

    applyAutoSwitch();
}

// handles GUID_ENERGY_SAVER_STATUS notifications, same as above (Windows 11 24H2 and up)
void onEnergySaverChange(bool energySaverOn) {
    isEnergySaverOn = energySaverOn;
    logMessage(isEnergySaverOn ? "[log] Energy Saver turned on." : "[log] Energy Saver turned off.");

    applyAutoSwitch();
}

// after waking up, re-reads the power source in case it changed while asleep and the notification got missed.
// nothing happens if it stayed the same (keeps manual toggles from being overwritten).
void syncPowerSourceAfterResume() {
    SYSTEM_POWER_STATUS status;
    if (!GetSystemPowerStatus(&status)) {
        logErrorMessage("GetSystemPowerStatus", GetLastError());
        return;
    }

    bool pluggedIn = status.ACLineStatus == 1;
    if (pluggedIn == isPluggedIn)
        return;

    onPowerSourceChange(pluggedIn);
}

void setAutoSwitch(bool enable) {
    isAutoSwitchOn = enable;
    logMessage(enable ? "[log] Turning auto-switching on." : "[log] Turning auto-switching off.");

    // catch up with the current power state right away
    applyAutoSwitch();
}

void showContextMenu(HWND hwnd) {
    POINT point;
    GetCursorPos(&point);

    HMENU hMenu = CreatePopupMenu();

    AppendMenu(hMenu, MF_STRING, IDM_TOGGLE_DRR, isDRROn ? "Turn DRR off" : "Turn DRR on");
    AppendMenu(hMenu, MF_STRING | (isAutoSwitchOn ? MF_CHECKED : MF_UNCHECKED), IDM_TOGGLE_AUTO_SWITCH, "Auto-switch DRR");
    AppendMenu(hMenu, MF_SEPARATOR, 0, NULL);
    AppendMenu(hMenu, MF_STRING, IDM_EXIT, "Exit");

    SetForegroundWindow(hwnd);
    TrackPopupMenu(hMenu, TPM_RIGHTBUTTON | TPM_BOTTOMALIGN, point.x, point.y, 0, hwnd, NULL);
    DestroyMenu(hMenu);
}

LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {

        case WM_POWERBROADCAST:
            if (wParam == PBT_POWERSETTINGCHANGE) {
                auto setting = reinterpret_cast<POWERBROADCAST_SETTING*>(lParam);

                // Data holds a DWORD with the new value for both settings
                auto value = *reinterpret_cast<DWORD*>(setting->Data);

                if (setting->PowerSetting == GUID_ACDC_POWER_SOURCE)
                    onPowerSourceChange(static_cast<SYSTEM_POWER_CONDITION>(value) == PoAc);
                else if (setting->PowerSetting == GUID_ENERGY_SAVER_STATUS)
                    onEnergySaverChange(static_cast<ENERGY_SAVER_STATUS>(value) != ENERGY_SAVER_OFF);
                else
                    break;

                return TRUE;
            }
            else if (wParam == PBT_APMSUSPEND) {
                logMessage("[log] Going to sleep.");

                return TRUE;
            }
            else if (wParam == PBT_APMRESUMEAUTOMATIC) {
                logMessage("[log] Resumed from sleep.");
                syncPowerSourceAfterResume();

                return TRUE;
            }

            break;

        case WM_DESTROY:
            UnregisterPowerSettingNotification(powerSourceNotify);
            UnregisterPowerSettingNotification(energySaverNotify);
            Shell_NotifyIcon(NIM_DELETE, &nid);

            PostQuitMessage(0);
            return 0;

        case WM_TRAYICON:
            if (LOWORD(lParam) == WM_RBUTTONUP) {
                showContextMenu(hwnd);

                return 0;
            }
            else if (LOWORD(lParam) == WM_LBUTTONDBLCLK) {
                setDRR(!isDRROn);

                return 0;
            }

            break;

        case WM_COMMAND:
            if (LOWORD(wParam) == IDM_TOGGLE_DRR) {
                setDRR(!isDRROn);

                return 0;
            }
            else if (LOWORD(wParam) == IDM_TOGGLE_AUTO_SWITCH) {
                setAutoSwitch(!isAutoSwitchOn);

                return 0;
            }
            else if (LOWORD(wParam) == IDM_EXIT) {
                DestroyWindow(hwnd);

                return 0;
            }

            break;
    }

    return DefWindowProc(hwnd, msg, wParam, lParam);
}

HWND initHiddenWindow(HINSTANCE hInstance) {
    WNDCLASS wc = {};
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInstance;
    wc.lpszClassName = "bleod";

    RegisterClass(&wc);

    return CreateWindowExA(
        0, wc.lpszClassName, "DRRTool Background Listener",
        0, 0, 0, 0, 0, NULL, NULL, hInstance, NULL
    );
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

    nid.cbSize = sizeof(NOTIFYICONDATA);
    nid.hWnd = hwnd;
    nid.uID = 1;
    nid.uFlags = NIF_ICON | NIF_MESSAGE | NIF_TIP;
    nid.uCallbackMessage = WM_TRAYICON;
    nid.hIcon = isDRROn ? drrOnIcon : drrOffIcon;

    strcpy_s(nid.szTip, "DRR Tool");

    Shell_NotifyIcon(NIM_ADD, &nid);
}

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR pCmdLine, int nCmdShow) {
    initLogFile();
    logMessage("[log] DRR Tool started.");

    HWND hwnd = initHiddenWindow(hInstance);

    if (hwnd == NULL) {
        logErrorMessage("CreateWindowExA", GetLastError());
        return 1;
    }

    initTrayIcon(hwnd);

    // the first notification arrives right after registering, so DRR gets applied for the
    // current power state right away instead of waiting for the first plug/unplug
    powerSourceNotify = RegisterPowerSettingNotification(hwnd, &GUID_ACDC_POWER_SOURCE, DEVICE_NOTIFY_WINDOW_HANDLE);

    if (powerSourceNotify == NULL) {
        logErrorMessage("RegisterPowerSettingNotification", GetLastError());
        DestroyWindow(hwnd); // removes the tray icon
        return 1;
    }

    // not fatal: older Windows versions without Energy Saver just keep plug/unplug switching
    energySaverNotify = RegisterPowerSettingNotification(hwnd, &GUID_ENERGY_SAVER_STATUS, DEVICE_NOTIFY_WINDOW_HANDLE);

    if (energySaverNotify == NULL)
        logErrorMessage("RegisterPowerSettingNotification (Energy Saver)", GetLastError());

    MSG msg = {};

    while (GetMessageW(&msg, NULL, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }

    DestroyIcon(drrOnIcon);
    DestroyIcon(drrOffIcon);

    logMessage("[log] DRR Tool exited.");

    return 0;
}
