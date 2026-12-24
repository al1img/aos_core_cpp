/*
 * Copyright (C) 2026 EPAM Systems, Inc.
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include <core/common/iamclient/itf/currentnodeinfoprovider.hpp>
#include <core/common/iamclient/itf/permhandler.hpp>
#include <core/common/imagemanager/itf/iteminfoprovider.hpp>
#include <core/common/ocispec/itf/ocispec.hpp>
#include <core/common/tools/fs.hpp>
#include <core/common/tools/logger.hpp>
#include <core/sm/launcher/itf/instanceidprovider.hpp>
#include <core/sm/launcher/itf/instancestatusreceiver.hpp>
#include <core/sm/networkmanager/itf/networkmanager.hpp>
#include <core/sm/resourcemanager/itf/resourceinfoprovider.hpp>

#include <sm/launcher/runtimes/itf/plugin.hpp>
#include <sm/launcher/runtimes/itf/storage.hpp>
#include <sm/logprovider/itf/instanceidprovider.hpp>
#include <sm/utils/itf/systemdconn.hpp>

namespace aos::sm::launcher {

namespace {

/**
 * Interface that is not provided by the application.
 */
class UnknownItf { };

/**
 * Runtime that does nothing, used to test loading of plugins.
 */
class TestRuntime : public RuntimeItf, public logprovider::InstanceIDProviderItf {
public:
    explicit TestRuntime(const std::string& type)
        : mType(type)
    {
    }

    Error Start() override { return ErrorEnum::eNone; }

    Error Stop() override { return ErrorEnum::eNone; }

    Error GetRuntimeInfo(RuntimeInfo& runtimeInfo) const override
    {
        return runtimeInfo.mRuntimeType.Assign(mType.c_str());
    }

    Error InitInstances(const Array<InstanceInfo>&) override { return ErrorEnum::eNone; }

    Error StartInstance(const InstanceInfo&, InstanceStatus&) override { return ErrorEnum::eNotSupported; }

    Error StopInstance(const InstanceIdent&, InstanceStatus&) override { return ErrorEnum::eNotSupported; }

    Error Reboot() override { return ErrorEnum::eNotSupported; }

    Error GetInstanceMonitoringData(const InstanceIdent&, monitoring::InstanceMonitoringData&) override
    {
        return ErrorEnum::eNotSupported;
    }

    Error GetInstanceIDs(const LogFilter&, std::vector<std::string>&) override { return ErrorEnum::eNotSupported; }

private:
    std::string mType;
};

} // namespace

extern "C" Error AosCreateRuntime(
    const RuntimeConfig& config, PluginContextItf& context, std::unique_ptr<RuntimeItf>& runtime)
{
    Log::SetCallback(context.GetLogCallback());

    LOG_DBG() << "Create test runtime" << Log::Field("type", config.mType.c_str());

    if (config.mType == "init-error") {
        return AOS_ERROR_WRAP(ErrorEnum::eInvalidArgument);
    }

    if (config.mType == "unknown-interface") {
        (void)context.Get<UnknownItf>();
    }

    // Check that the application provides all interfaces.
    (void)context.Get<iamclient::CurrentNodeInfoProviderItf>();
    (void)context.Get<iamclient::PermHandlerItf>();
    (void)context.Get<common::imagemanager::ItemInfoProviderItf>();
    (void)context.Get<oci::OCISpecItf>();
    (void)context.Get<fs::FileInfoProviderItf>();
    (void)context.Get<InstanceIDProviderItf>();
    (void)context.Get<InstanceStatusReceiverItf>();
    (void)context.Get<networkmanager::NetworkManagerItf>();
    (void)context.Get<resourcemanager::ResourceInfoProviderItf>();
    (void)context.Get<runtimes::StorageItf>();
    (void)context.Get<sm::utils::SystemdConnItf>();

    runtime = std::make_unique<TestRuntime>(config.mType);

    return ErrorEnum::eNone;
}

} // namespace aos::sm::launcher
