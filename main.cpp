#include <iostream>
#include <chrono>
#include "serial.hpp"
#include "decoder.hpp"
#include "storage.hpp"

int main(int argc, char** argv) {
    if (argc < 2) {
        std::cerr << "Usage: " << argv[0] << " <COMx>\n";
        return 1;
    }

    long long now = std::chrono::duration_cast<std::chrono::seconds>(
        std::chrono::system_clock::now().time_since_epoch()).count();

    recover();
    service(now);
    cleanup(now);

    if (!open_port(argv[1])) return 1;

    Decoder decoder;
    char buf[256];
    auto last_cleanup = std::chrono::steady_clock::now();

    for (;;) {
        int n = read_port(buf, sizeof(buf));
        if (n < 0) break;
        if (n > 0) {
            decoder.feed(buf, n, [](double value) {
                long long t = std::chrono::duration_cast<std::chrono::seconds>(
                    std::chrono::system_clock::now().time_since_epoch()).count();
                on_measurement(t, value);
                std::cout << "OK " << t << " " << value << "\n";
            });
        }

        now = std::chrono::duration_cast<std::chrono::seconds>(
            std::chrono::system_clock::now().time_since_epoch()).count();
        service(now);

        auto tnow = std::chrono::steady_clock::now();
        if (std::chrono::duration_cast<std::chrono::seconds>(tnow - last_cleanup).count() >= 60) {
            cleanup(now);
            last_cleanup = tnow;
        }
    }

    service(now);
    close_port();
    return 0;
}