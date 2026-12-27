cmake_minimum_required(VERSION 2.8)

include_directories(.)
set(CMAKE_C_FLAGS "-Wall -std=gnu90")
#add_definitions(-DSIMPLE_CONFIG_PBC_SUPPORT)
#add_definitions(-DCONFIG_NOFCS)
#Using iw command, not iwconifg command.
add_definitions(-DCONFIG_IOCTL_CFG80211)

add_executable(rtw_simple_config main.c)
target_link_libraries(rtw_simple_config -Wl,-Bstatic sc -Wl,-Bdynamic c)

install(TARGETS rtw_simple_config RUNTIME DESTINATION bin)
