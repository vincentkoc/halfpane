get_filename_component(core "${CMAKE_CURRENT_LIST_DIR}/../../.." ABSOLUTE)
get_filename_component(core_name "${core}" NAME)
idf_component_register(SRCS "main.c" INCLUDE_DIRS "../.."
                       REQUIRES ${core_name} esp_timer esp_lcd esp_driver_spi esp_driver_gpio esp_driver_tsens esp_adc)
