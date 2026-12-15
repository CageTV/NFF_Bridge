cmake_minimum_required(VERSION 3.21)

# NFFBridge.dll for Skyrim VR and 1.6.1130 and older: CharmedBaryon's CommonLibSSE-NG through vcpkg, the same sources as the SE/AE build in ../ng.cmake.
project(NFFBridge VERSION 1.0.4 LANGUAGES CXX)

find_package(CommonLibSSE CONFIG REQUIRED)
find_package(nlohmann_json CONFIG QUIET)

add_commonlibsse_plugin(${PROJECT_NAME} NAME "NFFBridge" AUTHOR "CageTV" SOURCES
    ../src/main.cpp
    ../src/Bridge.cpp
    ../src/Menu.cpp
    ../src/Mcm.cpp
    ../src/AutoToken.cpp
    ../src/Lang.cpp
    ../src/HomeGuard.cpp
)

target_compile_features(${PROJECT_NAME} PRIVATE cxx_std_23)
target_compile_definitions(${PROJECT_NAME} PRIVATE NFFBRIDGE_LEGACY_COMMONLIB)
target_include_directories(${PROJECT_NAME} PRIVATE ../src ../include)
target_precompile_headers(${PROJECT_NAME} PRIVATE ../src/PCH.h)
target_compile_options(${PROJECT_NAME} PRIVATE $<$<CONFIG:Release>:/Z7>)
target_link_options(${PROJECT_NAME} PRIVATE $<$<CONFIG:Release>:/DEBUG /OPT:REF /OPT:ICF>)
