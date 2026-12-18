#include <iostream>
#include <fstream>
#include <cstdio>
#include "storage.hpp"

int main() {
    std::remove("raw.csv");
    std::remove("hourly.csv");
    std::remove("daily.csv");

    long long t0 = 1700000000;
    long long hour = (t0 / 3600) * 3600;

    on_measurement(hour + 100, 10.0);
    on_measurement(hour + 200, 14.0);

    recover();

    on_measurement(hour + 300, 20.0);
    service(hour + 3600);

    std::ifstream h("hourly.csv");
    std::cout << "hourly.csv:\n";
    std::string line;
    while (std::getline(h, line)) std::cout << line << "\n";

    return 0;
}