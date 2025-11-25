add_executable(cflr)
target_sources(cflr PUBLIC cflr.cpp)
target_link_libraries(cflr PRIVATE crest)
set_target_properties(cflr PROPERTIES
		RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)