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
            Shell_NotifyIconW(NIM_DELETE, &nid);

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
            else if (LOWORD(wParam) == IDM_TOGGLE_FOLLOW_ENERGY_SAVER) {
                setFollowEnergySaver(!isFollowEnergySaverOn);

                return 0;
            }
            else if (LOWORD(wParam) == IDM_EXIT) {
                DestroyWindow(hwnd);

                return 0;
            }

            break;
    }

    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

HWND initHiddenWindow(HINSTANCE hInstance) {
    WNDCLASSW wc = {};
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInstance;
    wc.lpszClassName = L"bleod";

    RegisterClassW(&wc);

    return CreateWindowExW(
        0, wc.lpszClassName, L"DRRTool Background Listener",
        0, 0, 0, 0, 0, NULL, NULL, hInstance, NULL
    );
}

int WINAPI wWinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, PWSTR pCmdLine, int nCmdShow) {
    initLogFile();

    HANDLE instanceMutex = CreateMutexW(NULL, FALSE, L"Local\\DRRTool.SingleInstance");
    if (GetLastError() == ERROR_ALREADY_EXISTS) {
        logMessage("[log] DRR Tool is already running, exiting.");
        MessageBoxW(NULL, L"DRR Tool is already running (see the tray).", L"DRR Tool", MB_OK | MB_ICONINFORMATION);
        return 0;
    }

    logMessage("[log] DRR Tool started.");

    // Efficiency mode: lets Windows run this on low-power cores at low clocks (not fatal if unsupported)
    PROCESS_POWER_THROTTLING_STATE throttling = {};
    throttling.Version = PROCESS_POWER_THROTTLING_CURRENT_VERSION;
    throttling.ControlMask = PROCESS_POWER_THROTTLING_EXECUTION_SPEED;
    throttling.StateMask = PROCESS_POWER_THROTTLING_EXECUTION_SPEED;

    if (!SetProcessInformation(GetCurrentProcess(), ProcessPowerThrottling, &throttling, sizeof(throttling)))
        logErrorMessage("SetProcessInformation (Efficiency mode)", GetLastError());

    HWND hwnd = initHiddenWindow(hInstance);

    if (hwnd == NULL) {
        logErrorMessage("CreateWindowExW", GetLastError());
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

    CloseHandle(instanceMutex);

    return 0;
}
