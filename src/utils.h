#pragma once
#include <string>
#include <vector>
#include <sstream>
#include <cmath>
#include <iomanip>
#include <ctime>
#include <cstddef>

inline std::vector<std::string> split(const std::string &line, char separator = ';') {
    std::vector<std::string> parts;
    std::stringstream stream(line);
    std::string part;
    while (std::getline(stream, part, separator)) parts.push_back(part);
    return parts;
}

inline bool parseInt(const std::string &text, int &result) {
    try {
        std::size_t used = 0;
        result = std::stoi(text, &used);
        return used == text.size();
    } catch (...) {
        return false;
    }
}

inline bool parseDouble(const std::string &text, double &result) {
    try {
        std::size_t used = 0;
        result = std::stod(text, &used);
        return used == text.size() && std::isfinite(result);
    } catch (...) {
        return false;
    }
}

inline bool validText(const std::string &text) {
    return !text.empty() && text.find(';') == std::string::npos;
}

inline std::string number(double value) {
    std::ostringstream out;
    out << std::fixed << std::setprecision(2) << value;
    return out.str();
}

inline std::string money(double value) {
    std::string text = number(value);
    std::size_t dot = text.find('.');
    if (dot != std::string::npos) text[dot] = ',';
    return text + "zł";
}


inline std::string today() {
    std::time_t now = std::time(nullptr);
    std::tm local{};
#ifdef _WIN32
    localtime_s(&local, &now);
#else
    localtime_r(&now, &local);
#endif
    char buffer[16];
    std::strftime(buffer, sizeof(buffer), "%Y-%m-%d", &local);
    return buffer;
}
