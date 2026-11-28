#pragma once

#include <windows.h>

extern HPOWERNOTIFY powerSourceNotify;
extern HPOWERNOTIFY energySaverNotify;

extern bool isPluggedIn;
extern bool isEnergySaverOn;
extern bool isAutoSwitchOn;
extern bool isFollowEnergySaverOn;

bool isEnergySaverSupported();
void onPowerSourceChange(bool pluggedIn);
void onEnergySaverChange(bool energySaverOn);
void syncPowerSourceAfterResume();
void setAutoSwitch(bool enable);
void setFollowEnergySaver(bool enable);
