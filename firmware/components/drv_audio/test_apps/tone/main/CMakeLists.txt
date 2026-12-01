# EMBED_FILES names a symbol after the file alone, and vi/ and en/ share names, so each clip is copied under its language.
set(voices "")
foreach(lang vi en)
    foreach(name thanks look_ahead turn_left turn_right turn_back saved)
        set(copy ${CMAKE_CURRENT_BINARY_DIR}/${lang}_${name}.wav)
        configure_file(${CMAKE_CURRENT_LIST_DIR}/../../../../../assets/sounds/${lang}/${name}.wav ${copy} COPYONLY)
        list(APPEND voices ${copy})
    endforeach()
endforeach()

idf_component_register(
    SRCS test_tone.c
    REQUIRES common bsp_board drv_ioexp drv_audio unity
    PRIV_REQUIRES esp_timer esp_driver_gpio
    EMBED_FILES ../../../../../assets/sounds/beep.wav ${voices}
    WHOLE_ARCHIVE
)
