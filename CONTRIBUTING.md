# Contributing to MindWeaver

Thank you for your interest in contributing to MindWeaver! This document provides guidelines for contributing.

## How to Contribute

### Bug Reports

1. Check if the bug has already been reported in [Issues](../../issues)
2. If not, create a new issue with:
   - **Clear title** describing the problem
   - **Steps to reproduce** the issue
   - **Expected vs. actual behavior**
   - **Environment info** (OS, Qt version, etc.)
   - **Log output** if available

### Feature Requests

1. Check existing issues first
2. Create a new issue with the `feature` label
3. Describe the use case and expected behavior

### Pull Requests

1. **Fork** the repository
2. Create a **feature branch**: `git checkout -b feature/your-feature-name`
3. Make your changes
4. **Build and test** your changes
5. **Commit** with clear messages
6. **Push** to your fork
7. Create a **Pull Request**

### Development Setup

See [README.md](README.md#build-from-source) for build instructions.

#### Code Style

- **C++20** standard
- 4-space indentation
- `camelCase` for variables and functions
- `PascalCase` for classes
- Use `spdlog` for logging
- Qt coding conventions for UI code

#### Project Structure

```
src/
├── ai/          → AI client, config, prompt builder, response parser
├── app/         → MainWindow, CanvasWidget, ChatHistory, InputBar
├── io/          → FileManager, SessionManager, ProjectFile
├── model/       → DiagramModel, Node, Edge
├── renderer/    → PlantUMLRenderer, NodeGraphicsItem, EdgeGraphicsItem
└── utils/       → Logger
```

#### Commit Messages

Use clear, descriptive commit messages:

```
feat: add ER diagram support
fix: resolve PlantUML rendering crash on restart
docs: update build instructions
refactor: extract diagram type detection
```

### Adding a New Diagram Type

1. Add the type to `DiagramModel::DiagramType` enum in `src/model/DiagramModel.h`
2. Add string conversion in `DiagramModel::diagramTypeToString()`
3. Add PlantUML guidance in `PromptBuilder::systemPrompt()`
4. Test with AI-generated PlantUML code

## Release Process

1. Update version in `CMakeLists.txt` and `setup.iss`
2. Update `CHANGELOG.md`
3. Build and package: `ISCC.exe setup.iss`
4. Create GitHub Release with the installer

## Questions?

Feel free to open an issue or start a discussion.
