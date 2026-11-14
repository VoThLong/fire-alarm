cmake_minimum_required(VERSION 3.20.0)

# This app is self-contained: it carries its own default board and module
# list, so "west build rak11720" needs no extra variables. loramac-node is
# required only for SX1262 Kconfig symbols; the LoRaWAN backend here is LBM.
#
# ZEPHYR_MODULES (not _EXTRA_) must be set: an explicit list disables west
# module auto-discovery, which would register this manifest repository
# (self: path: .) as a module and recurse the Kconfig tree.
if(NOT BOARD)
  set(BOARD rak11720/apollo3_blue)
endif()
set(ZEPHYR_MODULES
  ${CMAKE_CURRENT_LIST_DIR}/../modules/hal/cmsis_6
  ${CMAKE_CURRENT_LIST_DIR}/../modules/hal/ambiq
  ${CMAKE_CURRENT_LIST_DIR}/../modules/lib/lora-basics-modem
  ${CMAKE_CURRENT_LIST_DIR}/../modules/lib/loramac-node
)

find_package(Zephyr REQUIRED HINTS $ENV{ZEPHYR_BASE})
project(fire_alarm_rak11720_lbm)

set(LBM_RADIO sx1262 CACHE STRING "LBM radio" FORCE)
set(LBM_REGIONS AS_923 CACHE STRING "LBM region" FORCE)
set(LBM_MODEM_TRACE OFF CACHE BOOL "LBM modem trace" FORCE)
add_subdirectory(${CMAKE_CURRENT_LIST_DIR}/../modules/lib/lora-basics-modem/lbm_lib
                 ${CMAKE_CURRENT_BINARY_DIR}/lbm_lib)

# lbm_lib is a standalone CMake project (it calls project() itself), so its
# targets do NOT inherit Zephyr's ARM toolchain flags; without these the
# engine compiles as ARM-mode code a Cortex-M4 cannot execute (Usage Fault,
# PC=0). Force the Zephyr arch flags onto every lbm_lib target, recursively.
function(force_lbm_arch_flags dir)
  get_property(tgts DIRECTORY ${dir} PROPERTY BUILDSYSTEM_TARGETS)
  foreach(t ${tgts})
    get_property(ttype TARGET ${t} PROPERTY TYPE)
    if(NOT ttype STREQUAL "INTERFACE_LIBRARY")
      target_compile_options(${t} PRIVATE
        -mcpu=cortex-m4 -mthumb -mabi=aapcs -mfp16-format=ieee -mtp=soft)
    endif()
  endforeach()
  get_property(subs DIRECTORY ${dir} PROPERTY SUBDIRECTORIES)
  foreach(d ${subs})
    if(IS_ABSOLUTE "${d}")
      cmake_path(SET sub_abs NORMALIZE "${d}")
    else()
      cmake_path(SET sub_abs NORMALIZE "${dir}/${d}")
    endif()
    force_lbm_arch_flags(${sub_abs})
  endforeach()
endfunction()
force_lbm_arch_flags(${CMAKE_CURRENT_LIST_DIR}/../modules/lib/lora-basics-modem/lbm_lib)

target_link_libraries(app PRIVATE lora_basics_modem_core LoRaBasicsModemApi)
target_sources(app PRIVATE src/main.c src/app_lorawan.c src/app_alarm.c
                           src/app_smoke.c src/random_port.c
                           src/storage_port.c)

# Zephyr 4.4.0 supplies placeholder LBM context functions.
zephyr_link_libraries(
  -Wl,--wrap=smtc_modem_hal_context_restore
  -Wl,--wrap=smtc_modem_hal_context_store
  -Wl,--wrap=smtc_modem_hal_user_lbm_irq
)

