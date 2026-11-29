# reti (Qt6, QtGui: una QRasterWindow nella scrivania Weston, via
# Wayland, disegnata con QPainter). wpa.c, indirizzo.c e psk.c restano in
# C: solo syscall (socket di wpa_supplicant, netlink, ioctl).
#
# reti-pc e' la prova (supplicant e indirizzo finti, schermo in
# memoria): si costruisce con il resto ma non si installa; si lancia
# sotto qemu-arm (pc/prova-sul-pc).
cmake_minimum_required(VERSION 3.16)
project(reti LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
find_package(Qt6 REQUIRED COMPONENTS Core Gui)
add_compile_options(-Wall)

add_executable(reti main.cpp app.cpp wpa.c indirizzo.c psk.c)
target_link_libraries(reti PRIVATE Qt6::Core Qt6::Gui)

add_executable(reti-pc pc.cpp app.cpp wpa-pc.c psk.c)
target_compile_definitions(reti-pc PRIVATE HOMETERMINAL_PC)
target_link_libraries(reti-pc PRIVATE Qt6::Core Qt6::Gui)

install(TARGETS reti RUNTIME DESTINATION bin)
