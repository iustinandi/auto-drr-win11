#include "power.h"
#include "drr.h"
#include "logging.h"

HPOWERNOTIFY powerSourceNotify = NULL;
HPOWERNOTIFY energySaverNotify = NULL;

bool isPluggedIn = false;
bool isEnergySaverOn = false;
bool isAutoSwitchOn = true;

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
