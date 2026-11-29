# meteo, menu and meteo-imposta (Qt6: QtGui and QtNetwork, no widgets),
# plus the programs of the PC tests.
cmake_minimum_required(VERSION 3.16)
project(meteo LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
find_package(Qt6 REQUIRED COMPONENTS Core Gui Network)

add_library(comune STATIC conf.cpp meteo.cpp disegno.cpp temi.cpp schermo.cpp)
target_link_libraries(comune PUBLIC Qt6::Core Qt6::Gui)
target_compile_options(comune PUBLIC -Wall)

add_executable(meteo meteo-main.cpp rete.cpp)
target_link_libraries(meteo PRIVATE comune Qt6::Network)

add_executable(menu menu-main.cpp)
target_link_libraries(menu PRIVATE comune)

add_executable(meteo-imposta imposta-main.cpp imposta.cpp rete.cpp)
target_link_libraries(meteo-imposta PRIVATE comune Qt6::Network)

add_executable(meteo-imposta-pc imposta-pc.cpp imposta.cpp)
target_link_libraries(meteo-imposta-pc PRIVATE comune)

install(TARGETS meteo menu meteo-imposta RUNTIME DESTINATION bin)
