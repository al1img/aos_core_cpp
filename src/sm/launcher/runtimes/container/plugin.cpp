/*
 * Copyright (C) 2026 EPAM Systems, Inc.
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include <sm/launcher/runtimes/itf/plugin.hpp>

#include "container.hpp"

namespace aos::sm::launcher {

extern "C" Error AosCreateRuntime(
    const RuntimeConfig& config, PluginContextItf& context, std::unique_ptr<RuntimeItf>& runtime)
{
    // The plugin has its own copy of the core library, redirect its log to the application.
    Log::SetCallback(context.GetLogCallback());

    auto containerRuntime = std::make_unique<ContainerRuntime>();

    if (auto err = containerRuntime->Init(config, context.Get<iamclient::CurrentNodeInfoProviderItf>(),
            context.Get<common::imagemanager::ItemInfoProviderItf>(), context.Get<networkmanager::NetworkManagerItf>(),
            context.Get<iamclient::PermHandlerItf>(), context.Get<resourcemanager::ResourceInfoProviderItf>(),
            context.Get<oci::OCISpecItf>(), context.Get<InstanceStatusReceiverItf>(),
            context.Get<InstanceIDProviderItf>(), context.Get<sm::utils::SystemdConnItf>());
        !err.IsNone()) {
        return AOS_ERROR_WRAP(err);
    }

    runtime = std::move(containerRuntime);

    return ErrorEnum::eNone;
}

} // namespace aos::sm::launcher
