cmake_minimum_required(VERSION 3.21)
project(BiscottoClicker VERSION 1.7.8 LANGUAGES CXX)

if(NOT WIN32)
    message(FATAL_ERROR "Biscotto Clicker requires Windows.")
endif()

find_package(Slint 1.19.1 CONFIG REQUIRED)

add_executable(BiscottoClicker WIN32
    src/app/Main.cpp
    src/app/Application.cpp
    src/app/Startup.cpp
    src/audio/SoundPlayer.cpp
    src/clicker/Clicker.cpp
    src/clicker/ClickRecorder.cpp
    src/clicker/DoubleClicker.cpp
    src/clicker/Jitter.cpp
    src/common/Helpers.cpp
    src/common/Logger.cpp
    src/config/Config.cpp
    src/input/Hotkeys.cpp
    src/input/MinecraftHotbar.cpp
    src/input/MouseHook.cpp
    src/platform/Windows.cpp
    src/ui/Dashboard.cpp
)
target_compile_features(BiscottoClicker PRIVATE cxx_std_20)
target_include_directories(BiscottoClicker PRIVATE src vendor/nlohmann)
target_compile_definitions(BiscottoClicker PRIVATE UNICODE _UNICODE NOMINMAX)
target_link_libraries(BiscottoClicker PRIVATE Slint::Slint user32 shell32 winmm)
if(MSVC)
    target_compile_options(BiscottoClicker PRIVATE /W3 /utf-8)
    set_property(TARGET BiscottoClicker PROPERTY MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
endif()

slint_target_sources(BiscottoClicker ui/biscotto-window.slint COMPILATION_UNITS 2)

add_custom_command(TARGET BiscottoClicker POST_BUILD
    COMMAND "${CMAKE_COMMAND}" -E copy_if_different
        $<TARGET_RUNTIME_DLLS:BiscottoClicker> "$<TARGET_FILE_DIR:BiscottoClicker>"
    COMMAND_EXPAND_LISTS
    VERBATIM
)
install(TARGETS BiscottoClicker RUNTIME DESTINATION .)
install(FILES $<TARGET_RUNTIME_DLLS:BiscottoClicker> LICENSE DESTINATION .)
get_filename_component(slint_sdk_root "${Slint_DIR}/../../.." ABSOLUTE)
install(DIRECTORY "${slint_sdk_root}/licenses/" DESTINATION licenses OPTIONAL)
