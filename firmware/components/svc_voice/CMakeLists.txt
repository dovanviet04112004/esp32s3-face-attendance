idf_component_register(
    SRCS src/svc_voice.c
    INCLUDE_DIRS include
    REQUIRES common
    PRIV_REQUIRES sys_storage net_provision mbedtls espressif__cjson log
)
