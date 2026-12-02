// Test PC de la reconnaissance d'un firmware de la balance (include/fwmarker.hpp) :
//   g++ -std=c++17 -Iinclude tools/fwmarker_test.cpp -o /tmp/fm && /tmp/fm .pio/build/upesy_wroom/{firmware,bootloader,partitions}.bin
// Le premier fichier doit être reconnu, les suivants non, quel que soit le découpage.
#include "fwmarker.hpp"
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <vector>

static bool scan(const std::vector<uint8_t>& d, size_t chunk) {
    FwMarkerScan s;
    for (size_t i = 0; i < d.size(); i += chunk)
        s.feed(d.data() + i, (d.size() - i < chunk) ? d.size() - i : chunk);
    return s.found;
}

static std::vector<uint8_t> load(const char* path) {
    FILE* f = fopen(path, "rb");
    if (!f) { perror(path); exit(1); }
    std::vector<uint8_t> d;
    int c;
    while ((c = fgetc(f)) != EOF) d.push_back((uint8_t)c);
    fclose(f);
    return d;
}

int main(int argc, char** argv) {
    const size_t len = sizeof(kFwMarker) - 1;
    // Le marqueur coupé à chaque position possible entre deux morceaux.
    std::vector<uint8_t> d(3000, 'e');
    for (size_t i = 0; i < len; i++) d[1500 + i] = (uint8_t)kFwMarker[i];
    for (size_t chunk = 1; chunk <= 40; chunk++) assert(scan(d, chunk));
    // Presque le marqueur (dernier caractère faux), précédé de « es » : non reconnu.
    d.assign(3000, 's');
    d[100] = 'e'; d[101] = 's';
    for (size_t i = 0; i < len - 1; i++) d[102 + i] = (uint8_t)kFwMarker[i];
    assert(!scan(d, 7));
    for (int a = 1; a < argc; a++) {
        const std::vector<uint8_t> f = load(argv[a]);
        const bool want = (a == 1);
        for (size_t chunk : {1u, 7u, 1436u, 4096u}) assert(scan(f, chunk) == want);
        printf("  %s : %s\n", argv[a], want ? "reconnu" : "refusé");
    }
    puts("fwmarker : OK");
}
