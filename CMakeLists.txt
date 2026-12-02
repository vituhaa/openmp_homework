cmake_minimum_required(VERSION 3.10)
project(HW2 C)

find_package(OpenMP REQUIRED)

add_executable(first_task first_task.c)
add_executable(second_task second_task.c)
add_executable(fourth_task fourth_task.c)

target_link_libraries(first_task PRIVATE OpenMP::OpenMP_C)
target_link_libraries(second_task PRIVATE OpenMP::OpenMP_C)

target_include_directories(fourth_task PRIVATE /usr/local/include)
target_link_directories(fourth_task PRIVATE /usr/local/lib)
file(GLOB MKL_RT_LIB "/usr/local/lib/libmkl_rt.so*")
list(GET MKL_RT_LIB 0 MKL_RT_PATH)

target_link_libraries(fourth_task PRIVATE 
    OpenMP::OpenMP_C 
    ${MKL_RT_PATH}
    m
)

set_target_properties(fourth_task PROPERTIES BUILD_RPATH "/usr/local/lib")
