// Offline campaign audit. Resources/levels.txt is the authored source of truth.
// Count substitutions, not solutions in continuous space. For each candidate, keep
// centers fixed and independently re-aim the exchanged tools in 15-degree increments.
#include "Physics.h"
#include <algorithm>
#include <fstream>
#include <iostream>
#include <numeric>
#include <random>
using namespace dew;

namespace {
bool reaim(const Level& l, std::vector<Part>& board, int i, int j) {
    for (int a = -180; a < 180; a += 15) {
        board[i].angle = float(a);
        if (j < 0) {
            if (solved(l, board))
                return true;
            continue;
        }
        for (int b = -180; b < 180; b += 15) {
            board[j].angle = float(b);
            if (solved(l, board))
                return true;
        }
    }
    return false;
}

int alternatives(const Level& l) {
    auto spare = l.stock;
    for (auto& p : l.answer)
        --spare[p.kind];
    int count = 0;
    for (int i = 0; i < int(l.answer.size()); ++i) {
        for (int kind = Drum; kind <= Sponge; ++kind) {
            if (!spare[kind] || l.answer[i].kind == kind)
                continue;
            auto trial = l.answer;
            trial[i].kind = kind;
            count += reaim(l, trial, i, -1);
        }
        for (int j = 0; j < i; ++j) {
            if (l.answer[i].kind == l.answer[j].kind)
                continue;
            auto trial = l.answer;
            std::swap(trial[i].kind, trial[j].kind);
            count += reaim(l, trial, i, j);
        }
    }
    return count;
}

// Perturb every piece together. This goes beyond the guaranteed one-at-a-time
// tolerances in tests/physics.cpp. Seed per level so failures are reproducible.
int stress(const Level& l, int stage) {
    std::mt19937 rng(stage * 7);
    int count = 0;
    for (int i = 0; i < 120; ++i) {
        auto trial = l.answer;
        for (auto& p : trial) {
            p.p.x += int(rng() % 9) - 4;
            p.p.y += int(rng() % 9) - 4;
            p.angle += int(rng() % 7) - 3;
        }
        count += solved(l, trial);
    }
    return count;
}
} // namespace

int main() {
    std::ifstream file("Resources/levels.txt");
    int stage = 0, lastAlternatives = 100, lastSpare = 100, total = 0;
    size_t lastSteps = 0, lastSources = 0;
    std::cout << "stage sources steps spare substitutions perturbed\n";
    for (std::string line; std::getline(file, line);) {
        Level l;
        if (!decode(line, l) || !solved(l, l.answer))
            return 1;
        if (++stage <= 5)
            continue;
        int extra = std::accumulate(l.stock.begin(), l.stock.end(), 0) - int(l.answer.size());
        int variants = alternatives(l);
        int passed = stress(l, stage);
        total += passed;
        std::cout << stage << " " << l.pairs.size() << " " << l.answer.size() << " " << extra << " "
                  << variants << " " << passed << "/120\n";
        if (l.answer.size() < lastSteps || l.pairs.size() < lastSources || extra > lastSpare ||
            variants > lastAlternatives || passed < 108 || (stage >= 18 && variants != 0)) {
            std::cerr << "Difficulty or tolerance regression at stage " << stage << "\n";
            return 1;
        }
        lastSteps = l.answer.size();
        lastSources = l.pairs.size();
        lastAlternatives = variants;
        lastSpare = extra;
    }
    std::cout << total << "/5400 joint perturbations solved\n";
    return stage == 50 ? 0 : 1;
}
