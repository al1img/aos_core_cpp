#
# Copyright (C) 2025 EPAM Systems, Inc.
#
# SPDX-License-Identifier: Apache-2.0
#

set(TARGET_NAME launcher_test)

# ######################################################################################################################
# Sources
# ######################################################################################################################

set(SOURCES instanceidprovider.cpp launcher.cpp)

# ######################################################################################################################
# Libraries
# ######################################################################################################################

set(LIBRARIES aos::core::common::tests::utils aos::core::sm::tests::mocks aos::sm::launcher GTest::gmock_main)

# ######################################################################################################################
# Runtimes
# ######################################################################################################################

get_filename_component(RUNTIMES_DIR ${CMAKE_CURRENT_BINARY_DIR}/../runtimes ABSOLUTE)

# ######################################################################################################################
# Target
# ######################################################################################################################

add_test(
    TARGET_NAME
    ${TARGET_NAME}
    LOG_MODULE
    SOURCES
    ${SOURCES}
    DEFINES
    RUNTIMES_DIR="${RUNTIMES_DIR}"
    LIBRARIES
    ${LIBRARIES}
)

foreach(RUNTIME boot container rootfs)
    if(TARGET aos::sm::runtimes::${RUNTIME})
        add_dependencies(${TARGET} aos::sm::runtimes::${RUNTIME})
    endif()
endforeach()
