cmake_minimum_required(VERSION 3.20)

project(CREST)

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
	message(FATAL_ERROR "Threads package not found.")
endif()

if (CMAKE_BUILD_TYPE MATCHES "debug")
	set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -g -O0")
	set(CMAKE_C_FLAGS "${CMAKE_CXX_FLAGS} -g -O0")
else ()
	set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -O3")
	set(CMAKE_C_FLAGS "${CMAKE_CXX_FLAGS} -O3")
endif ()

add_subdirectory(bin)
add_subdirectory(lib)


