// ============================================================================
// Project Title : AI Coding Assistant: Multi-Agent Developer Helper Console
// Course        : BSCS - 1st Semester, Programming Fundamentals (PF)
// Allowed Headers: <iostream>, <string>, <iomanip>, <cctype>,
//                  <cstdlib>, <fstream>, <cstdio> (for OpenRouter API calls),
//                  <windows.h> (for Windows Console colors & UTF-8 headings)
// Note          : Strictly procedural C++ (structs with data fields only,
//                 fixed-size arrays, loops, functions, and pass-by-reference).
// ============================================================================

#include <iostream>
#include <string>
#include <iomanip>
#include <cctype>
#include <cstdlib>
#include <fstream>
#include <cstdio>
#ifdef _WIN32
#include <windows.h>
#endif

using namespace std;

// ----------------------------------------------------------------------------
// GLOBAL CONSTANTS
// ----------------------------------------------------------------------------
const int MAX_TEMPLATES = 30;
const int MAX_LOGS = 50;
const int TABLE_WIDTH = 78;

// Console Color Library Constants (ANSI VT sequences enabled via <windows.h>)
const char* CLR_RESET          = "\033[0m";
const char* CLR_BOLD           = "\033[1m";
const char* CLR_DIM            = "\033[2m";
const char* CLR_RED            = "\033[31m";
const char* CLR_GREEN          = "\033[32m";
const char* CLR_YELLOW         = "\033[33m";
const char* CLR_BLUE           = "\033[34m";
const char* CLR_MAGENTA        = "\033[35m";
const char* CLR_CYAN           = "\033[36m";
const char* CLR_WHITE          = "\033[37m";
const char* CLR_BRIGHT_RED     = "\033[91m";
const char* CLR_BRIGHT_GREEN   = "\033[92m";
const char* CLR_BRIGHT_YELLOW  = "\033[93m";
const char* CLR_BRIGHT_BLUE    = "\033[94m";
const char* CLR_BRIGHT_MAGENTA = "\033[95m";
const char* CLR_BRIGHT_CYAN    = "\033[96m";
const char* CLR_BRIGHT_WHITE   = "\033[97m";

bool g_colorsEnabled = true;

// ----------------------------------------------------------------------------
// DATA STRUCTURES (Data fields only - NO classes or member methods)
// ----------------------------------------------------------------------------
struct CodeTemplate {
    int id;
    string domain;    // "Web", "App", or "Game"
    string title;     // Short descriptive name of the template
    string keyword;   // Space-separated lowercase trigger keywords
    string snippet;   // Multi-line starter code containing {{NAME}}
    int loc;          // Number of lines of code in snippet
};

struct SessionLog {
    int queryId;
    string prompt;
    string assignedAgent; // "Web Specialist", "App Specialist", or "Game Specialist"
    double matchPercent;  // Confidence score (0.0 to 100.0)
    int generatedLoc;
};

struct LLMConfig {
    string apiKey;
    string model;
    bool enabled;
};

// ----------------------------------------------------------------------------
// FUNCTION PROTOTYPES
// ----------------------------------------------------------------------------
// Helper & Validation Functions
void initConsoleUI();
string clr(const char* code);
const char* getDomainColor(const string &domain);
void printHeading(const string &title, const char* borderColor, const string &subtitle = "");
string toLowerCase(string text);
string trimString(string text);
int countLines(string code);
string replacePlaceholder(string code, string placeholder, string replacement);
string truncateText(string text, int maxLen);
int countKeywordHits(string lowerPrompt, string lowerKeywords);
void printDivider(char ch, int width);
void printBanner();
void printCodeWithLineNumbers(string code);
int readIntInRange(string prompt, int minVal, int maxVal);
string readNonEmptyLine(string prompt);
int findTemplateIndexById(const CodeTemplate templates[], int templateCount, int targetId);
void recordSessionLog(SessionLog logs[], int &logCount, string prompt,
                      string agentName, double matchPercent, int generatedLoc);

// OpenRouter LLM Helper Functions
void configureOpenRouter(LLMConfig &llm, bool isStartup);
string escapeJsonString(const string &text);
bool extractJsonStringValue(const string &json, const string &key,
                            size_t startPos, string &outValue, size_t &outEnd);
bool extractOpenRouterReply(const string &json, string &replyText, string &errorMsg);
bool callOpenRouterLLM(const LLMConfig &llm, const string &systemPrompt,
                       const string &userPrompt, string &replyText, string &errorMsg);
string routePromptWithLLM(const LLMConfig &llm, const string &userPrompt, bool &usedLLM);

// Initialization & Multi-Agent Functions
void initTemplates(CodeTemplate templates[], int &templateCount);
void runOrchestrator(CodeTemplate templates[], int templateCount,
                     SessionLog logs[], int &logCount, const LLMConfig &llm);
int runSpecialistWorkflow(CodeTemplate templates[], int templateCount,
                          string domain, string agentName, string userPrompt,
                          const LLMConfig &llm);
int webSpecialistAgent(CodeTemplate templates[], int templateCount,
                       string userPrompt, const LLMConfig &llm);
int appSpecialistAgent(CodeTemplate templates[], int templateCount,
                       string userPrompt, const LLMConfig &llm);
int gameSpecialistAgent(CodeTemplate templates[], int templateCount,
                        string userPrompt, const LLMConfig &llm);
void directSpecialistConsult(CodeTemplate templates[], int templateCount,
                             SessionLog logs[], int &logCount, const LLMConfig &llm);

// Library & Analytics Functions
void searchOrBrowseTemplates(const CodeTemplate templates[], int templateCount);
void addCustomTemplate(CodeTemplate templates[], int &templateCount);
void showSessionReport(const SessionLog logs[], int logCount);

// ============================================================================
// MAIN FUNCTION
// ============================================================================
int main() {
    CodeTemplate templates[MAX_TEMPLATES];
    SessionLog logs[MAX_LOGS];
    LLMConfig llm;
    llm.apiKey = "";
    llm.model = "openrouter/auto";
    llm.enabled = false;
    int templateCount = 0;
    int logCount = 0;
    int choice = -1;

    // Initialize Windows console colors (VT100) and UTF-8 box-drawing headings
    initConsoleUI();

    // Pre-populate library with 9 practical starter templates (3 Web, 3 App, 3 Game)
    initTemplates(templates, templateCount);

    printBanner();
    cout << clr(CLR_DIM) << "  Loaded " << clr(CLR_BRIGHT_WHITE) << templateCount
         << clr(CLR_DIM) << " starter templates across Web, App, and Game domains.\n";
    cout << "  Library capacity: " << MAX_TEMPLATES << " templates | Session log capacity: "
         << MAX_LOGS << " queries." << clr(CLR_RESET) << "\n";

    // Configure OpenRouter API key at runtime (optional; falls back to offline templates)
    configureOpenRouter(llm, true);

    // Main menu loop
    do {
        cout << "\n";
        string statusLine = llm.enabled
            ? ("Mode: [LIVE OpenRouter LLM]  |  Model: " + llm.model)
            : "Mode: [Offline Templates]  |  Option 6 to add OpenRouter API Key";
        printHeading("MAIN MENU", CLR_BRIGHT_CYAN, statusLine);

        cout << "  " << clr(CLR_BRIGHT_CYAN) << "1." << clr(CLR_RESET)
             << " Ask AI Coding Assistant (Orchestrator + Auto-Routing)\n";
        cout << "  " << clr(CLR_BRIGHT_CYAN) << "2." << clr(CLR_RESET)
             << " Directly Consult a Specialist Agent ("
             << clr(CLR_BRIGHT_CYAN) << "Web" << clr(CLR_RESET) << " / "
             << clr(CLR_BRIGHT_GREEN) << "App" << clr(CLR_RESET) << " / "
             << clr(CLR_BRIGHT_MAGENTA) << "Game" << clr(CLR_RESET) << ")\n";
        cout << "  " << clr(CLR_BRIGHT_CYAN) << "3." << clr(CLR_RESET)
             << " Browse or Search Code Template Library\n";
        cout << "  " << clr(CLR_BRIGHT_CYAN) << "4." << clr(CLR_RESET)
             << " Add Custom Code Snippet to Library\n";
        cout << "  " << clr(CLR_BRIGHT_CYAN) << "5." << clr(CLR_RESET)
             << " View Session History & Productivity Analytics\n";
        cout << "  " << clr(CLR_BRIGHT_YELLOW) << "6." << clr(CLR_RESET)
             << " Configure OpenRouter API Key / Model\n";
        cout << "  " << clr(CLR_BRIGHT_RED) << "0." << clr(CLR_RESET)
             << " Exit Program\n";
        cout << clr(CLR_CYAN);
        printDivider('-', TABLE_WIDTH);
        cout << clr(CLR_RESET);

        choice = readIntInRange("Select an option (0-6): ", 0, 6);

        switch (choice) {
            case 1:
                runOrchestrator(templates, templateCount, logs, logCount, llm);
                break;
            case 2:
                directSpecialistConsult(templates, templateCount, logs, logCount, llm);
                break;
            case 3:
                searchOrBrowseTemplates(templates, templateCount);
                break;
            case 4:
                addCustomTemplate(templates, templateCount);
                break;
            case 5:
                showSessionReport(logs, logCount);
                break;
            case 6:
                configureOpenRouter(llm, false);
                break;
            case 0:
                cout << "\n";
                printHeading("THANK YOU FOR USING AI CODING ASSISTANT!", CLR_BRIGHT_GREEN,
                             "Happy coding!");
                break;
            default:
                cout << clr(CLR_BRIGHT_RED)
                     << "Invalid choice. Please select between 0 and 6."
                     << clr(CLR_RESET) << "\n";
                break;
        }
    } while (choice != 0);

    return 0;
}

