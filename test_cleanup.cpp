#include <iostream>
#include <fstream>
#include <cstdio>
#include "storage.hpp"

int main() {
    std::remove("raw.csv");
    std::remove("hourly.csv");
    std::remove("daily.csv");

    long long now = 1700000000;

    on_measurement(now - 86401, 10.0);
    on_measurement(now - 86400, 20.0);
    on_measurement(now - 10, 30.0);

    service(now);
    cleanup(now);

    std::ifstream r("raw.csv");
    std::cout << "raw.csv after cleanup:\n";
    std::string line;
    while (std::getline(r, line)) std::cout << line << "\n";

    return 0;
}