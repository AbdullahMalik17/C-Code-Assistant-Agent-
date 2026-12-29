// ============================================================================
// Project Title : AI Coding Assistant: Multi-Agent Developer Helper Console
// Course        : BSCS - 1st Semester, Programming Fundamentals (PF)
// Students Details 
// 1. Name : Muhammad Abdullah Athar                            Roll Number : F26BDATS1M02071
// 2. Name : Aiman Fatima                                       Roll Number : F26BDATS1M02031
// Headers Files : <iostream>, <string>, <iomanip>, <cctype>,
//                  <cstdlib>, <fstream>, <cstdio> (for live LLM API calls),
//                  <windows.h> (for Windows Console colors & UTF-8 headings)
// 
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
const int MAX_CHAT_HISTORY = 20;
const int TABLE_WIDTH = 68;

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
    string assignedAgent; // "Web Specialist", "App Specialist", "Game Specialist", or "General Specialist"
    double matchPercent;  // Confidence score (0.0 to 100.0)
    int generatedLoc;
};

struct ChatMessage {
    string role;          // "user" or "assistant"
    string content;       // Message text
};

struct LLMConfig {
    string provider;      // "OpenRouter", "OpenAI", "Gemini", "Groq", or "Custom"
    string endpointUrl;   // OpenAI-compatible chat completions URL
    string apiKey;        // Runtime API key (in memory only)
    string model;         // Model identifier / slug
    bool enabled;         // True when an API key is configured
};

// ----------------------------------------------------------------------------
// FUNCTION PROTOTYPES
// ----------------------------------------------------------------------------
// Helper & Validation Functions
void initConsoleUI();
void clearScreen();
void pauseForEnter();
string clr(const char* code);
const char* getDomainColor(const string &domain);
string getDomainFriendlyName(const string &domain);
void printHeading(const string &title, const char* borderColor, const string &subtitle = "");
void printSimpleHeader(const string &title, const char* borderColor,
                       const string &badgeText = "", int badgeDisplayLen = 0,
                       const char* badgeColor = CLR_BRIGHT_GREEN,
                       const string &subtitle = "");
void printBar(int count, int total, int barWidth, const char* color);
void printFormattedReply(const string &text, const char* accentColor);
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

// Live LLM Agent & Multi-Provider Helper Functions
void applyProviderFromKey(LLMConfig &llm, const string &apiKey, bool setDefaultModel);
bool loadKeyFromEnvOrFile(LLMConfig &llm);
void configureLLM(LLMConfig &llm, bool isStartup);
string escapeJsonString(const string &text);
void appendUtf8Codepoint(string &out, unsigned int code);
bool extractJsonStringValue(const string &json, const string &key,
                            size_t startPos, string &outValue, size_t &outEnd);
bool extractChatCompletionReply(const string &json, string &replyText, string &errorMsg);
bool callLLMChat(const LLMConfig &llm, const string &systemPrompt,
                 const ChatMessage history[], int historyCount,
                 const string &userPrompt, string &replyText,
                 string &errorMsg, int &httpCode);
bool callLLMSingle(const LLMConfig &llm, const string &systemPrompt,
                   const string &userPrompt, string &replyText, string &errorMsg);
bool testLLMConnection(const LLMConfig &llm);
string getSpecialistSystemPrompt(const string &domain);
void addChatMessage(ChatMessage history[], int &historyCount,
                    const string &role, const string &content);
int runLiveAgentChat(const LLMConfig &llm, const string &domain,
                     const string &initialPrompt);
string routePromptWithLLM(const LLMConfig &llm, const string &userPrompt, bool &usedLLM);

// Initialization & Multi-Agent Functions
void initTemplates(CodeTemplate templates[], int &templateCount);
void runOrchestrator(CodeTemplate templates[], int templateCount,
                     SessionLog logs[], int &logCount, const LLMConfig &llm);
int runSpecialistWorkflow(CodeTemplate templates[], int templateCount,
                          string domain, string agentName, string userPrompt,
                          const LLMConfig &llm, bool autoLive);
int webSpecialistAgent(CodeTemplate templates[], int templateCount,
                       string userPrompt, const LLMConfig &llm, bool autoLive);
int appSpecialistAgent(CodeTemplate templates[], int templateCount,
                       string userPrompt, const LLMConfig &llm, bool autoLive);
int gameSpecialistAgent(CodeTemplate templates[], int templateCount,
                        string userPrompt, const LLMConfig &llm, bool autoLive);
