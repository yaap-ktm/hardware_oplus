/*
 * SPDX-FileCopyrightText: 2025-2026 The LineageOS Project
 * SPDX-License-Identifier: Apache-2.0
 */

#pragma once

#include <aidl/vendor/oplus/hardware/touch/IOplusTouch.h>
#include <hidl/MQDescriptor.h>
#include <hidl/Status.h>
#include <vendor/lineage/touch/1.0/IGloveMode.h>

#include <memory>

namespace vendor {
namespace lineage {
namespace touch {
namespace V1_0 {
namespace implementation {

using ::aidl::vendor::oplus::hardware::touch::IOplusTouch;
using ::android::hardware::Return;

class GloveMode : public IGloveMode {
  public:
    explicit GloveMode(std::shared_ptr<IOplusTouch> oplusTouch);

    Return<bool> isEnabled() override;
    Return<bool> setEnabled(bool enabled) override;

  private:
    std::shared_ptr<IOplusTouch> mOplusTouch;
};

}  // namespace implementation
}  // namespace V1_0
}  // namespace touch
}  // namespace lineage
}  // namespace vendor
