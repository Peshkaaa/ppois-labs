cmake_minimum_required(VERSION 3.21)

project(HotelManagement LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_executable(hotel src/main.cpp)
target_include_directories(hotel PRIVATE include)

if(MSVC)
    target_compile_options(hotel PRIVATE /utf-8)
endif()

# Одинаковый путь к исполняемому файлу для всех генераторов и конфигураций:
# build/bin/hotel (Linux/macOS) или build/bin/hotel.exe (Windows).
set_target_properties(hotel PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
    RUNTIME_OUTPUT_DIRECTORY_DEBUG "${CMAKE_BINARY_DIR}/bin"
    RUNTIME_OUTPUT_DIRECTORY_RELEASE "${CMAKE_BINARY_DIR}/bin"
    RUNTIME_OUTPUT_DIRECTORY_RELWITHDEBINFO "${CMAKE_BINARY_DIR}/bin"
    RUNTIME_OUTPUT_DIRECTORY_MINSIZEREL "${CMAKE_BINARY_DIR}/bin"
)
