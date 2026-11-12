cmake_minimum_required(VERSION 3.14)

set(PROJECT_SOURCES
    main.cpp

    ui/menu_window.cpp
    ui/menu_window.h
    ui/menu_window.ui
    ui/map_editor.cpp
    ui/map_editor.h
    ui/map_scene.cpp
    ui/map_scene.h
    ui/assets_set.cpp
    ui/assets_set.h

    model/assets_info.cpp
    model/assets_info.h
    model/dungeon_editor.cpp
    model/dungeon_editor.h

    tools/paint_tool.h
    tools/map_painter.h
    tools/brush_tool.cpp
    tools/brush_tool.h
    tools/area_tool.cpp
    tools/area_tool.h
    tools/bucket_tool.cpp
    tools/bucket_tool.h
    tools/eraser_tool.cpp
    tools/eraser_tool.h
    tools/entity_placer.h
    tools/entity_tool.cpp
    tools/entity_tool.h
    tools/portal_creator.h
    tools/portal_tool.cpp
    tools/portal_tool.h

    resources/recursos.qrc
)

target_sources(stardew_editor PRIVATE ${PROJECT_SOURCES})

target_include_directories(stardew_editor PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})

# TODO: cambiar por la ruta de instalación (~/.local/share/NAME/) cuando esté el instalador
target_compile_definitions(stardew_editor PRIVATE ASSETS_DIR="${CMAKE_SOURCE_DIR}/assets")

target_link_libraries(stardew_editor Qt${QT_VERSION_MAJOR}::Widgets common_map)

set_target_properties(stardew_editor PROPERTIES AUTOUIC ON AUTOMOC ON AUTORCC ON)
