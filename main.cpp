#include "polynomial.h"
#include <iostream>
#include <string>

template<std::size_t N>
bool check_ring() {
    Poly<N> a{}, b{}, expected{};
    a[N-1] = 1;
    b[1] = 1;
    expected[0] = 255;
    if (multiply(a,b) != expected) return false;
    // (2 + X^(N-1))(3 + X) = 5 + 2X + 3X^(N-1)
    a[0] = 2;
    b[0] = 3;
    expected[0] = 5;
    expected[1] = 2;
    expected[N-1] = 3;
    if (multiply(a,b) != expected) return false;
    a.fill(0);
    b.fill(0);
    expected.fill(0);
    a[0] = b[0] = 255;
    expected[0] = 1;
    return multiply(a,b) == expected;
}
int main(int argc, char** argv) {
    bool found = false;
    for (std::string level : {"128", "192", "256"}) {
        if (argc == 2 && level != argv[1]) continue;
        if (argc > 2) break;
        found = true;
        bool ok = level == "128" ? check_ring<512>() : check_ring<1024>();
        std::cout << "TiGER" << level << " ring: " << (ok ? "PASS" : "FAIL") << '\n';
        if (!ok) return 1;
    }
    if (!found) std::cerr << "Usage: tiger [128|192|256]\n";
    return found ? 0 : 2;
}