// ============================================================================
// CONSOLE UI LIBRARY (Windows VT Colors & Box-Drawing Headings)
// ============================================================================

// Enables ANSI virtual terminal colors and UTF-8 output on Windows consoles
void initConsoleUI() {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
    if (hOut != INVALID_HANDLE_VALUE) {
        DWORD dwMode = 0;
        if (GetConsoleMode(hOut, &dwMode)) {
            dwMode |= ENABLE_VIRTUAL_TERMINAL_PROCESSING;
            if (!SetConsoleMode(hOut, dwMode)) {
                g_colorsEnabled = false;
            }
        } else {
            g_colorsEnabled = false;
        }
    } else {
        g_colorsEnabled = false;
    }
#endif
}

// Returns the ANSI color code if colors are enabled, otherwise empty string
string clr(const char* code) {
    if (!g_colorsEnabled || code == nullptr) {
        return "";
    }
    return string(code);
}

// Maps a specialist domain name to its theme color
const char* getDomainColor(const string &domain) {
    if (domain == "Web") {
        return CLR_BRIGHT_CYAN;
    }
    if (domain == "App") {
        return CLR_BRIGHT_GREEN;
    }
    if (domain == "Game") {
        return CLR_BRIGHT_MAGENTA;
    }
    return CLR_BRIGHT_WHITE;
}

// Prints a centered Unicode double-line box heading with an optional subtitle
void printHeading(const string &title, const char* borderColor, const string &subtitle) {
    int innerWidth = TABLE_WIDTH - 2;
    string topBorder = "\xE2\x95\x94";    // ╔
    string botBorder = "\xE2\x95\x9A";    // ╚
    string side = "\xE2\x95\x91";         // ║
    string hLine = "\xE2\x95\x90";        // ═

    cout << clr(borderColor) << topBorder;
    for (int i = 0; i < innerWidth; i++) {
        cout << hLine;
    }
    cout << "\xE2\x95\x97" << clr(CLR_RESET) << "\n"; // ╗

    string displayTitle = truncateText(title, innerWidth - 2);
    int leftPad = (innerWidth - (int)displayTitle.length()) / 2;
    int rightPad = innerWidth - (int)displayTitle.length() - leftPad;
    cout << clr(borderColor) << side << clr(CLR_RESET)
         << string(leftPad, ' ')
         << clr(CLR_BOLD) << clr(CLR_BRIGHT_WHITE) << displayTitle << clr(CLR_RESET)
         << string(rightPad, ' ')
         << clr(borderColor) << side << clr(CLR_RESET) << "\n";

    if (!subtitle.empty()) {
        string displaySub = truncateText(subtitle, innerWidth - 2);
        int subLeftPad = (innerWidth - (int)displaySub.length()) / 2;
        int subRightPad = innerWidth - (int)displaySub.length() - subLeftPad;
        cout << clr(borderColor) << side << clr(CLR_RESET)
             << string(subLeftPad, ' ')
             << clr(borderColor) << displaySub << clr(CLR_RESET)
             << string(subRightPad, ' ')
             << clr(borderColor) << side << clr(CLR_RESET) << "\n";
    }

    cout << clr(borderColor) << botBorder;
    for (int i = 0; i < innerWidth; i++) {
        cout << hLine;
    }
    cout << "\xE2\x95\x9D" << clr(CLR_RESET) << "\n"; // ╝
}

// ============================================================================
// HELPER & INPUT VALIDATION FUNCTIONS
// ============================================================================

// Converts every character of a string to lowercase using <cctype> tolower()
string toLowerCase(string text) {
    string result = "";
    for (int i = 0; i < (int)text.length(); i++) {
        unsigned char ch = static_cast<unsigned char>(text[i]);
        result += static_cast<char>(tolower(ch));
    }
    return result;
}

// Removes leading and trailing spaces, tabs, and carriage returns
string trimString(string text) {
    int start = 0;
    int end = (int)text.length() - 1;

    while (start <= end && isspace(static_cast<unsigned char>(text[start]))) {
        start++;
    }
    while (end >= start && isspace(static_cast<unsigned char>(text[end]))) {
        end--;
    }

    if (start > end) {
        return "";
    }
    return text.substr(start, end - start + 1);
}

// Counts lines of code in a multi-line string
int countLines(string code) {
    if (code.empty()) {
        return 0;
    }

    int lines = 1;
    for (int i = 0; i < (int)code.length(); i++) {
        if (code[i] == '\n') {
            lines++;
        }
    }

    // Do not count a trailing empty line if the snippet ends with '\n'
    if (code[code.length() - 1] == '\n') {
        lines--;
    }
    return lines;
}

// Replaces all occurrences of placeholder (e.g., "{{NAME}}") with replacement
string replacePlaceholder(string code, string placeholder, string replacement) {
    if (placeholder.empty()) {
        return code;
    }

    string updated = code;
    size_t pos = updated.find(placeholder);
    while (pos != string::npos) {
        updated.replace(pos, placeholder.length(), replacement);
        pos = updated.find(placeholder, pos + replacement.length());
    }
    return updated;
}

// Truncates text to fit cleanly inside a fixed-width console table column
string truncateText(string text, int maxLen) {
    if ((int)text.length() <= maxLen) {
        return text;
    }
    if (maxLen <= 3) {
        return text.substr(0, maxLen);
    }
    return text.substr(0, maxLen - 3) + "...";
}

// Splits space-separated lowercase keywords and counts how many appear in lowerPrompt
int countKeywordHits(string lowerPrompt, string lowerKeywords) {
    int hits = 0;
    string token = "";
    int len = (int)lowerKeywords.length();

    for (int i = 0; i <= len; i++) {
        if (i < len && lowerKeywords[i] != ' ') {
            token += lowerKeywords[i];
        } else {
            if (!token.empty()) {
                if (lowerPrompt.find(token) != string::npos) {
                    hits++;
                }
                token = "";
            }
        }
    }
    return hits;
}

// Prints a horizontal ASCII divider line
void printDivider(char ch, int width) {
    for (int i = 0; i < width; i++) {
        cout << ch;
    }
    cout << "\n";
}

