cmake_minimum_required(VERSION 3.16)

project(distributed_cloud_storage VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

find_package(OpenSSL REQUIRED)

include(GNUInstallDirs)

if(MSVC)
    add_compile_options(/W4)
else()
    add_compile_options(-Wall -Wextra -Wpedantic)
endif()

add_executable(cloud-server
    src/server/main.cpp
    src/server/network/tcp_server.cpp
    src/common/protocol.cpp
    src/common/thread_pool.cpp
    src/storage/file_manager.cpp
    src/storage/file_chunker.cpp
    src/storage/postgres_config.cpp
    src/storage/postgres_file_metadata_repository.cpp
    src/storage/file_metadata_service.cpp
    src/storage/storage_node_manager.cpp
    src/storage/storage_node_health_monitor.cpp
)

target_include_directories(cloud-server
    PRIVATE
        ${CMAKE_SOURCE_DIR}/include
)

target_link_libraries(cloud-server PRIVATE OpenSSL::Crypto)

add_executable(cloud-client
    src/client/main.cpp
    src/client/network/tcp_client.cpp
    src/client/cli/command_parser.cpp
    src/common/protocol.cpp
    src/storage/file_manager.cpp
    src/storage/file_chunker.cpp
    src/storage/postgres_config.cpp
    src/storage/postgres_file_metadata_repository.cpp
    src/storage/file_metadata_service.cpp
    src/storage/storage_node_manager.cpp
    src/storage/storage_node_health_monitor.cpp
)

target_include_directories(cloud-client
    PRIVATE
        ${CMAKE_SOURCE_DIR}/include
)

target_link_libraries(cloud-client PRIVATE OpenSSL::Crypto)

add_executable(file-chunker-test
    tests/file_chunker_test.cpp
    src/storage/file_chunker.cpp
    src/storage/storage_node_manager.cpp
    src/storage/storage_node_health_monitor.cpp
)

target_include_directories(file-chunker-test
    PRIVATE
        ${CMAKE_SOURCE_DIR}/include
)

target_link_libraries(file-chunker-test PRIVATE OpenSSL::Crypto)

# Phase 2: modular networking and storage support for file operations.
