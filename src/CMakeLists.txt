# FW_APP selects the firmware that this component builds. PlatformIO passes
# it from board_build.cmake_extra_args (-DFW_APP=...). The default is the
# blind controller.
if(NOT DEFINED FW_APP)
    set(FW_APP "blind")
endif()

# Modules that more than one firmware uses.
set(COMMON_SRCS
    "motion.c"
    "ramp.c"
    "key_filter.c"
    "rf_switch.c"
)

if(FW_APP STREQUAL "blind")
    set(APP_SRCS
        "main.c"
        "ctl.c"
        "position.c"
        "keypad_logic.c"
        "keypad.c"
        "trace_ring.c"
        "trace.c"
        "blind_store.c"
        "status_led.c"
        "covering.c"
    )
    set(APP_REQUIRES "")
elseif(FW_APP STREQUAL "rig")
    set(APP_SRCS
        "rig_main.c"
        "rig_ctl.c"
        "rig_limit.c"
        "rig_temp.c"
        "rig_enc.c"
        "skip_check.c"
        "rig_cmd.c"
        "rig_record.c"
        "rig_console.c"
        "rig_store.c"
        "tmc2209.c"
        "tmc_uart.c"
        "rig_net_cfg.c"
        "rig_net.c"
    )
    set(APP_REQUIRES esp_driver_usb_serial_jtag esp_driver_uart vfs
        esp_driver_i2c esp_wifi esp_netif lwip mqtt espressif__onewire_bus espressif__ds18b20)
else()
    message(FATAL_ERROR "Unknown FW_APP '${FW_APP}' (expected: blind, rig)")
endif()

idf_component_register(
    SRCS ${COMMON_SRCS} ${APP_SRCS}
    INCLUDE_DIRS
        "."
        "../include"
    REQUIRES
        nvs_flash
        esp_event
        esp_timer
        esp_driver_gpio
        esp_driver_gptimer
        ${APP_REQUIRES}
)
