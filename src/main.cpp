#include <windows.h>
#include <iostream>
#include <vector>

void toggleDRR(bool isPluggedIn) {
    // TODO: actually implement display mode changing instead of dummy flag switch
    UINT32 queryFlags = QDC_DATABASE_CURRENT | QDC_VIRTUAL_REFRESH_RATE_AWARE;

    UINT32 pathArrSize, modeArrSize;

    // TODO: add guard for this too
    auto gdc_res = GetDisplayConfigBufferSizes(queryFlags, &pathArrSize, &modeArrSize);
    
    std::vector<DISPLAYCONFIG_PATH_INFO> PathArr(pathArrSize);
    std::vector<DISPLAYCONFIG_MODE_INFO> modeInfoArr(modeArrSize);
    DISPLAYCONFIG_TOPOLOGY_ID displayTopId;

    if (QueryDisplayConfig(queryFlags, &pathArrSize, PathArr.data(), &modeArrSize, modeInfoArr.data(), &displayTopId) != ERROR_SUCCESS) {
        std::cout << "QueryDisplayConfig call failed!" << std::endl;
        return;
    }

    if (isPluggedIn) {
        std::cout << "[log] Plugged in -- turning DRR off." << std::endl;

        for (int i = 0; i < pathArrSize; i++) {
            auto tech = PathArr[i].targetInfo.outputTechnology;
            if (tech == DISPLAYCONFIG_OUTPUT_TECHNOLOGY_INTERNAL ||
                tech == DISPLAYCONFIG_OUTPUT_TECHNOLOGY_DISPLAYPORT_EMBEDDED) {
                    PathArr[i].flags &= ~DISPLAYCONFIG_PATH_BOOST_REFRESH_RATE;
                }
        }
    
    } else {
        std::cout << "[log] Unplugged -- turning DRR on." << std::endl;

        for (int i = 0; i < pathArrSize; i++) {
            auto tech = PathArr[i].targetInfo.outputTechnology;
            if (tech == DISPLAYCONFIG_OUTPUT_TECHNOLOGY_INTERNAL ||
                tech == DISPLAYCONFIG_OUTPUT_TECHNOLOGY_DISPLAYPORT_EMBEDDED) {
                    PathArr[i].flags |= DISPLAYCONFIG_PATH_BOOST_REFRESH_RATE;
                }
        }
    }

    auto sdc_res = SetDisplayConfig(pathArrSize, PathArr.data(), modeArrSize, modeInfoArr.data(), SDC_APPLY);
    if (sdc_res != ERROR_SUCCESS) {
        std::cout << "SetDisplayConfig call failed!" << std::endl;
    }
}

LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {

        case WM_POWERBROADCAST:
            if (wParam == PBT_APMPOWERSTATUSCHANGE) {
                SYSTEM_POWER_STATUS status;
                GetSystemPowerStatus(&status);
                toggleDRR(status.ACLineStatus == 1);
            }

            return TRUE;

        case WM_DESTROY:
            PostQuitMessage(0);
            return 0;
    }

    return DefWindowProc(hwnd, msg, wParam, lParam);
}

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR pCmdLine, int nCmdShow) {
    // reroute stdout so its loggable
    if (AttachConsole(ATTACH_PARENT_PROCESS)) {
        FILE* fp;
        freopen_s(&fp, "CONOUT$", "w", stdout);
    }

    WNDCLASS wc = {};
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInstance;
    wc.lpszClassName = "bleod";

    RegisterClass(&wc);

    HWND hwnd = CreateWindowExA(
        0, wc.lpszClassName, "DRRTool Background Listener",
        0, 0, 0, 0, 0, NULL, NULL, hInstance, NULL
    );

    if (hwnd == NULL)
        return 1;

    MSG msg = {};

    while (GetMessageW(&msg, NULL, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }

    return 0;
}