cmake_minimum_required(VERSION 3.20)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
project(CANAPI_Reborn)

add_executable(CANAPI_Reborn main.cpp EventLoopShit.cpp CanSocketShit.cpp CycleStepShit.cpp)

target_compile_options(CANAPI_Reborn PRIVATE
        -Wall
        -Wextra
        -Werror
        -Wpedantic
        -fsanitize=address,undefined
)

target_link_options(CANAPI_Reborn PRIVATE
        -Wall
        -Wextra
        -Werror
        -Wpedantic
        -fsanitize=address,undefined
)

target_include_directories(CANAPI_Reborn PRIVATE
    .
)