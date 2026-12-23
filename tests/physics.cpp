#include "Physics.h"
#include <cassert>
#include <iostream>
#include <fstream>
#include <set>
using namespace dew;
int main() {
    int n = 0, total = 0;
    std::set<std::string> seen;
    std::ifstream f("Resources/levels.txt");
    std::string line;
    while (std::getline(f, line)) {
        Level l;
        assert(decode(line, l));
        assert(seen.insert(encode(l)).second);
        assert(!solved(l, {}));
        assert(solved(l, l.answer));
        auto stock = l.stock;
        for (unsigned i = 0; i < l.answer.size(); i++) {
            auto fewer = l.answer;
            assert(--stock[fewer[i].kind] >= 0);
            fewer.erase(fewer.begin() + i);
            assert(!solved(l, fewer));
        }
        for (unsigned i = 0; i < l.pairs.size(); i++) {
            for (int j = 0; j < goal; j++) {
                Drop d(l.pairs[i]);
                int result;
                do {
                    result = tick(d, l, l.answer);
                } while (result == -1);
                assert(result == int(i));
                total++;
            }
        }
        Level copy;
        assert(decode(encode(l), copy));
        assert(solved(copy, copy.answer));
        ++n;
    }
    assert(n == 50);
    Level bad;
    assert(!decode("1 5 -1 7 90 04", bad));
    assert(!decode("0", bad));
    Level custom;
    custom.pairs = {{0, {100, 80}, {220, 390}}, {1, {220, 80}, {100, 390}}};
    custom.walls = {{Rock, {180, 200}, -25}};
    custom.stock = {{2, 1, 0, 3}};
    Level saved;
    assert(decode(encode(custom), saved));
    assert(encode(saved) == encode(custom));
    Drop wrong(custom.pairs[0]);
    wrong.p = {100, 389.9};
    assert(tick(wrong, custom, {}) == -2);
    std::cout << n << " unique levels, " << total
              << " drops delivered. Inventory, solution, removal, wrong liquid and save tests passed.\n";
}
