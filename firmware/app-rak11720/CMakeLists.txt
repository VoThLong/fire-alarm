cmake_minimum_required(VERSION 3.20.0)

find_package(Zephyr REQUIRED HINTS $ENV{ZEPHYR_BASE})
project(fire_alarm_rak11720_lbm)

set(LBM_RADIO sx1262 CACHE STRING "LBM radio" FORCE)
set(LBM_REGIONS AS_923 CACHE STRING "LBM region" FORCE)
set(LBM_MODEM_TRACE OFF CACHE BOOL "LBM modem trace" FORCE)
add_subdirectory(${WEST_TOPDIR}/modules/lib/lora-basics-modem/lbm_lib
                 ${CMAKE_CURRENT_BINARY_DIR}/lbm_lib)

target_link_libraries(app PRIVATE lora_basics_modem_core LoRaBasicsModemApi)
target_sources(app PRIVATE src/main.c src/random_port.c src/storage_port.c)

# Zephyr 4.4.0 supplies placeholder LBM context functions.
zephyr_link_libraries(
  -Wl,--wrap=smtc_modem_hal_context_restore
  -Wl,--wrap=smtc_modem_hal_context_store
  -Wl,--wrap=smtc_modem_hal_user_lbm_irq
)
