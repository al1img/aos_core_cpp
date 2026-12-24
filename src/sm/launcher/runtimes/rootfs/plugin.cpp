/*
 * Copyright (C) 2026 EPAM Systems, Inc.
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include <sm/launcher/runtimes/itf/plugin.hpp>

#include "rootfs.hpp"

namespace aos::sm::launcher {

extern "C" Error AosCreateRuntime(
    const RuntimeConfig& config, PluginContextItf& context, std::unique_ptr<RuntimeItf>& runtime)
{
    // The plugin has its own copy of the core library, redirect its log to the application.
    Log::SetCallback(context.GetLogCallback());

    auto rootfsRuntime = std::make_unique<RootfsRuntime>();

    if (auto err = rootfsRuntime->Init(config, context.Get<iamclient::CurrentNodeInfoProviderItf>(),
            context.Get<common::imagemanager::ItemInfoProviderItf>(), context.Get<oci::OCISpecItf>(),
            context.Get<InstanceStatusReceiverItf>(), context.Get<sm::utils::SystemdConnItf>(),
            context.Get<runtimes::StorageItf>(), context.Get<fs::FileInfoProviderItf>());
        !err.IsNone()) {
        return AOS_ERROR_WRAP(err);
    }

    runtime = std::move(rootfsRuntime);

    return ErrorEnum::eNone;
}

} // namespace aos::sm::launcher
