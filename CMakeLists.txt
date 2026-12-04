cmake_minimum_required(VERSION 3.22)
project(plasma-shutdown-ui LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets DBus)
find_package(KF6Config REQUIRED)
find_package(KF6CoreAddons REQUIRED)
find_package(LibKWorkspace REQUIRED)

add_executable(plasma-shutdown-ui
    src/main.cpp
    src/powerdialog.cpp
    src/powerdialog.h
)
target_link_libraries(plasma-shutdown-ui PRIVATE Qt6::Widgets Qt6::DBus PW::KWorkspace)

include(CTest)
if(BUILD_TESTING)
    find_package(Qt6 REQUIRED COMPONENTS Test)
    add_executable(powerdialog-test tests/powerdialog-test.cpp src/powerdialog.cpp src/powerdialog.h)
    target_include_directories(powerdialog-test PRIVATE src)
    target_link_libraries(powerdialog-test PRIVATE Qt6::Widgets Qt6::Test)
    add_test(NAME powerdialog COMMAND powerdialog-test -platform offscreen)

    find_program(NODE_EXECUTABLE node)
    if(NODE_EXECUTABLE)
        add_test(NAME kwin-shortcut COMMAND "${NODE_EXECUTABLE}" --test "${CMAKE_CURRENT_SOURCE_DIR}/tests/shortcut.test.cjs")
    endif()
endif()

install(TARGETS plasma-shutdown-ui DESTINATION bin)
install(DIRECTORY kwin/ DESTINATION share/kwin/scripts/plasma-shutdown-ui)
install(CODE [[
    # D-Bus activation requires an absolute path. Resolve it at install time
    # so that cmake --install --prefix also works.
    set(serviceDir "$ENV{DESTDIR}${CMAKE_INSTALL_PREFIX}/share/dbus-1/services")
    set(executable "${CMAKE_INSTALL_PREFIX}/bin/plasma-shutdown-ui")
    string(REPLACE "\\" "\\\\" executable "${executable}")
    string(REPLACE "\"" "\\\"" executable "${executable}")
    file(MAKE_DIRECTORY "${serviceDir}")
    file(WRITE "${serviceDir}/io.github.plasmashutdownui.Dialog.service"
        "[D-BUS Service]\nName=io.github.plasmashutdownui.Dialog\nExec=\"${executable}\" --dbus\n")
]])
