/*
 * Copyright (C) 2026 EPAM Systems, Inc.
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#ifndef AOS_SM_LAUNCHER_RUNTIMES_ITF_PLUGIN_HPP_
#define AOS_SM_LAUNCHER_RUNTIMES_ITF_PLUGIN_HPP_

#include <memory>
#include <typeinfo>

#include <core/common/tools/log.hpp>
#include <core/sm/launcher/itf/runtime.hpp>

#include <sm/launcher/runtimes/config.hpp>

namespace aos::sm::launcher {

/**
 * Provides application interfaces to runtime plugins. A plugin requests only the interfaces it needs.
 */
class PluginContextItf {
public:
    /**
     * Destructor.
     */
    virtual ~PluginContextItf() = default;

    /**
     * Returns application log callback.
     *
     * @return LogCallback.
     */
    virtual LogCallback GetLogCallback() = 0;

    /**
     * Returns application interface. Throws exception if the application doesn't provide it.
     *
     * @tparam T interface type.
     * @return T&.
     */
    template <typename T>
    T& Get()
    {
        return *static_cast<T*>(GetInterface(typeid(T).name()));
    }

private:
    // Returns pointer to the interface with the given type name, never nullptr: throws if there is no such interface.
    virtual void* GetInterface(const char* name) = 0;
};

/**
 * Creates and initializes runtime. This is the only function exported by a runtime plugin. Throws exception if
 * the application doesn't provide a required interface.
 *
 * @param config runtime config.
 * @param context plugin context, valid only during the call.
 * @param[out] runtime created runtime.
 * @return Error.
 */
extern "C" Error AosCreateRuntime(
    const RuntimeConfig& config, PluginContextItf& context, std::unique_ptr<RuntimeItf>& runtime);

} // namespace aos::sm::launcher

#endif
