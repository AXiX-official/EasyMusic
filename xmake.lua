set_project("EasyMusic")

set_xmakever("2.8.3")

set_allowedplats("windows")
set_allowedmodes("debug", "release")

set_languages("c++20")
set_toolchains("msvc")

set_warnings("all")
add_rules("mode.debug", "mode.release")

set_encodings("source:utf-8")

add_requires("stb", "nlohmann_json")
includes("bili_sdk")

if is_mode("release") then
    add_requires("vc-ltl5")
end

target("MoMo")
    set_kind("binary")
    add_files(
        "src/*.cpp",
        "src/wind/*.cpp",
        "src/wind/tooltip/*.cpp",
        "src/res/*.rc",
        "src/player/*.cpp"
    )

    if is_mode("release") then
        add_cxflags("/O2", "/GL", "/GA", "/Gw", "/Gy", "/MP")
        add_ldflags("/OPT:REF", "/LTCG")
    elseif is_mode("debug") then
        add_defines("DEBUG")
        add_cxflags("/Od", "/Zi")
        add_ldflags("/DEBUG")
        set_basename("MoMo_debug")
    end

    add_syslinks(
        "gdi32", "gdiplus", "dwmapi", 
        "mf", "mfuuid", "mfplat", 
        "user32", "ole32", "advapi32",
        "strmiids", "shlwapi",
        "winhttp", "ws2_32"
    )

    add_packages("stb", "nlohmann_json")
    add_deps("bili_sdk")
    if is_mode("release") and is_plat("windows") then
        add_packages("vc-ltl5", {configs = {min_version = "6.1.7600.0"}})
    end

    after_build(function (target)
        os.cp("src/res/emf", target:targetdir() .. "/res/emf")
    end)

target("test_string")
    set_kind("binary")
    add_files("test/test_string.cpp")