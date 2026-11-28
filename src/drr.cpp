#include "drr.h"
#include "logging.h"
#include "tray.h"

#include <windows.h>
#include <vector>

bool isDRROn = false;

bool isInternalDisplay(const DISPLAYCONFIG_PATH_INFO& path) {
    auto tech = path.targetInfo.outputTechnology;
    return tech == DISPLAYCONFIG_OUTPUT_TECHNOLOGY_INTERNAL ||
           tech == DISPLAYCONFIG_OUTPUT_TECHNOLOGY_DISPLAYPORT_EMBEDDED;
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

    bool changed = false;

    for (UINT32 i = 0; i < pathArrSize; i++) {
        if (!isInternalDisplay(PathArr[i]))
            continue;

        const UINT32 oldFlags = PathArr[i].flags;
        const DISPLAYCONFIG_RATIONAL oldRefresh = PathArr[i].targetInfo.refreshRate;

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

        const DISPLAYCONFIG_RATIONAL& newRefresh = PathArr[i].targetInfo.refreshRate;
        if (PathArr[i].flags != oldFlags ||
            newRefresh.Numerator != oldRefresh.Numerator ||
            newRefresh.Denominator != oldRefresh.Denominator)
            changed = true;
    }

    // re-applying an identical config still does a mode set (can flicker), so skip it when
    // the displays are already in the wanted state, e.g. both startup notifications agreeing
    if (changed) {
        auto sdc_res = SetDisplayConfig(pathArrSize, PathArr.data(), modeArrSize, modeInfoArr.data(), setFlags);
        if (sdc_res != ERROR_SUCCESS) {
            logErrorMessage("SetDisplayConfig", sdc_res);
            return false;
        }
    }
    else {
        logMessage("[log] DRR already in the wanted state, nothing to apply.");
    }

    isDRROn = enable;
    updateTrayIcon();

    return true;
}
