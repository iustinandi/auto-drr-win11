#include "drr.h"
#include "logging.h"
#include "power.h"
#include "tray.h"

#include <windows.h>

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
