cmake_minimum_required(VERSION 3.21)

project(FactoryManagement LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
enable_testing()

add_executable(factory
    src/main.cpp
    src/console_io.cpp
    src/factory_core.cpp
    src/factory_staff_warehouse.cpp
    src/factory_shopfloor.cpp
    src/factory_quality.cpp
    src/factory_commerce.cpp
    src/factory_finance_safety.cpp
)
target_include_directories(factory PRIVATE include)

if(MSVC)
    target_compile_options(factory PRIVATE /utf-8)
endif()

# Единый путь к исполняемому файлу для всех генераторов и конфигураций:
# build/bin/factory (Linux/macOS) или build/bin/factory.exe (Windows).
set_target_properties(factory PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
    RUNTIME_OUTPUT_DIRECTORY_DEBUG "${CMAKE_BINARY_DIR}/bin"
    RUNTIME_OUTPUT_DIRECTORY_RELEASE "${CMAKE_BINARY_DIR}/bin"
    RUNTIME_OUTPUT_DIRECTORY_RELWITHDEBINFO "${CMAKE_BINARY_DIR}/bin"
    RUNTIME_OUTPUT_DIRECTORY_MINSIZEREL "${CMAKE_BINARY_DIR}/bin"
)

add_executable(factory_tests tests/factory_tests.cpp)
target_include_directories(factory_tests PRIVATE include)

if(MSVC)
    target_compile_options(factory_tests PRIVATE /utf-8)
endif()

set_target_properties(factory_tests PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
    RUNTIME_OUTPUT_DIRECTORY_DEBUG "${CMAKE_BINARY_DIR}/bin"
    RUNTIME_OUTPUT_DIRECTORY_RELEASE "${CMAKE_BINARY_DIR}/bin"
    RUNTIME_OUTPUT_DIRECTORY_RELWITHDEBINFO "${CMAKE_BINARY_DIR}/bin"
    RUNTIME_OUTPUT_DIRECTORY_MINSIZEREL "${CMAKE_BINARY_DIR}/bin"
)

add_test(NAME factory_tests COMMAND factory_tests)
