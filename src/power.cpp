#include "power.h"
#include "drr.h"
#include "logging.h"

HPOWERNOTIFY powerSourceNotify = NULL;
HPOWERNOTIFY energySaverNotify = NULL;

bool isPluggedIn = false;
bool isEnergySaverOn = false;
bool isAutoSwitchOn = true;
bool isFollowEnergySaverOn = true;

// set by the first notification of each setting, which Windows sends right after registering
bool hasPowerSourceState = false;
bool hasEnergySaverState = false;

// Energy Saver notifications only exist on Windows 11 24H2 and up
bool isEnergySaverSupported() {
    return energySaverNotify != NULL;
}

// DRR is never on while plugged in. on battery it follows Energy Saver, or is always on when
// following Energy Saver is turned off or unsupported (plug/unplug only).
// with auto-switching off the power state is still tracked, but DRR is left alone.
void applyAutoSwitch() {
    if (!isAutoSwitchOn)
        return;

    // wait until the initial state of every registered setting is known, otherwise startup would
    // apply DRR for a half-known state first (e.g. Energy Saver assumed off) and then flip it
    if (!hasPowerSourceState || (isEnergySaverSupported() && !hasEnergySaverState))
        return;

    bool followEnergySaver = isFollowEnergySaverOn && isEnergySaverSupported();
    setDRR(!isPluggedIn && (!followEnergySaver || isEnergySaverOn));
}

// handles GUID_ACDC_POWER_SOURCE notifications, which only fire on actual power source changes
// (plus once right after registering)
void onPowerSourceChange(bool pluggedIn) {
    isPluggedIn = pluggedIn;
    hasPowerSourceState = true;
    logMessage(isPluggedIn ? "[log] Plugged in." : "[log] Unplugged.");

    applyAutoSwitch();
}

// handles GUID_ENERGY_SAVER_STATUS notifications, same as above (Windows 11 24H2 and up)
void onEnergySaverChange(bool energySaverOn) {
    isEnergySaverOn = energySaverOn;
    hasEnergySaverState = true;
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

void setFollowEnergySaver(bool enable) {
    isFollowEnergySaverOn = enable;
    logMessage(enable ? "[log] Following Energy Saver turned on." : "[log] Following Energy Saver turned off.");

    applyAutoSwitch();
}
