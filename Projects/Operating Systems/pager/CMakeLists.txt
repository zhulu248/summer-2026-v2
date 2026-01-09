cmake_minimum_required(VERSION 3.16)

project(EECS482_P3)
set(CMAKE_CXX_STANDARD 20)

add_library(libpager STATIC IMPORTED)
add_library(libapp STATIC IMPORTED)

if (APPLE)
    add_compile_options(-D_XOPEN_SOURCE)
    set_target_properties(libpager PROPERTIES IMPORTED_LOCATION ${CMAKE_CURRENT_LIST_DIR}/libvm_pager_macos.o)
    set_target_properties(libapp PROPERTIES IMPORTED_LOCATION ${CMAKE_CURRENT_LIST_DIR}/libvm_app_macos.o)
else ()
    set_target_properties(libpager PROPERTIES IMPORTED_LOCATION ${CMAKE_CURRENT_LIST_DIR}/libvm_pager.o)
    set_target_properties(libapp PROPERTIES IMPORTED_LOCATION ${CMAKE_CURRENT_LIST_DIR}/libvm_app.o)
endif ()

# Pager build target (customize this with the source files for your pager)
add_executable(pager pager.cpp)
target_link_libraries(pager libpager)
get_target_property(PAGER_SOURCES pager SOURCES)
add_custom_command(TARGET pager PRE_LINK COMMAND bash -c 'PAGER_HEADERS=$$\(${CMAKE_CXX_COMPILER} --std=c++${CMAKE_CXX_STANDARD} -E -H ${PAGER_SOURCES} 2>&1 > /dev/null | grep ^\\\\.\\\\.*\ [^/] | sed s/^\\\\.*// | sort -u\) \; ${CMAKE_CURRENT_LIST_DIR}/autotag.sh ${PAGER_SOURCES} $$PAGER_HEADERS push')

# Add a build target for each test program
add_executable(testsample testsample.cpp)
target_link_libraries(testsample libapp ${CMAKE_DL_LIBS})
