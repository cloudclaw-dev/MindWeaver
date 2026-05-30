cmake_minimum_required(VERSION 3.20)
project(MindWeaver VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Qt 6 — do NOT hardcode CMAKE_PREFIX_PATH
find_package(Qt6 REQUIRED COMPONENTS Core Gui Widgets Network Svg)

qt_standard_project_setup()

# nlohmann/json — header-only, vendored
add_subdirectory(third_party/nlohmann)

# spdlog — vendored
add_subdirectory(third_party/spdlog)

# ---------- sources ----------
set(SOURCES
    src/main.cpp
    src/app/MainWindow.cpp
    src/app/CanvasWidget.cpp
    src/app/InputBar.cpp
    src/app/ChatHistory.cpp
    src/model/Node.cpp
    src/model/Edge.cpp
    src/model/DiagramModel.cpp
    src/renderer/NodeGraphicsItem.cpp
    src/renderer/EdgeGraphicsItem.cpp
    src/renderer/PlantUMLRenderer.cpp
    src/io/ProjectFile.cpp
    src/io/FileManager.cpp
    src/io/SessionManager.cpp
    src/utils/Logger.cpp
    src/ai/AIConfig.cpp
    src/ai/AISettingsWidget.cpp
    src/ai/AIClient.cpp
    src/ai/PromptBuilder.cpp
    src/ai/ResponseParser.cpp
    src/ai/IntentClassifier.cpp
)

set(HEADERS
    src/app/MainWindow.h
    src/app/CanvasWidget.h
    src/app/InputBar.h
    src/app/ChatHistory.h
    src/model/Node.h
    src/model/Edge.h
    src/model/DiagramModel.h
    src/renderer/NodeGraphicsItem.h
    src/renderer/EdgeGraphicsItem.h
    src/renderer/PlantUMLRenderer.h
    src/io/ProjectFile.h
    src/io/FileManager.h
    src/io/SessionManager.h
    src/utils/Logger.h
    src/ai/AIConfig.h
    src/ai/AISettingsWidget.h
    src/ai/AIClient.h
    src/ai/PromptBuilder.h
    src/ai/ResponseParser.h
    src/ai/IntentClassifier.h
)

qt_add_executable(MindWeaver
    ${SOURCES}
    ${HEADERS}
    resources.qrc
)

target_include_directories(MindWeaver PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
)

target_link_libraries(MindWeaver PRIVATE
    Qt6::Core
    Qt6::Gui
    Qt6::Widgets
    Qt6::Network
    Qt6::Svg
    nlohmann_json::nlohmann_json
    spdlog::spdlog_header_only
)

# Windows: keep console for debug output
if(WIN32)
    set_target_properties(MindWeaver PROPERTIES
        WIN32_EXECUTABLE FALSE
    )
endif()
