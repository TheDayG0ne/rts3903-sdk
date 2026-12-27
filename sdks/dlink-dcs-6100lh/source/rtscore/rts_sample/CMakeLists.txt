CMAKE_MINIMUM_REQUIRED(VERSION 2.8)

PROJECT(sample)

if (DIR_TMPFS)
	LINK_DIRECTORIES(${DIR_TMPFS}/lib)
endif()

set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -Wl,--copy-dt-needed-entries -Wl,-rpath-link,${DIR_TMPFS}/lib")

add_subdirectory(librtsio)
add_subdirectory(rtstream)
add_subdirectory(librtsaec)
add_subdirectory(librtsmp3)
add_subdirectory(simple_config)
add_subdirectory(librtscrypt)