// Prints the startup title banner with colored box heading & specialist badges
void printBanner() {
    cout << "\n";
    printHeading("AI CODING ASSISTANT", CLR_BRIGHT_CYAN,
                 "Multi-Agent Developer Helper Console  (OpenRouter LLM Ready)");
    cout << "    Specialists: "
         << clr(CLR_BRIGHT_CYAN) << clr(CLR_BOLD) << "[Web Specialist]" << clr(CLR_RESET)
         << "  |  "
         << clr(CLR_BRIGHT_GREEN) << clr(CLR_BOLD) << "[App Specialist]" << clr(CLR_RESET)
         << "  |  "
         << clr(CLR_BRIGHT_MAGENTA) << clr(CLR_BOLD) << "[Game Specialist]" << clr(CLR_RESET)
         << "\n";
    cout << clr(CLR_CYAN);
    printDivider('-', TABLE_WIDTH);
    cout << clr(CLR_RESET);
}

// Prints generated code line-by-line with colored right-aligned line numbers
void printCodeWithLineNumbers(string code) {
    int lineNum = 1;
    string currentLine = "";

    cout << clr(CLR_CYAN);
    printDivider('-', TABLE_WIDTH);
    cout << clr(CLR_RESET);
    for (int i = 0; i < (int)code.length(); i++) {
        if (code[i] == '\n') {
            cout << clr(CLR_DIM) << clr(CLR_CYAN) << right << setw(3) << lineNum
                 << " \xE2\x94\x82 " << clr(CLR_RESET) << currentLine << "\n";
            lineNum++;
            currentLine = "";
        } else {
            currentLine += code[i];
        }
    }
    if (!currentLine.empty()) {
        cout << clr(CLR_DIM) << clr(CLR_CYAN) << right << setw(3) << lineNum
             << " \xE2\x94\x82 " << clr(CLR_RESET) << currentLine << "\n";
    }
    cout << left; // Reset alignment to left for subsequent tables
    cout << clr(CLR_CYAN);
    printDivider('-', TABLE_WIDTH);
    cout << clr(CLR_RESET);
}

// Safely reads an integer inside [minVal, maxVal], preventing infinite loops on bad input
int readIntInRange(string prompt, int minVal, int maxVal) {
    int value = 0;

    while (true) {
        cout << prompt;
        cin >> value;

        if (cin.fail()) {
            cin.clear();
            cin.ignore(10000, '\n');
            cout << "  [Error] Invalid numeric input. Please enter a whole number ("
                 << minVal << "-" << maxVal << ").\n";
        } else if (value < minVal || value > maxVal) {
            cin.ignore(10000, '\n');
            cout << "  [Error] Out of range. Please enter a number between "
                 << minVal << " and " << maxVal << ".\n";
        } else {
            cin.ignore(10000, '\n');
            return value;
        }
    }
}

// Reads a line of text and rejects empty or whitespace-only inputs
string readNonEmptyLine(string prompt) {
    string line = "";

    while (true) {
        cout << prompt;
        getline(cin, line);
        line = trimString(line);

        if (line.empty()) {
            cout << "  [Error] Input cannot be empty. Please try again.\n";
        } else {
            return line;
        }
    }
}

// Linear search for a template ID; returns index if found or -1 if not found
int findTemplateIndexById(const CodeTemplate templates[], int templateCount, int targetId) {
    for (int i = 0; i < templateCount; i++) {
        if (templates[i].id == targetId) {
            return i;
        }
    }
    return -1;
}

// Saves a completed assistant interaction in logs[] if capacity remains
void recordSessionLog(SessionLog logs[], int &logCount, string prompt,
                      string agentName, double matchPercent, int generatedLoc) {
    if (logCount >= MAX_LOGS) {
        cout << "  [Warning] Session log is full (MAX_LOGS = " << MAX_LOGS
             << "). This interaction was not recorded.\n";
        return;
    }

    logs[logCount].queryId = logCount + 1;
    logs[logCount].prompt = prompt;
    logs[logCount].assignedAgent = agentName;
    logs[logCount].matchPercent = matchPercent;
    logs[logCount].generatedLoc = generatedLoc;
    logCount++;
}

