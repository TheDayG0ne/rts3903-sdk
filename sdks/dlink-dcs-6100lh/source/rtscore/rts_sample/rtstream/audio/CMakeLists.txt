
set(depend_lib rtsaec_chn rtsaudio rtstream asound)
FILE(GLOB SRC_LIST "*.c")

FOREACH(src ${SRC_LIST})
	get_filename_component(target ${src} NAME_WE)
	add_executable(${target} ${src})
	target_link_libraries(${target} ${depend_lib})
	install(TARGETS ${target} RUNTIME DESTINATION usr/bin)
ENDFOREACH(src)
