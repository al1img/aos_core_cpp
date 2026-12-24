/*
 * Copyright (C) 2026 EPAM Systems, Inc.
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include <sm/launcher/runtimes/itf/plugin.hpp>

#include "boot.hpp"

namespace aos::sm::launcher {

extern "C" Error AosCreateRuntime(
    const RuntimeConfig& config, PluginContextItf& context, std::unique_ptr<RuntimeItf>& runtime)
{
    // The plugin has its own copy of the core library, redirect its log to the application.
    Log::SetCallback(context.GetLogCallback());

    auto bootRuntime = std::make_unique<BootRuntime>();

    if (auto err = bootRuntime->Init(config, context.Get<iamclient::CurrentNodeInfoProviderItf>(),
            context.Get<common::imagemanager::ItemInfoProviderItf>(), context.Get<oci::OCISpecItf>(),
            context.Get<InstanceStatusReceiverItf>(), context.Get<sm::utils::SystemdConnItf>());
        !err.IsNone()) {
        return AOS_ERROR_WRAP(err);
    }

    runtime = std::move(bootRuntime);

    return ErrorEnum::eNone;
}

} // namespace aos::sm::launcher