// ============================================================================
// TEMPLATE LIBRARY INITIALIZATION (9 Starter Templates: 3 Web, 3 App, 3 Game)
// ============================================================================
void initTemplates(CodeTemplate templates[], int &templateCount) {
    templateCount = 0;

    // --- WEB DEVELOPMENT TEMPLATES (1-3) ---
    templates[templateCount].id = 1;
    templates[templateCount].domain = "Web";
    templates[templateCount].title = "Responsive Login Form";
    templates[templateCount].keyword = "web html css form login auth page responsive website frontend";
    templates[templateCount].snippet =
        "<!-- {{NAME}} Responsive Login Form -->\n"
        "<section class=\"auth-card\">\n"
        "  <h2>{{NAME}} Sign In</h2>\n"
        "  <form id=\"{{NAME}}Form\" action=\"/login\" method=\"POST\">\n"
        "    <label for=\"email\">Email Address</label>\n"
        "    <input type=\"email\" id=\"email\" name=\"email\" required>\n"
        "    <label for=\"password\">Password</label>\n"
        "    <input type=\"password\" id=\"password\" name=\"password\" required>\n"
        "    <button type=\"submit\">Login to {{NAME}}</button>\n"
        "  </form>\n"
        "</section>";
    templates[templateCount].loc = countLines(templates[templateCount].snippet);
    templateCount++;

    templates[templateCount].id = 2;
    templates[templateCount].domain = "Web";
    templates[templateCount].title = "REST API Endpoint Handler";
    templates[templateCount].keyword = "web api rest express node endpoint backend json route http server";
    templates[templateCount].snippet =
        "// {{NAME}} REST API Endpoint (Node.js / Express)\n"
        "app.get('/api/{{NAME}}', async (req, res) => {\n"
        "  try {\n"
        "    const itemId = req.query.id;\n"
        "    const payload = {\n"
        "      module: '{{NAME}}',\n"
        "      id: itemId || 'all',\n"
        "      status: 'ok'\n"
        "    };\n"
        "    return res.status(200).json(payload);\n"
        "  } catch (err) {\n"
        "    return res.status(500).json({ error: '{{NAME}} request failed' });\n"
        "  }\n"
        "});";
    templates[templateCount].loc = countLines(templates[templateCount].snippet);
    templateCount++;

    templates[templateCount].id = 3;
    templates[templateCount].domain = "Web";
    templates[templateCount].title = "Navbar & Hero Section";
    templates[templateCount].keyword = "web html css navbar header hero landing page ui website layout";
    templates[templateCount].snippet =
        "<!-- {{NAME}} Navbar & Hero Layout -->\n"
        "<header class=\"navbar\">\n"
        "  <a class=\"brand\" href=\"#\">{{NAME}}</a>\n"
        "  <nav>\n"
        "    <a href=\"#features\">Features</a>\n"
        "    <a href=\"#pricing\">Pricing</a>\n"
        "    <a href=\"#contact\">Contact</a>\n"
        "  </nav>\n"
        "</header>\n"
        "<main class=\"hero\">\n"
        "  <h1>Welcome to {{NAME}}</h1>\n"
        "  <p>Fast, responsive, and accessible web experience.</p>\n"
        "  <button type=\"button\">Get Started</button>\n"
        "</main>";
    templates[templateCount].loc = countLines(templates[templateCount].snippet);
    templateCount++;

    // --- APP DEVELOPMENT TEMPLATES (4-6) ---
    templates[templateCount].id = 4;
    templates[templateCount].domain = "App";
    templates[templateCount].title = "Mobile Expense Screen";
    templates[templateCount].keyword = "app mobile screen ui flutter android ios expense view widget dashboard";
    templates[templateCount].snippet =
        "// {{NAME}} Mobile Screen Structure (Flutter-style)\n"
        "class {{NAME}}Screen extends StatelessWidget {\n"
        "  @override\n"
        "  Widget build(BuildContext context) {\n"
        "    return Scaffold(\n"
        "      appBar: AppBar(title: Text('{{NAME}}')),\n"
        "      body: Padding(\n"
        "        padding: EdgeInsets.all(16.0),\n"
        "        child: Column(\n"
        "          children: [\n"
        "            Text('Welcome to {{NAME}}'),\n"
        "            ElevatedButton(onPressed: () {}, child: Text('Add Entry')),\n"
        "          ],\n"
        "        ),\n"
        "      ),\n"
        "    );\n"
        "  }\n"
        "}";
    templates[templateCount].loc = countLines(templates[templateCount].snippet);
    templateCount++;

    templates[templateCount].id = 5;
    templates[templateCount].domain = "App";
    templates[templateCount].title = "Form Input Validator";
    templates[templateCount].keyword = "app mobile form validation validator input email password screen login";
    templates[templateCount].snippet =
        "// {{NAME}} Mobile Form Input Validator\n"
        "String? validate{{NAME}}Field(String? value, bool isEmail) {\n"
        "  if (value == null || value.trim().isEmpty) {\n"
        "    return '{{NAME}} field is required';\n"
        "  }\n"
        "  if (isEmail && !value.contains('@')) {\n"
        "    return 'Enter a valid email address';\n"
        "  }\n"
        "  if (!isEmail && value.trim().length < 6) {\n"
        "    return 'Minimum 6 characters required';\n"
        "  }\n"
        "  return null; // Input is valid\n"
        "}";
    templates[templateCount].loc = countLines(templates[templateCount].snippet);
    templateCount++;

    templates[templateCount].id = 6;
    templates[templateCount].domain = "App";
    templates[templateCount].title = "Dynamic State List View";
    templates[templateCount].keyword = "app mobile list listview state items scroll feed android ios widget";
    templates[templateCount].snippet =
        "// {{NAME}} State & List View Logic\n"
        "Widget build{{NAME}}List(List<String> items) {\n"
        "  if (items.isEmpty) {\n"
        "    return Center(child: Text('No {{NAME}} items yet.'));\n"
        "  }\n"
        "  return ListView.builder(\n"
        "    itemCount: items.length,\n"
        "    itemBuilder: (context, index) {\n"
        "      return ListTile(\n"
        "        leading: Icon(Icons.check_circle_outline),\n"
        "        title: Text(items[index]),\n"
        "        subtitle: Text('{{NAME}} Item #' + (index + 1).toString()),\n"
        "      );\n"
        "    },\n"
        "  );\n"
        "}";
    templates[templateCount].loc = countLines(templates[templateCount].snippet);
    templateCount++;

    // --- GAME DEVELOPMENT TEMPLATES (7-9) ---
    templates[templateCount].id = 7;
    templates[templateCount].domain = "Game";
    templates[templateCount].title = "2D Player Game Loop";
    templates[templateCount].keyword = "game 2d loop update render frame player fps tick engine movement";
    templates[templateCount].snippet =
        "// {{NAME}} 2D Main Game Loop\n"
        "void run{{NAME}}GameLoop() {\n"
        "  bool isRunning = true;\n"
        "  double playerX = 100.0, playerY = 100.0;\n"
        "  int frameCount = 0;\n"
        "  while (isRunning) {\n"
        "    // 1. Handle Input\n"
        "    // 2. Update {{NAME}} Physics & Position\n"
        "    playerX += 1.5;\n"
        "    // 3. Render Scene\n"
        "    frameCount++;\n"
        "    if (frameCount >= 60) isRunning = false;\n"
        "  }\n"
        "}";
    templates[templateCount].loc = countLines(templates[templateCount].snippet);
    templateCount++;

    templates[templateCount].id = 8;
    templates[templateCount].domain = "Game";
    templates[templateCount].title = "AABB Collision Checker";
    templates[templateCount].keyword = "game collision aabb hitbox box overlap physics 2d player enemy";
    templates[templateCount].snippet =
        "// {{NAME}} AABB Bounding-Box Collision Checker\n"
        "bool check{{NAME}}Collision(float ax, float ay, float aw, float ah,\n"
        "                          float bx, float by, float bw, float bh) {\n"
        "  bool overlapX = (ax < bx + bw) && (ax + aw > bx);\n"
        "  bool overlapY = (ay < by + bh) && (ay + ah > by);\n"
        "  if (overlapX && overlapY) {\n"
        "    return true; // {{NAME}} objects collided\n"
        "  }\n"
        "  return false;\n"
        "}";
    templates[templateCount].loc = countLines(templates[templateCount].snippet);
    templateCount++;

    templates[templateCount].id = 9;
    templates[templateCount].domain = "Game";
    templates[templateCount].title = "Player Health & Score System";
    templates[templateCount].keyword = "game health score hp damage lives hud player points level";
    templates[templateCount].snippet =
        "// {{NAME}} Player Health & Score System\n"
        "void update{{NAME}}Stats(int &health, int &score, int damage, int bonus) {\n"
        "  health -= damage;\n"
        "  if (health < 0) health = 0;\n"
        "  if (health > 0) {\n"
        "    score += bonus;\n"
        "  }\n"
        "  cout << \"{{NAME}} | HP: \" << health << \" | Score: \" << score << endl;\n"
        "  if (health == 0) {\n"
        "    cout << \"GAME OVER\" << endl;\n"
        "  }\n"
        "}";
    templates[templateCount].loc = countLines(templates[templateCount].snippet);
    templateCount++;
}

// ============================================================================
// OPENROUTER LLM INTEGRATION (Runtime API key + curl.exe + JSON helpers)
// ============================================================================

// Prompts for OpenRouter API key & model at startup or from Menu Option 6.
// Checks OPENROUTER_API_KEY environment variable first on startup.
void configureOpenRouter(LLMConfig &llm, bool isStartup) {
    cout << "\n";
    printHeading("OPENROUTER API CONFIGURATION", CLR_BRIGHT_YELLOW);

    if (isStartup) {
        const char *envKey = getenv("OPENROUTER_API_KEY");
        if (envKey != nullptr) {
            string candidate = trimString(string(envKey));
            if (!candidate.empty()) {
                llm.apiKey = candidate;
                llm.enabled = true;
                cout << clr(CLR_BRIGHT_GREEN) << "  [OK] Loaded OPENROUTER_API_KEY from environment."
                     << clr(CLR_RESET) << "\n";
                cout << "  Model: " << clr(CLR_BRIGHT_CYAN) << llm.model << clr(CLR_RESET)
                     << " (change anytime via Menu Option 6).\n";
                cout << clr(CLR_YELLOW);
                printDivider('-', TABLE_WIDTH);
                cout << clr(CLR_RESET);
                return;
            }
        }
    }

    if (isStartup) {
        cout << "  Paste your OpenRouter API key (sk-or-...) to enable LIVE LLM agents.\n";
        cout << "  Press Enter to skip and use Offline Template Mode.\n";
    } else {
        cout << "  Current status: "
             << (llm.enabled ? clr(CLR_BRIGHT_GREEN) + "LIVE (" + llm.model + ")"
                             : clr(CLR_BRIGHT_YELLOW) + "Offline")
             << clr(CLR_RESET) << "\n";
        cout << "  Paste a new OpenRouter API key (sk-or-...), or press Enter to disable:\n";
    }

    cout << clr(CLR_BRIGHT_YELLOW) << "  OpenRouter API Key: " << clr(CLR_RESET);
    string keyInput = "";
    getline(cin, keyInput);
    keyInput = trimString(keyInput);

    if (keyInput.empty()) {
        llm.apiKey = "";
        llm.enabled = false;
        cout << clr(CLR_BRIGHT_YELLOW) << "  [Info] Running in Offline Template Mode."
             << clr(CLR_RESET) << "\n";
        cout << clr(CLR_YELLOW);
        printDivider('-', TABLE_WIDTH);
        cout << clr(CLR_RESET);
        return;
    }

    llm.apiKey = keyInput;
    llm.enabled = true;

    cout << clr(CLR_BRIGHT_YELLOW) << "  Model slug (Enter for default \"" << llm.model << "\"): "
         << clr(CLR_RESET);
    string modelInput = "";
    getline(cin, modelInput);
    modelInput = trimString(modelInput);
    if (!modelInput.empty()) {
        llm.model = modelInput;
    }

    cout << clr(CLR_BRIGHT_GREEN) << "  [OK] OpenRouter LIVE mode enabled using model: "
         << clr(CLR_BRIGHT_CYAN) << llm.model << clr(CLR_RESET) << "\n";
    cout << clr(CLR_YELLOW);
    printDivider('-', TABLE_WIDTH);
    cout << clr(CLR_RESET);
}

