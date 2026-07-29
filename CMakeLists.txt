cmake_minimum_required(VERSION 3.16)
project(FoodExplorer C CXX)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

# ----------------------------------------------------------------------------
# raylib (vendored source in third_party/)
# ----------------------------------------------------------------------------
set(BUILD_EXAMPLES        OFF CACHE BOOL "" FORCE)
set(BUILD_GAMES           OFF CACHE BOOL "" FORCE)
set(SUPPORT_MODULE_RAUDIO OFF CACHE BOOL "" FORCE)
add_subdirectory(third_party/raylib-5.5)

# ----------------------------------------------------------------------------
# Project executable
# ----------------------------------------------------------------------------
add_executable(FoodExplorer
    main.cpp
    src/ui/map_view.cpp
    src/ui/font_manager.cpp
    src/ui/widgets.cpp
    src/ui/chrome.cpp
    src/ui/detail_panel.cpp
    src/ui/theme.cpp
    src/ui/layout.cpp
    src/ui/win_api.cpp
    src/models/restaurant.cpp
    src/ds/graph.cpp
    src/services/data_service.cpp
    src/services/filter_service.cpp
    src/services/favorites_service.cpp
    src/services/history_service.cpp
    src/services/ranking_service.cpp
    src/services/route_service.cpp
    src/services/recommend_service.cpp
    src/services/search_rank_service.cpp
    src/utils/http_client.cpp
    resources/app_icon.rc
    resources/dpi_manifest.rc
)

target_include_directories(FoodExplorer PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
    ${CMAKE_CURRENT_SOURCE_DIR}/third_party/raygui
)

target_link_libraries(FoodExplorer PRIVATE raylib winhttp)

# Release build: hide console window on Windows
if(WIN32 AND CMAKE_BUILD_TYPE STREQUAL "Release")
    set_target_properties(FoodExplorer PROPERTIES WIN32_EXECUTABLE ON)
endif()
