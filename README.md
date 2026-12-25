# AI Coding Assistant: Multi-Agent Developer Helper Console

A procedural C++ console application featuring a **multi-agent orchestrator**, **live OpenRouter LLM routing and specialist handoff**, an **offline starter template library**, and **colored Unicode box-drawing headings** on Windows.

---

## Features

- **Orchestrator & Auto-Routing:** Analyzes your prompt using the live OpenRouter LLM (or offline keyword scoring fallback) and recommends the right specialist agent.
- **2-Step Real LLM Handoff:**
  1. **Orchestrator Call:** Classifies your request as `WEB`, `APP`, or `GAME`.
  2. **Specialist Call:** Hands the prompt off to the corresponding specialist agent with a domain-specific system prompt to generate ready-to-use code.
- **3 Specialist Agents:**
  - **Web Specialist** (`Cyan`) — HTML, CSS, JavaScript, React, Node.js, REST APIs
  - **App Specialist** (`Green`) — Flutter, Android/Kotlin, iOS/Swift, mobile UI & state management
  - **Game Specialist** (`Magenta`) — C++, Unity, Godot, game loops, physics, collision, scoring
- **Runtime OpenRouter API Key Configuration:**
  - Automatically loads `OPENROUTER_API_KEY` from the environment if set.
  - Otherwise prompts you at startup (or press `Enter` for Offline Template Mode).
  - Change the API key or model slug anytime via **Menu Option 6**.
- **Offline Template Library & Custom Snippets:** Includes 9 starter templates (3 Web, 3 App, 3 Game) with `{{NAME}}` customization, keyword search, and the ability to add custom templates.
- **Session History & Analytics:** Tracks handled queries, assigned agent, confidence score, lines of code (LOC), domain usage breakdown, and estimated minutes saved.
- **Styled Console UI:** Uses `<windows.h>` to enable UTF-8 box-drawing headings (`╔═╗`, `║`, `╚═╝`), ANSI colors, and a line-numbered code viewer.

---

## How It Works

```mermaid
flowchart LR
    U[User Prompt] --> O[Orchestrator Agent]
    O --> R{OpenRouter Key Set?}
    R -- Yes --> LLM[Live LLM Routing: WEB / APP / GAME]
    R -- No --> KW[Offline Keyword Scoring]
    LLM --> H[Handoff to Specialist]
    KW --> H
    H --> W[Web Specialist]
    H --> A[App Specialist]
    H --> G[Game Specialist]
    W --> OUT[Code Output + Session Log]
    A --> OUT
    G --> OUT
```

---

## Requirements

- **OS:** Windows 10/11 (includes built-in `curl.exe`)
- **Compiler:** MinGW-W64 `g++` (C++17 or newer)
- **Optional:** An [OpenRouter](https://openrouter.ai/) API key (`sk-or-...`) for live LLM responses

---

## Build

```powershell
g++ -Wall -Wextra -std=c++17 ai_coding_assistant.cpp -o assistant.exe
```

---

## Run & Configure OpenRouter API Key

### Option 1: Enter Key at Startup
Run the executable and paste your OpenRouter API key when prompted (default model: `openrouter/auto`):

```powershell
.\assistant.exe
```

### Option 2: Set Environment Variable
```powershell
$env:OPENROUTER_API_KEY = "sk-or-your-key-here"
.\assistant.exe
```

### Option 3: Configure Inside the App
Use **Menu Option 6 — Configure OpenRouter API Key / Model** at any time to add, update, or disable your key and switch models.

> **Offline Mode:** Press `Enter` when prompted for an API key to use the built-in template library without any internet connection or API key.

---

## Security Notes

- API keys are **never hardcoded** in source code.
- Requests are sent using temporary files (`_or_headers.txt`, `_or_request.json`, `_or_response.json`) that are deleted immediately after each call, keeping your API key and prompts off the command line.
- `.gitignore` excludes compiled binaries, `.env`, and temporary OpenRouter files.

---

## Project Structure

```text
C-Code-Assistant-Agent-/
├── ai_coding_assistant.cpp   # Full source code (multi-agent logic, OpenRouter, UI)
├── README.md                 # Project documentation
└── .gitignore                # Ignores binaries, temp API files, and .env
```

---

## Main Menu Options

1. **Ask AI Coding Assistant** — Orchestrator analysis + automatic handoff to specialist
2. **Directly Consult a Specialist Agent** — Jump straight to Web, App, or Game Specialist
3. **Browse or Search Code Template Library** — Filter by domain, keyword, or template ID
4. **Add Custom Code Snippet to Library** — Save your own `{{NAME}}` templates
5. **View Session History & Productivity Analytics** — Summary table and LOC stats
6. **Configure OpenRouter API Key / Model** — Update live LLM credentials anytime
0. **Exit Program**
