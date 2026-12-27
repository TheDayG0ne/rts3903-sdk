
if ($ENV{CONFIG_RTSTREAM_VIDEO} MATCHES "y")
	add_subdirectory(video)
endif()

if ($ENV{CONFIG_RTSTREAM_AUDIO} MATCHES "y")
	add_subdirectory(audio)
endif()
