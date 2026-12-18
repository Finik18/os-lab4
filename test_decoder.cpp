#include <iostream>
#include <cstring>
#include "decoder.hpp"

int main() {
    Decoder d;
    auto cb = [](double v) { std::cout << v << "\n"; };

    const char b1[] = "21.";
    const char b2[] = "5\r\n22.0\n2";
    const char b3[] = "3.0\n";
    const char b4[] = "bad\n12x\n";

    d.feed(b1, (int)std::strlen(b1), cb);
    d.feed(b2, (int)std::strlen(b2), cb);
    d.feed(b3, (int)std::strlen(b3), cb);
    d.feed(b4, (int)std::strlen(b4), cb);

    return 0;
}