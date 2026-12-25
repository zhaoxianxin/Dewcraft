#include "cocos2d.h"
#include "audio/include/AudioEngine.h"
#include "Physics.h"
#include <sstream>
#include <functional>
#include <map>
#include <algorithm>
#include <utility>

using namespace cocos2d;
namespace {
using dew::direction;
using dew::Drop;
using dew::Level;
using dew::limit;
using dew::Part;
using dew::Point;
using std::string;
using std::to_string;
using std::vector;
using ActionFn = std::function<void()>;
const int gold = 0xffd68a, milk = 0xfff6d8, mint = 0xa0f5c4, dim = 0x9dc6b9, ink = 0x083936;
const int colors[] = {0x52eaff, 0xffcb48, 0xff755a};
const char* toolNames[] = {"弹力鼓", "导轨", "喷射器", "海绵"};
const char* instructions[] = {"转动鼓面，改变水滴的反弹方向", "液滴会顺着箭头滑出导轨",
                              "喷口能把液滴射向高处", "海绵吸收液滴，再从铜嘴缓慢滴出"};
const char* chapters[] = {"青苔水庭", "琥珀回廊", "熔火深井", "双泉钟楼", "三色天穹"};
const char* titles[] = {
    "第一滴水", "折返", "石桥", "顺水而行", "斜坡",
    "风向标", "穿过栈桥", "接住水珠", "回弹轻落", "悬空水桥",
    "借势转弯", "顺流蓄力", "高台回落", "檐下折返", "反向火花",
    "三段接力", "琥珀阶梯", "倒挂飞泉", "中途停靠", "先升后折",
    "二次换向", "重力回环", "四步回廊", "虹桥尽头", "一分为二",
    "错层飞瀑", "水火相逢", "分流再汇", "双鼓齐鸣", "逆行双泉",
    "两岸灯火", "先后有序", "回旋蓄力", "回旋双桥", "沉浮交替",
    "折柳穿云", "六步回声", "交错长廊", "逆风钟摆", "并蒂之泉",
    "三色启程", "三色天平", "云间分配", "交错水网", "流转星轮",
    "层层回落", "风火疾行", "锦缎织流", "天河倒悬", "万流归海",
};
const char* actionName(char code) {
    switch (code) {
    case 'L': return "左";
    case 'R': return "右";
    case 'U': return "升";
    case 'D': return "降";
    case 'F': return "冲";
    case 'S': return "缓";
    case 'C': return "折";
    case 'T': return "蓄";
    default: return "";
    }
}
string number(int i) {
    return (i < 10 ? "0" : "") + to_string(i);
}
Color3B rgb(int c) {
    return {uint8_t(c >> 16), uint8_t(c >> 8), uint8_t(c)};
}
float angle(Point p) {
    return std::atan2(p.y, p.x) * 180 / dew::pi;
}
float distance(Point a, Point b) {
    return (a - b).len();
}
Point between(Point p, float x, float y) {
    return {limit(p.x, x, 400 - x), limit(p.y, y, 520 - y)};
}
string partFile(int k) {
    return k == 4 ? "wall" : "part" + to_string(k);
}
struct Hit {
    Point p;
    float w, h;
    ActionFn action;
    bool contains(Point pt) const {
        return std::abs(pt.x - p.x) < w / 2 && std::abs(pt.y - p.y) < h / 2;
    }
};
struct Speck {
    Point p, v;
    float life;
    int tint;
};
struct ImageList {
    vector<Sprite*> items;
    size_t count = 0;
};
enum class Page { Home, Map, Play, Editor, Slots };
enum class Popup { None, Paused, Win, Guide, Relay };
enum class Motion { Idle, Moving, Turning, Tap, Vessel, Barrier, TurnWall };
struct BoardState {
    Level level;
    vector<Part> tools;
};
class Game final : public Scene {
    std::map<string, ImageList> images;
    vector<Label*> labels;
    size_t labelCount = 0;
    int z = 0;
    float H = 800, top = 60, bottom = 765, sc = 1, boardY = 130, tray = 720;
    vector<Hit> buttons;
    Hit pressed{};
    bool holding = false;
    Page page = Page::Home;
    Popup popup = Popup::None;
    Motion motion = Motion::Idle;
    Level level;
    vector<Level> campaign;
    vector<Part> pieces;
    vector<BoardState> history;
    vector<Drop> drops;
    vector<Speck> sparks;
    std::array<int, 3> fill{}, progress{};
    std::array<bool, 3> connected{};
    std::array<float, 3> flash{};
    int stage = 0, chapter = 0, slot = 0, selected = -1, stars = 0;
    bool custom = false, audio = true, hint = false, hinted = false, fromTray = false;
    float time = 0, accum = 0, nextDrop = 0, lastSound = -1, toastTimer = 0, wonTime = 0;
    Point offset, touchNow, start;
    float initial = 0;
    string toast;
    UserDefault* prefs = nullptr;
    string slotKey() const { return "design" + to_string(slot); }
    int record(int i) const { return prefs->getIntegerForKey(("stars" + to_string(i)).c_str(), 0); }
    int total() const {
        int t = 0;
        for (int i = 0; i < 50; i++)
            t += record(i);
        return t;
    }
    Point screen(Point q) const { return {200 + (q.x - 200) * sc, boardY + q.y * sc}; }
    Point world(Point q) const { return {(q.x - 200) / sc + 200, (q.y - boardY) / sc}; }
    Point input(Touch* touch) const {
        auto p = touch->getLocation();
        return {p.x, H - p.y};
    }
    void sound(string name, float volume = .6f) {
        if (audio)
            AudioEngine::play2d(name + ".wav", false, volume);
    }
    void message(string s) {
        toast = s;
        toastTimer = 2.3f;
    }
    void draw(string name, Point q, float w, float h, float rotation = 0, int opacity = 255,
              int tint = 0xffffff) {
        auto& a = images[name];
        if (a.count == a.items.size()) {
            auto s = Sprite::create(name + ".png");
            if (!s)
                return;
            addChild(s);
            a.items.push_back(s);
        }
        auto s = a.items[a.count++];
        s->setVisible(true);
        s->setLocalZOrder(++z);
        s->setPosition(q.x, H - q.y);
        s->setRotation(rotation);
        s->setScale(w / s->getContentSize().width, h / s->getContentSize().height);
        s->setColor(rgb(tint));
        s->setOpacity(uint8_t(limit(float(opacity), 0, 255)));
    }
    void text(string s, Point q, float size, int tint = milk, float width = 390) {
        if (s.empty())
            return;
        // Rasterize native Chinese glyphs at 3x, then scale down.
        if (labelCount == labels.size()) {
#if CC_TARGET_PLATFORM == CC_PLATFORM_IOS
            const char* face = "PingFangSC-Semibold";
#else
            const char* face = "sans-serif-medium";
#endif
            auto label = Label::createWithSystemFont(s, face, 3 * size);
            labels.push_back(label);
            addChild(label);
        }
        auto label = labels[labelCount++];
        if (label->getSystemFontSize() != size * 3)
            label->setSystemFontSize(size * 3);
        if (label->getString() != s)
            label->setString(s);
        label->setColor(rgb(tint));
        label->setVisible(true);
        label->setLocalZOrder(++z);
        label->setPosition(q.x, H - q.y);
        label->setScale(std::min(1.f / 3, width / std::max(1.f, label->getContentSize().width)));
    }
    void hit(Point p, float w, float h, ActionFn fn) { buttons.push_back({p, w, h, std::move(fn)}); }
    bool down(Point q) const {
        return holding && distance(q, pressed.p) < 2 && pressed.contains(touchNow);
    }
    void icon(string name, Point q, ActionFn fn, bool active = true, float size = 45) {
        float r = down(q) ? size * .9f : size;
        draw("round", q, r, r + 1, 0, active ? 255 : 130);
        draw("i_" + name, {q.x, q.y - 1}, r * .55f, r * .55f, 0, active ? 255 : 85);
        if (active)
            hit(q, std::max(44.f, size), std::max(44.f, size), std::move(fn));
    }
    void button(string title, Point q, ActionFn fn, bool primary = false, float width = 163) {
        float k = down(q) ? .94f : 1;
        draw(primary ? "primary" : "action", q, width * k, (primary ? 57 : 51) * k);
        text(title, {q.x, q.y - 1}, (primary ? 19 : 16) * k, primary ? ink : milk, width - 12);
        hit(q, width, 52, std::move(fn));
    }
    void starRow(Point p, int count, float gap) {
        for (int i = 0; i < 3; i++) {
            const float s = gap * (i == 1 ? 1.04f : .88f);
            draw("star", {p.x + gap * (i - 1), p.y + (i == 1 ? -gap * .12f : 0)}, s, s, 0,
                 i < count ? 255 : 60);
        }
    }
    void beginFrame() {
        labelCount = 0;
        z = 0;
        buttons.clear();
        for (auto& a : images)
            a.second.count = 0;
        float w = std::max(400.f, H * 867.f / 1815);
        draw("ravine", {200, H * .5f}, w, w * 1815 / 867);
        for (int i = 0; i < 29; i++) {
            float x = 200 + 184 * std::sin(8.17f * i) + 6 * std::sin(.67f * time + i);
            float y = H - std::fmod(i * 137.2f + time * (2 + i % 5), H);
            float s = 1.5f + 1.4f * std::sin(i + time * 1.21f);
            draw("light", {x, y}, s * 6, s * 6, 0, 86, gold);
            draw("spark", {x, y}, s * 1.5f, s * 1.5f, 0, 220, gold);
        }
    }
    void endFrame() {
        for (auto& entry : images) {
            auto& a = entry.second;
            for (size_t i = a.count; i < a.items.size(); i++)
                a.items[i]->setVisible(false);
        }
        for (size_t i = labelCount; i < labels.size(); i++)
            labels[i]->setVisible(false);
    }
    bool relay() const {
        return !custom && !level.pairs.empty() && !level.pairs.front().relay.empty();
    }
    void layoutBoard() {
        float y = top + (relay() ? 94 : 59);
        float available = tray - 106 - y;
        sc = std::min(1.f, available / 520);
        boardY = y + (available - sc * 520) / 2;
    }
    // Re-evaluate only when a gesture ends. Keep earned drops on routes still connected.
    void recheck() {
        drops.clear();
        nextDrop = 0;
        for (size_t i = 0; i < level.pairs.size(); ++i) {
            connected[i] = dew::trace(level, pieces, level.pairs[i], &progress[i]) == int(i);
            if (!connected[i]) {
                fill[i] = 0;
                flash[i] = 0;
            }
        }
    }
    void clearFlow() {
        layoutBoard();
        connected.fill(false);
        progress.fill(0);
        drops.clear();
        sparks.clear();
        fill.fill(0);
        flash.fill(0);
        nextDrop = 0;
        accum = 0;
        selected = -1;
        motion = Motion::Idle;
    }
    void change(Page next) {
        page = next;
        popup = Popup::None;
        toastTimer = 0;
        motion = Motion::Idle;
        holding = false;
        selected = -1;
    }
    void play(int i) {
        stage = i;
        chapter = i / 10;
        prefs->setIntegerForKey("last", stage);
        prefs->flush();
        level = campaign[i];
        custom = false;
        hint = false;
        hinted = false;
        pieces.clear();
        history.clear();
        clearFlow();
        change(Page::Play);
        if (stage == 5)
            message("右 · 用道具把水滴向右送出");
        else if (stage == 6)
            message("左 · 朝左送出，绕开石墙");
        else if (stage == 7)
            message("两件接力 · 先向右送，再缓缓滴落");
        else if (stage == 11)
            message("先在导轨或海绵中蓄留，再高速冲出");
        else if (stage == 13)
            message("折 · 将向左飞的液滴折向右边");
        else if (stage == 24 || stage == 40)
            message("同时接通所有颜色，断流的瓶子会清空");
    }
    void save() {
        prefs->setStringForKey(slotKey().c_str(), dew::encode(level));
        prefs->flush();
    }
    void edit(int i) {
        slot = i;
        custom = true;
        hint = hinted = false;
        if (!dew::decode(prefs->getStringForKey(slotKey().c_str(), ""), level)) {
            level = Level{};
            level.pairs = {{0, {90, 85}, {303, 419}}};
            level.stock = {{2, 2, 1, 1}};
        }
        clearFlow();
        pieces.clear();
        history.clear();
        change(Page::Editor);
    }
    void testPlay() {
        save();
        clearFlow();
        history.clear();
        pieces.clear();
        custom = true;
        change(Page::Play);
    }
    void back() {
        if (popup == Popup::Win) {
            if (custom)
                edit(slot);
            else
                change(Page::Map);
            return;
        }
        if (popup != Popup::None) {
            popup = Popup::None;
            return;
        }
        if (page == Page::Play) {
            popup = Popup::Paused;
            return;
        }
        if (page == Page::Editor) {
            save();
            change(Page::Slots);
            return;
        }
        if (page != Page::Home)
            change(Page::Home);
        else
            Director::getInstance()->end();
    }
    void toggleAudio() {
        audio = !audio;
        prefs->setBoolForKey("sound", audio);
        prefs->flush();
        if (audio)
            sound("click");
        else
            AudioEngine::stopAll();
    }
    void home() {
        const float m = (bottom + top) * .5f, k = std::min(1.f, (bottom - top) / 645);
        icon(audio ? "sound" : "mute", {357, top + 26}, [this] { toggleAudio(); });
        icon("info", {43, top + 26}, [this] { popup = Popup::Guide; });
        float cy = m - 161 * k + 4 * std::sin(time * 1.3f);
        draw("light", {200, cy}, 330 * k, 330 * k, 0, 80, 0x53deb6);
        draw("emblem", {200, cy}, 184 * k, 184 * k);
        for (int i = 0; i < 3; i++) {
            float a = .7f * time + i * 2.0944f;
            draw("spark", {200 + std::cos(a) * 92 * k, cy + std::sin(a) * 92 * k}, 13, 13, 0, 220, gold);
        }
        text("滴 答 工 坊", {200, m - 27 * k + 2}, 42 * k, 0x041e25);
        text("滴 答 工 坊", {200, m - 27 * k}, 42 * k, milk);
        text("D E W C R A F T", {200, m + 15 * k}, 14 * k, gold);
        button((!total() && !stage) ? "开始游戏" : "继续  ·  第 " + to_string(stage + 1) + " 关",
               {200, m + 102 * k}, [this] { play(stage); }, true, 216);
        button(
            "选择关卡", {113, m + 177 * k},
            [this] {
                chapter = stage / 10;
                change(Page::Map);
            },
            false, 152);
        button("关卡工坊", {287, m + 177 * k}, [this] { change(Page::Slots); }, false, 152);
        draw("star", {169, m + 251 * k}, 21, 21);
        text(to_string(total()) + "  /  150", {216, m + 251 * k}, 14, gold);
    }
    void map() {
        float m = (top + bottom) / 2;
        icon("home", {41, top + 28}, [this] { change(Page::Home); });
        text("选择关卡", {200, top + 27}, 23);
        draw("star", {325, top + 27}, 21, 21);
        text(to_string(total()), {356, top + 27}, 15, gold);
        text("第 " + to_string(chapter + 1) + " 章", {200, m - 204}, 13, gold);
        text(chapters[chapter], {200, m - 169}, 29);
        icon("back", {54, m - 176}, [this] { chapter--; }, chapter > 0);
        icon("next", {346, m - 176}, [this] { chapter++; }, chapter < 4);
        for (int i = 0; i < 10; i++) {
            Point p{56.f + (i % 5) * 72, m - 67 + float(i / 5) * 93};
            int ix = chapter * 10 + i;
            if (ix == stage)
                draw("light", p, 108, 108, 0, 218, mint);
            draw("cell", p, down(p) ? 59 : 65, 72);
            text(number(ix + 1), {p.x, p.y - 9}, 21, ix == stage ? mint : milk);
            starRow({p.x, p.y + 14}, record(ix), 15);
            hit(p, 66, 75, [this, ix] { play(ix); });
        }
        for (int i = 0; i < 5; i++) {
            Point p{154.f + i * 23, m + 109};
            draw("spark", p, 12, 12, 0, chapter == i ? 255 : 70, gold);
            hit(p, 22, 40, [this, i] { chapter = i; });
        }
        button("关卡工坊", {200, m + 191}, [this] { change(Page::Slots); });
    }
    void slotPage() {
        icon("back", {41, top + 28}, [this] { change(Page::Home); });
        text("关卡工坊", {200, top + 27}, 22);
        float m = (top + bottom) / 2;
        text("设计水路，保存后就能随时试玩", {200, m - 199}, 15, mint);
        for (int i = 0; i < 4; i++) {
            Point p{200, m - 124 + 86 * i};
            Level a;
            bool exists = dew::decode(prefs->getStringForKey(("design" + to_string(i)).c_str(), ""), a);
            draw("card", p, down(p) ? 319 : 334, 74);
            text(number(i + 1), {73, p.y}, 21, gold);
            text(exists
                     ? to_string(a.pairs.size()) + " 组液体  ·  " + to_string(a.walls.size()) + " 面墙"
                     : "新建关卡",
                 {193, p.y}, 16);
            draw(exists ? "i_pencil" : "i_plus", {321, p.y}, 23, 23);
            hit(p, 335, 74, [this, i] { edit(i); });
        }
        text("作品保存在此设备上", {200, m + 213}, 13, dim);
    }
    int remaining(int k) const {
        int n = level.stock[k];
        for (auto& p : pieces)
            if (p.kind == k)
                n--;
        return n;
    }
    void remember() {
        if (history.size() >= 64)
            history.erase(history.begin());
        history.push_back({level, pieces});
    }
    void undo() {
        if (history.empty())
            return;
        level = history.back().level;
        pieces = history.back().tools;
        history.pop_back();
        if (relay()) {
            selected = -1;
            motion = Motion::Idle;
            recheck();
        } else {
            clearFlow();
        }
        if (page == Page::Editor)
            save();
    }
    void finish() {
        popup = Popup::Win;
        wonTime = time;
        motion = Motion::Idle;
        holding = false;
        sound("win", .68f);
        stars = 1 + int(!hinted) + int(pieces.size() <= level.answer.size());
        if (custom)
            return;
        prefs->setIntegerForKey(("stars" + to_string(stage)).c_str(), std::max(stars, record(stage)));
        prefs->setIntegerForKey("last", std::min(49, stage + 1));
        prefs->flush();
    }
    void simulate(float delta) {
        // Moving pieces give a live preview, but only stable layouts collect liquid.
        bool preview = relay() && motion != Motion::Idle;
        accum += std::min(delta, .09f);
        while (accum >= dew::dt) {
            accum -= dew::dt;
            nextDrop -= dew::dt;
            if (nextDrop <= 0) {
                nextDrop += .112f;
                for (size_t i = 0; i < level.pairs.size(); i++)
                    if (fill[i] < 50)
                        drops.emplace_back(level.pairs[i]);
            }
            for (int i = int(drops.size()) - 1; i >= 0; --i) {
                auto& d = drops[i];
                int result = dew::tick(d, level, pieces);
                if (d.hit >= 0 && time - lastSound > .22f && d.hit < 100) {
                    sound("bounce", .2f);
                    lastSound = time;
                }
                if (result == -1)
                    continue;
                if (!preview && result >= 0 && fill[result] < 50) {
                    int n = ++fill[result];
                    flash[result] = .23f;
                    if (n % 4 == 1 || n == 50)
                        sound("collect", .34f);
                    for (int k = -1; k <= 1; k += 2)
                        sparks.push_back(
                            {d.p, {float(k * (31 + n % 42)), -70.f - n % 25}, .29f, colors[d.type]});
                }
                drops[i] = drops.back();
                drops.pop_back();
            }
            for (int i = int(sparks.size()) - 1; i >= 0; --i) {
                auto& s = sparks[i];
                s.life -= dew::dt;
                s.p = s.p + s.v * dew::dt;
                s.v.y += 470 * dew::dt;
                if (s.life <= 0) {
                    sparks[i] = sparks.back();
                    sparks.pop_back();
                }
            }
            int full = 0;
            for (size_t j = 0; j < level.pairs.size(); j++) {
                flash[j] = std::max(0.f, flash[j] - dew::dt);
                if (fill[j] == 50)
                    full++;
            }
            if (!preview && full == int(level.pairs.size())) {
                finish();
                break;
            }
        }
    }
    void part(const Part& t, float scale, Point pos, int alpha = 255) {
        static const float w[] = {84, 96, 72, 76, 100}, h[] = {34, 24, 48, 38, 24};
        draw(partFile(t.kind), pos, w[t.kind] * scale, h[t.kind] * scale, t.angle, alpha);
    }
    void vessels() {
        for (size_t i = 0; i < level.pairs.size(); ++i) {
            auto& pair = level.pairs[i];
            string id = to_string(pair.type);
            Point a = screen(pair.source), b = screen(pair.jar);
            int c = colors[pair.type];
            draw("light", a, 76 * sc, 76 * sc, 0, 102, c);
            draw("tap" + id, screen(pair.source - Point{0, 29}), 78 * sc, 76 * sc);
            draw("light", b, 114 * sc, 114 * sc, 0, 80 + int(530 * flash[i]), c);
            draw("jar" + id, screen(pair.jar + Point{0, 29}), 80 * sc, 72 * sc);
            float f = fill[i] / 50.f;
            if (fill[i])
                draw("fill" + id, screen(pair.jar + Point{0, 48 - 19 * f}), sc * (41 + 11 * f),
                     sc * 38 * f, 0, 190);
            string s = fill[i] == 50 ? "50 / 50" : to_string(fill[i]) + " / 50";
            text(s, screen(pair.jar + Point{0, 30}), 14 * sc, 0x04171a);
            text(s, screen(pair.jar + Point{0, 29}), 14 * sc, fill[i] == 50 ? milk : 0xffffff);
        }
    }
    Point handle(const Part& t) const {
        auto axis = direction(t.angle);
        Point q = t.p + axis * 56;
        if (q.x > 380 || q.x < 20 || q.y < 13 || q.y > 507)
            q = t.p - axis * 56;
        return screen(q);
    }
    void selection(const Part& t) {
        draw("ring", screen(t.p), 128 * sc, 128 * sc);
        draw("handle", handle(t), 36 * sc, 36 * sc);
        Point label = t.p + Point{0, t.p.y > 92 ? -74.f : 75.f};
        int degrees = (int(std::round(t.angle)) % 360 + 360) % 360;
        text(to_string(degrees) + "°", screen(label), 14, mint);
    }
    bool showGuide() const {
        return !custom &&
               (hint || (stage == 0 && (pieces.empty() || (fromTray && motion == Motion::Moving))));
    }
    void board() {
        for (auto& t : level.walls)
            part(t, sc, screen(t.p));
        if (showGuide()) {
            for (auto& t : level.answer) {
                bool placed = false;
                for (auto& p : pieces)
                    if (p.kind == t.kind && distance(p.p, t.p) < 4 &&
                        std::abs(std::remainder(t.angle - p.angle, 360.f)) < 2)
                        placed = true;
                if (placed)
                    continue;
                draw("ring", screen(t.p), 112 * sc, 112 * sc, t.angle, 125);
                part(t, sc, screen(t.p), 151 + int(50 * std::sin(4 * time)));
                if (stage == 0 && pieces.empty()) {
                    text("把弹力鼓拖到这里", screen({230, 241}), 16 * sc, milk);
                    text("沿圆环转动，调整角度", screen({230, 268}), 13 * sc, dim);
                }
            }
        }
        for (auto& d : drops) {
            if (d.delay > 0 && d.last >= 0 && d.last < int(pieces.size()) &&
                pieces[d.last].kind == dew::Sponge)
                continue;
            Point p = screen(d.p);
            float len = std::min(10.f, d.v.len() * .017f);
            float dir = angle(d.v);
            draw("ball" + to_string(d.type), screen(d.p - direction(dir) * (len * .46f)),
                 (10 + len) * sc, 7 * sc, dir, 104);
            draw("ball" + to_string(d.type), p, 11 * sc, 11 * sc);
        }
        for (auto& s : sparks)
            draw("spark", screen(s.p), 6 * sc, 6 * sc, 0, int(850 * s.life), s.tint);
        vessels();
        for (auto& t : pieces)
            part(t, sc, screen(t.p));
        if (page == Page::Editor) {
            if (selected >= 0 && selected < int(level.walls.size()))
                selection(level.walls[selected]);
        } else if (selected >= 0 && selected < int(pieces.size()))
            selection(pieces[selected]);
    }
    void relayBar() {
        const float y = top + 72;
        float width = 0;
        for (const auto& p : level.pairs)
            width += 43 + p.relay.size() * 29;
        float x = (400 - width) * .5f;
        for (size_t i = 0; i < level.pairs.size(); ++i) {
            const auto& pair = level.pairs[i];
            float w = 37 + pair.relay.size() * 29;
            draw("tooltip", {x + w / 2, y}, w, 32);
            draw("drop" + to_string(pair.type), {x + 14, y}, 16, 20);
            for (int j = 0; j < int(pair.relay.size()); ++j) {
                float center = x + 36 + j * 29;
                if (j)
                    draw("i_next", {center - 14.5f, y}, 10, 10, 0, 178);
                bool lit = j < progress[i];
                text(actionName(pair.relay[j]), {center, y - 1}, 15, lit ? mint : milk);
                if (lit)
                    draw("white", {center, y + 10}, 13, 1.5f, 0, 230, mint);
            }
            if (connected[i])
                draw("i_tick", {x + w - 10, y}, 15, 15, 0, 255, mint);
            x += w + 6;
        }
        hit({200, y}, width, 35, [this] { popup = Popup::Relay; });
    }
    void playUI() {
        float y = top + 27;
        icon(custom ? "pencil" : "levels", {39, y}, [this] {
            if (custom)
                edit(slot);
            else
                change(Page::Map);
        });
        icon("pause", {361, y}, [this] { popup = Popup::Paused; });
        text(custom ? "关 卡 试 玩" : "第 " + number(stage + 1) + " 关   /   50", {200, y - 13}, 12,
             gold);
        text(custom ? "作品 " + number(slot + 1) : titles[stage], {200, y + 10}, 21);
        if (relay())
            relayBar();
        board();
        float line = tray - 74;
        icon("undo", {38, line}, [this] { undo(); }, !history.empty(), 41);
        icon(
            "reset", {94, line},
            [this] {
                remember();
                pieces.clear();
                clearFlow();
            },
            true, 41);
        icon("info", {306, line}, [this] { popup = relay() ? Popup::Relay : Popup::Guide; }, true, 41);
        icon(
            "hint", {362, line},
            [this] {
                hint = !hint;
                if (hint) {
                    hinted = true;
                    message("将同类道具拖到虚影处即可对齐");
                }
            },
            !custom, 41);
        if (hint)
            draw("spark", {377, line - 14}, 14, 14, 0, 255, mint);
        bool dragging = motion == Motion::Moving;
        if (relay() && !dragging) {
            bool ready = std::all_of(connected.begin(), connected.begin() + level.pairs.size(),
                                     [](bool ok) { return ok; });
            text(ready ? "水路已接通" : "依次接力 · 每步一件", {200, line - 9}, 13, mint);
            text(ready ? "每瓶收集 50 滴" : "点上方水路看规则", {200, line + 11}, 12, dim);
        } else if (selected >= 0 && !dragging) {
            int k = pieces[selected].kind;
            text(string(toolNames[k]) + "  ·  拖动旋钮", {200, line - 9}, 13, mint);
            text("拖回下方可收起", {200, line + 11}, 12, dim);
        } else {
            text(dragging ? "松手放置道具" : "每瓶收集 50 滴", {200, line}, 14, mint);
        }
        for (int k = 0; k < 4; k++) {
            Point p{56.f + 96 * k, tray};
            int n = remaining(k);
            draw("tool", p, 81, 78, 0, n ? 255 : 147);
            part({k, {}, 0}, .62f, {p.x, p.y - 10}, n ? 255 : 99);
            text(string(toolNames[k]) + " ×" + to_string(n), {p.x, p.y + 16}, 12, n ? milk : dim, 69);
        }
        if (dragging && touchNow.y > tray - 42) {
            draw("tooltip", {200, tray}, 324, 53);
            draw("i_trash", {142, tray}, 21, 21);
            text("松手收回道具", {215, tray}, 16, gold);
        }
    }
    void editorUI() {
        float y = top + 27, row = tray - 76;
        icon("back", {39, y}, [this] { back(); });
        text("关卡工坊  ·  " + number(slot + 1), {200, y - 11}, 19);
        text("拖动水源和瓶子，选中墙体后拖动旋钮", {200, y + 14}, 12, dim);
        icon("play", {361, y}, [this] { testPlay(); });
        board();
        icon("undo", {32, row}, [this] { undo(); }, !history.empty(), 40);
        icon(
            "plus", {86, row},
            [this] {
                remember();
                int i = int(level.pairs.size());
                level.pairs.push_back({i, {i == 1 ? 305.f : 200.f, 92}, {i == 1 ? 86.f : 203.f, 404}});
                save();
            },
            level.pairs.size() < 3, 40);
        icon(
            "minus", {136, row},
            [this] {
                remember();
                level.pairs.pop_back();
                save();
            },
            level.pairs.size() > 1, 40);
        text("液体", {111, row + 27}, 11, mint);
        Point wallBtn{214, row};
        draw("action", wallBtn, 77, 43);
        text("加墙", wallBtn, 14);
        hit(wallBtn, 76, 44, [this] {
            if (level.walls.size() >= 10) {
                message("最多可放置 10 面墙");
                return;
            }
            remember();
            selected = int(level.walls.size());
            level.walls.push_back({4, {200, 225.f + (selected % 4) * 52}, 0});
            save();
        });
        icon(
            "trash", {294, row},
            [this] {
                remember();
                level.walls.erase(level.walls.begin() + selected);
                selected = -1;
                save();
            },
            selected >= 0, 40);
        icon(
            "tick", {360, row},
            [this] {
                save();
                change(Page::Slots);
            },
            true, 40);
        for (int k = 0; k < 4; k++) {
            Point p{56.f + 96 * k, tray + 6};
            draw("tool", p, 82, 69);
            part({k, {}, 0}, .53f, {p.x, p.y - 10});
            text(string(toolNames[k]) + " ×" + to_string(level.stock[k]), {p.x, p.y + 14}, 12);
            hit(p, 88, 67, [this, k] {
                remember();
                level.stock[k] = (level.stock[k] + 1) % 7;
                save();
                message("点击道具调节数量，最多 6 件");
            });
        }
    }
    void dialog() {
        buttons.clear();
        float m = (bottom + top) * .5f;
        draw("white", {200, H / 2}, 400, H, 0, 181, 0x001319);
        draw("modal", {200, m}, 342, 420);
        if (popup == Popup::Relay) {
            text("水 路 接 力", {200, m - 168}, 22, gold);
            text("每滴液体按同色顺序经过不同的道具", {200, m - 129}, 14);
            text("看离开道具时的动作，松手后亮起绿线", {200, m - 105}, 13, mint);
            const char* names[] = {"左 · 右", "升 · 降", "冲", "缓", "蓄", "折"};
            const char* rules[] = {"向左或向右送出", "向上弹起或向下送出",
                                   "高速飞出，试试喷射或强反弹", "低速滴下，试试海绵",
                                   "在导轨或海绵中短暂停留", "把向左的液滴折向右，反之亦可"};
            for (int i = 0; i < 6; ++i) {
                float y = m - 65 + 28 * i;
                text(names[i], {84, y}, 14, gold);
                text(rules[i], {229, y}, 13, milk, 217);
            }
            text("同时接通所有瓶子，断流的瓶子会清空", {200, m + 110}, 13, mint);
            button("道具手册", {123, m + 158}, [this] { popup = Popup::Guide; }, false, 132);
            button("知道了", {277, m + 158}, [this] { popup = Popup::None; }, true, 132);
        } else if (popup == Popup::Guide) {
            text("工坊手册", {200, m - 165}, 22, gold);
            for (int i = 0; i < 4; i++) {
                float y = m - 106 + i * 57;
                part({i, {}, 0}, .61f, {81, y});
                text(toolNames[i], {229, y - 10}, 15, mint);
                text(instructions[i], {229, y + 11}, 12, milk, 211);
            }
            text("拖动放置  ·  旋钮调角度  ·  拖回工具栏收起", {200, m + 115}, 12, dim);
            button("知道了", {200, m + 161}, [this] { popup = Popup::None; }, true, 164);
        } else if (popup == Popup::Paused) {
            text("已暂停", {200, m - 157}, 26);
            button("继续游戏", {200, m - 83}, [this] { popup = Popup::None; }, true, 200);
            button(
                "重新开始", {200, m - 13},
                [this] {
                    if (custom)
                        testPlay();
                    else
                        play(stage);
                },
                false, 200);
            button(
                custom ? "返回编辑" : "选择关卡", {200, m + 53},
                [this] {
                    if (custom)
                        edit(slot);
                    else
                        change(Page::Map);
                },
                false, 200);
            icon(audio ? "sound" : "mute", {159, m + 139}, [this] { toggleAudio(); });
            icon("home", {241, m + 139}, [this] { change(Page::Home); });
        } else {
            text(custom ? "试玩成功" : stage == 49 ? "天穹之泉" : "收集完成", {200, m - 156}, 26, gold);
            starRow({200, m - 83}, custom ? 3 : stars, 54);
            for (int i = 0; i < 14; i++) {
                float a = i * 2.39f, r = 55 + std::fmod((time - wonTime) * 32 + 37 * i, 61.f);
                draw("spark", {200 + r * std::cos(a), m - 84 + r * .45f * std::sin(a)}, 9, 9, 0,
                     int((116 - r) * 4), mint);
            }
            text("收集 " + to_string(50 * level.pairs.size()) + " 滴   ·   使用 " +
                     to_string(pieces.size()) + " 件道具",
                 {200, m - 17}, 16);
            text(custom                                ? "你的作品已保存"
                 : hinted                              ? "关闭提示，重新挑战可多得一星"
                 : pieces.size() > level.answer.size() ? "减少道具用量可多得一星"
                                                       : "道具用量达标，未开启提示",
                 {200, m + 17}, 13, dim);
            button(
                custom        ? "继续编辑"
                : stage == 49 ? "关卡总览"
                              : "下一关",
                {200, m + 79},
                [this] {
                    if (custom)
                        edit(slot);
                    else if (stage < 49)
                        play(stage + 1);
                    else
                        change(Page::Map);
                },
                true, 208);
            button("再玩一次", {200, m + 146}, [this] {
                if (custom)
                    testPlay();
                else
                    play(stage);
            });
        }
    }
    bool tutorialDrag = false;
    int pairIndex = 0;
    int partAt(const vector<Part>& items, Point a) const {
        int found = -1;
        float best = 1e5f;
        for (int i = int(items.size()) - 1; i >= 0; --i) {
            auto& t = items[i];
            auto rel = a - t.p, axis = direction(t.angle);
            float score = rel.len();
            if (std::abs(rel.dot(axis)) < t.half() + 8 && std::abs(rel.dot(axis.perp())) < 24 &&
                score < best) {
                best = score;
                found = i;
            }
        }
        return found;
    }
    bool begin(Touch* touch) {
        if (holding || motion != Motion::Idle)
            return false;
        Point q = input(touch);
        start = touchNow = q;
        fromTray = false;
        tutorialDrag = showGuide();
        for (auto i = buttons.rbegin(); i != buttons.rend(); ++i)
            if (i->contains(q)) {
                pressed = *i;
                holding = true;
                return true;
            }
        if (popup != Popup::None || (page != Page::Play && page != Page::Editor))
            return false;
        bool editor = page == Page::Editor;
        auto& items = editor ? level.walls : pieces;
        Point p = world(q);
        if (!editor && std::abs(q.y - tray) < 43) {
            int kind = int((q.x - 8) / 96);
            if (kind < 0 || kind > 3)
                return false;
            if (!remaining(kind)) {
                message(level.stock[kind] ? "已全部放置，拖回工具栏可收起"
                                          : "本关没有" + string(toolNames[kind]));
                return false;
            }
            remember();
            selected = int(items.size());
            fromTray = true;
            items.push_back({kind, between(p, 43, 45), 0});
            offset = {};
            motion = Motion::Moving;
            sound("click");
            return true;
        }
        if (selected >= 0 && selected < int(items.size())) {
            Part& t = items[selected];
            if (distance(handle(t), q) < 25) {
                remember();
                initial = t.angle - angle(p - t.p);
                motion = editor ? Motion::TurnWall : Motion::Turning;
                return true;
            }
        }
        selected = partAt(items, p);
        if (selected >= 0) {
            remember();
            offset = items[selected].p - p;
            motion = editor ? Motion::Barrier : Motion::Moving;
            return true;
        }
        if (editor)
            for (size_t i = 0; i < level.pairs.size(); i++) {
                auto& a = level.pairs[i];
                bool isSource = distance(p, a.source - Point{0, 29}) < 39;
                if (isSource || distance(p, a.jar + Point{0, 27}) < 39) {
                    remember();
                    pairIndex = int(i);
                    motion = isSource ? Motion::Tap : Motion::Vessel;
                    offset = (isSource ? a.source : a.jar) - p;
                    return true;
                }
            }
        return false;
    }
    void move(Point q) {
        touchNow = q;
        if (holding || motion == Motion::Idle)
            return;
        Point p = world(q);
        if (motion == Motion::Tap || motion == Motion::Vessel) {
            auto& a = level.pairs[pairIndex];
            Point v = p + offset;
            v.x = limit(v.x, 42, 358);
            if (motion == Motion::Tap)
                a.source = {v.x, limit(v.y, 69, 421)};
            else
                a.jar = {v.x, limit(v.y, 92, 450)};
            return;
        }
        auto& items = page == Page::Editor ? level.walls : pieces;
        if (selected < 0 || selected >= int(items.size()))
            return;
        auto& t = items[selected];
        if (motion == Motion::Turning || motion == Motion::TurnWall) {
            if (distance(t.p, p) > 14)
                t.angle = dew::rotation(initial + angle(p - t.p), relay());
        } else {
            t.p = between(p + offset, t.kind == 4 ? 51 : 46, t.kind == 4 ? 50 : 45);
        }
    }
    void end(Touch* touch, bool cancel) {
        Point q = input(touch);
        if (holding) {
            holding = false;
            if (!cancel && pressed.contains(q)) {
                auto fn = pressed.action;
                sound("click", .37f);
                fn();
            }
            return;
        }
        if (motion == Motion::Idle)
            return;
        if (cancel) {
            undo();
            motion = Motion::Idle;
            return;
        }
        move(q);
        if (motion == Motion::Moving) {
            auto& t = pieces[selected];
            if (q.y >= tray - 43) {
                pieces.erase(pieces.begin() + selected);
                selected = -1;
                if (fromTray && !history.empty())
                    history.pop_back();
                if (fromTray && distance(q, start) < 12)
                    message("按住道具，拖到上方场景中");
            } else if (tutorialDrag) {
                for (auto& target : level.answer)
                    if (t.kind == target.kind && distance(t.p, target.p) < 33) {
                        t = target;
                        sound("collect");
                        break;
                    }
            } else if (fromTray)
                message(instructions[t.kind]);
        }
        motion = Motion::Idle;
        if (relay())
            recheck();
        if (page == Page::Editor)
            save();
    }

