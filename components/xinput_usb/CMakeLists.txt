idf_component_register(SRCS "xinput_usb.c"
                       INCLUDE_DIRS "include"
                       REQUIRES pad_core
                       PRIV_REQUIRES esp_tinyusb)

# TinyUSB has a weak, empty version of this hook. Force the linker to use ours,
# otherwise the PC sees the device but the XInput interface never opens.
target_link_libraries(${COMPONENT_LIB} INTERFACE "-u usbd_app_driver_get_cb")
