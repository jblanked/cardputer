cmake_minimum_required(VERSION 3.16)

set(IDF_TARGET "esp32s3")
set(CARDPUTER_APP_MAIN "${CMAKE_CURRENT_LIST_DIR}/main.c")
set(EXTRA_COMPONENT_DIRS "${CMAKE_CURRENT_LIST_DIR}/../src")

include($ENV{IDF_PATH}/tools/cmake/project.cmake)
project(example)
