cmake_minimum_required(VERSION 3.14)

set(PROJECT_SOURCES
    main.cpp
    menu_window.cpp
    menu_window.h
    menu_window.ui
    map_editor.cpp
    map_editor.h
    map_scene.cpp
    map_scene.h
    assets_set.cpp
    assets_set.h
    assets_info.cpp
    assets_info.h
    map_painter.h
    paint_tool.h
    brush_tool.cpp
    brush_tool.h
    area_tool.cpp
    area_tool.h
    bucket_tool.cpp
    bucket_tool.h
    eraser_tool.cpp
    eraser_tool.h
    recursos.qrc
)

target_sources(stardew_editor PRIVATE ${PROJECT_SOURCES})

# TODO: cambiar por la ruta de instalación (~/.local/share/NAME/) cuando esté el instalador
target_compile_definitions(stardew_editor PRIVATE ASSETS_DIR="${CMAKE_SOURCE_DIR}/assets")

target_link_libraries(stardew_editor Qt${QT_VERSION_MAJOR}::Widgets)

set_target_properties(stardew_editor PROPERTIES AUTOUIC ON AUTOMOC ON AUTORCC ON)
