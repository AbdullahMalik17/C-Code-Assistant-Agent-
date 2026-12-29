// ============================================================================
// Project Title : AI Coding Assistant: Multi-Agent Developer Helper Console
// Course        : BSCS - 1st Semester, Programming Fundamentals (PF)
// Students Details 
// 1. Name : Muhammad Abdullah Athar                            Roll Number : F26BDATS1M02071
// 2. Name : Aiman Fatima                                       Roll Number : F26BDATS1M02031
// Headers Files : <iostream>, <string>, <iomanip>, <cctype>, <ctime>,
//                  <cstdlib>, <fstream>, <cstdio> (for live LLM API calls),
//                  <windows.h> (for Windows Console colors & UTF-8 headings)
// 
// ============================================================================

#include <iostream>
#include <string>
#include <iomanip>
#include <cctype>
#include <ctime>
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
string g_userName = "";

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
string getTimeGreeting();
string formatPersonalSubtitle();
const char* getDomainColor(const string &domain);
string getTeammateFirstName(const string &domain);
string getDomainFriendlyName(const string &domain);
string getTeammateIntro(const string &domain);
string getTeammateThinkingLine(const string &domain, int turnCount);
string getTeammateSignOff(const string &domain);
string getAgentLogName(const string &domain);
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
int utf8DisplayLen(const string &text);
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
string extractLatestCodeBlock(const string &replyText);
void saveReplySnippetToLibrary(CodeTemplate templates[], int &templateCount,
                               const string &domain, const string &replyText);
int runLiveAgentChat(const LLMConfig &llm, string &domain,
                     const string &initialPrompt,
                     CodeTemplate templates[], int &templateCount);
string routePromptWithLLM(const LLMConfig &llm, const string &userPrompt, bool &usedLLM);

// Initialization & Multi-Agent Functions
void initTemplates(CodeTemplate templates[], int &templateCount);
void runOrchestrator(CodeTemplate templates[], int &templateCount,
                     SessionLog logs[], int &logCount, const LLMConfig &llm,
                     const string &prefilledPrompt = "");
int runSpecialistWorkflow(CodeTemplate templates[], int &templateCount,
                          string &domain, string agentName, string userPrompt,
                          const LLMConfig &llm, bool autoLive);
int webSpecialistAgent(CodeTemplate templates[], int &templateCount,
                       string userPrompt, const LLMConfig &llm, bool autoLive);
int appSpecialistAgent(CodeTemplate templates[], int &templateCount,
                       string userPrompt, const LLMConfig &llm, bool autoLive);
int gameSpecialistAgent(CodeTemplate templates[], int &templateCount,
                        string userPrompt, const LLMConfig &llm, bool autoLive);
int generalSpecialistAgent(CodeTemplate templates[], int &templateCount,
                           string userPrompt, const LLMConfig &llm);
