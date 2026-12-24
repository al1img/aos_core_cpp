/*
 * Copyright (C) 2025 EPAM Systems, Inc.
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#ifndef AOS_SM_LAUNCHER_RUNTIMES_HPP_
#define AOS_SM_LAUNCHER_RUNTIMES_HPP_

#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

#include <core/common/iamclient/itf/currentnodeinfoprovider.hpp>
#include <core/common/iamclient/itf/permhandler.hpp>
#include <core/common/imagemanager/itf/iteminfoprovider.hpp>
#include <core/common/ocispec/itf/ocispec.hpp>
#include <core/common/tools/fs.hpp>
#include <core/sm/launcher/itf/instanceidprovider.hpp>
#include <core/sm/launcher/itf/instancestatusreceiver.hpp>
#include <core/sm/launcher/itf/runtime.hpp>
#include <core/sm/networkmanager/itf/networkmanager.hpp>
#include <core/sm/resourcemanager/itf/resourceinfoprovider.hpp>

#include <sm/launcher/runtimes/itf/plugin.hpp>
#include <sm/launcher/runtimes/itf/storage.hpp>
#include <sm/logprovider/itf/instanceidprovider.hpp>
#include <sm/utils/itf/systemdconn.hpp>

#include "config.hpp"

namespace aos::sm::launcher {

/**
 * Runtimes factory.
 */
class Runtimes {
public:
    /**
     * Loads runtime plugins. Should be called before initializing other modules: loading of libcrun, used by
     * the container runtime, executes the current process again.
     *
     * @param config runtime config.
     * @return Error.
     */
    Error Load(const Config& config);

    /**
     * Initializes runtimes. Runtime plugins should be loaded before.
     *
     * @param config runtime config.
     * @param currentNodeInfoProvider current node info provider.
     * @param itemInfoProvider item info provider.
     * @param networkManager network manager.
     * @param permHandler permission handler.
     * @param resourceInfoProvider resource info provider.
     * @param ociSpec OCI spec interface.
     * @param statusReceiver instance status receiver.
     * @param systemdConn systemd connection.
     * @param instanceIDProvider instance ID provider.
     * @param runtimeStorage runtime storage.
     * @param fileInfoProvider file info provider.
     * @return Error.
     */
    Error Init(const Config& config, aos::iamclient::CurrentNodeInfoProviderItf& currentNodeInfoProvider,
        common::imagemanager::ItemInfoProviderItf& itemInfoProvider, networkmanager::NetworkManagerItf& networkManager,
        aos::iamclient::PermHandlerItf& permHandler, resourcemanager::ResourceInfoProviderItf& resourceInfoProvider,
        oci::OCISpecItf& ociSpec, InstanceStatusReceiverItf& statusReceiver, utils::SystemdConnItf& systemdConn,
        launcher::InstanceIDProviderItf& instanceIDProvider, runtimes::StorageItf& runtimeStorage,
        fs::FileInfoProviderItf& fileInfoProvider);

    /**
     * Returns runtimes.
     *
     * @param[out] runtimes array to store runtimes.
     * @return Error.
     */
    Error GetRuntimes(Array<RuntimeItf*>& runtimes) const;

    /**
     * Returns instance ID provider used to get instance logs.
     *
     * @return first runtime that provides instance IDs, or nullptr if there is no such runtime.
     */
    logprovider::InstanceIDProviderItf* GetInstanceIDProvider() const;

private:
    using CreateRuntimeFunc = decltype(&AosCreateRuntime);

    Error CreateRuntime(
        const RuntimeConfig& config, PluginContextItf& context, std::unique_ptr<RuntimeItf>& runtime) const;

    std::unordered_map<std::string, CreateRuntimeFunc> mPlugins;
    std::vector<std::unique_ptr<RuntimeItf>>           mRuntimes;
};

} // namespace aos::sm::launcher

#endif
