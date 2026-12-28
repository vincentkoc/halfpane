get_filename_component(core "${CMAKE_CURRENT_LIST_DIR}/../../.." ABSOLUTE)
get_filename_component(core_name "${core}" NAME)
idf_component_register(SRCS "main.c" REQUIRES ${core_name} esp_timer)
