# The four service windows (Qt6: QtGui, plus QtNetwork for Pi-hole) on the
# shared pannello library, and monitord in plain C.
cmake_minimum_required(VERSION 3.16)
project(servizi LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
find_package(Qt6 REQUIRED COMPONENTS Core Gui Network)
find_package(PkgConfig REQUIRED)
pkg_check_modules(SQLITE REQUIRED IMPORTED_TARGET sqlite3)
add_compile_options(-Wall)

add_library(pannello STATIC pannello.cpp dispositivi.cpp)
target_link_libraries(pannello PUBLIC Qt6::Core Qt6::Gui)

add_executable(file-server fileserver.cpp)
target_link_libraries(file-server PRIVATE pannello)

add_executable(monitor monitor.cpp)
target_link_libraries(monitor PRIVATE pannello PkgConfig::SQLITE)

add_executable(custom-pihole pihole.cpp)
target_link_libraries(custom-pihole PRIVATE pannello Qt6::Network)

add_executable(firewall firewall.cpp)
target_link_libraries(firewall PRIVATE pannello)

add_executable(monitord monitord.c)
target_compile_options(monitord PRIVATE -Wextra)

install(TARGETS file-server monitor custom-pihole firewall RUNTIME DESTINATION bin)
install(TARGETS monitord RUNTIME DESTINATION sbin)
