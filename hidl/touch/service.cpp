/*
 * SPDX-FileCopyrightText: 2022-2026 The LineageOS Project
 * SPDX-License-Identifier: Apache-2.0
 */

#define LOG_TAG "vendor.lineage.touch@1.0-service.oplus"

#include "GloveMode.h"
#include "HighTouchPollingRate.h"
#include "TouchscreenGesture.h"

#include <android-base/logging.h>
#include <android-base/properties.h>
#include <android/binder_manager.h>
#include <android/binder_process.h>
#include <hidl/HidlTransportSupport.h>
#include <sys/system_properties.h>

#include <functional>
#include <string>
#include <thread>

using ::aidl::vendor::oplus::hardware::touch::IOplusTouch;
using ::android::sp;
using ::android::base::GetProperty;
using ::android::base::WaitForPropertyCreation;
using ::android::hardware::configureRpcThreadpool;
using ::android::hardware::joinRpcThreadpool;

using ::vendor::lineage::touch::V1_0::IGloveMode;
using ::vendor::lineage::touch::V1_0::IHighTouchPollingRate;
using ::vendor::lineage::touch::V1_0::ITouchscreenGesture;
using ::vendor::lineage::touch::V1_0::implementation::GloveMode;
using ::vendor::lineage::touch::V1_0::implementation::HighTouchPollingRate;
using ::vendor::lineage::touch::V1_0::implementation::TouchscreenGesture;

namespace {

void startPropWatcher(const std::string& propName, std::function<void(bool)> applyFn) {
    std::thread([propName, applyFn = std::move(applyFn)]() {
        while (!WaitForPropertyCreation(propName)) {
            // retry until property is created by init
        }
        const prop_info* pi = __system_property_find(propName.c_str());
        if (!pi) return;

        uint32_t serial = 0;
        while (true) {
            std::string val = GetProperty(propName, "0");
            if (!val.empty()) {
                applyFn(val == "1");
            }
            if (!__system_property_wait(pi, serial, &serial, nullptr)) {
                break;
            }
        }
    }).detach();
}

}  // anonymous namespace

int main() {
    ABinderProcess_setThreadPoolMaxThreadCount(0);

    const std::string instance = std::string() + IOplusTouch::descriptor + "/default";
    std::shared_ptr<IOplusTouch> oplusTouch =
            USE_OPLUSTOUCH ? IOplusTouch::fromBinder(ndk::SpAIBinder(
                                     AServiceManager_waitForService(instance.c_str())))
                           : nullptr;

    sp<IGloveMode> gm = ENABLE_GM ? new GloveMode(oplusTouch) : nullptr;
    sp<IHighTouchPollingRate> htpr = ENABLE_HTPR ? new HighTouchPollingRate(oplusTouch) : nullptr;
    sp<ITouchscreenGesture> tg = ENABLE_TG ? new TouchscreenGesture(oplusTouch) : nullptr;

    configureRpcThreadpool(1, true /*callerWillJoin*/);

    if (gm) {
        if (gm->registerAsService() != android::OK) {
            LOG(WARNING) << "Can't register GloveMode HAL service";
        }
        startPropWatcher("vendor.oplus.touch.glove_mode",
                         [gm](bool enable) { gm->setEnabled(enable); });
    }

    if (htpr) {
        if (htpr->registerAsService() != android::OK) {
            LOG(WARNING) << "Can't register HighTouchPollingRate HAL service";
        }
        startPropWatcher("vendor.oplus.touch.high_touch_rate",
                         [htpr](bool enable) { htpr->setEnabled(enable); });
    }

    if (tg) {
        if (tg->registerAsService() != android::OK) {
            LOG(WARNING) << "Can't register TouchscreenGesture HAL service";
        }
    }

    joinRpcThreadpool();
    return 0;  // should never get here
}
