// ConsoleIO.h - small helpers for safe keyboard input.
#pragma once

#include <algorithm>
#include <cctype>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

namespace io {

// Thrown when the input stream ends (Ctrl+Z / Ctrl+D or end of a test file).
struct InputEnded : std::runtime_error {
    InputEnded() : std::runtime_error("input ended") {}
};

inline std::string trim(const std::string& s) {
    size_t a = s.find_first_not_of(" \t\r\n");
    if (a == std::string::npos) return "";
    size_t b = s.find_last_not_of(" \t\r\n");
    return s.substr(a, b - a + 1);
}

inline std::string upper(std::string s) {
    for (char& c : s) c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
    return s;
}

// Read one line (may be empty).
inline std::string ask(const std::string& prompt) {
    std::cout << prompt;
    std::string line;
    if (!std::getline(std::cin, line)) throw InputEnded();
    return trim(line);
}

// Read a non-empty line.
inline std::string askRequired(const std::string& prompt) {
    while (true) {
        std::string s = ask(prompt);
        if (!s.empty()) return s;
        std::cout << "  Value cannot be empty.\n";
    }
}

// Read an ID / code: non-empty, no spaces, upper case.
inline std::string askId(const std::string& prompt) {
    while (true) {
        std::string s = upper(askRequired(prompt));
        if (s.find(' ') == std::string::npos) return s;
        std::cout << "  Please do not use spaces (e.g. CENG300).\n";
    }
}

inline int askInt(const std::string& prompt, int lo, int hi) {
    while (true) {
        std::string s = ask(prompt);
        try {
            size_t used = 0;
            int v = std::stoi(s, &used);
            if (used == s.size() && v >= lo && v <= hi) return v;
        } catch (...) {}
        std::cout << "  Enter a whole number from " << lo << " to " << hi << ".\n";
    }
}

// Empty input keeps the current value (used by "modify" screens).
inline std::string askKeep(const std::string& prompt, const std::string& current) {
    std::string s = ask(prompt + " [" + current + "]: ");
    return s.empty() ? current : s;
}

inline bool askYesNo(const std::string& prompt) {
    while (true) {
        std::string s = upper(ask(prompt + " (y/n): "));
        if (s == "Y" || s == "YES") return true;
        if (s == "N" || s == "NO") return false;
    }
}

inline std::vector<std::string> splitList(const std::string& s) {
    std::vector<std::string> out;
    std::string cur;
    for (char c : s) {
        if (c == ',' || c == ' ' || c == ';') {
            if (!cur.empty()) out.push_back(upper(cur));
            cur.clear();
        } else {
            cur += c;
        }
    }
    if (!cur.empty()) out.push_back(upper(cur));
    return out;
}

inline void header(const std::string& title) {
    std::cout << "\n" << std::string(64, '=') << "\n  " << title << "\n"
              << std::string(64, '=') << "\n";
}

inline void pause() {
    ask("\nPress Enter to continue...");
}

}  // namespace io
