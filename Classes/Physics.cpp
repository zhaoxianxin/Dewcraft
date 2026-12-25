#include "Physics.h"
#include <sstream>
#include <iomanip>
namespace dew {
static bool collide(Drop& d, const Part& part, int id, Point prev) {
    if (id == d.last && d.cooldown > 0)
        return false;
    Point axis = direction(part.angle), n = axis.perp(), rel = d.p - part.p;
    float u = rel.dot(axis), h = rel.dot(n), before = (prev - part.p).dot(n);
    if (std::abs(u) > part.half() + 2)
        return false;
    const float radius = part.kind == Rock ? 13 : part.kind == Sponge ? 12 : part.kind == Jet ? 15 : 10;
    if (std::abs(h) > radius)
        return false;
    const float side = before < 0 ? -1.f : 1.f;
    if (part.kind == Drum || part.kind == Rock) {
        if (d.v.dot(n) * side >= 0)
            return false;
        float restitution = part.kind == Rock ? .44f : .91f;
        d.p = part.p + axis * u + n * (side * (radius + .25f));
        d.v = axis * (d.v.dot(axis) * .984f) - n * (d.v.dot(n) * restitution);
    } else if (part.kind == Slide) {
        // A one-way channel carries the droplet to the arrow end.
        d.delay = (48 - u) / 350;
        d.exit = part.p + axis * 49.f;
        d.out = axis * 214.f;
    } else if (part.kind == Jet) {
        d.p = part.p + axis * 33;
        d.v = axis * (d.type == 1 ? 409.f : 446.f);
    } else {
        d.delay = .31f;
        d.exit = part.p + n * 20;
        d.out = n * 26;
    }
    d.hit = d.last = id;
    d.cooldown = .069f;
    return true;
}
// Judge the motion leaving a tool, never its stored position or reference angle.
// Rails and sponges set their exit velocity before their animation finishes.
static bool matches(char effect, Point in, const Drop& d) {
    Point out = d.delay > 0 ? d.out : d.v;
    switch (effect) {
    case 'L': return out.x <= -80;
    case 'R': return out.x >= 80;
    case 'U': return out.y <= -65;
    case 'D': return out.y >= 65;
    case 'F': return out.dot(out) >= 360 * 360;
    case 'S': return out.dot(out) <= 50 * 50;
    case 'C': return (in.x <= -65 && out.x >= 65) || (in.x >= 65 && out.x <= -65);
    case 'T': return d.delay > 0;
    default: return false;
    }
}
int tick(Drop& d, const Level& level, const std::vector<Part>& parts) {
    d.hit = -1;
    d.age += dt;
    if (d.age > 7)
        return -2;
    if (d.delay > 0) {
        d.p = d.p + (d.exit - d.p) * std::min(1.f, dt / d.delay);
        d.delay -= dt;
        if (d.delay <= 0)
            d.v = d.out;
        return -1;
    }
    d.cooldown -= dt;
    Point prev = d.p;
    const float gravity[] = {600, 515, 687};
    d.v.y += gravity[d.type] * dt;
    d.p = d.p + d.v * dt;
    if (d.p.x < -5 || d.p.x > 405 || d.p.y > 526 || d.p.y < -8)
        return -2;
    for (size_t i = 0; i < level.pairs.size(); ++i) {
        auto& jar = level.pairs[i];
        if (prev.y <= jar.jar.y && d.p.y > jar.jar.y && std::abs(d.p.x - jar.jar.x) < 24)
            return d.type == jar.type && d.progress == int(jar.relay.size()) ? int(i) : -2;
    }
    for (size_t i = 0; i < level.walls.size(); ++i)
        if (collide(d, level.walls[i], int(i) + 100, prev))
            return -1;
    Point incoming = d.v;
    for (size_t i = 0; i < parts.size(); ++i) {
        if (!collide(d, parts[i], int(i), prev))
            continue;
        // A loop over the same piece cannot pay for another leg of the relay.
        // The editor and decoder cap inventory at 48 pieces.
        if (i < 64 && !(d.contacts & (std::uint64_t(1) << i))) {
            d.contacts |= std::uint64_t(1) << i;
            for (const auto& pair : level.pairs)
                if (pair.type == d.type && d.progress < int(pair.relay.size()) &&
                    matches(pair.relay[d.progress], incoming, d))
                    ++d.progress;
        }
        break;
    }
    return -1;
}
float rotation(float degrees, bool relay) {
    float angle = std::round(std::remainder(degrees, 360.f));
    float detent = std::round(angle / 15.f) * 15.f;
    return relay && std::abs(detent - angle) <= 5 ? detent : angle;
}
int trace(const Level& level, const std::vector<Part>& pieces, const Pair& source, int* progress) {
    Drop d(source);
    int result;
    do {
        result = tick(d, level, pieces);
    } while (result == -1);
    if (progress)
        *progress = d.progress;
    return result;
}
bool solved(const Level& l, const std::vector<Part>& pieces) {
    if (l.pairs.empty())
        return false;
    for (size_t i = 0; i < l.pairs.size(); ++i)
        if (trace(l, pieces, l.pairs[i]) != int(i))
            return false;
    return true;
}
std::string encode(const Level& l) {
    std::ostringstream s;
    s << std::setprecision(8) << l.pairs.size() << " ";
    for (auto& p : l.pairs)
        s << p.type << " " << p.source.x << " " << p.source.y << " " << p.jar.x << " " << p.jar.y << " ";
    for (auto& list : {l.walls, l.answer}) {
        s << list.size() << " ";
        for (auto& item : list)
            s << item.kind << " " << item.p.x << " " << item.p.y << " " << item.angle << " ";
    }
    for (int count : l.stock)
        s << count << " ";
    if (!l.pairs.empty() && !l.pairs.front().relay.empty()) {
        s << "relay";
        for (const auto& p : l.pairs)
            s << " " << p.relay;
    }
    return s.str();
}
bool decode(std::string line, Level& level) {
    std::istringstream s(line);
    Level l;
    int n;
    if (!(s >> n) || n < 1 || n > 3)
        return false;
    auto valid = [](Point p) { return p.x >= 0 && p.x <= 400 && p.y >= 0 && p.y <= 520; };
    bool used[3] = {};
    for (int i = 0; i < n; i++) {
        Pair p;
        if (!(s >> p.type >> p.source.x >> p.source.y >> p.jar.x >> p.jar.y) || p.type < 0 ||
            p.type > 2 || used[p.type] || !valid(p.source) || !valid(p.jar))
            return false;
        used[p.type] = true;
        l.pairs.push_back(p);
    }
    for (auto list : {&l.walls, &l.answer}) {
        if (!(s >> n) || n < 0 || n > 16)
            return false;
        for (int i = 0; i < n; i++) {
            Part item;
            if (!(s >> item.kind >> item.p.x >> item.p.y >> item.angle) || !valid(item.p) ||
                !std::isfinite(item.angle) || item.kind < 0 || item.kind > Rock ||
                ((list == &l.walls) != (item.kind == Rock)))
                return false;
            list->push_back(item);
        }
    }
    for (auto& count : l.stock)
        if (!(s >> count) || count < 0 || count > 12)
            return false;
    std::string tag;
    if (s >> tag) {
        if (tag != "relay")
            return false;
        for (auto& p : l.pairs)
            if (!(s >> p.relay) || p.relay.size() > 4 ||
                p.relay.find_first_not_of("LRUDFSCT") != std::string::npos)
                return false;
        if (s >> tag)
            return false;
    }
    level = l;
    return true;
}
} // namespace dew
