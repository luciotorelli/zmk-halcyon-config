# Vendored zmk-central-states-relay (MIT), see src/ headers.
if(CONFIG_ZMK_CENTRAL_STATES_RELAY)
  zephyr_include_directories(${CMAKE_CURRENT_LIST_DIR}/include)
  if(CONFIG_ZMK_SPLIT_ROLE_CENTRAL)
    zephyr_library_sources(src/central_states_sender.c)
  elseif(CONFIG_ZMK_SPLIT)
    zephyr_library_sources(src/central_states_receiver.c)
  endif()
endif()
