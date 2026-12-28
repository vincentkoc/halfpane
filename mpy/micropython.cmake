add_library(usermod_bistable INTERFACE)
target_sources(usermod_bistable INTERFACE
  ${CMAKE_CURRENT_LIST_DIR}/bistable_mp.c
  ${CMAKE_CURRENT_LIST_DIR}/core.c)
target_include_directories(usermod_bistable INTERFACE ${CMAKE_CURRENT_LIST_DIR})
target_link_libraries(usermod INTERFACE usermod_bistable)
