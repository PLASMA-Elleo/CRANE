cmake_minimum_required(VERSION 3.20)

project(CREST)

include(ExternalProject)

# Define minimum required versions for GCC and G++
set(C_COMPILER_VERSION_REQUIRED 4.9)
set(CXX_COMPILER_VERSION_REQUIRED 4.9)

# Check if the actual compiler versions meet the minimum requirements
if (CMAKE_C_COMPILER_VERSION VERSION_LESS ${C_COMPILER_VERSION_REQUIRED})
	message(FATAL_ERROR "GCC version must be at least ${C_COMPILER_VERSION_REQUIRED}")
endif()

if (CMAKE_CXX_COMPILER_VERSION VERSION_LESS ${CXX_COMPILER_VERSION_REQUIRED})
	message(FATAL_ERROR "G++ version must be at least ${CXX_COMPILER_VERSION_REQUIRED}")
endif()

find_package(Threads REQUIRED)
if(NOT THREADS_FOUND)
	message(FATAL_ERROR "Threads not found.")
endif()

find_package(OpenMP)
if(NOT OpenMP_CXX_FOUND)
	message(FATAL_ERROR "OpenMP not found.")
endif()

if (CMAKE_BUILD_TYPE MATCHES "debug")
	set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -g -O0")
	set(CMAKE_C_FLAGS "${CMAKE_CXX_FLAGS} -g -O0")
else ()
	set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -O3")
	set(CMAKE_C_FLAGS "${CMAKE_CXX_FLAGS} -O3")
endif ()


# External jemalloc setup
find_library(JEMALLOC_LIB jemalloc)

if(NOT JEMALLOC_LIB)
	message(STATUS "jemalloc not found, downloading and building it...")

	# TODO:
	ExternalProject_Add(
			jemalloc
			GIT_REPOSITORY https://github.com/jemalloc/jemalloc.git
			GIT_TAG 5.3.0
			CONFIGURE_COMMAND ./autogen.sh --prefix=${CMAKE_BINARY_DIR}/jemalloc_install --libdir=${CMAKE_BINARY_DIR}/jemalloc_install/lib --with-private-libpthread
			BUILD_COMMAND make
			INSTALL_COMMAND make install
			BUILD_IN_SOURCE 1
			PREFIX ${CMAKE_BINARY_DIR}/_deps/jemalloc
	)

	# Include jemalloc after install
	include_directories("${CMAKE_BINARY_DIR}/jemalloc_install/include")
	set(JEMALLOC_LIB "${CMAKE_BINARY_DIR}/jemalloc_install/lib/libjemalloc.a")
	set(JEMALLOC_LIBS ${JEMALLOC_LIB} pthread dl)

	# Dummy CMake target that depends on ExternalProject
	add_custom_target(libjemalloc)
	add_dependencies(libjemalloc jemalloc)
else()
	message(STATUS "jemalloc found!")
	set(JEMALLOC_LIBS ${JEMALLOC_LIB})
endif()

add_subdirectory(bin)
add_subdirectory(lib)