int generalSpecialistAgent(CodeTemplate templates[], int templateCount,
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
    llm.provider = "OpenRouter";
    llm.endpointUrl = "https://openrouter.ai/api/v1/chat/completions";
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

    // Connect AI quietly if a saved key exists, or offer a quick optional prompt
    configureLLM(llm, true);

    // Main menu loop
    do {
        clearScreen();
        cout << "\n";
        if (llm.enabled) {
            printSimpleHeader("AI Coding Assistant", CLR_BRIGHT_CYAN,
                              "\xE2\x97\x8F AI Ready", 10, CLR_BRIGHT_GREEN,
                              "Your friendly helper for websites, apps & games");
        } else {
            printSimpleHeader("AI Coding Assistant", CLR_BRIGHT_CYAN,
                              "\xE2\x97\x8B Offline", 9, CLR_BRIGHT_YELLOW,
                              "Your friendly helper for websites, apps & games");
        }

        cout << "\n";
        cout << "    " << clr(CLR_BRIGHT_CYAN) << "1." << clr(CLR_RESET)
             << "  Ask a Question          " << clr(CLR_DIM)
             << "(auto-picks the right helper)" << clr(CLR_RESET) << "\n";
        cout << "    " << clr(CLR_BRIGHT_CYAN) << "2." << clr(CLR_RESET)
             << "  Pick a Helper           " << clr(CLR_DIM)
             << "(" << clr(CLR_BRIGHT_CYAN) << "Web" << clr(CLR_RESET) << clr(CLR_DIM)
             << ", " << clr(CLR_BRIGHT_GREEN) << "App" << clr(CLR_RESET) << clr(CLR_DIM)
             << ", " << clr(CLR_BRIGHT_MAGENTA) << "Game" << clr(CLR_RESET) << clr(CLR_DIM)
             << ", or " << clr(CLR_BRIGHT_YELLOW) << "General" << clr(CLR_RESET) << clr(CLR_DIM)
             << ")" << clr(CLR_RESET) << "\n";
        cout << "    " << clr(CLR_BRIGHT_CYAN) << "3." << clr(CLR_RESET)
             << "  Ready-Made Examples     " << clr(CLR_DIM)
             << "(browse & copy starter code)" << clr(CLR_RESET) << "\n";
        cout << "    " << clr(CLR_BRIGHT_CYAN) << "4." << clr(CLR_RESET)
             << "  Save My Own Example     " << clr(CLR_DIM)
             << "(add your own code)" << clr(CLR_RESET) << "\n";
        cout << "    " << clr(CLR_BRIGHT_CYAN) << "5." << clr(CLR_RESET)
             << "  My Activity Summary     " << clr(CLR_DIM)
             << "(see what you've built)" << clr(CLR_RESET) << "\n";
        cout << "    " << clr(CLR_BRIGHT_YELLOW) << "6." << clr(CLR_RESET)
             << "  AI Settings             " << clr(CLR_DIM)
             << "(connect or change key)" << clr(CLR_RESET) << "\n";
        cout << "\n";
        cout << "    " << clr(CLR_BRIGHT_RED) << "0." << clr(CLR_RESET)
             << "  Exit\n\n";

        choice = readIntInRange("  What would you like to do? (0-6): ", 0, 6);

        switch (choice) {
            case 1:
                clearScreen();
                runOrchestrator(templates, templateCount, logs, logCount, llm);
                pauseForEnter();
                break;
            case 2:
                clearScreen();
                directSpecialistConsult(templates, templateCount, logs, logCount, llm);
                pauseForEnter();
                break;
            case 3:
                clearScreen();
                searchOrBrowseTemplates(templates, templateCount);
                pauseForEnter();
                break;
            case 4:
                clearScreen();
                addCustomTemplate(templates, templateCount);
                pauseForEnter();
                break;
            case 5:
                clearScreen();
                showSessionReport(logs, logCount);
                pauseForEnter();
                break;
            case 6:
                clearScreen();
                configureLLM(llm, false);
                pauseForEnter();
                break;
            case 0:
                cout << "\n";
                printSimpleHeader("Goodbye! Happy coding!", CLR_BRIGHT_GREEN);
                cout << "\n";
                break;
            default:
                cout << clr(CLR_BRIGHT_RED)
                     << "  Please type a number from 0 to 6."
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

// Clears the console screen so each page feels fresh and uncluttered
void clearScreen() {
#ifdef _WIN32
    system("cls");
#else
    system("clear");
#endif
}

// Pauses gently before returning to the main menu
void pauseForEnter() {
    cout << "\n" << clr(CLR_DIM) << "  Press Enter to go back to the menu..." << clr(CLR_RESET);
    string dummy = "";
    getline(cin, dummy);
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
    if (domain == "General") {
        return CLR_BRIGHT_YELLOW;
    }
    return CLR_BRIGHT_WHITE;
}

// Maps internal domain ID to a plain, friendly label
string getDomainFriendlyName(const string &domain) {
    if (domain == "Web") {
        return "Website Helper";
    }
    if (domain == "App") {
        return "Mobile App Helper";
    }
    if (domain == "Game") {
        return "Game Helper";
    }
    return "General Helper";
}

// Prints a clean rounded single-line box header with optional right-aligned badge
void printSimpleHeader(const string &title, const char* borderColor,
                       const string &badgeText, int badgeDisplayLen,
                       const char* badgeColor, const string &subtitle) {
    int innerWidth = TABLE_WIDTH - 4; // Accounting for 2-space left margin and 2 border chars
    string tl = "\xE2\x95\xAD";       // ╭
    string tr = "\xE2\x95\xAE";       // ╮
    string bl = "\xE2\x95\xB0";       // ╰
    string br = "\xE2\x95\xAF";       // ╯
    string side = "\xE2\x94\x82";     // │
    string hLine = "\xE2\x94\x80";    // ─

    cout << "  " << clr(borderColor) << tl;
    for (int i = 0; i < innerWidth; i++) {
        cout << hLine;
    }
    cout << tr << clr(CLR_RESET) << "\n";

    // Title row (with optional right-side badge)
    string displayTitle = truncateText(title, innerWidth - 4 - badgeDisplayLen);
    int contentLen = 2 + (int)displayTitle.length();
    if (!badgeText.empty()) {
        int gap = innerWidth - contentLen - badgeDisplayLen - 2;
        if (gap < 1) {
            gap = 1;
        }
        cout << "  " << clr(borderColor) << side << clr(CLR_RESET)
             << "  " << clr(CLR_BOLD) << clr(CLR_BRIGHT_WHITE) << displayTitle << clr(CLR_RESET)
             << string(gap, ' ')
             << clr(badgeColor) << badgeText << clr(CLR_RESET)
             << "  " << clr(borderColor) << side << clr(CLR_RESET) << "\n";
    } else {
        int rightPad = innerWidth - contentLen;
        if (rightPad < 0) {
            rightPad = 0;
        }
        cout << "  " << clr(borderColor) << side << clr(CLR_RESET)
             << "  " << clr(CLR_BOLD) << clr(CLR_BRIGHT_WHITE) << displayTitle << clr(CLR_RESET)
             << string(rightPad, ' ')
             << clr(borderColor) << side << clr(CLR_RESET) << "\n";
    }

    if (!subtitle.empty()) {
        string displaySub = truncateText(subtitle, innerWidth - 4);
        int rightPad = innerWidth - 2 - (int)displaySub.length();
        if (rightPad < 0) {
            rightPad = 0;
        }
        cout << "  " << clr(borderColor) << side << clr(CLR_RESET)
             << "  " << clr(CLR_DIM) << displaySub << clr(CLR_RESET)
             << string(rightPad, ' ')
             << clr(borderColor) << side << clr(CLR_RESET) << "\n";
    }

    cout << "  " << clr(borderColor) << bl;
    for (int i = 0; i < innerWidth; i++) {
        cout << hLine;
    }
    cout << br << clr(CLR_RESET) << "\n";
}

// Prints a clean lightweight section heading (reuses rounded single-line style)
void printHeading(const string &title, const char* borderColor, const string &subtitle) {
    printSimpleHeader(title, borderColor, "", 0, CLR_BRIGHT_WHITE, subtitle);
}

// Draws a simple visual bar using filled/empty blocks for activity summary
void printBar(int count, int total, int barWidth, const char* color) {
    int filled = 0;
    if (total > 0 && count > 0) {
        filled = (count * barWidth) / total;
        if (filled == 0) {
            filled = 1; // Show at least 1 block when count > 0
        }
    }
    cout << clr(color);
    for (int i = 0; i < filled; i++) {
        cout << "\xE2\x96\x88"; // █
    }
    cout << clr(CLR_DIM);
    for (int i = filled; i < barWidth; i++) {
        cout << "\xE2\x96\x91"; // ░
    }
    cout << clr(CLR_RESET);
}

// Prints a single text line with light markdown cleanup (**bold** and `code`)
void printCleanInline(const string &line) {
    bool inBold = false;
    bool inCode = false;
    int len = (int)line.length();

    for (int i = 0; i < len; i++) {
        if (!inCode && i + 1 < len && line[i] == '*' && line[i + 1] == '*') {
            inBold = !inBold;
            if (inBold) {
                cout << clr(CLR_BOLD) << clr(CLR_BRIGHT_WHITE);
            } else {
                cout << clr(CLR_RESET);
            }
            i++;
        } else if (line[i] == '`') {
            inCode = !inCode;
            if (inCode) {
                cout << clr(CLR_BRIGHT_CYAN);
            } else {
                cout << clr(CLR_RESET);
                if (inBold) {
                    cout << clr(CLR_BOLD) << clr(CLR_BRIGHT_WHITE);
                }
            }
        } else {
            cout << line[i];
        }
    }
    if (inBold || inCode) {
        cout << clr(CLR_RESET);
    }
}

// Renders an AI reply cleanly: highlights ```code``` blocks, bolds headings, tidies bullets
void printFormattedReply(const string &text, const char* accentColor) {
    bool inCodeBlock = false;
    string line = "";
    int len = (int)text.length();

    for (int i = 0; i <= len; i++) {
        if (i < len && text[i] != '\n') {
            if (text[i] != '\r') {
                line += text[i];
            }
            continue;
        }

        string trimmed = trimString(line);

        if (trimmed.find("```") == 0) {
            if (!inCodeBlock) {
                inCodeBlock = true;
                string lang = trimString(trimmed.substr(3));
                if (lang.empty()) {
                    lang = "code";
                }
                cout << "  " << clr(accentColor)
                     << "\xE2\x94\x8C\xE2\x94\x80 " << clr(CLR_DIM) << lang << clr(CLR_RESET) << "\n";
            } else {
                inCodeBlock = false;
                cout << "  " << clr(accentColor) << "\xE2\x94\x94";
                for (int k = 0; k < 28; k++) {
                    cout << "\xE2\x94\x80";
                }
                cout << clr(CLR_RESET) << "\n";
            }
        } else if (inCodeBlock) {
            cout << "  " << clr(accentColor) << "\xE2\x94\x82 " << clr(CLR_RESET)
                 << clr(CLR_BRIGHT_WHITE) << line << clr(CLR_RESET) << "\n";
        } else if (trimmed.find("### ") == 0 || trimmed.find("## ") == 0 || trimmed.find("# ") == 0) {
            size_t sp = trimmed.find(' ');
            string head = trimString(trimmed.substr(sp + 1));
            cout << "  " << clr(CLR_BOLD) << clr(CLR_BRIGHT_WHITE);
            printCleanInline(head);
            cout << clr(CLR_RESET) << "\n";
        } else if (trimmed.find("- ") == 0 || trimmed.find("* ") == 0) {
            cout << "    " << clr(accentColor) << "\xE2\x80\xA2 " << clr(CLR_RESET);
            printCleanInline(trimmed.substr(2));
            cout << "\n";
        } else {
            cout << "  ";
            printCleanInline(line);
            cout << "\n";
        }

        line = "";
    }

    if (inCodeBlock) {
        cout << "  " << clr(accentColor) << "\xE2\x94\x94";
        for (int k = 0; k < 28; k++) {
            cout << "\xE2\x94\x80";
        }
        cout << clr(CLR_RESET) << "\n";
    }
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

// Prints a horizontal subtle divider line indented to match the layout
void printDivider(char ch, int width) {
    int lineLen = width - 4;
    if (lineLen < 10) {
        lineLen = width;
    }
    cout << "  ";
    if (ch == '-') {
        for (int i = 0; i < lineLen; i++) {
            cout << "\xE2\x94\x80"; // ─
        }
    } else {
        for (int i = 0; i < lineLen; i++) {
            cout << ch;
        }
    }
    cout << "\n";
}

// Prints the startup title banner with clean rounded header
void printBanner() {
    cout << "\n";
    printSimpleHeader("AI Coding Assistant", CLR_BRIGHT_CYAN, "", 0, CLR_BRIGHT_GREEN,
                      "Your friendly helper for websites, apps & games");
}

// Prints generated code line-by-line with colored right-aligned line numbers
void printCodeWithLineNumbers(string code) {
    int lineNum = 1;
    string currentLine = "";

    cout << clr(CLR_DIM) << clr(CLR_CYAN);
    printDivider('-', TABLE_WIDTH);
    cout << clr(CLR_RESET);
    for (int i = 0; i < (int)code.length(); i++) {
        if (code[i] == '\n') {
            cout << "  " << clr(CLR_DIM) << clr(CLR_CYAN) << right << setw(3) << lineNum
                 << " \xE2\x94\x82 " << clr(CLR_RESET) << currentLine << "\n";
            lineNum++;
            currentLine = "";
        } else {
            currentLine += code[i];
        }
    }
    if (!currentLine.empty()) {
        cout << "  " << clr(CLR_DIM) << clr(CLR_CYAN) << right << setw(3) << lineNum
             << " \xE2\x94\x82 " << clr(CLR_RESET) << currentLine << "\n";
    }
    cout << left; // Reset alignment to left for subsequent tables
    cout << clr(CLR_DIM) << clr(CLR_CYAN);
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
            cout << clr(CLR_BRIGHT_YELLOW)
                 << "  Please type a number from " << minVal << " to " << maxVal << "."
                 << clr(CLR_RESET) << "\n";
        } else if (value < minVal || value > maxVal) {
            cin.ignore(10000, '\n');
            cout << clr(CLR_BRIGHT_YELLOW)
                 << "  Please choose a number between " << minVal << " and " << maxVal << "."
                 << clr(CLR_RESET) << "\n";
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
            cout << clr(CLR_BRIGHT_YELLOW)
                 << "  Please type something first."
                 << clr(CLR_RESET) << "\n";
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
// LIVE LLM AGENT ENGINE (Multi-Provider: OpenRouter, Gemini, Groq, OpenAI)
// Uses Windows built-in curl.exe + temp files + OpenAI-compatible JSON API
// ============================================================================

// Detects provider, endpoint URL, and default model from the API key prefix.
void applyProviderFromKey(LLMConfig &llm, const string &apiKey, bool setDefaultModel) {
    llm.apiKey = trimString(apiKey);
    llm.enabled = !llm.apiKey.empty();

    if (!llm.enabled) {
        return;
    }

    if (llm.apiKey.find("sk-or-") == 0) {
        llm.provider = "OpenRouter";
        llm.endpointUrl = "https://openrouter.ai/api/v1/chat/completions";
        if (setDefaultModel) {
            llm.model = "openrouter/auto";
        }
    } else if (llm.apiKey.find("AIza") == 0) {
        llm.provider = "Gemini";
        llm.endpointUrl = "https://generativelanguage.googleapis.com/v1beta/openai/chat/completions";
        if (setDefaultModel) {
            llm.model = "gemini-2.5-flash";
        }
    } else if (llm.apiKey.find("gsk_") == 0) {
        llm.provider = "Groq";
        llm.endpointUrl = "https://api.groq.com/openai/v1/chat/completions";
        if (setDefaultModel) {
            llm.model = "llama-3.3-70b-versatile";
        }
    } else if (llm.apiKey.find("sk-") == 0) {
        llm.provider = "OpenAI";
        llm.endpointUrl = "https://api.openai.com/v1/chat/completions";
        if (setDefaultModel) {
            llm.model = "gpt-4o-mini";
        }
    } else {
        llm.provider = "OpenRouter";
        llm.endpointUrl = "https://openrouter.ai/api/v1/chat/completions";
        if (setDefaultModel) {
            llm.model = "openrouter/auto";
        }
    }
}

// Checks environment variables and optional local .env file for a supported API key.
bool loadKeyFromEnvOrFile(LLMConfig &llm) {
    const char* envNames[4] = {
        "OPENROUTER_API_KEY",
        "GEMINI_API_KEY",
        "GROQ_API_KEY",
        "OPENAI_API_KEY"
    };

    for (int i = 0; i < 4; i++) {
        const char* val = getenv(envNames[i]);
        if (val != nullptr) {
            string candidate = trimString(string(val));
            if (!candidate.empty()) {
                applyProviderFromKey(llm, candidate, true);
                if (string(envNames[i]) == "GEMINI_API_KEY") {
                    llm.provider = "Gemini";
                    llm.endpointUrl = "https://generativelanguage.googleapis.com/v1beta/openai/chat/completions";
                    llm.model = "gemini-2.5-flash";
                } else if (string(envNames[i]) == "GROQ_API_KEY") {
                    llm.provider = "Groq";
                    llm.endpointUrl = "https://api.groq.com/openai/v1/chat/completions";
                    llm.model = "llama-3.3-70b-versatile";
                } else if (string(envNames[i]) == "OPENAI_API_KEY") {
                    llm.provider = "OpenAI";
                    llm.endpointUrl = "https://api.openai.com/v1/chat/completions";
                    llm.model = "gpt-4o-mini";
                }
                const char* modelEnv = getenv("LLM_MODEL");
                if (modelEnv != nullptr && !trimString(string(modelEnv)).empty()) {
                    llm.model = trimString(string(modelEnv));
                }
                return true;
            }
        }
    }

    // Check optional local .env file (never committed to git)
    ifstream envFile(".env");
    if (envFile.is_open()) {
        string line = "";
        string foundKey = "";
        string foundModel = "";
        string foundName = "";
        while (getline(envFile, line)) {
            line = trimString(line);
            if (line.empty() || line[0] == '#') {
                continue;
            }
            size_t eq = line.find('=');
            if (eq == string::npos) {
                continue;
            }
            string k = trimString(line.substr(0, eq));
            string v = trimString(line.substr(eq + 1));
            // Strip optional surrounding quotes
            if (v.length() >= 2 &&
                ((v[0] == '\"' && v[v.length() - 1] == '\"') ||
                 (v[0] == '\'' && v[v.length() - 1] == '\''))) {
                v = v.substr(1, v.length() - 2);
            }
            if (foundKey.empty() && !v.empty() &&
                (k == "OPENROUTER_API_KEY" || k == "GEMINI_API_KEY" ||
                 k == "GROQ_API_KEY" || k == "OPENAI_API_KEY")) {
                foundKey = v;
                foundName = k;
            } else if (k == "LLM_MODEL" && !v.empty()) {
                foundModel = v;
            }
        }
        envFile.close();

        if (!foundKey.empty()) {
            applyProviderFromKey(llm, foundKey, true);
            if (foundName == "GEMINI_API_KEY") {
                llm.provider = "Gemini";
                llm.endpointUrl = "https://generativelanguage.googleapis.com/v1beta/openai/chat/completions";
                llm.model = "gemini-2.5-flash";
            } else if (foundName == "GROQ_API_KEY") {
                llm.provider = "Groq";
                llm.endpointUrl = "https://api.groq.com/openai/v1/chat/completions";
                llm.model = "llama-3.3-70b-versatile";
            } else if (foundName == "OPENAI_API_KEY") {
                llm.provider = "OpenAI";
                llm.endpointUrl = "https://api.openai.com/v1/chat/completions";
                llm.model = "gpt-4o-mini";
            }
            if (!foundModel.empty()) {
                llm.model = foundModel;
            }
            return true;
        }
    }

    return false;
}

// Prompts for an API key & model at startup or from Menu Option 6.
// Auto-detects OpenRouter (sk-or-), Gemini (AIza), Groq (gsk_), or OpenAI (sk-).
void configureLLM(LLMConfig &llm, bool isStartup) {
    if (isStartup && loadKeyFromEnvOrFile(llm)) {
        cout << "\n  " << clr(CLR_DIM) << "Connecting to AI..." << clr(CLR_RESET) << flush;
        if (testLLMConnection(llm)) {
            return;
        }
        return;
    }

    cout << "\n";
    if (isStartup) {
        printSimpleHeader("AI Coding Assistant", CLR_BRIGHT_CYAN, "", 0, CLR_BRIGHT_GREEN,
                          "Quick setup (takes 5 seconds)");
        cout << "\n";
        cout << "  Paste an API key for live AI answers, or press Enter for Offline Mode.\n";
        cout << clr(CLR_DIM) << "  Supports OpenRouter, Gemini, Groq, and OpenAI keys."
             << clr(CLR_RESET) << "\n\n";
    } else {
        printSimpleHeader("AI Settings", CLR_BRIGHT_YELLOW,
                          llm.enabled ? "\xE2\x97\x8F Connected" : "\xE2\x97\x8B Offline",
                          llm.enabled ? 11 : 9,
                          llm.enabled ? CLR_BRIGHT_GREEN : CLR_BRIGHT_YELLOW,
                          llm.enabled ? (llm.provider + "  (" + llm.model + ")")
                                      : "Currently using ready-made offline examples");
        cout << "\n";
        cout << "  Paste a new API key to connect, or press Enter to go Offline:\n";
    }

    cout << "\n  " << clr(CLR_BRIGHT_YELLOW) << "API Key: " << clr(CLR_RESET);
    string keyInput = "";
    getline(cin, keyInput);
    keyInput = trimString(keyInput);

    if (keyInput.empty()) {
        llm.apiKey = "";
        llm.enabled = false;
        cout << clr(CLR_BRIGHT_YELLOW) << "\n  Using Offline Mode (ready-made examples only)."
             << clr(CLR_RESET) << "\n";
        return;
    }

    applyProviderFromKey(llm, keyInput, true);
    cout << clr(CLR_BRIGHT_CYAN) << "  Detected: " << llm.provider
         << "  |  Model: " << llm.model << clr(CLR_RESET) << "\n";

    cout << "  " << clr(CLR_DIM)
         << "Model name (press Enter to keep \"" << llm.model << "\"): "
         << clr(CLR_RESET);
    string modelInput = "";
    getline(cin, modelInput);
    modelInput = trimString(modelInput);
    string lowerModelInput = toLowerCase(modelInput);
    if (!modelInput.empty() && lowerModelInput != "default" &&
        lowerModelInput != "auto" && lowerModelInput != "none") {
        llm.model = modelInput;
    }

    cout << "\n  " << clr(CLR_DIM) << "Checking your connection..." << clr(CLR_RESET) << "\n";
    if (testLLMConnection(llm)) {
        cout << clr(CLR_BRIGHT_GREEN)
             << "  " << "\xE2\x97\x8F" << " AI is ready! You can ask anything now."
             << clr(CLR_RESET) << "\n";
    } else {
        cout << clr(CLR_BRIGHT_YELLOW)
             << "  Your key was saved, but the test didn't go through.\n"
             << "  You can check it anytime in Option 6 (AI Settings)."
             << clr(CLR_RESET) << "\n";
    }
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

// Encodes a Unicode codepoint as UTF-8 bytes for clean Windows UTF-8 console output
void appendUtf8Codepoint(string &out, unsigned int code) {
    if (code <= 0x7F) {
        out += static_cast<char>(code);
    } else if (code <= 0x7FF) {
        out += static_cast<char>(0xC0 | ((code >> 6) & 0x1F));
        out += static_cast<char>(0x80 | (code & 0x3F));
    } else if (code <= 0xFFFF) {
        out += static_cast<char>(0xE0 | ((code >> 12) & 0x0F));
        out += static_cast<char>(0x80 | ((code >> 6) & 0x3F));
        out += static_cast<char>(0x80 | (code & 0x3F));
    } else if (code <= 0x10FFFF) {
        out += static_cast<char>(0xF0 | ((code >> 18) & 0x07));
        out += static_cast<char>(0x80 | ((code >> 12) & 0x3F));
        out += static_cast<char>(0x80 | ((code >> 6) & 0x3F));
        out += static_cast<char>(0x80 | (code & 0x3F));
    }
}

// Extracts the string value for a given JSON key starting from startPos.
// Handles standard JSON escapes (\n, \r, \t, \", \\, \/, \uXXXX, and surrogate pairs).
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
                        unsigned int code = 0;
                        bool validHex = true;
                        for (int h = 0; h < 4; h++) {
                            char hc = static_cast<char>(tolower(static_cast<unsigned char>(json[pos + h])));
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
                        pos += 4;
                        if (validHex) {
                            // Handle UTF-16 surrogate pairs (\uD800-\uDBFF followed by \uDC00-\uDFFF)
                            if (code >= 0xD800 && code <= 0xDBFF && pos + 6 <= json.length() &&
                                json[pos] == '\\' && json[pos + 1] == 'u') {
                                unsigned int low = 0;
                                bool validLow = true;
                                for (int h = 0; h < 4; h++) {
                                    char hc = static_cast<char>(tolower(static_cast<unsigned char>(json[pos + 2 + h])));
                                    low *= 16;
                                    if (hc >= '0' && hc <= '9') {
                                        low += static_cast<unsigned int>(hc - '0');
                                    } else if (hc >= 'a' && hc <= 'f') {
                                        low += static_cast<unsigned int>(10 + hc - 'a');
                                    } else {
                                        validLow = false;
                                        break;
                                    }
                                }
                                if (validLow && low >= 0xDC00 && low <= 0xDFFF) {
                                    unsigned int full = 0x10000 + ((code - 0xD800) << 10) + (low - 0xDC00);
                                    appendUtf8Codepoint(value, full);
                                    pos += 6;
                                } else {
                                    value += '?';
                                }
                            } else {
                                appendUtf8Codepoint(value, code);
                            }
                        } else {
                            value += '?';
                        }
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

// Parses OpenAI-compatible chat completions JSON responses (OpenRouter, Gemini, Groq, OpenAI)
bool extractChatCompletionReply(const string &json, string &replyText, string &errorMsg) {
    // Check for API error object first
    size_t errorPos = json.find("\"error\"");
    if (errorPos != string::npos) {
        // Ensure it's not inside a normal choices response
        size_t choicesCheck = json.find("\"choices\"");
        if (choicesCheck == string::npos || errorPos < choicesCheck) {
            size_t endPos = 0;
            string msg = "";
            if (extractJsonStringValue(json, "message", errorPos, msg, endPos)) {
                errorMsg = msg;
                return false;
            }
            if (extractJsonStringValue(json, "error", 0, msg, endPos)) {
                errorMsg = msg;
                return false;
            }
            errorMsg = "API returned an error response.";
            return false;
        }
    }

    size_t choicesPos = json.find("\"choices\"");
    if (choicesPos == string::npos) {
        errorMsg = "Unexpected API response (no choices field found).";
        return false;
    }

    size_t messagePos = json.find("\"message\"", choicesPos);
    if (messagePos == string::npos) {
        errorMsg = "Unexpected API response (no message field found).";
        return false;
    }

    // Find "content" inside the assistant message object
    size_t endPos = 0;
    if (extractJsonStringValue(json, "content", messagePos, replyText, endPos)) {
        return true;
    }

    errorMsg = "Could not extract assistant content from API response (possibly null or empty).";
    return false;
}

// Sends a multi-turn chat completion request via Windows curl.exe using temp files.
// Keeps the API key and prompts out of the command line.
bool callLLMChat(const LLMConfig &llm, const string &systemPrompt,
                 const ChatMessage history[], int historyCount,
                 const string &userPrompt, string &replyText,
                 string &errorMsg, int &httpCode) {
    httpCode = 0;
    replyText = "";
    errorMsg = "";

    if (!llm.enabled || llm.apiKey.empty()) {
        errorMsg = "No API key is configured. Use Menu Option 6 to add one.";
        return false;
    }

    const string headerFile   = "_llm_headers.txt";
    const string requestFile  = "_llm_request.json";
    const string responseFile = "_llm_response.json";
    const string statusFile   = "_llm_httpcode.txt";

    // Write Authorization header to a temporary file
    ofstream hf(headerFile.c_str());
    if (!hf.is_open()) {
        errorMsg = "Failed to create temporary header file.";
        return false;
    }
    hf << "Authorization: Bearer " << llm.apiKey << "\n";
    if (llm.provider == "OpenRouter") {
        hf << "X-Title: AI Coding Assistant C++ Console\n";
    }
    hf.close();

    // Build OpenAI-compatible JSON payload with system prompt + conversation history
    string payload = "{\n  \"model\": \"" + escapeJsonString(llm.model) + "\",\n  \"messages\": [\n";
    payload += "    {\"role\": \"system\", \"content\": \"" + escapeJsonString(systemPrompt) + "\"}";

    for (int i = 0; i < historyCount; i++) {
        payload += ",\n    {\"role\": \"" + escapeJsonString(history[i].role)
                 + "\", \"content\": \"" + escapeJsonString(history[i].content) + "\"}";
    }

    payload += ",\n    {\"role\": \"user\", \"content\": \"" + escapeJsonString(userPrompt) + "\"}\n";
    payload += "  ]\n}\n";

    ofstream rf(requestFile.c_str());
    if (!rf.is_open()) {
        remove(headerFile.c_str());
        errorMsg = "Failed to create temporary request JSON file.";
        return false;
    }
    rf << payload;
    rf.close();

    // Execute HTTPS POST via built-in curl.exe and capture HTTP status code
    string cmd =
        "curl.exe -sS --max-time 90 "
        "\"" + llm.endpointUrl + "\" "
        "-H \"Content-Type: application/json\" "
        "-H @" + headerFile + " "
        "-d @" + requestFile + " "
        "-o " + responseFile + " "
        "-w \"%{http_code}\" > " + statusFile;

    int exitCode = system(cmd.c_str());

    // Immediately remove sensitive temp files
    remove(headerFile.c_str());
    remove(requestFile.c_str());

    // Read HTTP status code if available
    ifstream sf(statusFile.c_str());
    if (sf.is_open()) {
        string codeStr = "";
        getline(sf, codeStr);
        sf.close();
        codeStr = trimString(codeStr);
        if (!codeStr.empty()) {
            httpCode = atoi(codeStr.c_str());
        }
    }
    remove(statusFile.c_str());

    if (exitCode != 0) {
        remove(responseFile.c_str());
        errorMsg = "Couldn't reach the internet. Please check your Wi-Fi or connection.";
        return false;
    }

    // Read response JSON
    ifstream resp(responseFile.c_str());
    if (!resp.is_open()) {
        errorMsg = "Couldn't read the AI response. Please try again.";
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
        errorMsg = "No answer came back from the AI. Please try again.";
        return false;
    }

    bool ok = extractChatCompletionReply(jsonBody, replyText, errorMsg);
    if (!ok) {
        if (httpCode == 401) {
            errorMsg = "Your API key looks invalid. Update it in Option 6 (AI Settings).";
        } else if (httpCode == 402) {
            errorMsg = "Your AI account is out of credits. Check your account or try another key in Option 6.";
        } else if (httpCode == 404) {
            errorMsg = "The model \"" + llm.model + "\" wasn't found. Try a different one in Option 6.";
        } else if (httpCode == 429) {
            errorMsg = "Too many requests right now. Please wait a few seconds and try again.";
        } else if (httpCode >= 400) {
            errorMsg = "The AI service had a problem (" + to_string(httpCode) + "). " + errorMsg;
        }
        return false;
    }

    return true;
}

// Convenience wrapper for single-turn requests (routing, connection check)
bool callLLMSingle(const LLMConfig &llm, const string &systemPrompt,
                   const string &userPrompt, string &replyText, string &errorMsg) {
    ChatMessage emptyHistory[1];
    int httpCode = 0;
    return callLLMChat(llm, systemPrompt, emptyHistory, 0, userPrompt, replyText, errorMsg, httpCode);
}

// Sends a lightweight ping to verify API key, endpoint, and model work
bool testLLMConnection(const LLMConfig &llm) {
    string reply = "";
    string errorMsg = "";
    if (callLLMSingle(llm, "You are a helpful assistant. Reply with only the word OK.",
                      "Say OK", reply, errorMsg)) {
        return true;
    }
    cout << "\n  " << clr(CLR_BRIGHT_RED) << "Couldn't connect: " << errorMsg
         << clr(CLR_RESET) << "\n";
    return false;
}

// Returns the domain-specific system prompt for each specialist agent
 getSpecialistSystemPrompt(const string &domain) {
    if (domain == "Web") {
        return "You are the Web Specialist Agent (Senior Full-Stack Web Developer: "
               "HTML, CSS, JavaScript, React, Node.js, REST APIs , Next.js , Tailwind CSS and TypeScript). "
               "Answer the user's question clearly, concisely, and accurately with "
               "clean, ready-to-use code when helpful.";
    }
    if (domain == "App") {
        return "You are the App Specialist Agent (Senior Mobile App Developer: "
               "Flutter, Android/Kotlin, iOS/Swift, mobile UI & state management). "
               "Answer the user's question clearly, concisely, and accurately with "
               "clean, ready-to-use code when helpful.";
    }
    if (domain == "Game") {
        return "You are the Game Specialist Agent (Senior Game Developer: "
               "C++, Unity, stringGodot, game loops, physics, collision, scoring). "
               "Answer the user's question clearly, concisely, and accurately with "
               "clean, ready-to-use code when helpful.";
    }
    return "You are the General Coding Specialist Agent (Senior Software Engineer: "
           "C++, Python, Java, algorithms, data structures, debugging, and CS concepts). "
           "Answer the user's question clearly, concisely, and accurately with "
           "clean, ready-to-use code when helpful.";
}

// Appends a message to the fixed-size chat history, shifting older messages if full
void addChatMessage(ChatMessage history[], int &historyCount,
                    const string &role, const string &content) {
    if (historyCount >= MAX_CHAT_HISTORY) {
        for (int i = 1; i < MAX_CHAT_HISTORY; i++) {
            history[i - 1] = history[i];
        }
        historyCount = MAX_CHAT_HISTORY - 1;
    }
    history[historyCount].role = role;
    history[historyCount].content = content;
    historyCount++;
}

// Runs a live AI answer + multi-turn follow-up chat loop for the active specialist.
// Returns total lines generated across the conversation (0 if the first call failed).
int runLiveAgentChat(const LLMConfig &llm, const string &domain,
                     const string &initialPrompt) {
    ChatMessage history[MAX_CHAT_HISTORY];
    int historyCount = 0;
    int totalLines = 0;
    string systemPrompt = getSpecialistSystemPrompt(domain);
    string currentPrompt = initialPrompt;
    bool firstTurn = true;
    const char* accentColor = getDomainColor(domain);
    string helperLabel = getDomainFriendlyName(domain);

    while (true) {
        string replyText = "";
        string errorMsg = "";
        int httpCode = 0;

        cout << "\n  " << clr(CLR_DIM) << "Thinking..." << clr(CLR_RESET) << flush;

        bool ok = callLLMChat(llm, systemPrompt, history, historyCount,
                              currentPrompt, replyText, errorMsg, httpCode);

        // Clear the "Thinking..." indicator line
        cout << "\r               \r" << flush;

        if (!ok) {
            cout << "  " << clr(CLR_BRIGHT_RED) << errorMsg << clr(CLR_RESET) << "\n";
            if (firstTurn) {
                return 0; // Signal caller to fall back to offline templates
            }
            cout << "  " << clr(CLR_DIM)
                 << "Try asking again, or press Enter to return to the menu."
                 << clr(CLR_RESET) << "\n";
        } else {
            int turnLines = countLines(replyText);
            totalLines += turnLines;

            cout << "  " << clr(accentColor) << "\xE2\x97\x8F " << clr(CLR_BOLD)
                 << helperLabel << clr(CLR_RESET) << "\n";
            cout << clr(CLR_DIM);
            printDivider('-', TABLE_WIDTH);
            cout << clr(CLR_RESET);
            printFormattedReply(replyText, accentColor);
            cout << clr(CLR_DIM);
            printDivider('-', TABLE_WIDTH);
            cout << clr(CLR_RESET);

            addChatMessage(history, historyCount, "user", currentPrompt);
            addChatMessage(history, historyCount, "assistant", replyText);
            firstTurn = false;
        }

        cout << "\n  " << clr(CLR_BRIGHT_CYAN) << "You "
             << clr(CLR_DIM) << "(press Enter to go back)" << clr(CLR_RESET)
             << clr(CLR_BRIGHT_CYAN) << ": " << clr(CLR_RESET);
        string followUp = "";
        getline(cin, followUp);
        followUp = trimString(followUp);
        if (followUp.empty()) {
            break;
        }
        currentPrompt = followUp;
    }

    return totalLines;
}

// Step 1 of real LLM handoff: asks the LLM to classify the prompt as WEB, APP, GAME, or GENERAL.
string routePromptWithLLM(const LLMConfig &llm, const string &userPrompt, bool &usedLLM) {
    usedLLM = false;
    if (!llm.enabled) {
        return "";
    }

    string routerSystemPrompt =
        "You are an orchestrator routing agent for a coding assistant. "
        "Classify the user's request into exactly ONE domain: WEB, APP, GAME, or GENERAL. "
        "WEB = websites, HTML, CSS, JavaScript, React, Node.js, REST APIs, backend. "
        "APP = mobile apps, Android, iOS, Flutter, Kotlin, Swift, mobile UI/forms. "
        "GAME = video games, 2D/3D, Unity, Godot, physics, collision, player, score. "
        "GENERAL = general coding, C++, Python, Java, SQL, DSA, debugging, explanations, or other questions. "
        "Reply with ONLY one uppercase word: WEB, APP, GAME, or GENERAL.";

    string reply = "";
    string errorMsg = "";
    if (!callLLMSingle(llm, routerSystemPrompt, userPrompt, reply, errorMsg)) {
        return ""; // Silent fallback to offline keyword scoring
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
    if (upper.find("GENERAL") != string::npos) {
        usedLLM = true;
        return "General";
    }

    usedLLM = true;
    return "General";
}

// ============================================================================
// ORCHESTRATOR AGENT (Analyzes prompt, computes confidence, routes to agent)
// ============================================================================
void runOrchestrator(CodeTemplate templates[], int templateCount,
                     SessionLog logs[], int &logCount, const LLMConfig &llm) {
    cout << "\n";
    if (llm.enabled) {
        printSimpleHeader("Ask a Question", CLR_BRIGHT_CYAN,
                          "\xE2\x97\x8F AI Ready", 10, CLR_BRIGHT_GREEN,
                          "I'll automatically pick the best helper for you");
    } else {
        printSimpleHeader("Ask a Question", CLR_BRIGHT_YELLOW,
                          "\xE2\x97\x8B Offline", 9, CLR_BRIGHT_YELLOW,
                          "Using ready-made starter examples");
    }
    cout << "\n";

    string rawPrompt = readNonEmptyLine("  What would you like help with? ");
    string lowerPrompt = toLowerCase(rawPrompt);

    // Step 1: Try real LLM routing if an API key is active
    bool routedByLLM = false;
    string llmDomain = routePromptWithLLM(llm, rawPrompt, routedByLLM);

    // Baseline domain keyword banks for quick intent detection (and offline fallback)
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

    double confidence = 33.33;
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
        } else if (llmDomain == "Game") {
            recommendedChoice = 3;
            winningAgent = "Game Specialist";
        } else {
            recommendedChoice = 4;
            winningAgent = "General Specialist";
        }
        confidence = 95.0;
    }

    int finalChoice = recommendedChoice;
    string finalAgent = winningAgent;
    double loggedConfidence = confidence;

    // When live AI is enabled, keep routing silent and answer immediately.
    // Only show the analysis report and override menu in Offline mode.
    if (!llm.enabled) {
        cout << "\n";
        cout << "  " << clr(CLR_BOLD) << "Best Match: " << clr(CLR_RESET)
             << clr(getDomainColor(winningDomain)) << getDomainFriendlyName(winningDomain)
             << clr(CLR_RESET)
             << clr(CLR_DIM) << "  (confidence: " << fixed << setprecision(0)
             << confidence << "%)" << clr(CLR_RESET) << "\n";
        cout << clr(CLR_DIM);
        printDivider('-', TABLE_WIDTH);
        cout << clr(CLR_RESET);
        cout << "  1. Go with " << getDomainFriendlyName(winningDomain) << "\n";
        cout << "  2. Pick a different helper (Website / Mobile App / Game)\n\n";
        int routeOption = readIntInRange("  Choose an option (1-2): ", 1, 2);

        if (routeOption == 2) {
            cout << "\n";
            cout << "    1. Website Helper     (HTML, CSS, JS, APIs)\n";
            cout << "    2. Mobile App Helper  (Flutter, Android, iOS)\n";
            cout << "    3. Game Helper        (2D/3D, physics, scoring)\n\n";
            finalChoice = readIntInRange("  Which helper? (1-3): ", 1, 3);
            loggedConfidence = 100.0;
        }
    }

    int generatedLoc = 0;
    switch (finalChoice) {
        case 1:
            finalAgent = "Web Specialist";
            generatedLoc = webSpecialistAgent(templates, templateCount, rawPrompt, llm, llm.enabled);
            break;
        case 2:
            finalAgent = "App Specialist";
            generatedLoc = appSpecialistAgent(templates, templateCount, rawPrompt, llm, llm.enabled);
            break;
        case 3:
            finalAgent = "Game Specialist";
            generatedLoc = gameSpecialistAgent(templates, templateCount, rawPrompt, llm, llm.enabled);
            break;
        case 4:
            finalAgent = "General Specialist";
            generatedLoc = generalSpecialistAgent(templates, templateCount, rawPrompt, llm);
            break;
        default:
            break;
    }

    if (generatedLoc > 0) {
        recordSessionLog(logs, logCount, rawPrompt, finalAgent, loggedConfidence, generatedLoc);
        cout << clr(CLR_DIM) << "  Saved to your activity summary." << clr(CLR_RESET) << "\n";
    }
}

// ============================================================================
// SPECIALIST AGENTS (Live AI Chat + offline template fallback)
// ============================================================================
int runSpecialistWorkflow(CodeTemplate templates[], int templateCount,
                          string domain, string agentName, string userPrompt,
                          const LLMConfig &llm, bool autoLive) {
    (void)agentName;
    string lowerPrompt = toLowerCase(userPrompt);

    // Step 2: Let the specialist agent answer directly via the live LLM
    // (Keep routing/handoff headers hidden during live AI answers.)
    if (llm.enabled) {
        bool useLive = autoLive;
        if (!autoLive) {
            cout << "  1. Ask live AI (" << getDomainFriendlyName(domain) << ")\n";
            cout << "  2. Use a ready-made offline example\n";
            int modeChoice = readIntInRange("  Choose mode (1-2): ", 1, 2);
            useLive = (modeChoice == 1);
        }

        if (useLive) {
            int liveLines = runLiveAgentChat(llm, domain, userPrompt);
            if (liveLines > 0) {
                return liveLines;
            }
            if (domain == "General") {
                cout << "  General questions need a working AI key (check Option 6: AI Settings).\n";
                return 0;
            }
            cout << clr(CLR_DIM) << "  Showing ready-made offline examples instead...\n"
                 << clr(CLR_RESET);
        }
    }

    cout << "\n";
    printSimpleHeader(getDomainFriendlyName(domain), getDomainColor(domain),
                      "\xE2\x97\x8B Offline", 9, CLR_BRIGHT_YELLOW,
                      "Pick a starter example to customize");
    cout << "\n";

    // List all templates belonging to this domain and display keyword match count
    cout << "  " << left
         << setw(5) << "ID"
         << setw(30) << "Example Name"
         << setw(9) << "Lines"
         << setw(8) << "Match"
         << "Topics\n";
    cout << clr(CLR_DIM);
    printDivider('-', TABLE_WIDTH);
    cout << clr(CLR_RESET);

    int availableCount = 0;
    for (int i = 0; i < templateCount; i++) {
        if (templates[i].domain == domain) {
            int hits = countKeywordHits(lowerPrompt, toLowerCase(templates[i].keyword));
            cout << "  " << left
                 << setw(5) << templates[i].id
                 << setw(30) << truncateText(templates[i].title, 28)
                 << setw(9) << templates[i].loc
                 << setw(8) << hits
                 << truncateText(templates[i].keyword, 16) << "\n";
            availableCount++;
        }
    }
    cout << clr(CLR_DIM);
    printDivider('-', TABLE_WIDTH);
    cout << clr(CLR_RESET);

    if (availableCount == 0) {
        cout << "  No starter examples available for " << domain << " yet.\n";
        return 0;
    }

    // Validate that user picks a real template ID belonging to this specialist's domain
    int selectedIndex = -1;
    while (selectedIndex == -1) {
        int chosenId = readIntInRange("  Pick an example number (0 to go back): ", 0, 9999);
        if (chosenId == 0) {
            cout << "  Cancelled.\n";
            return 0;
        }
        int idx = findTemplateIndexById(templates, templateCount, chosenId);
        if (idx == -1) {
            cout << "  No example found with number " << chosenId << ".\n";
        } else if (templates[idx].domain != domain) {
            cout << "  Example #" << chosenId << " is for "
                 << templates[idx].domain << ", not " << domain << ".\n";
        } else {
            selectedIndex = idx;
        }
    }

    string customName = readNonEmptyLine("  Enter a name for your project/item: ");
    string generatedCode = replacePlaceholder(templates[selectedIndex].snippet, "{{NAME}}", customName);
    int generatedLoc = countLines(generatedCode);

    cout << "\n";
    cout << "  " << clr(CLR_BOLD) << templates[selectedIndex].title << clr(CLR_RESET)
         << clr(CLR_DIM) << "  |  " << customName
         << "  |  " << generatedLoc << " lines" << clr(CLR_RESET) << "\n";
    printCodeWithLineNumbers(generatedCode);

    return generatedLoc;
}

int webSpecialistAgent(CodeTemplate templates[], int templateCount,
                       string userPrompt, const LLMConfig &llm, bool autoLive) {
    return runSpecialistWorkflow(templates, templateCount, "Web", "Web Specialist", userPrompt, llm, autoLive);
}

int appSpecialistAgent(CodeTemplate templates[], int templateCount,
                       string userPrompt, const LLMConfig &llm, bool autoLive) {
    return runSpecialistWorkflow(templates, templateCount, "App", "App Specialist", userPrompt, llm, autoLive);
}

int gameSpecialistAgent(CodeTemplate templates[], int templateCount,
                        string userPrompt, const LLMConfig &llm, bool autoLive) {
    return runSpecialistWorkflow(templates, templateCount, "Game", "Game Specialist", userPrompt, llm, autoLive);
}

int generalSpecialistAgent(CodeTemplate templates[], int templateCount,
                           string userPrompt, const LLMConfig &llm) {
    if (!llm.enabled) {
        cout << "\n";
        printHeading("General Helper", CLR_BRIGHT_YELLOW,
                     "Needs an AI connection");
        cout << "\n  General questions need a live AI key.\n";
        cout << "  Go to Option 6 (AI Settings) to connect one in a few seconds.\n";
        return 0;
    }
    return runSpecialistWorkflow(templates, templateCount, "General", "General Specialist", userPrompt, llm, true);
}

// Menu Option 2: Bypass Orchestrator and talk directly to a Specialist Agent
void directSpecialistConsult(CodeTemplate templates[], int templateCount,
                             SessionLog logs[], int &logCount, const LLMConfig &llm) {
    cout << "\n";
    printSimpleHeader("Pick a Helper", CLR_BRIGHT_CYAN, "", 0, CLR_BRIGHT_GREEN,
                      "Choose who you'd like to talk to");
    cout << "\n";
    cout << "    " << clr(CLR_BRIGHT_CYAN) << "1." << clr(CLR_RESET)
         << "  Website Helper     " << clr(CLR_DIM)
         << "(HTML, CSS, JS, React, APIs)" << clr(CLR_RESET) << "\n";
    cout << "    " << clr(CLR_BRIGHT_GREEN) << "2." << clr(CLR_RESET)
         << "  Mobile App Helper  " << clr(CLR_DIM)
         << "(Flutter, Android, iOS)" << clr(CLR_RESET) << "\n";
    cout << "    " << clr(CLR_BRIGHT_MAGENTA) << "3." << clr(CLR_RESET)
         << "  Game Helper        " << clr(CLR_DIM)
         << "(2D/3D, Unity, Godot, C++)" << clr(CLR_RESET) << "\n";
    cout << "    " << clr(CLR_BRIGHT_YELLOW) << "4." << clr(CLR_RESET)
         << "  General Helper     " << clr(CLR_DIM)
         << "(C++, Python, math, debugging)" << clr(CLR_RESET) << "\n";
    cout << "\n";
    cout << "    " << clr(CLR_BRIGHT_RED) << "0." << clr(CLR_RESET)
         << "  Back to Menu\n\n";

    int pick = readIntInRange("  Which helper? (0-4): ", 0, 4);
    if (pick == 0) {
        return;
    }

    string userPrompt = readNonEmptyLine("\n  What would you like help with? ");
    string agentName = "";
    int generatedLoc = 0;

    switch (pick) {
        case 1:
            agentName = "Web Specialist";
            generatedLoc = webSpecialistAgent(templates, templateCount, userPrompt, llm, llm.enabled);
            break;
        case 2:
            agentName = "App Specialist";
            generatedLoc = appSpecialistAgent(templates, templateCount, userPrompt, llm, llm.enabled);
            break;
        case 3:
            agentName = "Game Specialist";
            generatedLoc = gameSpecialistAgent(templates, templateCount, userPrompt, llm, llm.enabled);
            break;
        case 4:
            agentName = "General Specialist";
            generatedLoc = generalSpecialistAgent(templates, templateCount, userPrompt, llm);
            break;
        default:
            break;
    }

    if (generatedLoc > 0) {
        recordSessionLog(logs, logCount, userPrompt, agentName, 100.0, generatedLoc);
        cout << clr(CLR_DIM) << "  Saved to your activity summary." << clr(CLR_RESET) << "\n";
    }
}

// ============================================================================
// MENU OPTION 3: BROWSE OR SEARCH TEMPLATE LIBRARY
// ============================================================================
void searchOrBrowseTemplates(const CodeTemplate templates[], int templateCount) {
    cout << "\n";
    printSimpleHeader("Ready-Made Code Examples", CLR_BRIGHT_BLUE, "", 0, CLR_BRIGHT_GREEN,
                      "Browse, search, and copy starter code");
    cout << "\n";
    cout << "    1.  Show all examples\n";
    cout << "    2.  Filter by type (Website / App / Game)\n";
    cout << "    3.  Search by word\n";
    cout << "    4.  View an example by number\n";
    cout << "\n";
    cout << "    0.  Back to Menu\n\n";

    int subChoice = readIntInRange("  Choose an option (0-4): ", 0, 4);
    if (subChoice == 0) {
        return;
    }

    if (subChoice == 1) {
        cout << "\n";
        cout << "  " << left
             << setw(5) << "ID"
             << setw(9) << "Type"
             << setw(31) << "Example Name"
             << setw(7) << "Lines"
             << "Topics\n";
        cout << clr(CLR_DIM);
        printDivider('-', TABLE_WIDTH);
        cout << clr(CLR_RESET);

        for (int i = 0; i < templateCount; i++) {
            cout << "  " << left
                 << setw(5) << templates[i].id
                 << clr(getDomainColor(templates[i].domain)) << setw(9) << templates[i].domain << clr(CLR_RESET)
                 << setw(31) << truncateText(templates[i].title, 29)
                 << setw(7) << templates[i].loc
                 << truncateText(templates[i].keyword, 12) << "\n";
        }
        cout << clr(CLR_DIM);
        printDivider('-', TABLE_WIDTH);
        cout << clr(CLR_RESET);
        cout << "  Total examples: " << templateCount << "\n";
    } else if (subChoice == 2) {
        cout << "\n  Types:  1 = Website   |   2 = App   |   3 = Game\n";
        int d = readIntInRange("  Pick a type (1-3): ", 1, 3);
        string domain = (d == 1) ? "Web" : (d == 2 ? "App" : "Game");
        int found = 0;

        cout << "\n";
        cout << "  " << clr(getDomainColor(domain)) << clr(CLR_BOLD)
             << domain << " Examples" << clr(CLR_RESET) << "\n";
        cout << clr(CLR_DIM);
        printDivider('-', TABLE_WIDTH);
        cout << clr(CLR_RESET);
        cout << "  " << left
             << setw(5) << "ID"
             << setw(32) << "Example Name"
             << setw(7) << "Lines"
             << "Topics\n";
        cout << clr(CLR_DIM);
        printDivider('-', TABLE_WIDTH);
        cout << clr(CLR_RESET);

        for (int i = 0; i < templateCount; i++) {
            if (templates[i].domain == domain) {
                cout << "  " << left
                     << setw(5) << templates[i].id
                     << setw(32) << truncateText(templates[i].title, 30)
                     << setw(7) << templates[i].loc
                     << truncateText(templates[i].keyword, 18) << "\n";
                found++;
            }
        }
        cout << clr(CLR_DIM);
        printDivider('-', TABLE_WIDTH);
        cout << clr(CLR_RESET);
        cout << "  Found: " << found << "\n";
    } else if (subChoice == 3) {
        string query = toLowerCase(readNonEmptyLine("\n  Search for a word (e.g. login, game, form): "));
        int found = 0;

        cout << "\n";
        cout << "  " << left
             << setw(5) << "ID"
             << setw(9) << "Type"
             << setw(31) << "Example Name"
             << setw(7) << "Lines"
             << "Topics\n";
        cout << clr(CLR_DIM);
        printDivider('-', TABLE_WIDTH);
        cout << clr(CLR_RESET);

        for (int i = 0; i < templateCount; i++) {
            string lowerTitle = toLowerCase(templates[i].title);
            string lowerKeys = toLowerCase(templates[i].keyword);
            if (lowerTitle.find(query) != string::npos || lowerKeys.find(query) != string::npos) {
                cout << "  " << left
                     << setw(5) << templates[i].id
                     << clr(getDomainColor(templates[i].domain)) << setw(9) << templates[i].domain << clr(CLR_RESET)
                     << setw(31) << truncateText(templates[i].title, 29)
                     << setw(7) << templates[i].loc
                     << truncateText(templates[i].keyword, 12) << "\n";
                found++;
            }
        }
        cout << clr(CLR_DIM);
        printDivider('-', TABLE_WIDTH);
        cout << clr(CLR_RESET);
        if (found == 0) {
            cout << "  No examples matched \"" << query << "\".\n";
        } else {
            cout << "  Found: " << found << "\n";
        }
    } else if (subChoice == 4) {
        int id = readIntInRange("\n  Enter example number: ", 1, 9999);
        int idx = findTemplateIndexById(templates, templateCount, id);
        if (idx == -1) {
            cout << "  No example found with number " << id << ".\n";
            return;
        }
        cout << "\n";
        cout << "  " << clr(CLR_BOLD) << templates[idx].title << clr(CLR_RESET)
             << clr(CLR_DIM) << "  (#" << templates[idx].id << " | "
             << templates[idx].domain << " | " << templates[idx].loc << " lines)"
             << clr(CLR_RESET) << "\n";
        printCodeWithLineNumbers(templates[idx].snippet);
    }
}

// ============================================================================
// MENU OPTION 4: ADD CUSTOM CODE TEMPLATE
// ============================================================================
void addCustomTemplate(CodeTemplate templates[], int &templateCount) {
    cout << "\n";
    printSimpleHeader("Save Your Own Code Example", CLR_BRIGHT_GREEN, "", 0, CLR_BRIGHT_GREEN,
                      "Keep reusable snippets handy");
    cout << "\n";

    if (templateCount >= MAX_TEMPLATES) {
        cout << "  Your saved library is full (" << MAX_TEMPLATES << " examples).\n";
        return;
    }

    cout << "  Type:  1 = Website   |   2 = App   |   3 = Game\n";
    int d = readIntInRange("  Pick a type (1-3): ", 1, 3);
    string domain = (d == 1) ? "Web" : (d == 2 ? "App" : "Game");

    string title = readNonEmptyLine("  Give it a short name: ");
    string keywords = toLowerCase(readNonEmptyLine("  Words to search it by (space-separated): "));

    cout << "\n  Paste your code below. Type " << clr(CLR_BRIGHT_GREEN) << "END"
         << clr(CLR_RESET) << " on a new line when done.\n";
    cout << clr(CLR_DIM) << "  Tip: use {{NAME}} anywhere you want a custom name later."
         << clr(CLR_RESET) << "\n\n";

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
        cout << "\n  Nothing was saved because the code was empty.\n";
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

    cout << "\n  " << clr(CLR_BRIGHT_GREEN) << "\xE2\x97\x8F Saved!" << clr(CLR_RESET)
         << " \"" << title << "\" (#" << nextId << ", "
         << templates[templateCount - 1].loc << " lines).\n";
}

// ============================================================================
// MENU OPTION 5: SESSION HISTORY & PRODUCTIVITY ANALYTICS
// ============================================================================
void showSessionReport(const SessionLog logs[], int logCount) {
    cout << "\n";
    printSimpleHeader("My Activity Summary", CLR_BRIGHT_MAGENTA, "", 0, CLR_BRIGHT_GREEN,
                      "Everything you've asked & built in this session");
    cout << "\n";

    if (logCount == 0) {
        cout << "  Nothing here yet!\n";
        cout << clr(CLR_DIM)
             << "  Try Option 1 (Ask a Question) or Option 2 (Pick a Helper) to get started."
             << clr(CLR_RESET) << "\n";
        return;
    }

    int totalLoc = 0;
    int webCount = 0;
    int appCount = 0;
    int gameCount = 0;
    int generalCount = 0;
    int maxLocIndex = 0;

    for (int i = 0; i < logCount; i++) {
        totalLoc += logs[i].generatedLoc;

        if (logs[i].assignedAgent == "Web Specialist") {
            webCount++;
        } else if (logs[i].assignedAgent == "App Specialist") {
            appCount++;
        } else if (logs[i].assignedAgent == "Game Specialist") {
            gameCount++;
        } else if (logs[i].assignedAgent == "General Specialist") {
            generalCount++;
        }

        if (logs[i].generatedLoc > logs[maxLocIndex].generatedLoc) {
            maxLocIndex = i;
        }
    }

    double minutesSaved = totalLoc * 0.45;

    cout << "  Questions answered : " << clr(CLR_BRIGHT_WHITE) << logCount << clr(CLR_RESET) << "\n";
    cout << "  Total code lines   : " << clr(CLR_BRIGHT_WHITE) << totalLoc << " lines" << clr(CLR_RESET) << "\n";
    cout << fixed << setprecision(0);
    cout << "  Est. time saved    : " << clr(CLR_BRIGHT_GREEN) << "~" << minutesSaved
         << " minutes" << clr(CLR_RESET) << "\n\n";

    cout << "    Web      ";
    printBar(webCount, logCount, 12, CLR_BRIGHT_CYAN);
    cout << "  " << webCount << "\n";
    cout << "    App      ";
    printBar(appCount, logCount, 12, CLR_BRIGHT_GREEN);
    cout << "  " << appCount << "\n";
    cout << "    Game     ";
    printBar(gameCount, logCount, 12, CLR_BRIGHT_MAGENTA);
    cout << "  " << gameCount << "\n";
    cout << "    General  ";
    printBar(generalCount, logCount, 12, CLR_BRIGHT_YELLOW);
    cout << "  " << generalCount << "\n\n";

    cout << "  " << left
         << setw(4) << "#"
         << setw(31) << "Question"
         << setw(20) << "Helper"
         << "Lines\n";
    cout << clr(CLR_DIM);
    printDivider('-', TABLE_WIDTH);
    cout << clr(CLR_RESET);

    for (int i = 0; i < logCount; i++) {
        string shortHelper = "General";
        if (logs[i].assignedAgent == "Web Specialist") shortHelper = "Website";
        else if (logs[i].assignedAgent == "App Specialist") shortHelper = "Mobile App";
        else if (logs[i].assignedAgent == "Game Specialist") shortHelper = "Game";

        cout << "  " << left
             << setw(4) << logs[i].queryId
             << setw(31) << truncateText(logs[i].prompt, 29)
             << setw(20) << shortHelper
             << logs[i].generatedLoc << "\n";
    }

    cout << clr(CLR_DIM);
    printDivider('-', TABLE_WIDTH);
    cout << clr(CLR_RESET);
}
