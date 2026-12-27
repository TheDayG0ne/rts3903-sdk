
set(depend_lib rtsvideo rtstream rtsio pthread freetype m)
FILE(GLOB SRC_LIST "*.c")
set(src ${SRC_LIST})

set(ENABLE_H264 1)
set(ENABLE_H265 1)

if (NOT ($ENV{CONFIG_PACKAGE_h1_encoder} MATCHES "y"))
	set(ENABLE_H264 0)
endif()

if (NOT ($ENV{CONFIG_PACKAGE_H265} MATCHES "y"))
	set(ENABLE_H265 0)
endif()

include_directories("$ENV{DIR_TMPFS}/include/freetype2")

if (ENABLE_H264)
	FILE(GLOB_RECURSE SRC_LIST "h264/*.c")
	set(src ${src} ${SRC_LIST})
endif()

if (ENABLE_H265)
	FILE(GLOB_RECURSE SRC_LIST "h265/*.c")
	set(src ${src} ${SRC_LIST})
endif()

FOREACH(app ${src})
	get_filename_component(target ${app} NAME_WE)
	add_executable(${target} ${app})
	target_link_libraries(${target} ${depend_lib})
	install(TARGETS ${target} RUNTIME DESTINATION usr/bin)
ENDFOREACH(app)

install(FILES logo_pic.bin DESTINATION etc)
