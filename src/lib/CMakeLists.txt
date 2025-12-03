# declare a target
add_library(crest)

# collect files into LIB_SOURCES
file(GLOB LIB_SOURCES
		Util/*.cpp
		CFLGrammar/*.cpp
		CFLGraph/*.cpp
		CFLRSolver/*.cpp
		CFGCompiler/*.cpp)

# specify sources of the target
target_sources(crest PUBLIC ${LIB_SOURCES})

# specify the dirs of header files
target_include_directories(crest PUBLIC ${CMAKE_SOURCE_DIR}/include)

# lib crest depends on pthread
target_link_libraries(crest PUBLIC
		Threads::Threads
		OpenMP::OpenMP_CXX
		${JEMALLOC_LIBS}
		)

# set properties
set_target_properties(crest PROPERTIES
		LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib
		ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)