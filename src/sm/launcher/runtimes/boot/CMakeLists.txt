#
# Copyright (C) 2025 EPAM Systems, Inc.
#
# SPDX-License-Identifier: Apache-2.0
#

# ######################################################################################################################
# Target name
# ######################################################################################################################

set(TARGET_NAME boot)

# ######################################################################################################################
# Sources
# ######################################################################################################################

set(SOURCES boot.cpp config.cpp efibootcontroller.cpp efivar.cpp partitionmanager.cpp plugin.cpp)

# ######################################################################################################################
# Libraries
# ######################################################################################################################

find_package(PkgConfig REQUIRED)

pkg_check_modules(BLKID blkid REQUIRED)
pkg_check_modules(EFIVAR efivar REQUIRED)
pkg_check_modules(EFIBOOT efiboot REQUIRED)

set(LIBRARIES
    Poco::JSON
    aos::common::utils
    aos::sm::config
    aos::sm::utils
    aos::sm::runtimes::utils
    aos::core::common::tools
    ${BLKID_LIBRARIES}
    ${EFIVAR_LIBRARIES}
    ${EFIBOOT_LIBRARIES}
)

# ######################################################################################################################
# Target
# ######################################################################################################################

add_plugin(
    TARGET_NAME
    ${TARGET_NAME}
    LOG_MODULE
    STACK_USAGE
    ${AOS_STACK_USAGE}
    SOURCES
    ${SOURCES}
    LIBRARIES
    ${LIBRARIES}
    PROPERTIES
    OUTPUT_NAME
    aos${TARGET_NAME}runtime
    EXPORTS
    AosCreateRuntime
)

# ######################################################################################################################
# Install
# ######################################################################################################################

install(TARGETS ${TARGET} LIBRARY DESTINATION lib/aos/runtimes)

# ######################################################################################################################
# Tests
# ######################################################################################################################

if(WITH_TEST)
    add_subdirectory(tests)
endif()
