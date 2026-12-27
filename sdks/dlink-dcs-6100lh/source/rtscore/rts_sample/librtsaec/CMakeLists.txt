add_executable(aec_example aec_example.c)
target_link_libraries(aec_example rtsaec)

install(TARGETS aec_example RUNTIME DESTINATION usr/bin)
