cmake_minimum_required(VERSION 3.22)
project(plasma-shutdown-ui LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets DBus)
find_package(KF6Config REQUIRED)
find_package(KF6CoreAddons REQUIRED)
find_package(LibKWorkspace REQUIRED)

find_program(CARGO cargo REQUIRED)
set(CARGO_ARGS --manifest-path "${CMAKE_CURRENT_SOURCE_DIR}/rust/Cargo.toml"
    --target-dir "${CMAKE_CURRENT_BINARY_DIR}/cargo" --locked --offline)
set(POWER_CORE "${CMAKE_CURRENT_BINARY_DIR}/cargo/release/libplasma_power_core.a")
add_custom_command(OUTPUT "${POWER_CORE}"
    COMMAND "${CARGO}" build ${CARGO_ARGS} --release
    DEPENDS rust/Cargo.toml rust/Cargo.lock rust/src/lib.rs
    VERBATIM)
add_custom_target(build-power-core DEPENDS "${POWER_CORE}")
add_library(power-core STATIC IMPORTED)
set_target_properties(power-core PROPERTIES IMPORTED_LOCATION "${POWER_CORE}")
add_dependencies(power-core build-power-core)

add_executable(plasma-shutdown-ui
    src/sessionadapter.cpp
    src/main.cpp
    src/powerdialog.cpp
    src/powerdialog.h
)
target_link_libraries(plasma-shutdown-ui PRIVATE power-core Qt6::Widgets Qt6::DBus PW::KWorkspace)

include(CTest)
if(BUILD_TESTING)
    add_test(NAME rust-core COMMAND "${CARGO}" test ${CARGO_ARGS})
    find_package(Qt6 REQUIRED COMPONENTS Test)
    add_executable(powerdialog-test tests/powerdialog-test.cpp src/powerdialog.cpp src/powerdialog.h)
    target_include_directories(powerdialog-test PRIVATE src)
    target_link_libraries(powerdialog-test PRIVATE power-core Qt6::Widgets Qt6::Test)
    add_test(NAME powerdialog COMMAND powerdialog-test -platform offscreen)
    add_test(NAME dbus-activation COMMAND bash "${CMAKE_CURRENT_SOURCE_DIR}/tests/dbus-activation.sh" "${CMAKE_BINARY_DIR}")
    set_tests_properties(dbus-activation PROPERTIES TIMEOUT 30)

    find_program(NODE_EXECUTABLE node)
    if(NODE_EXECUTABLE)
        add_test(NAME kwin-shortcut COMMAND "${NODE_EXECUTABLE}" --test "${CMAKE_CURRENT_SOURCE_DIR}/tests/shortcut.test.cjs")
    endif()

    option(TEST_KWIN_WAYLAND "Run the integration test with a private virtual KWin" OFF)
    if(TEST_KWIN_WAYLAND)
        find_program(KWIN_TEST_PYTHON python3 REQUIRED)
        execute_process(COMMAND "${KWIN_TEST_PYTHON}" -c "import dbus; from gi.repository import GLib"
            COMMAND_ERROR_IS_FATAL ANY)
        add_test(NAME kwin-wayland COMMAND "${KWIN_TEST_PYTHON}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tests/kwin-wayland.py" "${CMAKE_BINARY_DIR}")
        set_tests_properties(kwin-wayland PROPERTIES TIMEOUT 120)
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
