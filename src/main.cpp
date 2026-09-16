#include <windows.h>
#include <iostream>
#include <vector>
#include <string_view>

#define WM_TRAYICON (WM_APP + 1)

NOTIFYICONDATA nid = {};

void logErrorMessage(std::string_view functionName, long errorCode) {
    std::cout << "Error " << errorCode << ": " << functionName << " call failed!" << std::endl;
}

void toggleDRR(bool isPluggedIn) {
    UINT32 queryFlags = QDC_ONLY_ACTIVE_PATHS | QDC_VIRTUAL_MODE_AWARE | QDC_VIRTUAL_REFRESH_RATE_AWARE;
    UINT32 setFlags = SDC_APPLY | SDC_VIRTUAL_MODE_AWARE | SDC_VIRTUAL_REFRESH_RATE_AWARE | SDC_USE_SUPPLIED_DISPLAY_CONFIG;

    UINT32 pathArrSize, modeArrSize;

    auto gdc_res = GetDisplayConfigBufferSizes(queryFlags, &pathArrSize, &modeArrSize);
    if (gdc_res != ERROR_SUCCESS) {
        logErrorMessage("GetDisplayConfigBufferSizes", gdc_res);
        return;
    }
    
    std::vector<DISPLAYCONFIG_PATH_INFO> PathArr(pathArrSize);
    std::vector<DISPLAYCONFIG_MODE_INFO> modeInfoArr(modeArrSize);
    // DISPLAYCONFIG_TOPOLOGY_ID displayTopId; // only needed when querying non-ONLY_ACTIVE_PATHS
    
    // TODO: do loop in case config changes and ERROR_INSUFFICIENT_BUFFER is caught
    auto qdc_res = QueryDisplayConfig(queryFlags, &pathArrSize, PathArr.data(), &modeArrSize, modeInfoArr.data(), NULL); 
    if (qdc_res != ERROR_SUCCESS) {
        logErrorMessage("QueryDisplayConfig", qdc_res);
        return;
    }

    if (isPluggedIn) {
        std::cout << "[log] Plugged in -- turning DRR off." << std::endl;

        for (UINT32 i = 0; i < pathArrSize; i++) {
            auto tech = PathArr[i].targetInfo.outputTechnology;
            if (tech == DISPLAYCONFIG_OUTPUT_TECHNOLOGY_INTERNAL ||
                tech == DISPLAYCONFIG_OUTPUT_TECHNOLOGY_DISPLAYPORT_EMBEDDED) {
                    PathArr[i].flags &= ~DISPLAYCONFIG_PATH_BOOST_REFRESH_RATE;
                    
                    // set virtual refresh rate to physical
                    auto modeIdx = PathArr[i].targetInfo.targetModeInfoIdx;
                    if (modeIdx == DISPLAYCONFIG_PATH_MODE_IDX_INVALID) continue;

                    PathArr[i].targetInfo.refreshRate = modeInfoArr[modeIdx].targetMode.targetVideoSignalInfo.vSyncFreq;
                }
        }
    
    } else {
        std::cout << "[log] Unplugged -- turning DRR on." << std::endl;

        for (UINT32 i = 0; i < pathArrSize; i++) {
            auto tech = PathArr[i].targetInfo.outputTechnology;
            if (tech == DISPLAYCONFIG_OUTPUT_TECHNOLOGY_INTERNAL ||
                tech == DISPLAYCONFIG_OUTPUT_TECHNOLOGY_DISPLAYPORT_EMBEDDED) {
                    PathArr[i].flags |= DISPLAYCONFIG_PATH_BOOST_REFRESH_RATE;

                    // TODO: remove 60hz hardcode somehow
                    DISPLAYCONFIG_RATIONAL virtualBaseRefresh;
                    virtualBaseRefresh.Numerator = static_cast<UINT32>(60);
                    virtualBaseRefresh.Denominator = static_cast<UINT32>(1);
                    PathArr[i].targetInfo.refreshRate = virtualBaseRefresh;
                }
        }
    }

    auto sdc_res = SetDisplayConfig(pathArrSize, PathArr.data(), modeArrSize, modeInfoArr.data(), setFlags);
    if (sdc_res != ERROR_SUCCESS) {
        logErrorMessage("SetDisplayConfig", sdc_res);
    }
}

LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {

        case WM_POWERBROADCAST:
            if (wParam == PBT_APMPOWERSTATUSCHANGE) {
                SYSTEM_POWER_STATUS status;
                GetSystemPowerStatus(&status);
                toggleDRR(status.ACLineStatus == 1);

                return TRUE;
            }

            break;

        case WM_DESTROY:
            PostQuitMessage(0);
            return 0;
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

void initTrayIcon(HWND hwnd) {
    nid.cbSize = sizeof(NOTIFYICONDATA);
    nid.hWnd = hwnd;
    nid.uID = 1;
    nid.uFlags = NIF_ICON | NIF_MESSAGE | NIF_TIP;
    nid.uCallbackMessage = WM_TRAYICON;
    nid.hIcon = LoadIcon(NULL, IDI_APPLICATION);
    
    strcpy_s(nid.szTip, "DRR Tool");

    Shell_NotifyIcon(NIM_ADD, &nid);
}

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR pCmdLine, int nCmdShow) {
    // reroute stdout so its loggable
    if (AttachConsole(ATTACH_PARENT_PROCESS)) {
        FILE* fp;
        freopen_s(&fp, "CONOUT$", "w", stdout);
    }

    HWND hwnd = initHiddenWindow(hInstance);

    if (hwnd == NULL)
        return 1;

    initTrayIcon(hwnd);

    MSG msg = {};

    while (GetMessageW(&msg, NULL, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }

    return 0;
}