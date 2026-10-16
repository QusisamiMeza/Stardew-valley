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
    recursos.qrc
)

target_sources(stardew_editor PRIVATE ${PROJECT_SOURCES})

target_link_libraries(stardew_editor Qt${QT_VERSION_MAJOR}::Widgets)

set_target_properties(stardew_editor PROPERTIES AUTOUIC ON AUTOMOC ON AUTORCC ON)
