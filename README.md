# AI Coding Assistant: Multi-Agent Developer Helper Console

A procedural C++ console application featuring a **multi-agent orchestrator**, **live multi-provider LLM answers (OpenRouter, Google Gemini, Groq, OpenAI)**, **multi-turn follow-up chat**, an **offline starter template library**, and **colored Unicode box-drawing headings** on Windows.

---

## Features

- **Orchestrator & Auto-Routing:** Analyzes your prompt using the live LLM (or offline keyword scoring fallback) and immediately routes it to the right specialist agent.
- **2-Step Real LLM Handoff (Zero Extra Friction):**
  1. **Orchestrator Call:** Classifies your request as `WEB`, `APP`, `GAME`, or `GENERAL`.
  2. **Immediate Specialist Answer + Follow-Up Chat:** Hands off straight to the specialist agent, prints the real LLM answer with line numbers, and keeps **multi-turn conversation memory** (`20` messages) so you can ask follow-up questions.
- **4 Specialist Agents:**
  - **Web Specialist** (`Cyan`) — HTML, CSS, JavaScript, React, Node.js, REST APIs
  - **App Specialist** (`Green`) — Flutter, Android/Kotlin, iOS/Swift, mobile UI & state management
  - **Game Specialist** (`Magenta`) — C++, Unity, Godot, game loops, physics, collision, scoring
  - **General Specialist** (`Yellow`) — C++, Python, Java, SQL, DSA, debugging, CS concepts
- **Multi-Provider API Key Auto-Detection & Live Test:**
  - Paste any supported key and it automatically detects the provider, endpoint, and default model:
    - **OpenRouter:** `sk-or-...` (`openrouter/auto`)
    - **Google Gemini:** `AIza...` (`gemini-2.5-flash`)
    - **Groq:** `gsk_...` (`llama-3.3-70b-versatile`)
    - **OpenAI:** `sk-...` (`gpt-4o-mini`)
  - Automatically loads keys from environment variables (`OPENROUTER_API_KEY`, `GEMINI_API_KEY`, `GROQ_API_KEY`, `OPENAI_API_KEY`) or a local `.env` file (with optional `LLM_MODEL`).
  - Runs a **live connection test** right after you enter a key and reports clear HTTP status errors (`401`, `402`, `404`, `429`).
- **Offline Template Library & Custom Snippets:** Includes 9 starter templates (3 Web, 3 App, 3 Game) with `{{NAME}}` customization, keyword search, and the ability to add custom templates.
- **Session History & Analytics:** Tracks handled queries, assigned agent, confidence score, lines of code (LOC), domain usage breakdown, and estimated minutes saved.
- **Styled Console UI:** Uses `<windows.h>` to enable UTF-8 box-drawing headings (`╔═╗`, `║`, `╚═╝`), ANSI colors, and a line-numbered code viewer.

---

## How It Works

```mermaid
flowchart LR
    U[User Prompt] --> O[Orchestrator Agent]
    O --> R{API Key Set?}
    R -- Yes --> LLM[Live LLM Routing: WEB / APP / GAME / GENERAL]
    R -- No --> KW[Offline Keyword Scoring]
    LLM --> H[Immediate Handoff]
    KW --> H
    H --> W[Web Specialist]
    H --> A[App Specialist]
    H --> G[Game Specialist]
    H --> GEN[General Specialist]
    W --> OUT[Live Answer + Multi-Turn Follow-Up Chat]
    A --> OUT
    G --> OUT
    GEN --> OUT
```

---

## Requirements

- **OS:** Windows 10/11 (includes built-in `curl.exe`)
- **Compiler:** MinGW-W64 `g++` (C++17 or newer)
- **Optional:** An API key from **OpenRouter** (`sk-or-...`), **Google Gemini** (`AIza...`), **Groq** (`gsk_...`), or **OpenAI** (`sk-...`)

---

## Build

```powershell
g++ -Wall -Wextra -std=c++17 ai_coding_assistant.cpp -o assistant.exe
```

---

## Run & Configure API Key

### Option 1: Enter Key at Startup
Run the executable and paste your API key when prompted. Provider and default model are detected automatically:

```powershell
.\assistant.exe
```

### Option 2: Set Environment Variable or `.env` File
```powershell
$env:OPENROUTER_API_KEY = "sk-or-your-key-here"
# or GEMINI_API_KEY, GROQ_API_KEY, OPENAI_API_KEY
# optional: $env:LLM_MODEL = "your-preferred-model"
.\assistant.exe
```

### Option 3: Configure Inside the App
Use **Menu Option 6 — Configure AI API Key / Provider / Model** at any time to add, update, verify, or disable your key and switch models.

> **Offline Mode:** Press `Enter` when prompted for an API key to use the built-in template library without any internet connection or API key.

---

## Security Notes

- API keys are **never hardcoded** in source code.
- Requests are sent using temporary files (`_llm_headers.txt`, `_llm_request.json`, `_llm_response.json`, `_llm_httpcode.txt`) that are deleted immediately after each call, keeping your API key and prompts off the command line.
- `.gitignore` excludes compiled binaries, `.env`, and temporary API files.

---

## Project Structure

```text
C-Code-Assistant-Agent-/
├── ai_coding_assistant.cpp   # Full source code (multi-agent logic, LLM client, UI)
├── README.md                 # Project documentation
└── .gitignore                # Ignores binaries, temp API files, and .env
```

---

## Main Menu Options

1. **Ask AI Coding Assistant** — Orchestrator analysis + automatic handoff + live follow-up chat
2. **Directly Consult a Specialist Agent** — Jump straight to Web, App, Game, or General Specialist
3. **Browse or Search Code Template Library** — Filter by domain, keyword, or template ID
4. **Add Custom Code Snippet to Library** — Save your own `{{NAME}}` templates
5. **View Session History & Productivity Analytics** — Summary table and LOC stats
6. **Configure AI API Key / Provider / Model** — Add, verify, or switch providers/models anytime
0. **Exit Program**
