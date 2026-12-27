if(CONFIG_ZMK_POINTING)
  zephyr_library()
  zephyr_library_include_directories(${APPLICATION_SOURCE_DIR}/include)
  zephyr_library_sources(
    src/sensitivity.c
    src/behavior_sensitivity.c
    src/input_processor_sensitivity.c
  )
  if(CONFIG_ZMK_BLE AND CONFIG_ZMK_SPLIT_ROLE_CENTRAL)
    # Intercept only the BLE mouse path, after ZMK has applied layer and CPI scaling.
    zephyr_library_sources(src/ble_motion.c)
    target_link_options(zephyr_interface INTERFACE -Wl,--wrap=zmk_hog_send_mouse_report)
  endif()
endif()