// Escapes special characters so a C++ string is valid inside a JSON string literal
string escapeJsonString(const string &text) {
    string out = "";
    for (int i = 0; i < (int)text.length(); i++) {
        unsigned char c = static_cast<unsigned char>(text[i]);
        switch (c) {
            case '\"': out += "\\\""; break;
            case '\\': out += "\\\\"; break;
            case '\b': out += "\\b"; break;
            case '\f': out += "\\f"; break;
            case '\n': out += "\\n"; break;
            case '\r': out += "\\r"; break;
            case '\t': out += "\\t"; break;
            default:
                if (c < 0x20) {
                    out += ' ';
                } else {
                    out += static_cast<char>(c);
                }
                break;
        }
    }
    return out;
}

// Extracts the string value for a given JSON key starting from startPos.
// Handles standard JSON escapes (\n, \r, \t, \", \\, \/, and \uXXXX).
bool extractJsonStringValue(const string &json, const string &key,
                            size_t startPos, string &outValue, size_t &outEnd) {
    string needle = "\"" + key + "\"";
    size_t pos = json.find(needle, startPos);
    if (pos == string::npos) {
        return false;
    }

    pos += needle.length();
    while (pos < json.length() && isspace(static_cast<unsigned char>(json[pos]))) {
        pos++;
    }
    if (pos >= json.length() || json[pos] != ':') {
        return false;
    }
    pos++;
    while (pos < json.length() && isspace(static_cast<unsigned char>(json[pos]))) {
        pos++;
    }
    if (pos >= json.length() || json[pos] != '\"') {
        return false;
    }
    pos++; // Skip opening quote

    string value = "";
    while (pos < json.length()) {
        char ch = json[pos++];
        if (ch == '\"') {
            outValue = value;
            outEnd = pos;
            return true;
        }
        if (ch == '\\' && pos < json.length()) {
            char esc = json[pos++];
            switch (esc) {
                case '\"': value += '\"'; break;
                case '\\': value += '\\'; break;
                case '/':  value += '/'; break;
                case 'b':  value += '\b'; break;
                case 'f':  value += '\f'; break;
                case 'n':  value += '\n'; break;
                case 'r':  value += '\r'; break;
                case 't':  value += '\t'; break;
                case 'u':
                    if (pos + 4 <= json.length()) {
                        string hex = json.substr(pos, 4);
                        unsigned int code = 0;
                        bool validHex = true;
                        for (int h = 0; h < 4; h++) {
                            char hc = static_cast<char>(tolower(static_cast<unsigned char>(hex[h])));
                            code *= 16;
                            if (hc >= '0' && hc <= '9') {
                                code += static_cast<unsigned int>(hc - '0');
                            } else if (hc >= 'a' && hc <= 'f') {
                                code += static_cast<unsigned int>(10 + hc - 'a');
                            } else {
                                validHex = false;
                                break;
                            }
                        }
                        if (validHex && code >= 0x20 && code <= 0x7E) {
                            value += static_cast<char>(code);
                        } else if (validHex && code == 0x0A) {
                            value += '\n';
                        } else {
                            value += '?';
                        }
                        pos += 4;
                    }
                    break;
                default:
                    value += esc;
                    break;
            }
        } else {
            value += ch;
        }
    }

    return false;
}

// Parses OpenRouter's OpenAI-compatible chat completions JSON response
bool extractOpenRouterReply(const string &json, string &replyText, string &errorMsg) {
    size_t errorObjPos = json.find("\"error\"");
    if (errorObjPos != string::npos) {
        size_t endPos = 0;
        string msg = "";
        if (extractJsonStringValue(json, "message", errorObjPos, msg, endPos)) {
            errorMsg = msg;
            return false;
        }
    }

    size_t choicesPos = json.find("\"choices\"");
    if (choicesPos == string::npos) {
        errorMsg = "Unexpected response from OpenRouter (no choices returned).";
        return false;
    }

    size_t messagePos = json.find("\"message\"", choicesPos);
    if (messagePos == string::npos) {
        errorMsg = "Unexpected response from OpenRouter (no message returned).";
        return false;
    }

    size_t endPos = 0;
    if (extractJsonStringValue(json, "content", messagePos, replyText, endPos)) {
        return true;
    }

    errorMsg = "Could not extract assistant content from OpenRouter response.";
    return false;
}

// Sends a chat completion request to OpenRouter using built-in curl.exe and temp files.
// Keeps the API key and prompt out of the shell command line for safety.
bool callOpenRouterLLM(const LLMConfig &llm, const string &systemPrompt,
                       const string &userPrompt, string &replyText, string &errorMsg) {
    if (!llm.enabled || llm.apiKey.empty()) {
        errorMsg = "OpenRouter API key is not configured.";
        return false;
    }

    const string headerFile = "_or_headers.txt";
    const string requestFile = "_or_request.json";
    const string responseFile = "_or_response.json";

    // Write Authorization header to a temporary file
    ofstream hf(headerFile.c_str());
    if (!hf.is_open()) {
        errorMsg = "Failed to create temporary header file.";
        return false;
    }
    hf << "Authorization: Bearer " << llm.apiKey << "\n";
    hf << "X-Title: AI Coding Assistant C++ Console\n";
    hf.close();

    // Write JSON request payload to a temporary file
    string payload =
        "{\n"
        "  \"model\": \"" + escapeJsonString(llm.model) + "\",\n"
        "  \"messages\": [\n"
        "    {\"role\": \"system\", \"content\": \"" + escapeJsonString(systemPrompt) + "\"},\n"
        "    {\"role\": \"user\", \"content\": \"" + escapeJsonString(userPrompt) + "\"}\n"
        "  ]\n"
        "}\n";

    ofstream rf(requestFile.c_str());
    if (!rf.is_open()) {
        remove(headerFile.c_str());
        errorMsg = "Failed to create temporary request JSON file.";
        return false;
    }
    rf << payload;
    rf.close();

    // Call OpenRouter HTTPS endpoint via Windows built-in curl.exe
    string cmd =
        "curl.exe -sS --max-time 60 "
        "https://openrouter.ai/api/v1/chat/completions "
        "-H \"Content-Type: application/json\" "
        "-H @" + headerFile + " "
        "-d @" + requestFile + " "
        "-o " + responseFile;

    int exitCode = system(cmd.c_str());

    // Immediately remove sensitive temp files
    remove(headerFile.c_str());
    remove(requestFile.c_str());

    if (exitCode != 0) {
        remove(responseFile.c_str());
        errorMsg = "Network call via curl.exe failed (exit code " + to_string(exitCode) + ").";
        return false;
    }

    // Read response JSON
    ifstream resp(responseFile.c_str());
    if (!resp.is_open()) {
        errorMsg = "Could not open OpenRouter response file.";
        return false;
    }
    string jsonBody = "";
    string line = "";
    while (getline(resp, line)) {
        jsonBody += line + "\n";
    }
    resp.close();
    remove(responseFile.c_str());

    if (trimString(jsonBody).empty()) {
        errorMsg = "OpenRouter returned an empty response.";
        return false;
    }

    return extractOpenRouterReply(jsonBody, replyText, errorMsg);
}

// Step 1 of real LLM handoff: asks OpenRouter to classify the prompt as WEB, APP, or GAME.
string routePromptWithLLM(const LLMConfig &llm, const string &userPrompt, bool &usedLLM) {
    usedLLM = false;
    if (!llm.enabled) {
        return "";
    }

    string routerSystemPrompt =
        "You are an orchestrator routing agent for a coding assistant. "
        "Classify the user's request into exactly ONE domain: WEB, APP, or GAME. "
        "WEB = websites, HTML, CSS, JavaScript, React, Node.js, REST APIs, backend. "
        "APP = mobile apps, Android, iOS, Flutter, Kotlin, Swift, mobile UI/forms. "
        "GAME = video games, 2D/3D, Unity, Godot, physics, collision, player, score. "
        "Reply with ONLY one uppercase word: WEB, APP, or GAME.";

    string reply = "";
    string errorMsg = "";
    cout << "\n  [Orchestrator] Calling OpenRouter (" << llm.model << ") to route request...\n";
    if (!callOpenRouterLLM(llm, routerSystemPrompt, userPrompt, reply, errorMsg)) {
        cout << "  [Warning] Live routing failed: " << errorMsg << "\n";
        cout << "  [Fallback] Using offline keyword scoring.\n";
        return "";
    }

    string upper = "";
    for (int i = 0; i < (int)reply.length(); i++) {
        upper += static_cast<char>(toupper(static_cast<unsigned char>(reply[i])));
    }

    if (upper.find("GAME") != string::npos) {
        usedLLM = true;
        return "Game";
    }
    if (upper.find("APP") != string::npos) {
        usedLLM = true;
        return "App";
    }
    if (upper.find("WEB") != string::npos) {
        usedLLM = true;
        return "Web";
    }

    cout << "  [Warning] Unexpected router reply (\"" << truncateText(trimString(reply), 30)
         << "\"). Falling back to keyword scoring.\n";
    return "";
}

