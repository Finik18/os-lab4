#pragma once
#include <string>
#include <sstream>
#include <locale>
#include <cmath>

inline bool parse_number(const std::string& line, double& value) {
    std::istringstream in(line);
    in.imbue(std::locale::classic());
    if (!(in >> value) || !std::isfinite(value)) return false;
    in >> std::ws;
    return in.eof();
}

struct Decoder {
    std::string tail;
    bool dropping = false;

    template<typename F>
    void feed(const char* buf, int n, F on_value) {
        for (int i = 0; i < n; ++i) {
            char c = buf[i];
            if (c == '\n') {
                if (!dropping) {
                    if (!tail.empty() && tail.back() == '\r') tail.pop_back();
                    double value;
                    if (parse_number(tail, value)) on_value(value);
                }
                tail.clear();
                dropping = false;
            } else if (!dropping) {
                if (tail.size() < 64) tail += c;
                else { tail.clear(); dropping = true; }
            }
        }
    }
};