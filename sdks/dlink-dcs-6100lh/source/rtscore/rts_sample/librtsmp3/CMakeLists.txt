add_executable(MP3_decode_example MP3_decode_example.c)
target_link_libraries(MP3_decode_example rtsmp3)

install(TARGETS MP3_decode_example RUNTIME DESTINATION usr/bin)
