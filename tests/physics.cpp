#include "Physics.h"
#include <cassert>
#include <algorithm>
#include <iostream>
#include <fstream>
#include <set>
using namespace dew;
namespace {
const char* originals[] = {
    "1 0 86 86 313 430 0 1 0 86 244 55 1 0 0 0",
    "1 0 295 105 107 400 0 1 0 295 263 -55 1 0 0 0",
    "1 0 100 110 252 372 1 4 322 147 30 1 0 100 172 55 1 0 0 0",
    "1 0 165 105 303 415 1 4 100 402 -30 1 1 165 337 10 0 1 0 0",
    "1 0 75 105 198 428 1 4 291 213 90 1 1 75 203 45 0 1 0 0",
};

void checkRelay(const Level& l, int stage) {
    size_t steps = 0;
    for (size_t i = 0; i < l.pairs.size(); ++i) {
        const auto& source = l.pairs[i];
        assert(!source.relay.empty());
        if (i)
            assert(l.pairs[i - 1].source.x < source.source.x);
        steps += source.relay.size();
        int progress = 0;
        assert(trace(l, l.answer, source, &progress) == int(i));
        assert(progress == int(source.relay.size()));
    }
    assert(steps == l.answer.size());
    // Placement order and stored hints must not affect the reference routes.
    auto independent = l;
    independent.answer.clear();
    auto board = l.answer;
    std::reverse(board.begin(), board.end());
    assert(solved(independent, board));
    for (auto& p : board)
        p.angle = rotation(p.angle, true);
    assert(solved(l, board));
    for (size_t i = 0; i < l.answer.size(); ++i) {
        auto a = l.answer;
        const Part& p = l.answer[i];
        assert(p.p.x >= 46 && p.p.x <= 354 && p.p.y >= 45 && p.p.y <= 475);
        assert(std::remainder(p.angle, 15.f) == 0);
        for (int offset = -6; offset <= 6; ++offset) {
            a[i].angle = p.angle + offset;
            bool ok = solved(l, a);
            if (!ok)
                std::cerr << "angle regression " << stage << " piece " << i << " at " << offset << "\n";
            assert(ok);
        }
        a[i] = p;
        for (Point axis : {Point{1, 0}, Point{0, 1}})
            for (int offset = -5; offset <= 5; ++offset) {
                a[i].p = p.p + axis * offset;
                bool ok = solved(l, a);
                if (!ok)
                    std::cerr << "position regression " << stage << " piece " << i << " at " << offset << "\n";
                assert(ok);
            }
    }
}

void rules() {
    assert(rotation(34, false) == 34 && rotation(34, true) == 30);
    assert(rotation(37, true) == 37 && rotation(-56, true) == -60);
    Level l;
    l.pairs = {{0, {100, 80}, {100, 400}, "S"}};
    l.stock = {{0, 0, 0, 2}};
    // A direct fall reaches the correct jar but misses the action.
    assert(!solved(l, {}));
    Part sponge{Sponge, {100, 180}, 0};
    assert(solved(l, {sponge}));
    l.pairs[0].relay = "SS";
    assert(!solved(l, {sponge}));
    assert(solved(l, {sponge, {Sponge, {100, 290}, 0}}));
    Drop d(l.pairs[0]);
    for (int attempt = 0; attempt < 2; ++attempt) {
        d.p = {100, 167};
        d.v = {0, 230};
        d.delay = d.cooldown = 0;
        assert(tick(d, l, {sponge}) == -1 && d.hit == 0);
        assert(d.progress == 1);
    }
    Level copy;
    assert(!decode(encode(l) + " extra", copy));
    for (auto code : {"X", "LSSRR", "LR5"}) {
        l.pairs[0].relay = code;
        assert(!decode(encode(l), copy));
    }
}
} // namespace

int main() {
    rules();
    int n = 0, total = 0;
    std::set<std::string> seen;
    std::ifstream f("Resources/levels.txt");
    std::string line;
    while (std::getline(f, line)) {
        Level l;
        assert(decode(line, l));
        if (n < 5)
            assert(line == std::string(originals[n]) + " ");
        else
            checkRelay(l, n + 1);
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
        assert(encode(copy) == encode(l));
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
              << " drops delivered. Relays, tolerances, inventory, removal, wrong liquid and save tests passed.\n";
}
