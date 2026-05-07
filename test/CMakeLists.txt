cmake_minimum_required(VERSION 3.10)
project(test_talky)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Debug CACHE STRING "Build type" FORCE)
    set_property(CACHE CMAKE_BUILD_TYPE PROPERTY STRINGS "Debug" "Release" "RelWithDebInfo" "MinSizeRel")
endif()

# 使用 C++17
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# 自动收集测试源文件和依赖的源文件
# 使用 file(GLOB) 自动包含所有 .cc 文件，新增文件时会自动包含
file(GLOB TEST_SOURCES "${CMAKE_CURRENT_SOURCE_DIR}/*.cc")
file(GLOB NET_SOURCES "${CMAKE_CURRENT_SOURCE_DIR}/../net/*.cc")
file(GLOB BASE_SOURCES "${CMAKE_CURRENT_SOURCE_DIR}/../base/*.cc")
file(GLOB MYSQLMGR_SOURCES "${CMAKE_CURRENT_SOURCE_DIR}/../mysqlmgr/*.cc")
file(GLOB MYSQLAPI_SOURCES "${CMAKE_CURRENT_SOURCE_DIR}/../mysqlapi/*.cc")
file(GLOB ZLIB_SOURCES "${CMAKE_CURRENT_SOURCE_DIR}/../zlib1.2.11/*.c")
file(GLOB JSONCPP_SOURCES "${CMAKE_CURRENT_SOURCE_DIR}/../jsoncpp-1.9.0/*.cc")

# 合并所有测试源文件
set(ALL_TEST_SOURCES
    ${TEST_SOURCES}
    ${NET_SOURCES}
    ${BASE_SOURCES}
    ${MYSQLMGR_SOURCES}
    ${MYSQLAPI_SOURCES}
    ${ZLIB_SOURCES}
    ${JSONCPP_SOURCES}
)

# 排除主程序入口（如果有）
list(FILTER ALL_TEST_SOURCES EXCLUDE REGEX ".*server/main\\.cc$")

add_executable(test_talky ${ALL_TEST_SOURCES})

# 包含目录
target_include_directories(test_talky PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/..
    ${CMAKE_CURRENT_SOURCE_DIR}/../base
    ${CMAKE_CURRENT_SOURCE_DIR}/../net
)

# Boost（用于 Boost.Test）
find_package(Boost REQUIRED COMPONENTS unit_test_framework)
# 链接 pthread（用于 std::thread）
find_package(Threads REQUIRED)
set(MYSQLCLIENT_LIB /usr/lib64/mysql/libmysqlclient.so)
target_link_libraries(test_talky PRIVATE Threads::Threads Boost::unit_test_framework ${MYSQLCLIENT_LIB})
