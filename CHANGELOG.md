# Changelog

All notable changes to MindWeaver will be documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.1.0/),
and this project adheres to [Semantic Versioning](https://semver.org/spec/v2.0.0.html).

## [1.0.0] - 2026-05-30

### Added
- AI-powered diagram generation from natural language descriptions
- Support for 7 diagram types: Class, Sequence, Flowchart, Mind Map, ER, Architecture, Activity
- PlantUML rendering engine with 800 DPI output
- Iterative diagram refinement through chat interface
- OpenAI-compatible API backend (configurable endpoint, key, model)
- Custom HTTP headers support for authentication
- Save/Open project files (`.mw` format)
- Session persistence (restores tabs and chat on restart)
- Export diagrams as PNG/JPG images (right-click → Save as Image)
- Zoom and pan on diagrams (Ctrl+Scroll, middle-click drag)
- Fit diagram to view
- Tabbed interface for multiple diagrams
- AI Settings dialog (`Ctrl+,`)
- Dark-themed chat history panel
- Application icon and About dialog
- Windows installer (Inno Setup)

### Technical
- C++20 with Qt 6.11
- Bundled JRE for PlantUML (no external Java dependency)
- CMake + Ninja build system
- nlohmann/json for JSON handling
- spdlog for logging
