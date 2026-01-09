cmake_minimum_required(VERSION 3.16)

project(EECS482_P4)
set(CMAKE_CXX_STANDARD 20)

find_package(Boost REQUIRED thread)

add_library(libfs_client STATIC IMPORTED)
add_library(libfs_server STATIC IMPORTED)

if (APPLE)
    add_compile_options(-D_XOPEN_SOURCE)
    set_target_properties(libfs_client PROPERTIES IMPORTED_LOCATION ${CMAKE_CURRENT_LIST_DIR}/libfs_client_macos.o)
    set_target_properties(libfs_server PROPERTIES IMPORTED_LOCATION ${CMAKE_CURRENT_LIST_DIR}/libfs_server_macos.o)
else ()
    set_target_properties(libfs_client PROPERTIES IMPORTED_LOCATION ${CMAKE_CURRENT_LIST_DIR}/libfs_client.o)
    set_target_properties(libfs_server PROPERTIES IMPORTED_LOCATION ${CMAKE_CURRENT_LIST_DIR}/libfs_server.o)
endif ()

# File server build target (customize this with the source files for your file server)
add_executable(fs fs.cpp)
target_link_libraries(fs libfs_server Boost::thread ${CMAKE_DL_LIBS})
get_target_property(FS_SOURCES fs SOURCES)
add_custom_command(TARGET fs PRE_LINK COMMAND bash -c 'FS_HEADERS=$$\(${CMAKE_CXX_COMPILER} --std=c++${CMAKE_CXX_STANDARD} -E -H ${FS_SOURCES} 2>&1 > /dev/null | grep ^\\\\.\\\\.*\ [^/] | sed s/^\\\\.*// | sort -u\) \; ${CMAKE_CURRENT_LIST_DIR}/autotag.sh ${FS_SOURCES} $$FS_HEADERS push')

# Add a build target for each test program
add_executable(testsample testsample.cpp)
target_link_libraries(testsample libfs_client Boost::thread)
