cmake_minimum_required(VERSION 3.20.0)

# This app is self-contained: it carries its own default board and module
# list, so "west build rak3172" needs no extra variables. Override the board
# explicitly (west build -b ...) when building for the Nucleo demo.
#
# ZEPHYR_MODULES (not _EXTRA_) must be set: an explicit list disables west
# module auto-discovery, which would register this manifest repository
# (self: path: .) as a module and recurse the Kconfig tree.
if(NOT BOARD)
  set(BOARD rak3172/stm32wle5xx)
endif()
set(ZEPHYR_MODULES
  ${CMAKE_CURRENT_LIST_DIR}/../modules/hal/cmsis_6
  ${CMAKE_CURRENT_LIST_DIR}/../modules/hal/stm32
  ${CMAKE_CURRENT_LIST_DIR}/../modules/lib/loramac-node
)

find_package(Zephyr REQUIRED HINTS $ENV{ZEPHYR_BASE})
project(fire_alarm_rak3172)

zephyr_compile_definitions(
        REGION_AS923_DEFAULT_CHANNEL_PLAN=CHANNEL_PLAN_GROUP_AS923_2
)

target_sources(app PRIVATE src/main.c)
