if(CONFIG_MONA2_LIVE_TRACKBALL)
  zephyr_library()
  zephyr_library_sources(
    src/mona2_live_trackball.c
    src/mona2_axis_lock.c
    src/mona2_switcher_reset.c
  )
endif()
