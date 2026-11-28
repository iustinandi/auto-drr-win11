#pragma once

#include <windows.h>
#include <shellapi.h>

#define WM_TRAYICON (WM_APP + 1)
#define IDM_EXIT 1001
#define IDM_TOGGLE_DRR 1002
#define IDM_TOGGLE_AUTO_SWITCH 1003
#define IDM_TOGGLE_FOLLOW_ENERGY_SAVER 1004

extern NOTIFYICONDATAW nid;
extern HICON drrOnIcon;
extern HICON drrOffIcon;

void updateTrayIcon();
void initTrayIcon(HWND hwnd);
void showContextMenu(HWND hwnd);
