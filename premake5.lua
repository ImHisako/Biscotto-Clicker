workspace "BiscottoClicker"
    location "build/vs2022"
    configurations { "Debug", "Release" }
    architecture "x64"
    system "windows"
    systemversion "latest"
    startproject "BiscottoClicker"

project "BiscottoClicker"
    kind "ConsoleApp"
    language "C++"
    cppdialect "C++17"
    characterset "Unicode"

    targetdir "bin/%{cfg.buildcfg}"
    objdir "bin-Inter/premake/%{cfg.buildcfg}"
    pchheader "pch.h"
    pchsource "src/pch.cpp"
    flags { "MultiProcessorCompile" }

    files { "src/**.cpp", "src/**.h", "vendor/**.cpp", "vendor/**.h", "vendor/**.hpp" }
    includedirs { "src", "vendor/nlohmann", "vendor/imgui" }
    links { "d3d9", "winmm", "dwmapi", "imm32", "shell32" }

    filter "files:vendor/**.cpp"
        flags { "NoPCH" }

    filter "configurations:Debug"
        defines { "_DEBUG" }
        runtime "Debug"
        optimize "Off"
        symbols "On"

    filter "configurations:Release"
        kind "WindowedApp"
        defines { "NDEBUG" }
        runtime "Release"
        staticruntime "On"
        optimize "On"
        symbols "Off"

    filter {}
