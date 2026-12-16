# bringup – A stand-alone test app that checks each part of the circuit with
# the real drivers, one key at a time. It is a separate ESP-IDF project from
# the firmware: it uses only the drivers and logic components, not net.
cmake_minimum_required(VERSION 3.22)

set(EXTRA_COMPONENT_DIRS
    "${CMAKE_CURRENT_LIST_DIR}/../../components/drivers"
    "${CMAKE_CURRENT_LIST_DIR}/../../components/logic")

include($ENV{IDF_PATH}/tools/cmake/project.cmake)
idf_build_set_property(MINIMAL_BUILD ON)
project(plantagotchi_bringup)