  public:
    bool init() override {
        if (!Scene::init())
            return false;
        prefs = UserDefault::getInstance();
        audio = prefs->getBoolForKey("sound", true);
        stage = int(limit(float(prefs->getIntegerForKey("last", 0)), 0, 49));
        std::istringstream file(FileUtils::getInstance()->getStringFromFile("levels.txt"));
        string line;
        while (std::getline(file, line)) {
            Level a;
            if (dew::decode(line, a))
                campaign.push_back(a);
        }
        if (campaign.size() != 50) {
            CCLOG("Expected 50 levels");
            return false;
        }
        H = Director::getInstance()->getWinSize().height;
        Rect safe = Director::getInstance()->getSafeAreaRect();
        top = std::max(H > 790 ? 52.f : 24.f, H - safe.getMaxY() + 6);
        bottom = H - std::max(22.f, safe.getMinY() + 4);
        tray = bottom - 39;
        layoutBoard();
        auto touch = EventListenerTouchOneByOne::create();
        touch->setSwallowTouches(true);
        touch->onTouchBegan = [this](Touch* t, Event*) { return begin(t); };
        touch->onTouchMoved = [this](Touch* t, Event*) { move(input(t)); };
        touch->onTouchEnded = [this](Touch* t, Event*) { end(t, false); };
        touch->onTouchCancelled = [this](Touch* t, Event*) { end(t, true); };
        _eventDispatcher->addEventListenerWithSceneGraphPriority(touch, this);
        auto keys = EventListenerKeyboard::create();
        keys->onKeyReleased = [this](EventKeyboard::KeyCode k, Event*) {
            if (k == EventKeyboard::KeyCode::KEY_BACK && !holding && motion == Motion::Idle)
                back();
        };
        _eventDispatcher->addEventListenerWithSceneGraphPriority(keys, this);
        // The scheduler runs before Director activates the initial scene.
        // Build the menu now so the first render already has visible content.
        update(0.f);
        scheduleUpdate();
        return true;
    }
    void update(float delta) override {
        time += delta;
        toastTimer -= delta;
        if (page == Page::Play && popup == Popup::None)
            simulate(delta);
        beginFrame();
        switch (page) {
        case Page::Home:
            home();
            break;
        case Page::Map:
            map();
            break;
        case Page::Play:
            playUI();
            break;
        case Page::Editor:
            editorUI();
            break;
        case Page::Slots:
            slotPage();
            break;
        }
        if (popup != Popup::None)
            dialog();
        else if (toastTimer > 0) {
            draw("tooltip", {200, tray - 119}, 310, 34);
            text(toast, {200, tray - 120}, 13, milk, 287);
        }
        endFrame();
    }
    CREATE_FUNC(Game);
};
} // namespace
Scene* makeGame() {
    return Game::create();
}
