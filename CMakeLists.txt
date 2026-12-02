cmake_minimum_required(VERSION 3.24)
project(hyprmv VERSION 0.2.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 6.6 REQUIRED COMPONENTS Core Concurrent Gui Qml Quick QuickControls2)
qt_standard_project_setup(REQUIRES 6.6)
qt_policy(SET QTP0004 NEW)

qt_add_executable(hyprmv
    src/main.cpp
    src/viewercontroller.cpp
    src/viewercontroller.h
)

qt_add_qml_module(hyprmv
    URI HyprMV
    VERSION 1.0
    QML_FILES
        qml/Main.qml
        qml/HyprToolButton.qml
        qml/PanelButton.qml
        qml/FolderIcon.qml
        qml/ModeTab.qml
        qml/FixedIcon.qml
        qml/ThemeComboBox.qml
        qml/ThemeSlider.qml
        qml/CropSpinBox.qml
)

qt_add_resources(hyprmv "app_icon"
    PREFIX "/HyprMV"
    BASE "${CMAKE_CURRENT_SOURCE_DIR}/dist"
    FILES dist/io.github.hewigkeyt.hyprmv.png
)

target_link_libraries(hyprmv PRIVATE
    Qt6::Core Qt6::Concurrent Qt6::Gui Qt6::Qml Qt6::Quick Qt6::QuickControls2
)

install(TARGETS hyprmv RUNTIME DESTINATION bin)
install(FILES dist/io.github.hewigkeyt.hyprmv.desktop
        DESTINATION share/applications)
install(FILES dist/io.github.hewigkeyt.hyprmv.png
        DESTINATION share/icons/hicolor/512x512/apps)

