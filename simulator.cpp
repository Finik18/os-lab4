#include "serial.hpp"
#include <sstream>
#include <iomanip>
#include <locale>
#include <thread>
#include <chrono>
#include <string>

int main(int argc, char** argv) {
    if (argc < 2) return 1;
    if (!open_port(argv[1])) return 1;
    for (int i = 0; i < 20; ++i) {
        double v = 20.0 + (i % 5) * 0.5;
        std::ostringstream out;
        out.imbue(std::locale::classic());
        out << std::fixed << std::setprecision(2) << v << "\n";
        std::string s = out.str();
        if (!write_all(s.data(), (int)s.size())) break;
        std::this_thread::sleep_for(std::chrono::seconds(1));
    }
    close_port();
    return 0;
}