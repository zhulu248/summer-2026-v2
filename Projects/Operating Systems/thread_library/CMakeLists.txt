cmake_minimum_required(VERSION 3.16)

project(EECS482_P2)
set(CMAKE_CXX_STANDARD 20)
set(THREADS_PREFER_PTHREAD_FLAG ON)

find_package(Threads REQUIRED)

add_library(libcpu STATIC IMPORTED)
if (APPLE)
    add_compile_options(-D_XOPEN_SOURCE -Wno-deprecated-declarations)
    set_target_properties(libcpu PROPERTIES IMPORTED_LOCATION ${CMAKE_CURRENT_LIST_DIR}/libcpu_macos.o)
else ()
    set_target_properties(libcpu PROPERTIES IMPORTED_LOCATION ${CMAKE_CURRENT_LIST_DIR}/libcpu.o)
endif ()

# Thread library build target (customize this with the source files for your thread library)
add_library(libthread cpu.cpp cv.cpp mutex.cpp thread.cpp)
get_target_property(THREAD_SOURCES libthread SOURCES)
add_custom_command(TARGET libthread PRE_LINK COMMAND bash -c 'THREAD_HEADERS=$$\(${CMAKE_CXX_COMPILER} --std=c++${CMAKE_CXX_STANDARD} -E -H ${THREAD_SOURCES} 2>&1 > /dev/null | grep ^\\\\.\\\\.*\ [^/] | sed s/^\\\\.*// | sort -u\) \; ${CMAKE_CURRENT_LIST_DIR}/autotag.sh ${THREAD_SOURCES} $$THREAD_HEADERS push')

# Add a build target for each test program
add_executable(testsample testsample.cpp)
target_link_libraries(testsample libcpu libthread ${CMAKE_DL_LIBS} Threads::Threads)
