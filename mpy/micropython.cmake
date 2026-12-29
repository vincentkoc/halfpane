add_library(usermod_halfpane INTERFACE)
target_sources(usermod_halfpane INTERFACE
  ${CMAKE_CURRENT_LIST_DIR}/halfpane_mp.c
  ${CMAKE_CURRENT_LIST_DIR}/core.c)
target_include_directories(usermod_halfpane INTERFACE ${CMAKE_CURRENT_LIST_DIR})
target_link_libraries(usermod INTERFACE usermod_halfpane)
