#
# Copyright (C) 2025 EPAM Systems, Inc.
#
# SPDX-License-Identifier: Apache-2.0
#

set(TARGET_NAME container_test)

# ######################################################################################################################
# Sources
# ######################################################################################################################

set(SOURCES
    config.cpp
    container.cpp
    crunrunner.cpp
    filesystem.cpp
    instance.cpp
    monitoring.cpp
    runner.cpp
    runtimeconfig.cpp
)

# ######################################################################################################################
# Libraries
# ######################################################################################################################

list(APPEND LIBRARIES aos::core::common::tests::utils GTest::gmock_main)

# ######################################################################################################################
# Target
# ######################################################################################################################

add_test(
    TARGET_NAME
    ${TARGET_NAME}
    LOG_MODULE
    SOURCES
    ${SOURCES}
    OBJECTS
    ${TARGET}
    LIBRARIES
    ${LIBRARIES}
)
