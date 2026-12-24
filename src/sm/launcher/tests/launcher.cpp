/*
 * Copyright (C) 2025 EPAM Systems, Inc.
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include <filesystem>

#include <gtest/gtest.h>

#include <core/common/tests/mocks/currentnodeinfoprovidermock.hpp>
#include <core/common/tests/mocks/fileinfoprovidermock.hpp>
#include <core/common/tests/mocks/iteminfoprovidermock.hpp>
#include <core/common/tests/mocks/ocispecmock.hpp>
#include <core/common/tests/mocks/permhandlermock.hpp>
#include <core/common/tests/utils/log.hpp>
#include <core/common/tests/utils/utils.hpp>
#include <core/sm/tests/mocks/instanceidprovidermock.hpp>
#include <core/sm/tests/mocks/instancestatusreceivermock.hpp>
#include <core/sm/tests/mocks/networkmanagermock.hpp>
#include <core/sm/tests/mocks/resourcemanagermock.hpp>

#include <sm/launcher/runtimes.hpp>
#include <sm/tests/mocks/runtimestoragemock.hpp>
#include <sm/tests/mocks/systemdconnmock.hpp>

using namespace testing;

namespace aos::sm::launcher {

namespace {

/***********************************************************************************************************************
 * Consts
 **********************************************************************************************************************/

constexpr auto cTestDirRoot = "/tmp/aos_test/sm_launcher";

/***********************************************************************************************************************
 * Static
 **********************************************************************************************************************/

RuntimeConfig CreateRuntimeConfig(const std::string& plugin, const std::string& type)
{
    return RuntimeConfig {plugin, type, false, cTestDirRoot, Poco::makeShared<Poco::JSON::Object>()};
}

} // namespace

/***********************************************************************************************************************
 * Suite
 **********************************************************************************************************************/

class RuntimesTest : public Test {
protected:
    static void SetUpTestSuite() { tests::utils::InitLog(); }

    void SetUp() override { std::filesystem::remove_all(cTestDirRoot); }

    void TearDown() override { std::filesystem::remove_all(cTestDirRoot); }

    Error InitRuntimes(Runtimes& runtimes, const Config& config)
    {
        return runtimes.Init(config, mCurrentNodeInfoProviderMock, mItemInfoProviderMock, mNetworkManagerMock,
            mPermHandlerMock, mResourceInfoProviderMock, mOCISpecMock, mInstanceStatusReceiverMock, mSystemdConnMock,
            mInstanceIDProviderMock, mRuntimeStorageMock, mFileInfoProviderMock);
    }

    NiceMock<iamclient::CurrentNodeInfoProviderMock>     mCurrentNodeInfoProviderMock;
    NiceMock<common::imagemanager::ItemInfoProviderMock> mItemInfoProviderMock;
    NiceMock<networkmanager::NetworkManagerMock>         mNetworkManagerMock;
    NiceMock<iamclient::PermHandlerMock>                 mPermHandlerMock;
    NiceMock<resourcemanager::ResourceInfoProviderMock>  mResourceInfoProviderMock;
    NiceMock<oci::OCISpecMock>                           mOCISpecMock;
    NiceMock<InstanceStatusReceiverMock>                 mInstanceStatusReceiverMock;
    NiceMock<sm::utils::SystemdConnMock>                 mSystemdConnMock;
    NiceMock<launcher::InstanceIDProviderMock>           mInstanceIDProviderMock;
    NiceMock<runtimes::StorageMock>                      mRuntimeStorageMock;
    NiceMock<fs::FileInfoProviderMock>                   mFileInfoProviderMock;
};

/***********************************************************************************************************************
 * Tests
 **********************************************************************************************************************/

TEST_F(RuntimesTest, InitNoRuntimes)
{
    Runtimes runtimes;

    auto err = InitRuntimes(runtimes, Config {});
    ASSERT_TRUE(err.IsNone()) << tests::utils::ErrorToStr(err);

    auto runtimesArray = std::make_unique<StaticArray<RuntimeItf*, cMaxNumNodeRuntimes>>();

    err = runtimes.GetRuntimes(*runtimesArray);
    ASSERT_TRUE(err.IsNone()) << tests::utils::ErrorToStr(err);

    EXPECT_TRUE(runtimesArray->IsEmpty());
    EXPECT_EQ(runtimes.GetInstanceIDProvider(), nullptr);
}

