/*
 * SPDX-FileCopyrightText: 2025-2026 The LineageOS Project
 * SPDX-License-Identifier: Apache-2.0
 */

#define LOG_TAG "vendor.lineage.touch@1.0-service.oplus"

#include "HighTouchPollingRate.h"

#include <android-base/file.h>
#include <android-base/logging.h>

#include <OplusTouchConstants.h>

using ::android::base::ReadFileToString;
using ::android::base::WriteStringToFile;

namespace {

constexpr const char* kGameSwitchEnablePath = "/proc/touchpanel/game_switch_enable";

}  // anonymous namespace

namespace vendor {
namespace lineage {
namespace touch {
namespace V1_0 {
namespace implementation {

HighTouchPollingRate::HighTouchPollingRate(std::shared_ptr<IOplusTouch> oplusTouch)
    : mOplusTouch(std::move(oplusTouch)) {}

Return<bool> HighTouchPollingRate::isEnabled() {
    std::string value;

    if (mOplusTouch) {
        ndk::ScopedAStatus status = mOplusTouch->touchReadNodeFile(
                OplusTouchConstants::DEFAULT_TP_IC_ID, HTPR_ENABLE_NODE, &value);
        if (!status.isOk()) {
            LOG(ERROR) << "Failed to read current AIDL HighTouchPollingRate state";
            return false;
        }
    } else if (!ReadFileToString(kGameSwitchEnablePath, &value)) {
        LOG(ERROR) << "Failed to read current HighTouchPollingRate state";
        return false;
    }

    return !value.empty() && value[0] != '0';
}

Return<bool> HighTouchPollingRate::setEnabled(bool enable) {
    if (mOplusTouch) {
        int aidl_return = 0;
        ndk::ScopedAStatus status = mOplusTouch->touchWriteNodeFile(
                OplusTouchConstants::DEFAULT_TP_IC_ID, HTPR_ENABLE_NODE,
                enable ? HTPR_ENABLE_VALUE : "0", &aidl_return);
        if (!status.isOk() || aidl_return < 0) {
            LOG(ERROR) << "Failed to write AIDL HighTouchPollingRate state";
            return false;
        }
    } else if (!WriteStringToFile(enable ? "1" : "0", kGameSwitchEnablePath, true)) {
        LOG(ERROR) << "Failed to write HighTouchPollingRate state";
        return false;
    }

    return true;
}

}  // namespace implementation
}  // namespace V1_0
}  // namespace touch
}  // namespace lineage
}  // namespace vendor
