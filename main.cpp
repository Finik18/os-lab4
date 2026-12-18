#include <iostream>
#include <fstream>
#include <string>
#include <sstream>
#include <cmath>
#include <locale>
#include <chrono>
#include "serial.hpp"

std::string tail;
bool dropping = false;

bool parse_number(const std::string& line, double& value) {
    std::istringstream in(line);
    in.imbue(std::locale::classic());
    if (!(in >> value) || !std::isfinite(value)) return false;
    in >> std::ws;
    return in.eof();
}

void on_measurement(long long t, double value) {
    bool need_header = false;
    {
        std::ifstream check("raw.csv");
        need_header = !check.good() || check.peek() == std::char_traits<char>::eof();
    }
    std::ofstream out("raw.csv", std::ios::app);
    if (!out) {
        std::cerr << "Cannot open raw.csv\n";
        std::exit(1);
    }
    if (need_header) out << "timestamp,temp\n";
    out.imbue(std::locale::classic());
    out << t << "," << value << "\n";
    out.flush();
    if (!out) {
        std::cerr << "Write raw.csv failed\n";
        std::exit(1);
    }
}

void feed(const char* buf, int n) {
    for (int i = 0; i < n; ++i) {
        char c = buf[i];
        if (c == '\n') {
            if (!dropping) {
                if (!tail.empty() && tail.back() == '\r') tail.pop_back();
                double value;
                if (parse_number(tail, value)) {
                    auto now = std::chrono::system_clock::now();
                    auto t = std::chrono::duration_cast<std::chrono::seconds>(
                        now.time_since_epoch()).count();
                    on_measurement(t, value);
                    std::cout << "OK " << t << " " << value << "\n";
                }
            }
            tail.clear();
            dropping = false;
        } else if (!dropping) {
            if (tail.size() < 64) tail += c;
            else { tail.clear(); dropping = true; }
        }
    }
}

int main(int argc, char** argv) {
    if (argc < 2) { std::cerr << "Usage: " << argv[0] << " <COMx>\n"; return 1; }
    if (!open_port(argv[1])) return 1;

    char buf[256];
    for (;;) {
        int n = read_port(buf, sizeof(buf));
        if (n < 0) break;
        if (n > 0) feed(buf, n);
    }

    close_port();
    return 0;
}