void directSpecialistConsult(CodeTemplate templates[], int &templateCount,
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

    // Main conversational hub loop
    do {
        clearScreen();
        cout << "\n";
        string hubSubtitle = formatPersonalSubtitle();
        if (llm.enabled) {
            printSimpleHeader("Your Coding Studio", CLR_BRIGHT_CYAN,
                              "\xE2\x97\x8F Live Team", 11, CLR_BRIGHT_GREEN,
                              hubSubtitle);
        } else {
            printSimpleHeader("Your Coding Studio", CLR_BRIGHT_CYAN,
                              "\xE2\x97\x8B Starter Mode", 14, CLR_BRIGHT_YELLOW,
                              hubSubtitle);
        }

        cout << "\n";
        cout << "    " << clr(CLR_BRIGHT_CYAN) << "1." << clr(CLR_RESET)
             << "  Chat About Anything     " << clr(CLR_DIM)
             << "(we'll loop in the best teammate)" << clr(CLR_RESET) << "\n";
        cout << "    " << clr(CLR_BRIGHT_CYAN) << "2." << clr(CLR_RESET)
             << "  Pick a Teammate         " << clr(CLR_DIM)
             << "(" << clr(CLR_BRIGHT_CYAN) << "Zara" << clr(CLR_RESET) << clr(CLR_DIM)
             << ", " << clr(CLR_BRIGHT_GREEN) << "Bilal" << clr(CLR_RESET) << clr(CLR_DIM)
             << ", " << clr(CLR_BRIGHT_MAGENTA) << "Hamza" << clr(CLR_RESET) << clr(CLR_DIM)
             << ", or " << clr(CLR_BRIGHT_YELLOW) << "Sara" << clr(CLR_RESET) << clr(CLR_DIM)
             << ")" << clr(CLR_RESET) << "\n";
        cout << "    " << clr(CLR_BRIGHT_CYAN) << "3." << clr(CLR_RESET)
             << "  Starter Code Library    " << clr(CLR_DIM)
             << "(browse & customize ready-made snippets)" << clr(CLR_RESET) << "\n";
        cout << "    " << clr(CLR_BRIGHT_CYAN) << "4." << clr(CLR_RESET)
             << "  Save a Code Snippet     " << clr(CLR_DIM)
             << "(keep your own reusable code)" << clr(CLR_RESET) << "\n";
        cout << "    " << clr(CLR_BRIGHT_CYAN) << "5." << clr(CLR_RESET)
             << "  Today's Coding Recap    " << clr(CLR_DIM)
             << "(see what we built together)" << clr(CLR_RESET) << "\n";
        cout << "    " << clr(CLR_BRIGHT_YELLOW) << "6." << clr(CLR_RESET)
             << "  AI & Profile Settings   " << clr(CLR_DIM)
             << "(API key, model, or your name)" << clr(CLR_RESET) << "\n";
        cout << "\n";
        cout << "    " << clr(CLR_BRIGHT_RED) << "0." << clr(CLR_RESET)
             << "  Wrap Up & Exit\n\n";

        cout << "  " << clr(CLR_DIM)
             << "Tip: Pick 0-6, or just type your coding question right here!"
             << clr(CLR_RESET) << "\n";
        cout << "  " << clr(CLR_BRIGHT_CYAN) << "> " << clr(CLR_RESET);

        string hubInput = "";
        if (!getline(cin, hubInput)) {
            choice = 0;
            break;
        }
        hubInput = trimString(hubInput);
        if (hubInput.empty()) {
            continue;
        }

        string lowerHub = toLowerCase(hubInput);
        string directQuestion = "";

        if (hubInput == "0" || lowerHub == "exit" || lowerHub == "quit" || lowerHub == "bye") {
            choice = 0;
        } else if (hubInput.length() == 1 && hubInput[0] >= '1' && hubInput[0] <= '6') {
            choice = hubInput[0] - '0';
        } else {
            choice = 1;
            directQuestion = hubInput;
        }

        switch (choice) {
            case 1:
                clearScreen();
                runOrchestrator(templates, templateCount, logs, logCount, llm, directQuestion);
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
            case 0: {
                cout << "\n";
                string farewell = g_userName.empty()
                    ? "Catch you next time! Happy building!"
                    : ("Great working with you, " + g_userName + "! Happy building!");
                printSimpleHeader(farewell, CLR_BRIGHT_GREEN, "", 0, CLR_BRIGHT_GREEN,
                                  "Zara, Bilal, Hamza & Sara are always one run away.");
                cout << "\n";
                break;
            }
            default:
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

// Pauses gently before returning to the main studio hub
void pauseForEnter() {
    cout << "\n" << clr(CLR_DIM) << "  Press Enter whenever you're ready to head back..." << clr(CLR_RESET);
    string dummy = "";
    if (!getline(cin, dummy)) {
        return;
    }
}

// Returns the ANSI color code if colors are enabled, otherwise empty string
string clr(const char* code) {
    if (!g_colorsEnabled || code == nullptr) {
        return "";
    }
    return string(code);
}

// Returns a natural time-of-day greeting using local system clock
string getTimeGreeting() {
    time_t now = time(nullptr);
    tm *localTm = localtime(&now);
    if (localTm == nullptr) {
        return "Hey there";
    }
    int hour = localTm->tm_hour;
    if (hour >= 5 && hour < 12) {
        return "Good morning";
    }
    if (hour >= 12 && hour < 17) {
        return "Good afternoon";
    }
    if (hour >= 17 && hour < 22) {
        return "Good evening";
    }
    return "Coding late tonight";
}

// Builds a warm personalized subtitle for the main studio header
string formatPersonalSubtitle() {
    string greet = getTimeGreeting();
    if (!g_userName.empty()) {
        return greet + ", " + g_userName + "! What are we building today?";
    }
    return greet + "! Your friendly dev team for web, apps & games";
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

// Maps domain ID to each human teammate's first name
string getTeammateFirstName(const string &domain) {
    if (domain == "Web") {
        return "Zara";
    }
    if (domain == "App") {
        return "Bilal";
    }
    if (domain == "Game") {
        return "Hamza";
    }
    return "Sara";
}

// Maps internal domain ID to a warm human teammate title
string getDomainFriendlyName(const string &domain) {
    if (domain == "Web") {
        return "Zara \xC2\xB7 Web Dev Partner";
    }
    if (domain == "App") {
        return "Bilal \xC2\xB7 Mobile App Partner";
    }
    if (domain == "Game") {
        return "Hamza \xC2\xB7 Game Dev Partner";
    }
    return "Sara \xC2\xB7 Coding & Logic Mentor";
}

// Friendly one-line greeting when a teammate joins the conversation
string getTeammateIntro(const string &domain) {
    string who = g_userName.empty() ? "there" : g_userName;
    if (domain == "Web") {
        return "Hey " + who + "! Zara here — let's build something clean for the web.";
    }
    if (domain == "App") {
        return "Hey " + who + "! Bilal here — let's get your mobile app feeling smooth.";
    }
    if (domain == "Game") {
        return "Hey " + who + "! Hamza here — excited to work on your game idea!";
    }
    return "Hi " + who + "! Sara here — let's walk through the code together step by step.";
}

// Natural, varied status lines while waiting for an AI reply
string getTeammateThinkingLine(const string &domain, int turnCount) {
    string name = getTeammateFirstName(domain);
    if (turnCount == 0) {
        if (domain == "Web") return name + " is sketching out the web solution...";
        if (domain == "App") return name + " is putting together your app layout...";
        if (domain == "Game") return name + " is working out the game mechanics...";
        return name + " is thinking through your question...";
    }
    if (turnCount % 2 == 1) {
        return name + " is writing up a follow-up for you...";
    }
    return name + " is checking the details...";
}

// Warm human sign-off when wrapping up a chat
string getTeammateSignOff(const string &domain) {
    string suffix = g_userName.empty() ? "!" : (", " + g_userName + "!");
    if (domain == "Web") {
        return "Zara: Anytime" + suffix + " Shout whenever you want to tweak the UI or API.";
    }
    if (domain == "App") {
        return "Bilal: Happy to help" + suffix + " Good luck with the app build.";
    }
    if (domain == "Game") {
        return "Hamza: That was fun" + suffix + " Keep iterating on that game loop!";
    }
    return "Sara: Glad we walked through it" + suffix + " Come back anytime you hit a tricky bug.";
}

// Maps domain ID to internal SessionLog agent identifier
string getAgentLogName(const string &domain) {
    if (domain == "Web") return "Web Specialist";
    if (domain == "App") return "App Specialist";
    if (domain == "Game") return "Game Specialist";
    return "General Specialist";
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
    int contentLen = 2 + utf8DisplayLen(displayTitle);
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
        int rightPad = innerWidth - 2 - utf8DisplayLen(displaySub);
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

// Counts visible UTF-8 characters (ignoring UTF-8 continuation bytes 10xxxxxx)
int utf8DisplayLen(const string &text) {
    int cols = 0;
    for (int i = 0; i < (int)text.length(); i++) {
        unsigned char c = static_cast<unsigned char>(text[i]);
        if ((c & 0xC0) != 0x80) {
            cols++;
        }
    }
    return cols;
}

// Truncates UTF-8 text cleanly on character boundaries to fit a fixed-width column
string truncateText(string text, int maxLen) {
    if (utf8DisplayLen(text) <= maxLen) {
        return text;
    }
    int targetCols = (maxLen <= 3) ? maxLen : (maxLen - 3);
    int cols = 0;
    int byteEnd = 0;
    while (byteEnd < (int)text.length()) {
        unsigned char c = static_cast<unsigned char>(text[byteEnd]);
        if ((c & 0xC0) != 0x80) {
            if (cols == targetCols) {
                break;
            }
            cols++;
        }
        byteEnd++;
    }
    if (maxLen <= 3) {
        return text.substr(0, byteEnd);
    }
    return text.substr(0, byteEnd) + "...";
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
        if (!(cin >> value)) {
            if (cin.eof()) {
                return minVal;
            }
            cin.clear();
            cin.ignore(10000, '\n');
            cout << clr(CLR_BRIGHT_YELLOW)
                 << "  No worries — just enter a number from " << minVal << " to " << maxVal << "."
                 << clr(CLR_RESET) << "\n";
        } else if (value < minVal || value > maxVal) {
            cin.ignore(10000, '\n');
            cout << clr(CLR_BRIGHT_YELLOW)
                 << "  Pick any number between " << minVal << " and " << maxVal << "."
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
        if (!getline(cin, line)) {
            return "";
        }
        line = trimString(line);

        if (line.empty()) {
            cout << clr(CLR_BRIGHT_YELLOW)
                 << "  Go ahead and type a quick message first!"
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

// Prompts for optional display name + API key at startup, or opens Profile & AI Settings (Option 6).
// Auto-detects OpenRouter (sk-or-), Gemini (AIza), Groq (gsk_), or OpenAI (sk-).
void configureLLM(LLMConfig &llm, bool isStartup) {
    if (isStartup) {
        cout << "\n";
        printSimpleHeader("Welcome to Your Coding Studio", CLR_BRIGHT_CYAN, "", 0, CLR_BRIGHT_GREEN,
                          getTimeGreeting() + "! Meet Zara, Bilal, Hamza & Sara.");
        cout << "\n  Before we dive in, what should the team call you? "
             << clr(CLR_DIM) << "(press Enter to skip)" << clr(CLR_RESET) << "\n";
        cout << "  " << clr(CLR_BRIGHT_CYAN) << "Your first name: " << clr(CLR_RESET);
        string nameInput = "";
        if (getline(cin, nameInput)) {
            g_userName = trimString(nameInput);
        }
        if (!g_userName.empty()) {
            cout << clr(CLR_BRIGHT_GREEN) << "  Awesome — glad you're here, "
                 << g_userName << "!" << clr(CLR_RESET) << "\n";
        }

        if (loadKeyFromEnvOrFile(llm)) {
            cout << "\n  " << clr(CLR_DIM) << "Found your saved " << llm.provider
                 << " key — waking up the team..." << clr(CLR_RESET) << flush;
            if (!testLLMConnection(llm)) {
                llm.enabled = false;
                cout << clr(CLR_BRIGHT_YELLOW)
                     << "  Starting in Starter Mode for now (you can reconnect anytime in Option 6).\n"
                     << clr(CLR_RESET);
            }
            return;
        }

        cout << "\n  Have an AI API key? Paste it below for live back-and-forth chat,\n";
        cout << "  or just press Enter to start right away with our Starter Code Library.\n";
        cout << clr(CLR_DIM) << "  (Works with OpenRouter, Google Gemini, Groq, and OpenAI keys)"
             << clr(CLR_RESET) << "\n";
    } else {
        cout << "\n";
        string statusSub = llm.enabled
            ? ("Connected via " + llm.provider + " (" + llm.model + ")")
            : "Currently in Starter Mode (offline code examples)";
        printSimpleHeader("AI & Profile Settings", CLR_BRIGHT_YELLOW,
                          llm.enabled ? "\xE2\x97\x8F Connected" : "\xE2\x97\x8B Starter Mode",
                          llm.enabled ? 11 : 14,
                          llm.enabled ? CLR_BRIGHT_GREEN : CLR_BRIGHT_YELLOW,
                          statusSub);
        cout << "\n";
        cout << "  Your display name : " << clr(CLR_BRIGHT_WHITE)
             << (g_userName.empty() ? "(not set)" : g_userName) << clr(CLR_RESET) << "\n\n";
        cout << "    1.  Connect or update AI API key & model\n";
        cout << "    2.  Change what the team calls you\n";
        cout << "    3.  Switch to Offline Starter Mode\n";
        cout << "\n    0.  Keep everything as-is & go back\n\n";

        int settingPick = readIntInRange("  What would you like to update? (0-3): ", 0, 3);
        if (settingPick == 0) {
            return;
        }
        if (settingPick == 2) {
            cout << "\n  What should we call you? "
                 << clr(CLR_DIM) << "(leave blank to clear)" << clr(CLR_RESET) << ": ";
            string newName = "";
            if (getline(cin, newName)) {
                g_userName = trimString(newName);
            }
            if (g_userName.empty()) {
                cout << clr(CLR_BRIGHT_YELLOW) << "  Got it — we'll keep things casual without a name.\n"
                     << clr(CLR_RESET);
            } else {
                cout << clr(CLR_BRIGHT_GREEN) << "  Updated! We'll call you " << g_userName << " from now on.\n"
                     << clr(CLR_RESET);
            }
            return;
        }
        if (settingPick == 3) {
            llm.apiKey = "";
            llm.enabled = false;
            cout << clr(CLR_BRIGHT_YELLOW)
                 << "\n  Switched to Starter Mode — offline templates are ready whenever you need them.\n"
                 << clr(CLR_RESET);
            return;
        }
        cout << "\n  Paste your API key below " << clr(CLR_DIM)
             << "(or press Enter to cancel)" << clr(CLR_RESET) << ":\n";
    }

    cout << "\n  " << clr(CLR_BRIGHT_YELLOW) << "API Key: " << clr(CLR_RESET);
    string keyInput = "";
    if (!getline(cin, keyInput)) {
        return;
    }
    keyInput = trimString(keyInput);

    if (keyInput.empty()) {
        if (isStartup) {
            llm.apiKey = "";
            llm.enabled = false;
            cout << clr(CLR_BRIGHT_YELLOW)
                 << "\n  Starting in Starter Mode — let's explore some ready-made examples!"
                 << clr(CLR_RESET) << "\n";
        } else {
            cout << clr(CLR_DIM) << "  No changes made to your current AI settings.\n" << clr(CLR_RESET);
        }
        return;
    }

    applyProviderFromKey(llm, keyInput, true);
    cout << clr(CLR_BRIGHT_CYAN) << "  Nice — detected " << llm.provider
         << "  |  Default model: " << llm.model << clr(CLR_RESET) << "\n";

    cout << "  " << clr(CLR_DIM)
         << "Custom model (press Enter to stick with \"" << llm.model << "\"): "
         << clr(CLR_RESET);
    string modelInput = "";
    if (getline(cin, modelInput)) {
        modelInput = trimString(modelInput);
    }
    string lowerModelInput = toLowerCase(modelInput);
    if (!modelInput.empty() && lowerModelInput != "default" &&
        lowerModelInput != "auto" && lowerModelInput != "none") {
        llm.model = modelInput;
    }

    cout << "\n  " << clr(CLR_DIM) << "Saying hello to " << llm.provider << "..." << clr(CLR_RESET) << "\n";
    if (testLLMConnection(llm)) {
        cout << clr(CLR_BRIGHT_GREEN)
             << "  \xE2\x97\x8F Everyone's online! Zara, Bilal, Hamza & Sara are ready to chat."
             << clr(CLR_RESET) << "\n";
    } else {
        cout << clr(CLR_BRIGHT_YELLOW)
             << "  We saved your key, though the quick ping didn't go through yet.\n"
             << "  You can double-check it anytime under Option 6 (AI & Profile Settings)."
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

// Returns a warm, conversational human-teammate system prompt for each specialist
string getSpecialistSystemPrompt(const string &domain) {
    string userContext = g_userName.empty()
        ? "Speak warmly like a supportive human coding partner pairing with a friend. "
        : ("You are pairing with " + g_userName +
           ". Use their name naturally once in a while (not in every message) like a real teammate. ");

    string humanStyle =
        "Use natural, conversational English with contractions. Never sound stiff or say 'As an AI'. "
        "Start by briefly acknowledging what they're building or stuck on in 1-2 friendly sentences, "
        "share clean, ready-to-run code when helpful, explain tricky parts in plain words, "
        "and end with one casual, helpful next-step idea or follow-up question.";

    if (domain == "Web") {
        return "You are Zara, a warm, upbeat Senior Full-Stack Web Developer (HTML, CSS, JavaScript, "
               "TypeScript, React, Next.js, Tailwind CSS, Node.js, and REST APIs). " +
               userContext + humanStyle;
    }
    if (domain == "App") {
        return "You are Bilal, a friendly, practical Mobile App Developer (Flutter, Android/Kotlin, "
               "iOS/Swift, smooth mobile UI, forms, and state management). " +
               userContext + humanStyle;
    }
    if (domain == "Game") {
        return "You are Hamza, an enthusiastic Indie Game Developer (C++, Unity, Godot, 2D/3D game loops, "
               "physics, feel, collisions, and scoring systems). " +
               userContext + humanStyle;
    }
    return "You are Sara, a patient, encouraging Software Engineer and CS Mentor (C++, Python, Java, SQL, "
           "data structures, algorithms, debugging, and core programming concepts). " +
           userContext + humanStyle;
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

// Extracts the last fenced ```code``` block from an assistant reply (or full trimmed reply if none)
string extractLatestCodeBlock(const string &replyText) {
    size_t fenceStart = replyText.rfind("```");
    if (fenceStart == string::npos) {
        return trimString(replyText);
    }
    // Find the matching opening fence before the closing fence
    if (fenceStart == 0) {
        return trimString(replyText);
    }
    size_t openFence = replyText.rfind("```", fenceStart - 1);
    if (openFence == string::npos) {
        return trimString(replyText);
    }
    size_t codeBegin = replyText.find('\n', openFence);
    if (codeBegin == string::npos || codeBegin >= fenceStart) {
        return trimString(replyText);
    }
    return trimString(replyText.substr(codeBegin + 1, fenceStart - codeBegin - 1));
}

// Saves a code block from the live conversation straight into the Starter Code Library
void saveReplySnippetToLibrary(CodeTemplate templates[], int &templateCount,
                               const string &domain, const string &replyText) {
    if (templateCount >= MAX_TEMPLATES) {
        cout << clr(CLR_BRIGHT_YELLOW)
             << "  Your Starter Library is full (" << MAX_TEMPLATES << " items) right now.\n"
             << clr(CLR_RESET);
        return;
    }
    if (trimString(replyText).empty()) {
        cout << clr(CLR_BRIGHT_YELLOW) << "  There isn't a reply to save yet!\n" << clr(CLR_RESET);
        return;
    }

    string extracted = extractLatestCodeBlock(replyText);
    if (extracted.empty()) {
        cout << clr(CLR_BRIGHT_YELLOW) << "  Couldn't find any code in that reply to save.\n" << clr(CLR_RESET);
        return;
    }

    string saveDomain = (domain == "App" || domain == "Game") ? domain : "Web";
    string title = readNonEmptyLine("  Give this snippet a quick title: ");
    if (title.empty()) {
        return;
    }
    string tags = toLowerCase(readNonEmptyLine("  A couple of search words (space-separated): "));

    int nextId = (templateCount == 0) ? 1 : (templates[templateCount - 1].id + 1);
    templates[templateCount].id = nextId;
    templates[templateCount].domain = saveDomain;
    templates[templateCount].title = title;
    templates[templateCount].keyword = tags.empty() ? toLowerCase(title) : tags;
    templates[templateCount].snippet = extracted;
    templates[templateCount].loc = countLines(extracted);
    templateCount++;

    cout << clr(CLR_BRIGHT_GREEN) << "  \xE2\x97\x8F Saved \"" << title << "\" (#" << nextId
         << ", " << templates[templateCount - 1].loc << " lines) to your Starter Library!\n"
         << clr(CLR_RESET);
}

// Runs a live AI answer + natural multi-turn conversation loop with the active teammate.
// Supports 'save' (save code to library), 'switch' (bring in another teammate), and warm sign-offs.
int runLiveAgentChat(const LLMConfig &llm, string &domain,
                     const string &initialPrompt,
                     CodeTemplate templates[], int &templateCount) {
    ChatMessage history[MAX_CHAT_HISTORY];
    int historyCount = 0;
    int totalLines = 0;
    int turnCount = 0;
    string currentPrompt = initialPrompt;
    string lastReply = "";
    bool firstTurn = true;

    cout << "\n  " << clr(getDomainColor(domain)) << "\xE2\x97\x8F "
         << clr(CLR_RESET) << clr(CLR_DIM) << getTeammateIntro(domain)
         << clr(CLR_RESET) << "\n";

    while (true) {
        const char* accentColor = getDomainColor(domain);
        string helperLabel = getDomainFriendlyName(domain);
        string systemPrompt = getSpecialistSystemPrompt(domain);
        string replyText = "";
        string errorMsg = "";
        int httpCode = 0;

        string thinkingMsg = getTeammateThinkingLine(domain, turnCount);
        cout << "\n  " << clr(CLR_DIM) << thinkingMsg << clr(CLR_RESET) << flush;

        bool ok = callLLMChat(llm, systemPrompt, history, historyCount,
                              currentPrompt, replyText, errorMsg, httpCode);

        // Clear the thinking status line cleanly
        cout << "\r" << string(thinkingMsg.length() + 6, ' ') << "\r" << flush;

        if (!ok) {
            cout << "  " << clr(CLR_BRIGHT_RED) << errorMsg << clr(CLR_RESET) << "\n";
            if (firstTurn) {
                return 0; // Signal caller to fall back to offline starter examples
            }
            cout << "  " << clr(CLR_DIM)
                 << "Feel free to try your message again, or press Enter to head back."
                 << clr(CLR_RESET) << "\n";
        } else {
            int turnLines = countLines(replyText);
            totalLines += turnLines;
            lastReply = replyText;
            turnCount++;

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

        while (true) {
            cout << "\n  " << clr(CLR_BRIGHT_CYAN)
                 << (g_userName.empty() ? "You" : g_userName) << " "
                 << clr(CLR_DIM) << "(ask follow-up \xC2\xB7 'save' code \xC2\xB7 'switch' teammate \xC2\xB7 Enter to finish)"
                 << clr(CLR_RESET) << clr(CLR_BRIGHT_CYAN) << ": " << clr(CLR_RESET);

            string followUp = "";
            if (!getline(cin, followUp)) {
                return totalLines;
            }
            followUp = trimString(followUp);
            string lowerFollow = toLowerCase(followUp);

            if (followUp.empty() || lowerFollow == "done" || lowerFollow == "back" ||
                lowerFollow == "menu" || lowerFollow == "bye" || lowerFollow == "thanks" ||
                lowerFollow == "thank you" || lowerFollow == "thx") {
                cout << "\n  " << clr(getDomainColor(domain)) << getTeammateSignOff(domain)
                     << clr(CLR_RESET) << "\n";
                return totalLines;
            }

            if (lowerFollow == "save") {
                saveReplySnippetToLibrary(templates, templateCount, domain, lastReply);
                continue;
            }

            if (lowerFollow == "switch") {
                cout << "\n  Who should jump into the chat?\n";
                cout << "    1. Zara (Web)   2. Bilal (App)   3. Hamza (Game)   4. Sara (General)\n";
                int nextPick = readIntInRange("  Pick a teammate (1-4): ", 1, 4);
                if (nextPick == 1) domain = "Web";
                else if (nextPick == 2) domain = "App";
                else if (nextPick == 3) domain = "Game";
                else domain = "General";

                cout << "  " << clr(getDomainColor(domain)) << "\xE2\x97\x8F "
                     << getTeammateIntro(domain) << clr(CLR_RESET) << "\n";
                continue;
            }

            currentPrompt = followUp;
            break;
        }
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
// ORCHESTRATOR AGENT (Analyzes prompt, computes confidence, routes to teammate)
// ============================================================================
void runOrchestrator(CodeTemplate templates[], int &templateCount,
                     SessionLog logs[], int &logCount, const LLMConfig &llm,
                     const string &prefilledPrompt) {
    cout << "\n";
    if (llm.enabled) {
        printSimpleHeader("Chat With Your Coding Team", CLR_BRIGHT_CYAN,
                          "\xE2\x97\x8F Live Team", 11, CLR_BRIGHT_GREEN,
                          "Tell us what you're building — we'll loop in a teammate");
    } else {
        printSimpleHeader("Chat With Your Coding Team", CLR_BRIGHT_YELLOW,
                          "\xE2\x97\x8B Starter Mode", 14, CLR_BRIGHT_YELLOW,
                          "Describe what you're building to match a starter template");
    }
    cout << "\n";

    string rawPrompt = trimString(prefilledPrompt);
    if (!rawPrompt.empty()) {
        cout << "  " << clr(CLR_BRIGHT_CYAN) << (g_userName.empty() ? "You" : g_userName)
             << ": " << clr(CLR_RESET) << rawPrompt << "\n";
    } else {
        string askLine = g_userName.empty()
            ? "  What are you building or stuck on today? "
            : ("  What are we working on, " + g_userName + "? ");
        rawPrompt = readNonEmptyLine(askLine);
        if (rawPrompt.empty()) {
            return;
        }
    }
    string lowerPrompt = toLowerCase(rawPrompt);

    // Step 1: Try real LLM routing if an API key is active
    bool routedByLLM = false;
    if (llm.enabled) {
        cout << "  " << clr(CLR_DIM) << "Finding the best teammate for this..."
             << clr(CLR_RESET) << flush;
    }
    string llmDomain = routePromptWithLLM(llm, rawPrompt, routedByLLM);
    if (llm.enabled) {
        cout << "\r                                           \r" << flush;
    }

    // Baseline domain keyword banks for quick intent detection (and offline fallback)
    string webBaseKeys = "web website html css javascript js react next tailwind api rest endpoint backend frontend login navbar server";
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
    int winningScore = webScore;

    if (appScore > winningScore) {
        recommendedChoice = 2;
        winningDomain = "App";
        winningScore = appScore;
    }
    if (gameScore > winningScore) {
        recommendedChoice = 3;
        winningDomain = "Game";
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
        } else if (llmDomain == "App") {
            recommendedChoice = 2;
        } else if (llmDomain == "Game") {
            recommendedChoice = 3;
        } else {
            recommendedChoice = 4;
        }
        confidence = 95.0;
    }

    int finalChoice = recommendedChoice;
    double loggedConfidence = confidence;

    // In Starter (Offline) Mode, let the user confirm or pick another teammate warmly
    if (!llm.enabled) {
        cout << "\n";
        cout << "  " << clr(CLR_BOLD) << "Suggested Teammate: " << clr(CLR_RESET)
             << clr(getDomainColor(winningDomain)) << getDomainFriendlyName(winningDomain)
             << clr(CLR_RESET)
             << clr(CLR_DIM) << "  (" << fixed << setprecision(0)
             << confidence << "% match)" << clr(CLR_RESET) << "\n";
        cout << clr(CLR_DIM);
        printDivider('-', TABLE_WIDTH);
        cout << clr(CLR_RESET);
        cout << "  1. Continue with " << getTeammateFirstName(winningDomain) << "\n";
        cout << "  2. Switch to a different teammate (Zara / Bilal / Hamza)\n\n";
        int routeOption = readIntInRange("  Sound good? (1-2): ", 1, 2);

        if (routeOption == 2) {
            cout << "\n";
            cout << "    1. Zara  \xC2\xB7 Web Dev Partner     (HTML, CSS, JS, APIs)\n";
            cout << "    2. Bilal \xC2\xB7 Mobile App Partner  (Flutter, Android, iOS)\n";
            cout << "    3. Hamza \xC2\xB7 Game Dev Partner    (2D/3D, physics, scoring)\n\n";
            finalChoice = readIntInRange("  Who would you like to pair with? (1-3): ", 1, 3);
            loggedConfidence = 100.0;
        }
    }

    string activeDomain = "Web";
    if (finalChoice == 2) activeDomain = "App";
    else if (finalChoice == 3) activeDomain = "Game";
    else if (finalChoice == 4) activeDomain = "General";

    int generatedLoc = 0;
    if (activeDomain == "General" && !llm.enabled) {
        generatedLoc = generalSpecialistAgent(templates, templateCount, rawPrompt, llm);
    } else {
        generatedLoc = runSpecialistWorkflow(templates, templateCount, activeDomain,
                                             getAgentLogName(activeDomain), rawPrompt, llm, llm.enabled);
    }

    if (generatedLoc > 0) {
        recordSessionLog(logs, logCount, rawPrompt, getAgentLogName(activeDomain),
                         loggedConfidence, generatedLoc);
        cout << clr(CLR_DIM) << "  Added to Today's Coding Recap." << clr(CLR_RESET) << "\n";
    }
}

// ============================================================================
// SPECIALIST AGENTS (Live Teammate Chat + friendly offline starter fallback)
// ============================================================================
int runSpecialistWorkflow(CodeTemplate templates[], int &templateCount,
                          string &domain, string agentName, string userPrompt,
                          const LLMConfig &llm, bool autoLive) {
    (void)agentName;
    string lowerPrompt = toLowerCase(userPrompt);

    // Step 2: Let the teammate chat directly via the live LLM
    if (llm.enabled) {
        bool useLive = autoLive;
        if (!autoLive) {
            cout << "  1. Chat live with " << getTeammateFirstName(domain) << "\n";
            cout << "  2. Browse " << getTeammateFirstName(domain) << "'s offline starter templates\n";
            int modeChoice = readIntInRange("  How would you like to work? (1-2): ", 1, 2);
            useLive = (modeChoice == 1);
        }

        if (useLive) {
            int liveLines = runLiveAgentChat(llm, domain, userPrompt, templates, templateCount);
            if (liveLines > 0) {
                return liveLines;
            }
            if (domain == "General") {
                cout << "  Sara needs an active AI connection for open-ended coding chat (see Option 6).\n";
                return 0;
            }
            cout << clr(CLR_DIM) << "  Pulling up " << getTeammateFirstName(domain)
                 << "'s offline starter templates instead...\n" << clr(CLR_RESET);
        }
    }

    cout << "\n";
    printSimpleHeader(getDomainFriendlyName(domain), getDomainColor(domain),
                      "\xE2\x97\x8B Starter Mode", 14, CLR_BRIGHT_YELLOW,
                      getTeammateFirstName(domain) + "'s ready-to-customize starter code");
    cout << "\n";
    cout << "  " << clr(getDomainColor(domain)) << getTeammateFirstName(domain) << ": "
         << clr(CLR_RESET)
         << "\"We're offline right now, so I pulled my starter templates for you!\"\n\n";

    // Find best matching template in this domain so we can highlight it warmly
    int bestId = -1;
    int bestHits = 0;
    for (int i = 0; i < templateCount; i++) {
        if (templates[i].domain == domain) {
            int hits = countKeywordHits(lowerPrompt, toLowerCase(templates[i].keyword));
            if (hits > bestHits) {
                bestHits = hits;
                bestId = templates[i].id;
            }
        }
    }

    cout << "  " << left
         << setw(5) << "ID"
         << setw(31) << "Starter Template"
         << setw(8) << "Lines"
         << "Fit\n";
    cout << clr(CLR_DIM);
    printDivider('-', TABLE_WIDTH);
    cout << clr(CLR_RESET);

    int availableCount = 0;
    for (int i = 0; i < templateCount; i++) {
        if (templates[i].domain == domain) {
            int hits = countKeywordHits(lowerPrompt, toLowerCase(templates[i].keyword));
            string fitTag = (templates[i].id == bestId && bestHits > 0)
                ? (clr(CLR_BRIGHT_GREEN) + "\xE2\x98\x85 Best fit (" + to_string(hits) + ")" + clr(CLR_RESET))
                : (hits > 0 ? (to_string(hits) + " keyword match") : clr(CLR_DIM) + string("Ready to use") + clr(CLR_RESET));

            cout << "  " << left
                 << setw(5) << templates[i].id
                 << setw(31) << truncateText(templates[i].title, 29)
                 << setw(8) << templates[i].loc
                 << fitTag << "\n";
            availableCount++;
        }
    }
    cout << clr(CLR_DIM);
    printDivider('-', TABLE_WIDTH);
    cout << clr(CLR_RESET);

    if (availableCount == 0) {
        cout << "  No starter templates saved for " << domain << " yet.\n";
        return 0;
    }

    int selectedIndex = -1;
    while (selectedIndex == -1) {
        int chosenId = readIntInRange("  Which template number should we customize? (0 to go back): ", 0, 9999);
        if (chosenId == 0) {
            cout << "  No problem — heading back.\n";
            return 0;
        }
        int idx = findTemplateIndexById(templates, templateCount, chosenId);
        if (idx == -1) {
            cout << "  Hmm, couldn't find #" << chosenId << " — pick one of the IDs above.\n";
        } else if (templates[idx].domain != domain) {
            cout << "  Template #" << chosenId << " belongs to "
                 << getTeammateFirstName(templates[idx].domain) << "'s "
                 << templates[idx].domain << " collection.\n";
        } else {
            selectedIndex = idx;
        }
    }

    string customName = readNonEmptyLine("  What project or component name should I plug in? ");
    if (customName.empty()) {
        customName = "MyProject";
    }
    string generatedCode = replacePlaceholder(templates[selectedIndex].snippet, "{{NAME}}", customName);
    int generatedLoc = countLines(generatedCode);

    cout << "\n";
    cout << "  " << clr(getDomainColor(domain)) << getTeammateFirstName(domain) << ": "
         << clr(CLR_RESET) << "\"Here's your customized "
         << clr(CLR_BOLD) << templates[selectedIndex].title << clr(CLR_RESET)
         << " for " << clr(CLR_BRIGHT_WHITE) << customName << clr(CLR_RESET)
         << " (" << generatedLoc << " lines):\"\n";
    printCodeWithLineNumbers(generatedCode);
    cout << "  " << clr(CLR_DIM)
         << "Tip: Copy the code above into your project, or connect an API key in Option 6 for custom follow-ups!"
         << clr(CLR_RESET) << "\n";

    return generatedLoc;
}

int webSpecialistAgent(CodeTemplate templates[], int &templateCount,
                       string userPrompt, const LLMConfig &llm, bool autoLive) {
    string domain = "Web";
    return runSpecialistWorkflow(templates, templateCount, domain, "Web Specialist", userPrompt, llm, autoLive);
}

int appSpecialistAgent(CodeTemplate templates[], int &templateCount,
                       string userPrompt, const LLMConfig &llm, bool autoLive) {
    string domain = "App";
    return runSpecialistWorkflow(templates, templateCount, domain, "App Specialist", userPrompt, llm, autoLive);
}

int gameSpecialistAgent(CodeTemplate templates[], int &templateCount,
                        string userPrompt, const LLMConfig &llm, bool autoLive) {
    string domain = "Game";
    return runSpecialistWorkflow(templates, templateCount, domain, "Game Specialist", userPrompt, llm, autoLive);
}

int generalSpecialistAgent(CodeTemplate templates[], int &templateCount,
                           string userPrompt, const LLMConfig &llm) {
    if (!llm.enabled) {
        cout << "\n";
        printHeading(getDomainFriendlyName("General"), CLR_BRIGHT_YELLOW,
                     "Connect a live AI key so Sara can walk through custom questions");
        cout << "\n  Sara handles open-ended C++, Python, DSA, and debugging conversations.\n";
        cout << "  Pop over to Option 6 (AI & Profile Settings) to paste a free Gemini, Groq, or OpenRouter key!\n";
        return 0;
    }
    string domain = "General";
    return runSpecialistWorkflow(templates, templateCount, domain, "General Specialist", userPrompt, llm, true);
}

// Menu Option 2: Talk directly to a chosen teammate
void directSpecialistConsult(CodeTemplate templates[], int &templateCount,
                             SessionLog logs[], int &logCount, const LLMConfig &llm) {
    cout << "\n";
    printSimpleHeader("Meet Your Coding Team", CLR_BRIGHT_CYAN, "", 0, CLR_BRIGHT_GREEN,
                      "Pick who you'd like to pair up with right now");
    cout << "\n";
    cout << "    " << clr(CLR_BRIGHT_CYAN) << "1." << clr(CLR_RESET)
         << "  Zara   \xC2\xB7 Web Dev Partner       " << clr(CLR_DIM)
         << "(HTML, CSS, JS, React, Next.js, APIs)" << clr(CLR_RESET) << "\n";
    cout << "    " << clr(CLR_BRIGHT_GREEN) << "2." << clr(CLR_RESET)
         << "  Bilal  \xC2\xB7 Mobile App Partner    " << clr(CLR_DIM)
         << "(Flutter, Android, iOS, smooth UI)" << clr(CLR_RESET) << "\n";
    cout << "    " << clr(CLR_BRIGHT_MAGENTA) << "3." << clr(CLR_RESET)
         << "  Hamza  \xC2\xB7 Game Dev Partner      " << clr(CLR_DIM)
         << "(2D/3D, Unity, Godot, C++, physics)" << clr(CLR_RESET) << "\n";
    cout << "    " << clr(CLR_BRIGHT_YELLOW) << "4." << clr(CLR_RESET)
         << "  Sara   \xC2\xB7 Coding & Logic Mentor " << clr(CLR_DIM)
         << "(C++, Python, DSA, debugging, CS)" << clr(CLR_RESET) << "\n";
    cout << "\n";
    cout << "    " << clr(CLR_BRIGHT_RED) << "0." << clr(CLR_RESET)
         << "  Back to Studio\n\n";

    int pick = readIntInRange("  Who would you like to chat with? (0-4): ", 0, 4);
    if (pick == 0) {
        return;
    }

    string activeDomain = "Web";
    if (pick == 2) activeDomain = "App";
    else if (pick == 3) activeDomain = "Game";
    else if (pick == 4) activeDomain = "General";

    string askPrompt = "\n  What would you like to ask " + getTeammateFirstName(activeDomain) + "? ";
    string userPrompt = readNonEmptyLine(askPrompt);
    if (userPrompt.empty()) {
        return;
    }

    int generatedLoc = 0;
    if (activeDomain == "General" && !llm.enabled) {
        generatedLoc = generalSpecialistAgent(templates, templateCount, userPrompt, llm);
    } else {
        generatedLoc = runSpecialistWorkflow(templates, templateCount, activeDomain,
                                             getAgentLogName(activeDomain), userPrompt, llm, llm.enabled);
    }

    if (generatedLoc > 0) {
        recordSessionLog(logs, logCount, userPrompt, getAgentLogName(activeDomain), 100.0, generatedLoc);
        cout << clr(CLR_DIM) << "  Added to Today's Coding Recap." << clr(CLR_RESET) << "\n";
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
// MENU OPTION 5: TODAY'S CODING RECAP & PRODUCTIVITY SUMMARY
// ============================================================================
void showSessionReport(const SessionLog logs[], int logCount) {
    cout << "\n";
    string recapSub = g_userName.empty()
        ? "Everything we've brainstormed & built together this session"
        : ("Look at everything you've built today, " + g_userName + "!");
    printSimpleHeader("Today's Coding Recap", CLR_BRIGHT_MAGENTA, "", 0, CLR_BRIGHT_GREEN,
                      recapSub);
    cout << "\n";

    if (logCount == 0) {
        cout << "  Our session board is still blank!\n";
        cout << clr(CLR_DIM)
             << "  Ask a question right from the main screen or pick a teammate to get rolling."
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

    cout << "  Conversations completed : " << clr(CLR_BRIGHT_WHITE) << logCount << clr(CLR_RESET) << "\n";
    cout << "  Lines of code crafted   : " << clr(CLR_BRIGHT_WHITE) << totalLoc << " lines" << clr(CLR_RESET) << "\n";
    cout << fixed << setprecision(0);
    cout << "  Estimated time saved    : " << clr(CLR_BRIGHT_GREEN) << "~" << minutesSaved
         << " minutes" << clr(CLR_RESET) << "\n";
    cout << "  Biggest build so far    : " << clr(CLR_BRIGHT_CYAN)
         << "\"" << truncateText(logs[maxLocIndex].prompt, 32) << "\""
         << clr(CLR_DIM) << " (" << logs[maxLocIndex].generatedLoc << " lines)"
         << clr(CLR_RESET) << "\n\n";

    cout << "    Zara (Web)     ";
    printBar(webCount, logCount, 12, CLR_BRIGHT_CYAN);
    cout << "  " << webCount << "\n";
    cout << "    Bilal (App)    ";
    printBar(appCount, logCount, 12, CLR_BRIGHT_GREEN);
    cout << "  " << appCount << "\n";
    cout << "    Hamza (Game)   ";
    printBar(gameCount, logCount, 12, CLR_BRIGHT_MAGENTA);
    cout << "  " << gameCount << "\n";
    cout << "    Sara (General) ";
    printBar(generalCount, logCount, 12, CLR_BRIGHT_YELLOW);
    cout << "  " << generalCount << "\n\n";

    cout << "  " << left
         << setw(4) << "#"
         << setw(30) << "What You Worked On"
         << setw(21) << "Teammate"
         << "Lines\n";
    cout << clr(CLR_DIM);
    printDivider('-', TABLE_WIDTH);
    cout << clr(CLR_RESET);

    for (int i = 0; i < logCount; i++) {
        string shortHelper = "Sara (General)";
        if (logs[i].assignedAgent == "Web Specialist") shortHelper = "Zara (Web)";
        else if (logs[i].assignedAgent == "App Specialist") shortHelper = "Bilal (App)";
        else if (logs[i].assignedAgent == "Game Specialist") shortHelper = "Hamza (Game)";

        cout << "  " << left
             << setw(4) << logs[i].queryId
             << setw(30) << truncateText(logs[i].prompt, 28)
             << setw(21) << shortHelper
             << logs[i].generatedLoc << "\n";
    }

    cout << clr(CLR_DIM);
    printDivider('-', TABLE_WIDTH);
    cout << clr(CLR_RESET);
}
