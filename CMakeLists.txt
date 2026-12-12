cmake_minimum_required(VERSION 3.20)
project(sgbm_point_cloud VERSION 1.0.0)

find_package(OpenCV REQUIRED COMPONENTS core imgproc imgcodecs calib3d)

add_executable(sgbm_point_cloud
src/main.cpp
src/calibration.cpp
src/disparity.cpp
src/point_cloud.cpp
src/evaluation.cpp)

target_include_directories(sgbm_point_cloud PRIVATE ${OpenCV_INCLUDE_DIRS})
target_link_libraries(sgbm_point_cloud PRIVATE ${OpenCV_LIBS})

if(NOT MSVC)
    target_compile_options(sgbm_point_cloud PRIVATE -Wall -Wextra -Wfloat-conversion)
endif()

set_property(TARGET sgbm_point_cloud PROPERTY CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()
