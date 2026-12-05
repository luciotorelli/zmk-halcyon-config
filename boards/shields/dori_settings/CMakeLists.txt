if(CONFIG_DORI_LIGHTS_APPLY)
  zephyr_library_include_directories(${CMAKE_SOURCE_DIR}/include)
  zephyr_library_sources(src/lights_stamp.c)
endif()
