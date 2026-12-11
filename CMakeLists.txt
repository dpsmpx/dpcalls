cmake_minimum_required(VERSION 3.16)
project(dpcalls LANGUAGES C CXX)

include(GNUInstallDirs)
include(CTest)

add_library(dpcalls_c STATIC dpcalls_C.c)
add_library(dpcalls::c ALIAS dpcalls_c)
add_library(dpcalls_cpp INTERFACE)
add_library(dpcalls::cpp ALIAS dpcalls_cpp)
set_target_properties(dpcalls_c PROPERTIES EXPORT_NAME c POSITION_INDEPENDENT_CODE ON)
set_target_properties(dpcalls_cpp PROPERTIES EXPORT_NAME cpp)

if(MSVC)
    target_compile_features(dpcalls_c PUBLIC c_std_11)
    target_compile_options(dpcalls_c PRIVATE /utf-8)
    target_compile_options(dpcalls_cpp INTERFACE /utf-8 /Zc:__cplusplus)
else()
    target_compile_features(dpcalls_c PUBLIC c_std_99)
endif()
target_compile_features(dpcalls_cpp INTERFACE cxx_std_11)

foreach(target dpcalls_c dpcalls_cpp)
    target_include_directories(${target} INTERFACE
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}>
        $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>)
endforeach()

if(BUILD_TESTING)
    function(dpcalls_test name source)
        add_executable(${name} "${source}")
        target_link_libraries(${name} PRIVATE ${ARGN})
        # The existing checks use assert(), including calls with side effects.
        # Keep them active even in Release builds.
        if(MSVC)
            target_compile_options(${name} PRIVATE /UNDEBUG /utf-8)
        else()
            target_compile_options(${name} PRIVATE -UNDEBUG)
        endif()
        file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/test-work/${name}")
        add_test(NAME ${name} COMMAND ${name})
        set_tests_properties(${name} PROPERTIES
            WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/test-work/${name}"
            TIMEOUT 60)
    endfunction()
    dpcalls_test(test_c test_C.c dpcalls::c)
    dpcalls_test(test_json_c test_json_C.c dpcalls::c)
    dpcalls_test(test_cpp test.cpp dpcalls::cpp)
    dpcalls_test(test_json_cpp test_json.cpp dpcalls::cpp)
    dpcalls_test(test_parity tests/test_parity.cpp dpcalls::c dpcalls::cpp)
endif()

install(TARGETS dpcalls_c dpcalls_cpp EXPORT dpcallsTargets
    ARCHIVE DESTINATION "${CMAKE_INSTALL_LIBDIR}")
install(FILES dpcalls.h dpcalls_C.h DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}")
install(FILES LICENSE DESTINATION "${CMAKE_INSTALL_DATADIR}/dpcalls")
install(EXPORT dpcallsTargets NAMESPACE dpcalls::
    DESTINATION "${CMAKE_INSTALL_LIBDIR}/cmake/dpcalls")
install(FILES cmake/dpcallsConfig.cmake
    DESTINATION "${CMAKE_INSTALL_LIBDIR}/cmake/dpcalls")
