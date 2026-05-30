# MindWeaver

**AI-Powered Diagram Generator** — Generate professional diagrams from natural language descriptions.

![MindWeaver](resources/icon.png)

## Features

- 🧠 **AI-Driven** — Describe what you want in natural language, MindWeaver generates the diagram
- 📊 **Multiple Diagram Types** — Class diagrams, Sequence diagrams, Flowcharts, Mind maps, ER diagrams, Architecture diagrams, and more
- 🔄 **Iterative Refinement** — Chat with AI to modify and improve your diagrams
- 💾 **Save & Export** — Save projects, export diagrams as PNG images
- 🔌 **Pluggable LLM Backend** — Connect to any OpenAI-compatible API (OpenAI, GLM, DeepSeek, etc.)
- 🎨 **PlantUML Powered** — Industry-standard diagram rendering engine

## Screenshots

*(Coming soon)*

## Quick Start

### Prerequisites

- **Windows 10/11** (x64)
- No Java installation required — JRE is bundled

### Installation

1. Download the latest `MindWeaver-x.x.x-Setup.exe` from [Releases](../../releases)
2. Run the installer
3. Launch MindWeaver
4. Go to **AI → Settings** (or `Ctrl+,`) and configure your LLM provider:
   - **API URL**: Your OpenAI-compatible endpoint (e.g., `https://api.openai.com/v1`)
   - **API Key**: Your API key
   - **Model**: The model to use (e.g., `gpt-4o`, `glm-4`)
5. Start creating diagrams!

### Usage

1. Type a description in the input bar, e.g.: *"Generate a class diagram with Student and Teacher"*
2. MindWeaver sends your request to the configured AI model
3. The AI generates PlantUML code and renders it as a diagram
4. Iterate by typing follow-up instructions: *"Add a Course class"*, *"Show the login flow"*
5. **Right-click** on the diagram to save it as an image

## Build from Source

### Prerequisites

- **Qt 6.11+** with MinGW 13.1+ toolchain
- **CMake 3.21+**
- **Ninja** build system
- Python 3 (for icon generation, optional)

### Build Steps

```bash
# Clone the repository
git clone https://github.com/your-org/mindweaver.git
cd mindweaver

# Configure (adjust Qt path to your installation)
cmake -B build -G Ninja \
  -DCMAKE_PREFIX_PATH="C:/Qt/6.11.1/mingw_64" \
  -DCMAKE_BUILD_TYPE=Release

# Build
cmake --build build

# Run
./build/MindWeaver.exe
```

### Package Installer (Windows)

```bash
# Build first, then run Inno Setup
"C:\Program Files (x86)\Inno Setup 6\ISCC.exe" setup.iss
```

## Architecture

```
mindweaver/
├── src/
│   ├── ai/              # AI integration (client, config, prompt builder, response parser)
│   ├── app/             # Qt UI components (main window, canvas, chat history)
│   ├── io/              # File I/O, session management
│   ├── model/           # Data models (diagram, nodes, edges)
│   ├── renderer/        # PlantUML renderer, graphics items
│   └── utils/           # Logger and utilities
├── resources/           # JRE, PlantUML JAR, icons
├── CMakeLists.txt
└── setup.iss            # Inno Setup installer config
```

### Tech Stack

| Component | Technology |
|-----------|-----------|
| UI Framework | Qt 6 (Widgets) |
| Diagram Engine | PlantUML |
| Runtime | Bundled JRE (Java) |
| Build System | CMake + Ninja |
| Language | C++20 |
| AI Protocol | OpenAI-compatible Chat API |

## Configuration

### AI Settings

Configure via **AI → Settings** (`Ctrl+,`):

| Setting | Description |
|---------|-------------|
| API URL | OpenAI-compatible endpoint URL |
| API Key | Your API key |
| Model | Model name (e.g., `gpt-4o`) |
| Custom Headers | Optional JSON headers for authentication |

### Data Storage

- **Config**: `~/.mindweaver/config.json`
- **Session**: `~/.mindweaver/session.json`
- **Logs**: Console output (stderr)

## Supported Diagram Types

| Type | Keyword | Example Prompt |
|------|---------|---------------|
| Class Diagram | *"class diagram"* | "Create a class diagram for an e-commerce system" |
| Sequence Diagram | *"sequence diagram"* | "Show the login flow between client and server" |
| Flowchart | *"flowchart"* / *"activity diagram"* | "Draw a user registration flowchart" |
| Mind Map | *"mind map"* | "Create a mind map for project planning" |
| ER Diagram | *"ER diagram"* | "Design a database schema for a blog system" |
| Architecture | *"architecture"* / *"component"* | "Show the microservices architecture" |

## Contributing

Contributions are welcome! Please see [CONTRIBUTING.md](CONTRIBUTING.md) for guidelines.

## License

This project is licensed under the MIT License — see the [LICENSE](LICENSE) file for details.

## Acknowledgments

- [PlantUML](https://plantuml.com/) — The diagram rendering engine
- [Qt](https://www.qt.io/) — Cross-platform application framework
- [nlohmann/json](https://github.com/nlohmann/json) — JSON for Modern C++
- [spdlog](https://github.com/gabime/spdlog) — Fast C++ logging library
