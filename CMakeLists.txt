cmake_minimum_required(VERSION 3.10)

project(TalkyServer LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# 自动收集所有源文件
# 使用 file(GLOB) 自动包含指定目录下的所有 .cc 文件
# 新增文件时会自动包含，无需手动修改 CMakeLists.txt
file(GLOB BASE_SOURCES "base/*.cc")
file(GLOB NET_SOURCES "net/*.cc")
file(GLOB SERVER_SOURCES "server/*.cc")
file(GLOB MYSQLMGR_SOURCES "mysqlmgr/*.cc")
file(GLOB MYSQLAPI_SOURCES "mysqlapi/*.cc")
file(GLOB ZLIB_SOURCES "zlib1.2.11/*.c")
file(GLOB JSONCPP_SOURCES "jsoncpp-1.9.0/*.cc")

list(FILTER ZLIB_SOURCES EXCLUDE REGEX "zlibdemo\\.c$")

# 合并所有源文件
set(SOURCES
    ${BASE_SOURCES}
    ${NET_SOURCES}
    ${SERVER_SOURCES}
    ${MYSQLMGR_SOURCES}
    ${MYSQLAPI_SOURCES}
    ${ZLIB_SOURCES}
    ${JSONCPP_SOURCES}
)

# 创建可执行文件
add_executable(TalkyServer ${SOURCES})

# 设置包含目录（使用现代 CMake 语法）
target_include_directories(TalkyServer PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/base
    ${CMAKE_CURRENT_SOURCE_DIR}/net
    ${CMAKE_CURRENT_SOURCE_DIR}/server
)

# 链接线程库
find_package(Threads REQUIRED)
set(MYSQLCLIENT_LIB /usr/lib64/mysql/libmysqlclient.so)

target_link_libraries(TalkyServer PRIVATE Threads::Threads ${MYSQLCLIENT_LIB})

# 修复动态链接器路径问题（主程序也需要）
if(UNIX AND NOT APPLE)
    set(SYSTEM_LD "/usr/lib64/ld-linux-x86-64.so.2")
    if(NOT EXISTS ${SYSTEM_LD})
        set(LD_PATHS 
            /lib64/ld-linux-x86-64.so.2
            /lib/ld-linux-x86-64.so.2
            /usr/lib/ld-linux-x86-64.so.2
        )
        foreach(LD_PATH ${LD_PATHS})
            if(EXISTS ${LD_PATH})
                set(SYSTEM_LD ${LD_PATH})
                break()
            endif()
        endforeach()
    endif()
    
    if(EXISTS ${SYSTEM_LD})
        set_target_properties(TalkyServer PROPERTIES
            LINK_FLAGS "-Wl,--dynamic-linker=${SYSTEM_LD}"
        )
        message(STATUS "Setting dynamic linker to: ${SYSTEM_LD}")
    endif()
endif()

# 添加测试（可选）
# option(BUILD_TESTS "Build test programs" ON)
# if(BUILD_TESTS)
#     enable_testing()
#     add_subdirectory(test)
# endif()
