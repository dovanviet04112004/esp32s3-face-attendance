idf_component_register(
    SRCS app_main.c app_boot.c app_tasks.c app_wiring.c app_console.c
    INCLUDE_DIRS "."
    REQUIRES common bsp_board sys_storage sys_time net_wifi net_mqtt net_ota net_provision ai_engine drv_audio drv_camera drv_ioexp drv_lcd
             drv_touch drv_tof drv_servo svc_facedb svc_vision svc_door svc_attendance svc_sync svc_voice ui_kiosk esp_timer esp_system esp_app_format console espressif__cjson mbedtls
)
