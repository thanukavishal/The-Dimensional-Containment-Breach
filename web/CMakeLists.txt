cmake_minimum_required(VERSION 3.20)
project(ContainmentBreachWeb LANGUAGES C CXX)
if(NOT EMSCRIPTEN)
    message(FATAL_ERROR "Use emcmake cmake to configure the browser build. See web/README.md.")
endif()

include(FetchContent)
set(NOX11 ON CACHE BOOL "" FORCE)
set(NOEGL ON CACHE BOOL "" FORCE)
set(STATICLIB ON CACHE BOOL "" FORCE)
set(NO_INIT_CONSTRUCTOR ON CACHE BOOL "" FORCE)
set(DEFAULT_ES 2 CACHE STRING "" FORCE)
FetchContent_Declare(gl4es
    GIT_REPOSITORY https://github.com/ptitSeb/gl4es.git
    GIT_TAG afa2a3466a91b6e84c284e95e7586107c4cbd869)
FetchContent_MakeAvailable(gl4es)

set(APP "${CMAKE_CURRENT_SOURCE_DIR}/../App")
add_executable(demo
    BrowserPlatform.cpp
    "${APP}/App/Main.cpp"
    "${APP}/App/Camera.cpp"
    "${APP}/App/JungleEnvironment.cpp"
    "${APP}/App/JungleVegetation.cpp"
    "${APP}/App/JungleAtmosphere.cpp"
    "${APP}/App/TempleAtmosphere.cpp"
    "${APP}/App/TempleVegetation.cpp"
    "${APP}/App/PuzzleRenderer.cpp"
    "${APP}/App/WaterRenderer.cpp"
    "${APP}/Lib/Mesh.cpp"
    "${APP}/Lib/MeshRenderer.cpp"
    "${APP}/Lib/TempleRoom.cpp"
    "${APP}/Lib/Props.cpp"
    "${APP}/Lib/Relic.cpp")
target_compile_features(demo PRIVATE cxx_std_20)
target_include_directories(demo PRIVATE compat "${APP}/Lib" "${APP}/App" "${gl4es_SOURCE_DIR}/include")
target_link_libraries(demo PRIVATE GL)
set_target_properties(demo PROPERTIES SUFFIX ".html")
target_link_options(demo PRIVATE
    "-sFULL_ES2=1"
    "-sALLOW_MEMORY_GROWTH=1"
    "-sINITIAL_MEMORY=134217728"
    "-sMAX_WEBGL_VERSION=1"
    "-sGL_ENABLE_GET_PROC_ADDRESS=1"
    "-sFORCE_FILESYSTEM=1"
    "--use-preload-plugins"
    "--shell-file=${CMAKE_CURRENT_SOURCE_DIR}/shell.html")
foreach(texture floor wall pillar dais door relic gold)
    target_link_options(demo PRIVATE "SHELL:--preload-file \"${APP}/App/${texture}.jpg@/${texture}.jpg\"")
    set_property(TARGET demo APPEND PROPERTY LINK_DEPENDS "${APP}/App/${texture}.jpg")
endforeach()
set_property(TARGET demo APPEND PROPERTY LINK_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/shell.html")
configure_file(index.html index.html COPYONLY)
configure_file("${gl4es_SOURCE_DIR}/LICENSE" GL4ES-LICENSE.txt COPYONLY)
