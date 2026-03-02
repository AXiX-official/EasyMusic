
set_project("bili_sdk")
set_xmakever("2.8.3")

set_languages("c++20")
set_toolchains("msvc")

set_warnings("all")
add_rules("mode.debug", "mode.release")

set_encodings("source:utf-8")


add_requires("nlohmann_json")
add_requires("cpr")

target("bili_sdk")
    set_kind("static")
    add_files("src/*.cpp")
    add_packages("nlohmann_json", "cpr")
    add_syslinks("winhttp", "ws2_32", "advapi32")

target("test_biliapi")
    set_kind("binary")
    add_files("test/test_biliapi.cpp")
    add_deps("bili_sdk")
    add_packages("nlohmann_json")