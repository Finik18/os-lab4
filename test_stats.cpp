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
    long long day  = (t0 / 86400) * 86400;

    on_measurement(hour + 100, 10.0);
    on_measurement(hour + 200, 14.0);
    on_measurement(hour + 3600, 20.0);

    service(hour + 3600);

    std::ifstream h("hourly.csv");
    std::cout << "hourly.csv:\n";
    std::string line;
    while (std::getline(h, line)) std::cout << line << "\n";

    std::remove("daily.csv");
    std::remove("hourly.csv");
    std::remove("raw.csv");

    on_measurement(day + 100, 10.0);
    on_measurement(day + 200, 30.0);
    on_measurement(day + 300, 30.0);
    on_measurement(day + 400, 30.0);
    service(day + 86400);

    std::ifstream d("daily.csv");
    std::cout << "daily.csv:\n";
    while (std::getline(d, line)) std::cout << line << "\n";

    return 0;
}