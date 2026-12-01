cmake_minimum_required(VERSION 3.14)

set(PROJECT_SOURCES
    main.cpp

    ui/menu_window.cpp
    ui/menu_window.h
    ui/menu_window.ui
    ui/map_editor_window.cpp
    ui/map_editor_window.h
    ui/map_scene.cpp
    ui/map_scene.h
    ui/assets_set.cpp
    ui/assets_set.h
    ui/selected_asset_preview.cpp
    ui/selected_asset_preview.h
    ui/editor_dialogs.cpp
    ui/editor_dialogs.h
    ui/zone_view.cpp
    ui/zone_view.h
    ui/zone_names.h
    ui/world_image_exporter.cpp
    ui/world_image_exporter.h

    utils/cell_items.cpp
    utils/cell_items.h

    model/assets_info.cpp
    model/assets_info.h
    model/dungeon_editor.cpp
    model/dungeon_editor.h
    model/map_editor.cpp
    model/map_editor.h

    tools/paint_tool.h
    tools/map_painter.cpp
    tools/map_painter.h
    tools/brush_tool.cpp
    tools/brush_tool.h
    tools/area_tool.cpp
    tools/area_tool.h
    tools/bucket_tool.cpp
    tools/bucket_tool.h
    tools/eraser_tool.cpp
    tools/eraser_tool.h
    tools/enemy_spawn_placer.cpp
    tools/enemy_spawn_placer.h
    tools/enemy_spawn_tool.cpp
    tools/enemy_spawn_tool.h
    tools/entity_placer.cpp
    tools/entity_placer.h
    tools/player_spawn_placer.cpp
    tools/player_spawn_placer.h
    tools/player_spawn_tool.cpp
    tools/player_spawn_tool.h
    tools/entity_tool.cpp
    tools/entity_tool.h
    tools/portal_creator.cpp
    tools/portal_creator.h
    tools/portal_tool.cpp
    tools/portal_tool.h
    tools/tool_selector.cpp
    tools/tool_selector.h

    resources/recursos.qrc
)

target_sources(stardew_editor PRIVATE ${PROJECT_SOURCES})

target_include_directories(stardew_editor PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})

target_compile_definitions(stardew_editor PRIVATE ASSETS_DIR="${STARDEW_ASSETS_DIR}")

install(PROGRAMS $<TARGET_FILE:stardew_editor> DESTINATION bin RENAME stardew-valley-editor COMPONENT binaries)

target_link_libraries(stardew_editor Qt${QT_VERSION_MAJOR}::Widgets common_map)

set_target_properties(stardew_editor PROPERTIES AUTOUIC ON AUTOMOC ON AUTORCC ON)
