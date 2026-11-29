# meteo, menu e meteo-imposta (Qt6, QtGui senza
# QtWidgets: ogni schermo e' una QRasterWindow disegnata con QPainter).
# Lo compila bitbake con qt6-cmake; la prova sul PC usa gli stessi binari
# per la scheda, sotto qemu-arm (pc/prova-sul-pc).
#
# meteo-imposta-pc e' la prova delle impostazioni (rete finta,
# schermo in memoria): si costruisce con il resto ma non si installa.
cmake_minimum_required(VERSION 3.16)
project(meteo LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
find_package(Qt6 REQUIRED COMPONENTS Core Gui Network)

# conf, dati, disegno, temi e display: comuni ai programmi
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