// ============================================================================
// ORCHESTRATOR AGENT (Analyzes prompt, computes confidence, routes to agent)
// ============================================================================
void runOrchestrator(CodeTemplate templates[], int templateCount,
                     SessionLog logs[], int &logCount, const LLMConfig &llm) {
    cout << "\n";
    printHeading("ORCHESTRATOR AGENT", CLR_BRIGHT_YELLOW,
                 "Prompt Analysis & Multi-Agent Auto-Routing");

    string rawPrompt = readNonEmptyLine("Describe what you want to build: ");
    string lowerPrompt = toLowerCase(rawPrompt);

    // Step 1: Try real LLM routing if OpenRouter API key is active
    bool routedByLLM = false;
    string llmDomain = routePromptWithLLM(llm, rawPrompt, routedByLLM);

    // Baseline domain keyword banks for quick intent detection (and fallback)
    string webBaseKeys = "web website html css javascript js react api rest endpoint backend frontend login navbar server";
    string appBaseKeys = "app mobile android ios flutter kotlin swift screen widget listview validator form notification";
    string gameBaseKeys = "game 2d 3d player enemy score health hp collision hitbox loop unity godot physics sprite level";

    int webScore = countKeywordHits(lowerPrompt, webBaseKeys);
    int appScore = countKeywordHits(lowerPrompt, appBaseKeys);
    int gameScore = countKeywordHits(lowerPrompt, gameBaseKeys);

    // Also scan every template's keywords in the library for extra precision
    for (int i = 0; i < templateCount; i++) {
        int hits = countKeywordHits(lowerPrompt, toLowerCase(templates[i].keyword));
        if (templates[i].domain == "Web") {
            webScore += hits;
        } else if (templates[i].domain == "App") {
            appScore += hits;
        } else if (templates[i].domain == "Game") {
            gameScore += hits;
        }
    }

    // Sequential arithmetic to determine winning domain and confidence %
    int totalScore = webScore + appScore + gameScore;
    int recommendedChoice = 1;
    string winningDomain = "Web";
    string winningAgent = "Web Specialist";
    int winningScore = webScore;

    if (appScore > winningScore) {
        recommendedChoice = 2;
        winningDomain = "App";
        winningAgent = "App Specialist";
        winningScore = appScore;
    }
    if (gameScore > winningScore) {
        recommendedChoice = 3;
        winningDomain = "Game";
        winningAgent = "Game Specialist";
        winningScore = gameScore;
    }

    double confidence = 33.33; // Default equal-split fallback when 0 keywords match
    if (totalScore > 0) {
        confidence = (static_cast<double>(winningScore) / static_cast<double>(totalScore)) * 100.0;
    }

    // Override recommendation with the real LLM router decision when available
    if (routedByLLM) {
        winningDomain = llmDomain;
        if (llmDomain == "Web") {
            recommendedChoice = 1;
            winningAgent = "Web Specialist";
        } else if (llmDomain == "App") {
            recommendedChoice = 2;
            winningAgent = "App Specialist";
        } else {
            recommendedChoice = 3;
            winningAgent = "Game Specialist";
        }
        confidence = 95.0; // Live LLM routing decision
    }

    // Display Orchestrator analysis table using <iomanip>
    cout << "\n";
    printDivider('-', TABLE_WIDTH);
    cout << "  ORCHESTRATOR ANALYSIS REPORT"
         << (routedByLLM ? " [Routed by LIVE OpenRouter LLM]" : " [Offline Keyword Scoring]") << "\n";
    printDivider('-', TABLE_WIDTH);
    cout << left
         << setw(14) << "Web Score"
         << setw(14) << "App Score"
         << setw(14) << "Game Score"
         << setw(22) << "Winning Specialist"
         << setw(14) << "Confidence" << "\n";
    printDivider('-', TABLE_WIDTH);
    cout << left
         << setw(14) << webScore
         << setw(14) << appScore
         << setw(14) << gameScore
         << setw(22) << winningAgent
         << fixed << setprecision(1) << confidence << "%\n";
    printDivider('-', TABLE_WIDTH);

    if (!routedByLLM && totalScore == 0) {
        cout << "  [Note] No strong domain keywords detected. Defaulting recommendation to Web Specialist.\n";
    }

    // Option to accept recommendation or manually override
    cout << "  1. Accept handoff to " << winningAgent << "\n";
    cout << "  2. Override and choose specialist manually (Web / App / Game)\n";
    int routeOption = readIntInRange("Select routing option (1-2): ", 1, 2);

    int finalChoice = recommendedChoice;
    string finalAgent = winningAgent;
    double loggedConfidence = confidence;

    if (routeOption == 2) {
        cout << "\n  Manual Override:\n";
        cout << "    1. Web Specialist\n";
        cout << "    2. App Specialist\n";
        cout << "    3. Game Specialist\n";
        finalChoice = readIntInRange("Choose specialist (1-3): ", 1, 3);
        loggedConfidence = 100.0; // User explicitly selected the specialist
    }

    int generatedLoc = 0;
    switch (finalChoice) {
        case 1:
            finalAgent = "Web Specialist";
            generatedLoc = webSpecialistAgent(templates, templateCount, rawPrompt, llm);
            break;
        case 2:
            finalAgent = "App Specialist";
            generatedLoc = appSpecialistAgent(templates, templateCount, rawPrompt, llm);
            break;
        case 3:
            finalAgent = "Game Specialist";
            generatedLoc = gameSpecialistAgent(templates, templateCount, rawPrompt, llm);
            break;
        default:
            break;
    }

    if (generatedLoc > 0) {
        recordSessionLog(logs, logCount, rawPrompt, finalAgent, loggedConfidence, generatedLoc);
        cout << "  [Logged] Query saved to session history (" << logCount << "/" << MAX_LOGS << ").\n";
    }
}

