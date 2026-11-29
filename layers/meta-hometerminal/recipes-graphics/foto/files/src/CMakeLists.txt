# foto: Qt6 (QtGui only), a raster window in the Weston desktop.
cmake_minimum_required(VERSION 3.16)
project(foto LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
find_package(Qt6 REQUIRED COMPONENTS Core Gui)

add_executable(foto foto.cpp)
target_link_libraries(foto PRIVATE Qt6::Core Qt6::Gui)
target_compile_options(foto PRIVATE -Wall -Wextra)

install(TARGETS foto RUNTIME DESTINATION bin)