TEST_F(RuntimesTest, InitRuntimes)
{
    Runtimes runtimes;
    Config   config;

    // Two runtimes use the same plugin.
    config.mRuntimes.push_back(CreateRuntimeConfig(TEST_RUNTIME, "type0"));
    config.mRuntimes.push_back(CreateRuntimeConfig(TEST_RUNTIME, "type1"));

    auto err = runtimes.Load(config);
    ASSERT_TRUE(err.IsNone()) << tests::utils::ErrorToStr(err);

    err = InitRuntimes(runtimes, config);
    ASSERT_TRUE(err.IsNone()) << tests::utils::ErrorToStr(err);

    auto runtimesArray = std::make_unique<StaticArray<RuntimeItf*, cMaxNumNodeRuntimes>>();

    err = runtimes.GetRuntimes(*runtimesArray);
    ASSERT_TRUE(err.IsNone()) << tests::utils::ErrorToStr(err);

    ASSERT_EQ(runtimesArray->Size(), config.mRuntimes.size());

    for (size_t i = 0; i < config.mRuntimes.size(); i++) {
        auto runtimeInfo = std::make_unique<RuntimeInfo>();

        err = (*runtimesArray)[i]->GetRuntimeInfo(*runtimeInfo);
        ASSERT_TRUE(err.IsNone()) << tests::utils::ErrorToStr(err);

        EXPECT_STREQ(runtimeInfo->mRuntimeType.CStr(), config.mRuntimes[i].mType.c_str());
    }

    EXPECT_NE(runtimes.GetInstanceIDProvider(), nullptr);
}

TEST_F(RuntimesTest, PluginLogsToApplication)
{
    static std::vector<std::string> sModules;

    sModules.clear();

    Runtimes runtimes;
    Config   config;

    config.mRuntimes.push_back(CreateRuntimeConfig(TEST_RUNTIME, "type0"));

    auto err = runtimes.Load(config);
    ASSERT_TRUE(err.IsNone()) << tests::utils::ErrorToStr(err);

    Log::SetCallback(
        [](const String& moduleName, LogLevel, const String&) { sModules.emplace_back(moduleName.CStr()); });

    err = InitRuntimes(runtimes, config);

    tests::utils::InitLog();

    ASSERT_TRUE(err.IsNone()) << tests::utils::ErrorToStr(err);

    EXPECT_THAT(sModules, Contains("testruntime"));
}

TEST_F(RuntimesTest, LoadFailsOnInvalidPlugin)
{
    // Not existing library and library that is not a runtime plugin.
    for (const auto& plugin : {"/unknown/plugin.so", "libc.so.6"}) {
        Runtimes runtimes;
        Config   config;

        config.mRuntimes.push_back(CreateRuntimeConfig(plugin, "unknown"));

        auto err = runtimes.Load(config);
        EXPECT_TRUE(err.Is(ErrorEnum::eNotSupported)) << plugin << ": " << tests::utils::ErrorToStr(err);
    }
}

TEST_F(RuntimesTest, InitFailsOnNotLoadedPlugin)
{
    Runtimes runtimes;
    Config   config;

    config.mRuntimes.push_back(CreateRuntimeConfig(TEST_RUNTIME, "type0"));

    auto err = InitRuntimes(runtimes, config);
    EXPECT_TRUE(err.Is(ErrorEnum::eNotFound)) << tests::utils::ErrorToStr(err);
}

TEST_F(RuntimesTest, InitFailsOnRuntimeInitError)
{
    Runtimes runtimes;
    Config   config;

    config.mRuntimes.push_back(CreateRuntimeConfig(TEST_RUNTIME, "init-error"));

    auto err = runtimes.Load(config);
    ASSERT_TRUE(err.IsNone()) << tests::utils::ErrorToStr(err);

    err = InitRuntimes(runtimes, config);
    EXPECT_TRUE(err.Is(ErrorEnum::eInvalidArgument)) << tests::utils::ErrorToStr(err);
}

TEST_F(RuntimesTest, InitFailsOnUnknownInterface)
{
    Runtimes runtimes;
    Config   config;

    config.mRuntimes.push_back(CreateRuntimeConfig(TEST_RUNTIME, "unknown-interface"));

    auto err = runtimes.Load(config);
    ASSERT_TRUE(err.IsNone()) << tests::utils::ErrorToStr(err);

    err = InitRuntimes(runtimes, config);
    EXPECT_TRUE(err.Is(ErrorEnum::eNotFound)) << tests::utils::ErrorToStr(err);
}

TEST_F(RuntimesTest, GetRuntimesFailsOnSmallArray)
{
    Runtimes runtimes;
    Config   config;

    config.mRuntimes.push_back(CreateRuntimeConfig(TEST_RUNTIME, "type0"));
    config.mRuntimes.push_back(CreateRuntimeConfig(TEST_RUNTIME, "type1"));

    auto err = runtimes.Load(config);
    ASSERT_TRUE(err.IsNone()) << tests::utils::ErrorToStr(err);

    err = InitRuntimes(runtimes, config);
    ASSERT_TRUE(err.IsNone()) << tests::utils::ErrorToStr(err);

    auto runtimesArray = std::make_unique<StaticArray<RuntimeItf*, 1>>();

    err = runtimes.GetRuntimes(*runtimesArray);
    EXPECT_TRUE(err.Is(ErrorEnum::eNoMemory)) << tests::utils::ErrorToStr(err);

    EXPECT_EQ(runtimesArray->Size(), 1);
}

} // namespace aos::sm::launcher
