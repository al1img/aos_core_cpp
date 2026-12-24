/*
 * Copyright (C) 2025 EPAM Systems, Inc.
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include <dlfcn.h>

#include <core/common/tools/logger.hpp>

#include <common/utils/exception.hpp>

#include "runtimes.hpp"

namespace aos::sm::launcher {

namespace {

/***********************************************************************************************************************
 * Static
 **********************************************************************************************************************/

constexpr auto cCreateRuntimeFunc = "AosCreateRuntime";

/**
 * Keeps application interfaces available for plugins.
 */
class PluginContext : public PluginContextItf {
public:
    template <typename T>
    void Add(T& itf)
    {
        mInterfaces[typeid(T).name()] = &itf;
    }

    LogCallback GetLogCallback() override
    {
        return
            [](const String& moduleName, LogLevel level, const String& message) { Log(moduleName, level) << message; };
    }

private:
    void* GetInterface(const char* name) override
    {
        const auto it = mInterfaces.find(name);
        if (it == mInterfaces.end()) {
            LOG_ERR() << "Interface required by plugin is not provided" << Log::Field("name", name);

            AOS_ERROR_THROW(ErrorEnum::eNotFound, "plugin interface not found");
        }

        return it->second;
    }

    std::unordered_map<std::string, void*> mInterfaces;
};

} // namespace

/***********************************************************************************************************************
 * Public
 **********************************************************************************************************************/

Error Runtimes::Load(const Config& config)
{
    for (const auto& runtimeConfig : config.mRuntimes) {
        const auto& plugin = runtimeConfig.mPlugin;

        if (mPlugins.count(plugin) != 0) {
            continue;
        }

        LOG_DBG() << "Load runtime plugin" << Log::Field("plugin", plugin.c_str());

        // The library is never closed: its code should be available as long as the runtime and its threads exist.
        auto library = dlopen(plugin.c_str(), RTLD_NOW | RTLD_LOCAL);
        if (library == nullptr) {
            LOG_ERR() << "Can't load plugin" << Log::Field("reason", dlerror());

            return AOS_ERROR_WRAP(Error(ErrorEnum::eNotSupported, "can't load plugin"));
        }

        auto createRuntime = reinterpret_cast<CreateRuntimeFunc>(dlsym(library, cCreateRuntimeFunc));
        if (createRuntime == nullptr) {
            return AOS_ERROR_WRAP(Error(ErrorEnum::eNotSupported, "library is not a runtime plugin"));
        }

        (void)mPlugins.emplace(plugin, createRuntime);
    }

    return ErrorEnum::eNone;
}

Error Runtimes::Init(const Config& config, iamclient::CurrentNodeInfoProviderItf& currentNodeInfoProvider,
    common::imagemanager::ItemInfoProviderItf& itemInfoProvider, networkmanager::NetworkManagerItf& networkManager,
    iamclient::PermHandlerItf& permHandler, resourcemanager::ResourceInfoProviderItf& resourceInfoProvider,
    oci::OCISpecItf& ociSpec, InstanceStatusReceiverItf& statusReceiver, sm::utils::SystemdConnItf& systemdConn,
    launcher::InstanceIDProviderItf& instanceIDProvider, runtimes::StorageItf& runtimeStorage,
    fs::FileInfoProviderItf& fileInfoProvider)
{
    LOG_DBG() << "Init runtimes" << Log::Field("numRuntimes", config.mRuntimes.size());

    PluginContext context;

    context.Add(currentNodeInfoProvider);
    context.Add(itemInfoProvider);
    context.Add(networkManager);
    context.Add(permHandler);
    context.Add(resourceInfoProvider);
    context.Add(ociSpec);
    context.Add(statusReceiver);
    context.Add(systemdConn);
    context.Add(instanceIDProvider);
    context.Add(runtimeStorage);
    context.Add(fileInfoProvider);

    for (const auto& runtimeConfig : config.mRuntimes) {
        LOG_DBG() << "Init runtime" << Log::Field("plugin", runtimeConfig.mPlugin.c_str())
                  << Log::Field("type", runtimeConfig.mType.c_str());

        std::unique_ptr<RuntimeItf> runtime;

        if (auto err = CreateRuntime(runtimeConfig, context, runtime); !err.IsNone()) {
            return AOS_ERROR_WRAP(err);
        }

        (void)mRuntimes.emplace_back(std::move(runtime));
    }

    return ErrorEnum::eNone;
}

Error Runtimes::GetRuntimes(Array<RuntimeItf*>& runtimes) const
{
    for (const auto& runtime : mRuntimes) {
        if (auto err = runtimes.EmplaceBack(runtime.get()); !err.IsNone()) {
            return AOS_ERROR_WRAP(err);
        }
    }

    return ErrorEnum::eNone;
}

logprovider::InstanceIDProviderItf* Runtimes::GetInstanceIDProvider() const
{
    for (const auto& runtime : mRuntimes) {
        if (auto provider = dynamic_cast<logprovider::InstanceIDProviderItf*>(runtime.get()); provider != nullptr) {
            return provider;
        }
    }

    return nullptr;
}

/***********************************************************************************************************************
 * Private
 **********************************************************************************************************************/

Error Runtimes::CreateRuntime(
    const RuntimeConfig& config, PluginContextItf& context, std::unique_ptr<RuntimeItf>& runtime) const
{
    const auto it = mPlugins.find(config.mPlugin);
    if (it == mPlugins.end()) {
        return AOS_ERROR_WRAP(Error(ErrorEnum::eNotFound, "plugin is not loaded"));
    }

    try {
        return it->second(config, context, runtime);
    } catch (const std::exception& e) {
        return AOS_ERROR_WRAP(common::utils::ToAosError(e));
    }
}

} // namespace aos::sm::launcher
