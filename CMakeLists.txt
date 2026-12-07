cmake_minimum_required(VERSION 3.16)
project(Argx VERSION 1.0.0 LANGUAGES CXX)

include(GNUInstallDirs)
include(CMakePackageConfigHelpers)

add_library(argx INTERFACE)
add_library(Argx::argx ALIAS argx)
target_compile_features(argx INTERFACE cxx_std_23)
target_include_directories(argx INTERFACE
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}>
    $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>)

install(FILES argx.hpp DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/Argx)
install(TARGETS argx EXPORT ArgxTargets)
set(ARGX_CMAKE_DIR ${CMAKE_INSTALL_LIBDIR}/cmake/Argx)
install(EXPORT ArgxTargets NAMESPACE Argx:: DESTINATION ${ARGX_CMAKE_DIR})
configure_package_config_file(cmake/ArgxConfig.cmake.in
    ${CMAKE_CURRENT_BINARY_DIR}/ArgxConfig.cmake
    INSTALL_DESTINATION ${ARGX_CMAKE_DIR})
write_basic_package_version_file(${CMAKE_CURRENT_BINARY_DIR}/ArgxConfigVersion.cmake
    VERSION ${PROJECT_VERSION} COMPATIBILITY SameMajorVersion)
install(FILES ${CMAKE_CURRENT_BINARY_DIR}/ArgxConfig.cmake
    ${CMAKE_CURRENT_BINARY_DIR}/ArgxConfigVersion.cmake DESTINATION ${ARGX_CMAKE_DIR})

include(CTest)
if(BUILD_TESTING)
    add_executable(argx_tests test.cpp)
    target_link_libraries(argx_tests PRIVATE Argx::argx)
    add_test(NAME argx_tests COMMAND argx_tests)
endif()