// ============================================================================
// SPECIALIST AGENTS (Live OpenRouter LLM + offline template fallback)
// ============================================================================
int runSpecialistWorkflow(CodeTemplate templates[], int templateCount,
                          string domain, string agentName, string userPrompt,
                          const LLMConfig &llm) {
    string lowerPrompt = toLowerCase(userPrompt);

    cout << "\n";
    printHeading("HANDOFF -> " + agentName, getDomainColor(domain),
                 "Active Domain: " + domain);

    // Step 2 of real LLM handoff: let the specialist agent answer via OpenRouter
    if (llm.enabled) {
        cout << "  1. Answer with LIVE " << agentName << " (OpenRouter: " << llm.model << ")\n";
        cout << "  2. Use Offline Starter Template Library\n";
        int modeChoice = readIntInRange("Choose response mode (1-2): ", 1, 2);

        if (modeChoice == 1) {
            string specialistPrompt = "";
            if (domain == "Web") {
                specialistPrompt =
                    "You are the Web Specialist Agent (Senior Full-Stack Web Developer: "
                    "HTML, CSS, JavaScript, React, Node.js, REST APIs). "
                    "Answer the user's request clearly with clean, ready-to-use code "
                    "and a concise explanation.";
            } else if (domain == "App") {
                specialistPrompt =
                    "You are the App Specialist Agent (Senior Mobile App Developer: "
                    "Flutter, Android/Kotlin, iOS/Swift, UI & state management). "
                    "Answer the user's request clearly with clean, ready-to-use code "
                    "and a concise explanation.";
            } else {
                specialistPrompt =
                    "You are the Game Specialist Agent (Senior Game Developer: "
                    "C++, Unity, Godot, game loops, physics, collision, scoring). "
                    "Answer the user's request clearly with clean, ready-to-use code "
                    "and a concise explanation.";
            }

            cout << "\n  [" << agentName << "] Generating answer via OpenRouter...\n";
            string replyText = "";
            string errorMsg = "";
            if (callOpenRouterLLM(llm, specialistPrompt, userPrompt, replyText, errorMsg)) {
                int generatedLoc = countLines(replyText);
                cout << "\n";
                cout << "  Generated by : " << agentName << " (LIVE OpenRouter LLM)\n";
                cout << "  Model        : " << llm.model << "\n";
                cout << "  Total Lines  : " << generatedLoc << " lines\n";
                printCodeWithLineNumbers(replyText);
                return generatedLoc;
            } else {
                cout << "  [Error] OpenRouter request failed: " << errorMsg << "\n";
                cout << "  [Fallback] Switching to Offline Template Library...\n\n";
            }
        }
    }

    // List all templates belonging to this domain and display keyword match count
    cout << left
         << setw(6) << "ID"
         << setw(30) << "Template Title"
         << setw(10) << "LOC"
         << setw(12) << "Match Hits"
         << "Keywords\n";
    printDivider('-', TABLE_WIDTH);

    int availableCount = 0;
    for (int i = 0; i < templateCount; i++) {
        if (templates[i].domain == domain) {
            int hits = countKeywordHits(lowerPrompt, toLowerCase(templates[i].keyword));
            cout << left
                 << setw(6) << templates[i].id
                 << setw(30) << truncateText(templates[i].title, 28)
                 << setw(10) << templates[i].loc
                 << setw(12) << hits
                 << truncateText(templates[i].keyword, 20) << "\n";
            availableCount++;
        }
    }
    printDivider('-', TABLE_WIDTH);

    if (availableCount == 0) {
        cout << "  No templates available for domain '" << domain << "'.\n";
        return 0;
    }

    // Validate that user picks a real template ID belonging to this specialist's domain
    int selectedIndex = -1;
    while (selectedIndex == -1) {
        int chosenId = readIntInRange("Enter Template ID to customize (0 to cancel): ", 0, 9999);
        if (chosenId == 0) {
            cout << "  Operation cancelled.\n";
            return 0;
        }
        int idx = findTemplateIndexById(templates, templateCount, chosenId);
        if (idx == -1) {
            cout << "  [Error] Template ID " << chosenId << " does not exist.\n";
        } else if (templates[idx].domain != domain) {
            cout << "  [Error] Template ID " << chosenId << " belongs to '"
                 << templates[idx].domain << "', not '" << domain << "'.\n";
        } else {
            selectedIndex = idx;
        }
    }

    string customName = readNonEmptyLine("Enter custom module/screen/entity name (replaces {{NAME}}): ");
    string generatedCode = replacePlaceholder(templates[selectedIndex].snippet, "{{NAME}}", customName);
    int generatedLoc = countLines(generatedCode);

    cout << "\n";
    cout << "  Generated by : " << agentName << " (Offline Template)\n";
    cout << "  Template     : " << templates[selectedIndex].title
         << " (ID " << templates[selectedIndex].id << ")\n";
    cout << "  Custom Name  : " << customName << "\n";
    cout << "  Total LOC    : " << generatedLoc << " lines\n";
    printCodeWithLineNumbers(generatedCode);

    return generatedLoc;
}

int webSpecialistAgent(CodeTemplate templates[], int templateCount,
                       string userPrompt, const LLMConfig &llm) {
    return runSpecialistWorkflow(templates, templateCount, "Web", "Web Specialist", userPrompt, llm);
}

int appSpecialistAgent(CodeTemplate templates[], int templateCount,
                       string userPrompt, const LLMConfig &llm) {
    return runSpecialistWorkflow(templates, templateCount, "App", "App Specialist", userPrompt, llm);
}

int gameSpecialistAgent(CodeTemplate templates[], int templateCount,
                        string userPrompt, const LLMConfig &llm) {
    return runSpecialistWorkflow(templates, templateCount, "Game", "Game Specialist", userPrompt, llm);
}

// Menu Option 2: Bypass Orchestrator and talk directly to a Specialist Agent
void directSpecialistConsult(CodeTemplate templates[], int templateCount,
                             SessionLog logs[], int &logCount, const LLMConfig &llm) {
    cout << "\n";
    printHeading("DIRECT SPECIALIST CONSULTATION", CLR_BRIGHT_CYAN);
    cout << "  " << clr(CLR_BRIGHT_CYAN) << "1. Web Specialist" << clr(CLR_RESET)
         << "  (HTML / CSS / JS / REST API)\n";
    cout << "  " << clr(CLR_BRIGHT_GREEN) << "2. App Specialist" << clr(CLR_RESET)
         << "  (Mobile UI / Validation / List State)\n";
    cout << "  " << clr(CLR_BRIGHT_MAGENTA) << "3. Game Specialist" << clr(CLR_RESET)
         << " (Game Loop / Collision / Health & Score)\n";
    cout << "  " << clr(CLR_BRIGHT_RED) << "0. Back to Main Menu" << clr(CLR_RESET) << "\n";
    cout << clr(CLR_CYAN);
    printDivider('-', TABLE_WIDTH);
    cout << clr(CLR_RESET);

    int pick = readIntInRange("Select specialist (0-3): ", 0, 3);
    if (pick == 0) {
        return;
    }

    string userPrompt = readNonEmptyLine("Enter your coding question or prompt: ");
    string agentName = "";
    int generatedLoc = 0;

    switch (pick) {
        case 1:
            agentName = "Web Specialist";
            generatedLoc = webSpecialistAgent(templates, templateCount, userPrompt, llm);
            break;
        case 2:
            agentName = "App Specialist";
            generatedLoc = appSpecialistAgent(templates, templateCount, userPrompt, llm);
            break;
        case 3:
            agentName = "Game Specialist";
            generatedLoc = gameSpecialistAgent(templates, templateCount, userPrompt, llm);
            break;
        default:
            break;
    }

    if (generatedLoc > 0) {
        recordSessionLog(logs, logCount, userPrompt, agentName, 100.0, generatedLoc);
        cout << "  [Logged] Direct consultation saved (" << logCount << "/" << MAX_LOGS << ").\n";
    }
}

