# AI Coding Assistant: Multi-Agent Developer Helper Console

A procedural C++ console application designed to feel **natural, friendly, and conversational** rather than like a rigid console menu. Features **automatic agent routing**, **live multi-provider LLM chat (OpenRouter, Google Gemini, Groq, OpenAI)**, **personal greetings & name memory**, **in-chat code saving & agent switching**, and an **offline Starter Code Library**.

---

## Features

- **Conversational Main Prompt:** Pick a menu number (`0-6`) **or just type your coding question directly at the main `>` prompt** — no extra steps needed.
- **Personal Time-of-Day Greeting & Name Memory:** Greets you naturally based on your local clock (*Good morning / Good afternoon / Good evening / Coding late tonight*) and optionally remembers your first name across chats and recaps.
- **4 Simple, Focused Coding Agents (With Friendly Conversational Tone):**
  - **Web Agent** (`Cyan`) — HTML, CSS, JavaScript, TypeScript, React, Next.js, Tailwind CSS, Node.js, REST APIs
  - **App Agent** (`Green`) — Flutter, Android/Kotlin, iOS/Swift, mobile UI, forms & state management
  - **Game Agent** (`Magenta`) — C++, Unity, Godot, 2D/3D game loops, physics, collisions & scoring
  - **General Agent** (`Yellow`) — C++, Python, Java, SQL, DSA, debugging & core CS concepts
- **Natural Multi-Turn Chat Shortcuts:**
  - Ask follow-up questions freely (`20`-message conversation memory).
  - Type `save` right inside a chat to save the latest code block directly into your **Starter Code Library**.
  - Type `switch` mid-conversation to hand the chat over to another agent (`Web`, `App`, `Game`, or `General`).
  - Type `thanks`, `bye`, `done`, or press `Enter` for a friendly agent sign-off.
- **Multi-Provider API Key Auto-Detection & Safe Settings:**
  - Paste any supported key and it automatically detects the provider, endpoint, and default model:
    - **OpenRouter:** `sk-or-...` (`openrouter/auto`)
    - **Google Gemini:** `AIza...` (`gemini-2.5-flash`)
    - **Groq:** `gsk_...` (`llama-3.3-70b-versatile`)
    - **OpenAI:** `sk-...` (`gpt-4o-mini`)
  - Loads keys automatically from environment variables (`OPENROUTER_API_KEY`, `GEMINI_API_KEY`, `GROQ_API_KEY`, `OPENAI_API_KEY`) or a local `.env` file (with optional `LLM_MODEL`).
- **Friendly Offline Starter Mode:** Works out of the box without internet or an API key — agents share 9 customizable `{{NAME}}` starter templates and highlight the `★ Best fit` for your prompt.
- **Session Recap:** Summarizes your session progress, lines of code crafted, biggest build of the day, estimated time saved, and agent activity bars.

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

> **Tip:** From the main `>` prompt, you can either type an option number (`0-6`) **or** type any coding question directly!

1. **Ask a Question** — Automatic agent routing + live multi-turn conversation
2. **Choose an Agent** — Chat directly with **Web Agent**, **App Agent**, **Game Agent**, or **General Agent**
3. **Starter Code Library** — Browse, filter, and search ready-to-use templates
4. **Save a Code Snippet** — Add your own `{{NAME}}` templates (or type `save` during live chat)
5. **Session Recap** — Personal session summary, biggest build, and agent usage breakdown
6. **AI & Profile Settings** — Update your display name, connect/change API keys, or switch to Starter Mode
0. **Exit** — Or simply type `bye` / `exit`
