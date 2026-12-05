if(CONFIG_ZMK_DISPLAY AND CONFIG_HALCYON_PARROT_SCREEN)
  zephyr_library_include_directories(${CMAKE_SOURCE_DIR}/include)
  zephyr_library_sources(parrot_screen.c parrot_draw.c parrot_assets.c parrot_art.c)
endif()