// ============================================================================
// MENU OPTION 3: BROWSE OR SEARCH TEMPLATE LIBRARY
// ============================================================================
void searchOrBrowseTemplates(const CodeTemplate templates[], int templateCount) {
    cout << "\n";
    printHeading("CODE TEMPLATE LIBRARY BROWSER", CLR_BRIGHT_BLUE);
    cout << "  1. View All Templates\n";
    cout << "  2. Filter by Domain (Web / App / Game)\n";
    cout << "  3. Search by Keyword\n";
    cout << "  4. Search by Template ID & Preview Snippet\n";
    cout << "  0. Back to Main Menu\n";
    printDivider('-', TABLE_WIDTH);

    int subChoice = readIntInRange("Choose an option (0-4): ", 0, 4);
    if (subChoice == 0) {
        return;
    }

    if (subChoice == 1) {
        cout << "\n";
        printDivider('-', TABLE_WIDTH);
        cout << left
             << setw(6) << "ID"
             << setw(9) << "Domain"
             << setw(31) << "Title"
             << setw(7) << "LOC"
             << "Keywords\n";
        printDivider('-', TABLE_WIDTH);

        for (int i = 0; i < templateCount; i++) {
            cout << left
                 << setw(6) << templates[i].id
                 << setw(9) << templates[i].domain
                 << setw(31) << truncateText(templates[i].title, 29)
                 << setw(7) << templates[i].loc
                 << truncateText(templates[i].keyword, 24) << "\n";
        }
        printDivider('-', TABLE_WIDTH);
        cout << "  Total templates shown: " << templateCount << "\n";
    } else if (subChoice == 2) {
        cout << "  Domains: 1 = Web | 2 = App | 3 = Game\n";
        int d = readIntInRange("Select domain (1-3): ", 1, 3);
        string domain = (d == 1) ? "Web" : (d == 2 ? "App" : "Game");
        int found = 0;

        cout << "\n";
        printDivider('-', TABLE_WIDTH);
        cout << "  FILTERED DOMAIN: " << domain << "\n";
        printDivider('-', TABLE_WIDTH);
        cout << left
             << setw(6) << "ID"
             << setw(32) << "Title"
             << setw(7) << "LOC"
             << "Keywords\n";
        printDivider('-', TABLE_WIDTH);

        for (int i = 0; i < templateCount; i++) {
            if (templates[i].domain == domain) {
                cout << left
                     << setw(6) << templates[i].id
                     << setw(32) << truncateText(templates[i].title, 30)
                     << setw(7) << templates[i].loc
                     << truncateText(templates[i].keyword, 32) << "\n";
                found++;
            }
        }
        printDivider('-', TABLE_WIDTH);
        cout << "  Matches found: " << found << "\n";
    } else if (subChoice == 3) {
        string query = toLowerCase(readNonEmptyLine("Enter search keyword: "));
        int found = 0;

        cout << "\n";
        printDivider('-', TABLE_WIDTH);
        cout << left
             << setw(6) << "ID"
             << setw(9) << "Domain"
             << setw(31) << "Title"
             << setw(7) << "LOC"
             << "Keywords\n";
        printDivider('-', TABLE_WIDTH);

        for (int i = 0; i < templateCount; i++) {
            string lowerTitle = toLowerCase(templates[i].title);
            string lowerKeys = toLowerCase(templates[i].keyword);
            if (lowerTitle.find(query) != string::npos || lowerKeys.find(query) != string::npos) {
                cout << left
                     << setw(6) << templates[i].id
                     << setw(9) << templates[i].domain
                     << setw(31) << truncateText(templates[i].title, 29)
                     << setw(7) << templates[i].loc
                     << truncateText(templates[i].keyword, 24) << "\n";
                found++;
            }
        }
        printDivider('-', TABLE_WIDTH);
        if (found == 0) {
            cout << "  No templates matched keyword \"" << query << "\".\n";
        } else {
            cout << "  Matches found: " << found << "\n";
        }
    } else if (subChoice == 4) {
        int id = readIntInRange("Enter Template ID to preview: ", 1, 9999);
        int idx = findTemplateIndexById(templates, templateCount, id);
        if (idx == -1) {
            cout << "  [Error] No template found with ID " << id << ".\n";
            return;
        }
        cout << "\n";
        cout << "  ID       : " << templates[idx].id << "\n";
        cout << "  Domain   : " << templates[idx].domain << "\n";
        cout << "  Title    : " << templates[idx].title << "\n";
        cout << "  Keywords : " << templates[idx].keyword << "\n";
        cout << "  LOC      : " << templates[idx].loc << "\n";
        printCodeWithLineNumbers(templates[idx].snippet);
    }
}

// ============================================================================
// MENU OPTION 4: ADD CUSTOM CODE TEMPLATE
// ============================================================================
void addCustomTemplate(CodeTemplate templates[], int &templateCount) {
    cout << "\n";
    printHeading("ADD CUSTOM CODE TEMPLATE", CLR_BRIGHT_GREEN);

    if (templateCount >= MAX_TEMPLATES) {
        cout << "  [Error] Template library is full (MAX_TEMPLATES = "
             << MAX_TEMPLATES << "). Cannot add more templates.\n";
        return;
    }

    cout << "  Select Domain: 1 = Web | 2 = App | 3 = Game\n";
    int d = readIntInRange("Domain choice (1-3): ", 1, 3);
    string domain = (d == 1) ? "Web" : (d == 2 ? "App" : "Game");

    string title = readNonEmptyLine("Enter template title: ");
    string keywords = toLowerCase(readNonEmptyLine("Enter space-separated trigger keywords: "));

    cout << "Enter multi-line code snippet (use {{NAME}} as placeholder).\n";
    cout << "Type END on a new line when finished:\n";

    string snippet = "";
    string line = "";
    int lineCount = 0;

    while (true) {
        getline(cin, line);
        if (trimString(line) == "END") {
            break;
        }
        if (lineCount > 0) {
            snippet += "\n";
        }
        snippet += line;
        lineCount++;
    }

    if (lineCount == 0 || trimString(snippet).empty()) {
        cout << "  [Error] Snippet cannot be empty. Custom template was not added.\n";
        return;
    }

    int nextId = (templateCount == 0) ? 1 : (templates[templateCount - 1].id + 1);
    templates[templateCount].id = nextId;
    templates[templateCount].domain = domain;
    templates[templateCount].title = title;
    templates[templateCount].keyword = keywords;
    templates[templateCount].snippet = snippet;
    templates[templateCount].loc = countLines(snippet);
    templateCount++;

    cout << "\n  [Success] Added template #" << nextId << " (" << title
         << ") to '" << domain << "' with " << templates[templateCount - 1].loc
         << " LOC. Library: " << templateCount << "/" << MAX_TEMPLATES << ".\n";
}

// ============================================================================
// MENU OPTION 5: SESSION HISTORY & PRODUCTIVITY ANALYTICS
// ============================================================================
void showSessionReport(const SessionLog logs[], int logCount) {
    cout << "\n";
    printHeading("SESSION HISTORY & ANALYTICS REPORT", CLR_BRIGHT_MAGENTA);

    if (logCount == 0) {
        cout << "  No queries recorded yet in this session.\n";
        cout << "  Use Option 1 (Orchestrator) or Option 2 (Direct Specialist) to generate code.\n";
        printDivider('=', TABLE_WIDTH);
        return;
    }

    cout << left
         << setw(5) << "ID"
         << setw(28) << "Prompt"
         << setw(18) << "Assigned Agent"
         << setw(13) << "Match %"
         << "LOC\n";
    printDivider('-', TABLE_WIDTH);

    int totalLoc = 0;
    int webCount = 0;
    int appCount = 0;
    int gameCount = 0;
    int maxLocIndex = 0;

    for (int i = 0; i < logCount; i++) {
        cout << left
             << setw(5) << logs[i].queryId
             << setw(28) << truncateText(logs[i].prompt, 26)
             << setw(18) << logs[i].assignedAgent
             << fixed << setprecision(1) << setw(12) << logs[i].matchPercent << " "
             << logs[i].generatedLoc << "\n";

        totalLoc += logs[i].generatedLoc;

        if (logs[i].assignedAgent == "Web Specialist") {
            webCount++;
        } else if (logs[i].assignedAgent == "App Specialist") {
            appCount++;
        } else if (logs[i].assignedAgent == "Game Specialist") {
            gameCount++;
        }

        if (logs[i].generatedLoc > logs[maxLocIndex].generatedLoc) {
            maxLocIndex = i;
        }
    }

    printDivider('-', TABLE_WIDTH);

    // Sequential productivity calculations
    double webPct = (static_cast<double>(webCount) / static_cast<double>(logCount)) * 100.0;
    double appPct = (static_cast<double>(appCount) / static_cast<double>(logCount)) * 100.0;
    double gamePct = (static_cast<double>(gameCount) / static_cast<double>(logCount)) * 100.0;
    double minutesSaved = totalLoc * 0.45;

    cout << "  Total Tasks Handled          : " << logCount << "\n";
    cout << "  Total Lines of Code (LOC)    : " << totalLoc << " lines\n";
    cout << fixed << setprecision(1);
    cout << "  Usage Breakdown              : Web " << webPct << "% (" << webCount << ")"
         << " | App " << appPct << "% (" << appCount << ")"
         << " | Game " << gamePct << "% (" << gameCount << ")\n";
    cout << "  Highest-LOC Query            : #" << logs[maxLocIndex].queryId
         << " \"" << truncateText(logs[maxLocIndex].prompt, 30) << "\" ("
         << logs[maxLocIndex].generatedLoc << " LOC, "
         << logs[maxLocIndex].assignedAgent << ")\n";
    cout << "  Estimated Dev Minutes Saved  : " << minutesSaved << " minutes\n";
    printDivider('=', TABLE_WIDTH);
}
