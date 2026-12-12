/*
 * SPDX-FileCopyrightText: 2022-2026 The LineageOS Project
 * SPDX-License-Identifier: Apache-2.0
 */

#define LOG_TAG "vendor.lineage.touch@1.0-service.oplus"

#include <android-base/file.h>
#include <android-base/logging.h>
#include <android-base/strings.h>

#include <OplusTouchConstants.h>
#include <TouchscreenGestureConfig.h>

#include <cstdlib>
#include <vector>

using ::android::base::ReadFileToString;
using ::android::base::Trim;
using ::android::base::WriteStringToFile;

namespace vendor {
namespace lineage {
namespace touch {
namespace V1_0 {
namespace implementation {

TouchscreenGesture::TouchscreenGesture(std::shared_ptr<IOplusTouch> oplusTouch)
    : mOplusTouch(std::move(oplusTouch)) {}

Return<void> TouchscreenGesture::getSupportedGestures(getSupportedGestures_cb resultCb) {
    std::vector<Gesture> gestures;

    for (const auto& [id, name] : kGestureNames) {
        if (kSupportedGestures & (1 << id)) {
            gestures.push_back({static_cast<int>(gestures.size()), name, kGestureStartKey + id});
        }
    }

    resultCb(gestures);
    return Void();
}

Return<bool> TouchscreenGesture::setGestureEnabled(const Gesture& gesture, bool enabled) {
    const auto updateMask = [&](int contents) {
        const int bit = 1 << (gesture.keycode - kGestureStartKey);
        return enabled ? (contents | bit) : (contents & ~bit);
    };

    if (mOplusTouch) {
        std::string tmp;
        ndk::ScopedAStatus status = mOplusTouch->touchReadNodeFile(
                OplusTouchConstants::DEFAULT_TP_IC_ID,
                OplusTouchConstants::DOUBLE_TAP_INDEP_NODE, &tmp);
        if (!status.isOk()) {
            LOG(ERROR) << "Failed to read gesture mask via IOplusTouch";
            return false;
        }
        int current = 0;
        std::string trimmed = Trim(tmp);
        if (!trimmed.empty()) {
            current = static_cast<int>(std::strtol(trimmed.c_str(), nullptr, 16));
        }
        const int contents = updateMask(current);
        int aidl_return = 0;
        mOplusTouch->touchWriteNodeFile(OplusTouchConstants::DEFAULT_TP_IC_ID,
                                        OplusTouchConstants::DOUBLE_TAP_ENABLE_NODE, "1",
                                        &aidl_return);
        status = mOplusTouch->touchWriteNodeFile(OplusTouchConstants::DEFAULT_TP_IC_ID,
                                                 OplusTouchConstants::DOUBLE_TAP_INDEP_NODE,
                                                 std::to_string(contents), &aidl_return);
        if (!status.isOk() || aidl_return < 0) {
            LOG(ERROR) << "Failed to write gesture mask via IOplusTouch";
            return false;
        }
    } else {
        for (const auto& node : ::android::base::Split(GESTURE_ENABLE_INDEP_NODES, " ")) {
            if (node.empty()) continue;

            std::string tmp;
            if (!ReadFileToString(node, &tmp)) {
                return false;
            }
            std::string trimmed = Trim(tmp);
            int current = trimmed.empty()
                                  ? 0
                                  : static_cast<int>(std::strtol(trimmed.c_str(), nullptr, 16));
            const int contents = updateMask(current);
            if (!WriteStringToFile(std::to_string(contents), node, true)) {
                return false;
            }
        }
    }

    return true;
}

}  // namespace implementation
}  // namespace V1_0
}  // namespace touch
}  // namespace lineage
}  // namespace vendor
