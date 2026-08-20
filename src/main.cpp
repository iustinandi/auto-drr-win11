#include <windows.h>
#include <iostream>

void toggleDRR(bool isPluggedIn) {
    if (isPluggedIn) {
        std::cout << "[log] Plugged in -- turning DRR off." << std::endl;
    } else {
        std::cout << "[log] Unplugged -- turning DRR on." << std::endl;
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