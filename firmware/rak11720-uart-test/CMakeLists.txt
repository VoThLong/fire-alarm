cmake_minimum_required(VERSION 3.20.0)

# Minimal UART console test app. Same self-contained convention as the
# other apps: default board + explicit ZEPHYR_MODULES (see the rak11720
# CMakeLists for why explicit, not _EXTRA_). No LoRa stacks needed here,
# so loramac-node / lora-basics-modem are absent from the list.
if(NOT BOARD)
  set(BOARD rak11720/apollo3_blue)
endif()
set(ZEPHYR_MODULES
  ${CMAKE_CURRENT_LIST_DIR}/../modules/hal/cmsis_6
  ${CMAKE_CURRENT_LIST_DIR}/../modules/hal/ambiq
)

find_package(Zephyr REQUIRED HINTS $ENV{ZEPHYR_BASE})
project(uart_test_rak11720)

target_sources(app PRIVATE src/main.c)
