// Retrosama - massive open-world RPG prototype for Wii U (SDL2/WUT).
//
// Canon implemented here (Aurou, 2026-12-29):
//   * Ninth (black hair, tiny white streaks, stylus weapon), age 12 -> 16,
//     wakes in an unknown dimension and must find a way back up, defeat
//     the Rift King and bring peace to the Rifters.
//   * First-Eighth, the ancient beings, died trying to beat the Rift King
//     in a corrupting world; the Rift King turns people from other
//     dimensions into nightmares.
//   * Battles tell you what attack to use and which enemy to use it on.
//   * In a fight Ninth draws unlocked weapons with his stylus: bow and
//     arrows, scythe, Basic Shield -> Shield of Spirits -> Shield of
//     Sorrow, and the Sword of Bane (can damage the Rift King).
//     Weapons unlock by upgrading mastery; class can be upgraded too.
//   * Massive open world: a 1024x1024-tile procedurally generated rift
//     dimension (about 49,000 x 49,000 pixels) with a Rifter village,
//     eight ancient shrines, rift portals, corruption zones and the
//     Rift King's throne far to the north-east. Only the tiles around
//     the camera are generated/drawn, so the world streams as you walk.
//
// Controls: D-pad / left stick / WASD / arrows move, A confirm/interact,
// B back, X or Y mastery/class menu, touch/click confirms.

#include <SDL2/SDL.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstdint>
#include <random>
#include <string>
#include <vector>

namespace {

constexpr int kScreenW = 1280;
constexpr int kScreenH = 720;
constexpr int kTile = 48;
constexpr int kWorldTiles = 1024;              // massive open world
constexpr float kWorldPx = kWorldTiles * kTile;
constexpr float kSpawnX = 512.0f * kTile;
constexpr float kSpawnY = 512.0f * kTile;
constexpr float kThroneX = 880.0f * kTile;
constexpr float kThroneY = 140.0f * kTile;

struct Colour { Uint8 r, g, b; };
const Colour kWhite{255, 255, 255};
const Colour kCyan{90, 230, 255};
const Colour kGold{255, 209, 102};
const Colour kPink{255, 120, 190};
const Colour kDim{170, 170, 200};

uint32_t hash2(int x, int y) {
    uint32_t h = static_cast<uint32_t>(x * 374761393 + y * 668265263);
    h = (h ^ (h >> 13)) * 1274126177u;
    return h ^ (h >> 16);
}
float dist2(float ax, float ay, float bx, float by) {
    const float dx = ax - bx, dy = ay - by;
    return dx * dx + dy * dy;
}
std::string upper(std::string s) {
    for (char& c : s) if (c >= 'a' && c <= 'z') c = static_cast<char>(c - 'a' + 'A');
    return s;
}

// ---- tiny 3x5 bitmap font (no SDL_ttf dependency) ----
const std::array<const char*, 5>* glyph(char c) {
    using G = std::array<const char*, 5>;
    static const G A{"010","101","111","101","101"}, B{"110","101","110","101","110"},
        C{"011","100","100","100","011"}, D{"110","101","101","101","110"},
        E{"111","100","110","100","111"}, F{"111","100","110","100","100"},
        Gg{"011","100","101","101","011"}, H{"101","101","111","101","101"},
        I{"111","010","010","010","111"}, J{"001","001","001","101","010"},
        K{"101","101","110","101","101"}, L{"100","100","100","100","111"},
        M{"101","111","101","101","101"}, N{"101","111","111","111","101"},
        O{"010","101","101","101","010"}, P{"110","101","110","100","100"},
        Q{"010","101","101","110","011"}, R{"110","101","110","101","101"},
        S{"011","100","010","001","110"}, T{"111","010","010","010","010"},
        U{"101","101","101","101","111"}, V{"101","101","101","101","010"},
        W{"101","101","101","111","101"}, X{"101","101","010","101","101"},
        Y{"101","101","010","010","010"}, Z{"111","001","010","100","111"},
        D0{"010","101","101","101","010"}, D1{"010","110","010","010","111"},
        D2{"110","001","010","100","111"}, D3{"110","001","010","001","110"},
        D4{"101","101","111","001","001"}, D5{"111","100","110","001","110"},
        D6{"011","100","110","101","010"}, D7{"111","001","010","010","010"},
        D8{"010","101","010","101","010"}, D9{"010","101","011","001","110"},
        Dash{"000","000","111","000","000"}, Bang{"010","010","010","000","010"},
        Quest{"110","001","010","000","010"}, Dot{"000","000","000","000","010"},
        Colon{"000","010","000","010","000"}, Slash{"001","001","010","100","100"},
        Plus{"000","010","111","010","000"}, Gt{"100","010","001","010","100"},
        Lt{"001","010","100","010","001"}, Apos{"010","010","000","000","000"},
        Comma{"000","000","000","010","100"}, Star{"101","010","101","000","000"};
    switch (c) {
        case 'A': return &A; case 'B': return &B; case 'C': return &C;
        case 'D': return &D; case 'E': return &E; case 'F': return &F;
        case 'G': return &Gg; case 'H': return &H; case 'I': return &I;
        case 'J': return &J; case 'K': return &K; case 'L': return &L;
        case 'M': return &M; case 'N': return &N; case 'O': return &O;
        case 'P': return &P; case 'Q': return &Q; case 'R': return &R;
        case 'S': return &S; case 'T': return &T; case 'U': return &U;
        case 'V': return &V; case 'W': return &W; case 'X': return &X;
        case 'Y': return &Y; case 'Z': return &Z; case '0': return &D0;
        case '1': return &D1; case '2': return &D2; case '3': return &D3;
        case '4': return &D4; case '5': return &D5; case '6': return &D6;
        case '7': return &D7; case '8': return &D8; case '9': return &D9;
        case '-': return &Dash; case '!': return &Bang; case '?': return &Quest;
        case '.': return &Dot; case ':': return &Colon; case '/': return &Slash;
        case '+': return &Plus; case '>': return &Gt; case '<': return &Lt;
        case '\'': return &Apos; case ',': return &Comma; case '*': return &Star;
        default: return nullptr;
    }
}
int textWidth(const std::string& s, int scale) {
    return static_cast<int>(s.size()) * 4 * scale;
}

// ---- world generation ----
enum class Tile { Void, Meadow, Crystal, Ash, Snow, Path, Bridge, Corrupt };
struct Shrine { const char* name; const char* numeral; float x, y; bool visited = false; };

std::vector<Shrine> makeShrines() {
    auto at = [](float tx, float ty) { return std::pair<float, float>{tx * kTile, ty * kTile}; };
    std::vector<Shrine> s;
    const char* names[8] = {"FIRST", "SECOND", "THIRD", "FOURTH",
                            "FIFTH", "SIXTH", "SEVENTH", "EIGHTH"};
    const char* nums[8] = {"I", "II", "III", "IV", "V", "VI", "VII", "VIII"};
    const float pos[8][2] = {{430, 470}, {610, 430}, {350, 610}, {680, 620},
                             {240, 360}, {790, 470}, {300, 190}, {700, 240}};
    for (int i = 0; i < 8; ++i) {
        auto p = at(pos[i][0], pos[i][1]);
        s.push_back({names[i], nums[i], p.first, p.second, false});
    }
    return s;
}

Tile tileAt(int tx, int ty, const std::vector<Shrine>& shrines) {
    if (tx < 0 || ty < 0 || tx >= kWorldTiles || ty >= kWorldTiles) return Tile::Void;
    const float px = tx * kTile, py = ty * kTile;
    if (dist2(px, py, kSpawnX, kSpawnY) < 900.0f * 900.0f) return Tile::Meadow;
    for (const auto& s : shrines)
        if (dist2(px, py, s.x, s.y) < 260.0f * 260.0f) return Tile::Path;
    if (dist2(px, py, kThroneX, kThroneY) < 700.0f * 700.0f) return Tile::Corrupt;
    if (tx % 128 < 2 || ty % 128 < 2) return Tile::Bridge;  // rift roads
    const float e = std::sin(tx * 0.011f) + std::cos(ty * 0.013f) +
                    std::sin((tx + ty) * 0.005f) +
                    (hash2(tx / 8, ty / 8) % 100) / 90.0f;
    if (e < -1.55f) return Tile::Void;  // gaps between floating islands
    const float dThrone = std::sqrt(dist2(px, py, kThroneX, kThroneY));
    if (dThrone < 9000.0f && (hash2(tx, ty) % 100) < 55) return Tile::Corrupt;
    if (ty < 300) return Tile::Snow;
    if (tx > 640) return Tile::Crystal;
    if (ty > 700) return Tile::Ash;
    return Tile::Meadow;
}
bool walkable(Tile t) { return t != Tile::Void; }
const char* regionName(float x, float y) {
    if (dist2(x, y, kSpawnX, kSpawnY) < 1000.0f * 1000.0f) return "RIFTER VILLAGE";
    if (dist2(x, y, kThroneX, kThroneY) < 1200.0f * 1200.0f) return "RIFT KING THRONE";
    if (y < 300.0f * kTile) return "FROZEN RIFT NORTH";
    if (x > 640.0f * kTile) return "CRYSTAL EAST";
    if (y > 700.0f * kTile) return "ASHEN SOUTH";
    if (x < 320.0f * kTile) return "WESTERN ISLES";
    return "CENTRAL RIFT PLAINS";
}

struct Npc { float x, y, phase; Colour cloak; std::vector<std::string> lines; };
struct Roamer { float x, y, phase; int kind; };
struct BattleEnemy { std::string name; int hp, maxHp, atk; bool boss = false; };
struct Attack {
    const char* name; int power; int mp; int masteryReq; bool shield;
};

enum class State { Title, World, Battle, Menu, Victory };

struct Input {
    bool confirm = false, back = false, menu = false;
    bool up = false, down = false, left = false, right = false;
};

struct Game {
    SDL_Renderer* r = nullptr;
    SDL_GameController* pad = nullptr;
    State state = State::Title;
    std::mt19937 rng{12345};
    Uint32 ticks = 0;

    // Ninth
    float px = kSpawnX, py = kSpawnY + 200;
    int facing = 1;
    int level = 1, xp = 0, classRank = 0, classPoints = 0;
    int hp = 70, mp = 35;
    int masteryXp = 0;
    bool bossDefeated = false;
    float invuln = 0, spawnTimer = 2.0f, mpRegen = 0;

    std::vector<Shrine> shrines = makeShrines();
    std::vector<Npc> npcs;
    std::vector<Roamer> roamers;
    std::vector<std::pair<float, float>> portals;

    // dialogue
    std::vector<std::string> dialogue;
    size_t dialogueIdx = 0;
    std::string toast;
    float toastTimer = 0;

    // battle
    std::vector<BattleEnemy> enemies;
    int promptAttack = 0, promptTarget = 0;
    int selAttack = 0, selTarget = 0;
    int shieldTier = -1;  // -1 none, 0 basic, 1 spirits, 2 sorrow
    std::string battleMsg;
    int battlePhase = 0;  // 0 choose, 1 message, 2 enemy turn, 3 done
    float battleTimer = 0;
    bool battleWon = false, battleBoss = false;

    int maxHp() const { return 70 + (level - 1) * 12 + classRank * 8; }
    int maxMp() const { return 35 + (level - 1) * 6; }
    int masteryLevel() const { return std::min(15, 1 + masteryXp / 40); }
    int shrinesVisited() const {
        int n = 0; for (const auto& s : shrines) if (s.visited) ++n; return n;
    }
    int age() const { return std::min(16, 12 + shrinesVisited() / 2); }

    std::vector<Attack> attacks() const {
        return {
            {"STYLUS", 12, 0, 1, false},
            {"BOW AND ARROWS", 18, 4, 2, false},
            {"SCYTHE", 24, 6, 3, false},
            {"BASIC SHIELD", 0, 3, 1, true},
            {"SHIELD OF SPIRITS", 0, 5, 5, true},
            {"SHIELD OF SORROW", 0, 8, 12, true},
            {"SWORD OF BANE", 38, 10, 8, false},
        };
    }
    bool unlocked(const Attack& a) const { return masteryLevel() >= a.masteryReq; }

    Game() {
        const Colour cloaks[5] = {{90,60,160},{40,140,150},{170,90,60},{70,120,70},{150,60,110}};
        const char* talk[5][3] = {
            {"YOU FELL FROM UP THERE, NINTH.", "THE RIFT KING STOLE OUR PEOPLE.", "BRING THEM PEACE. PLEASE."},
            {"FIRST THROUGH EIGHTH DIED HERE.", "THEIR SHRINES STILL REMEMBER.", "VISIT THEM. GROW STRONGER."},
            {"DRAW YOUR WEAPONS, LITTLE ONE.", "MASTERY UNLOCKS NEW SHAPES.", "EVEN THE SWORD OF BANE."},
            {"NIGHTMARES WERE PEOPLE ONCE.", "THE GAME WILL TELL YOU HOW", "TO FIGHT THEM. LISTEN."},
            {"THE THRONE IS FAR NORTH-EAST.", "NOTHING HURTS THE RIFT KING", "EXCEPT THE SWORD OF BANE."},
        };
        for (int i = 0; i < 5; ++i) {
            Npc n; n.x = kSpawnX + (i - 2) * 190.0f; n.y = kSpawnY - 120.0f + (i % 2) * 260.0f;
            n.phase = i * 1.7f; n.cloak = cloaks[i];
            for (auto* line : talk[i]) n.lines.push_back(line);
            npcs.push_back(n);
        }
        portals = {{kSpawnX + 420, kSpawnY + 60}, {300.0f*kTile, 300.0f*kTile},
                   {720.0f*kTile, 720.0f*kTile}, {200.0f*kTile, 820.0f*kTile},
                   {820.0f*kTile, 820.0f*kTile}, {kThroneX - 900, kThroneY + 500}};
    }

    // ---- drawing helpers ----
    void setCol(Colour c, Uint8 a = 255) { SDL_SetRenderDrawColor(r, c.r, c.g, c.b, a); }
    void rect(int x, int y, int w, int h, Colour c) {
        setCol(c); SDL_Rect q{x, y, w, h}; SDL_RenderFillRect(r, &q);
    }
    void rectOutline(int x, int y, int w, int h, Colour c) {
        setCol(c); SDL_Rect q{x, y, w, h}; SDL_RenderDrawRect(r, &q);
    }
    void line(int x1, int y1, int x2, int y2, Colour c) {
        setCol(c); SDL_RenderDrawLine(r, x1, y1, x2, y2);
    }
    void fillCircle(int cx, int cy, int rad, Colour c) {
        setCol(c);
        for (int dy = -rad; dy <= rad; ++dy) {
            int dx = static_cast<int>(std::sqrt(static_cast<float>(rad * rad - dy * dy)));
            SDL_RenderDrawLine(r, cx - dx, cy + dy, cx + dx, cy + dy);
        }
    }
    void circleOutline(int cx, int cy, int rad, Colour c) {
        setCol(c);
        for (int i = 0; i < 48; ++i) {
            float a1 = i * 6.28318f / 48, a2 = (i + 1) * 6.28318f / 48;
            SDL_RenderDrawLine(r, cx + int(std::cos(a1) * rad), cy + int(std::sin(a1) * rad),
                               cx + int(std::cos(a2) * rad), cy + int(std::sin(a2) * rad));
        }
    }
    void text(const std::string& raw, int x, int y, int scale, Colour c) {
        std::string s = upper(raw);
        setCol(c);
        int cx = x;
        for (char ch : s) {
            if (const auto* g = glyph(ch)) {
                for (int row = 0; row < 5; ++row)
                    for (int col = 0; col < 3; ++col)
                        if ((*g)[row][col] == '1') {
                            SDL_Rect q{cx + col * scale, y + row * scale, scale, scale};
                            SDL_RenderFillRect(r, &q);
                        }
            }
            cx += 4 * scale;
        }
    }
    void textCenter(const std::string& s, int cx, int y, int scale, Colour c) {
        text(s, cx - textWidth(s, scale) / 2, y, scale, c);
    }
    void panel(int x, int y, int w, int h) {
        rect(x, y, w, h, {18, 14, 42});
        rectOutline(x, y, w, h, {110, 90, 220});
        rectOutline(x + 3, y + 3, w - 6, h - 6, {60, 45, 130});
    }
    void bar(int x, int y, int w, int h, int v, int vmax, Colour c) {
        rect(x, y, w, h, {35, 30, 60});
        int fw = vmax > 0 ? std::clamp(v, 0, vmax) * (w - 2) / vmax : 0;
        rect(x + 1, y + 1, fw, h - 2, c);
        rectOutline(x, y, w, h, {140, 130, 200});
    }

    void say(std::vector<std::string> lines) { dialogue = lines; dialogueIdx = 0; }
    void showToast(const std::string& s) { toast = s; toastTimer = 3.5f; }

    void gainMastery(int n) {
        int before = masteryLevel();
        masteryXp += n;
        if (masteryLevel() > before)
            showToast("MASTERY UP! LV " + std::to_string(masteryLevel()) +
                      " - NEW WEAPONS MAY UNLOCK");
    }
    void gainXp(int n) {
        xp += n;
        while (xp >= level * 30) {
            xp -= level * 30; ++level; ++classPoints;
            hp = maxHp(); mp = maxMp();
            showToast("LEVEL UP! LV " + std::to_string(level) + " CLASS POINT +1");
        }
    }

    // ---- world ----
    bool canStand(float x, float y) {
        if (!walkable(tileAt(int(x / kTile), int(y / kTile), shrines))) return false;
        // village houses
        for (int i = 0; i < 6; ++i) {
            float hx = kSpawnX + (i - 3) * 260.0f + 90, hy = kSpawnY - 420.0f + (i % 2) * 620.0f;
            if (dist2(x, y, hx, hy) < 85.0f * 85.0f) return false;
        }
        return true;
    }

    void startBattle(bool boss) {
        dialogue.clear();
        enemies.clear();
        battleBoss = boss;
        if (boss) {
            enemies.push_back({"RIFT KING", 420, 420, 22, true});
        } else {
            int count = 1 + int(rng() % 3);
            const char* names[3] = {"NIGHTMARE", "NIGHTMARE WISP", "NIGHTMARE BRUTE"};
            for (int i = 0; i < count; ++i) {
                int kind = int(rng() % 3);
                int base = 34 + level * 7 + kind * 14;
                enemies.push_back({names[kind], base, base, 6 + level + kind * 3, false});
            }
        }
        shieldTier = -1;
        battlePhase = 0;
        newPrompt();
        state = State::Battle;
    }
    void newPrompt() {
        auto atk = attacks();
        std::vector<int> usable;
        for (int i = 0; i < int(atk.size()); ++i) if (unlocked(atk[i])) usable.push_back(i);
        promptAttack = usable[rng() % usable.size()];
        if (battleBoss && unlocked(atk[6]) && (rng() % 2)) promptAttack = 6;
        std::vector<int> alive;
        for (int i = 0; i < int(enemies.size()); ++i) if (enemies[i].hp > 0) alive.push_back(i);
        promptTarget = alive.empty() ? 0 : alive[rng() % alive.size()];
        selAttack = promptAttack;
        selTarget = promptTarget;
    }

    void interact() {
        for (auto& n : npcs) {
            if (dist2(px, py, n.x, n.y) < 110.0f * 110.0f) { say(n.lines); return; }
        }
        for (auto& s : shrines) {
            if (dist2(px, py, s.x, s.y) < 150.0f * 150.0f) {
                if (!s.visited) {
                    s.visited = true;
                    hp = maxHp(); mp = maxMp();
                    gainMastery(30); gainXp(20);
                    say({std::string("SHRINE OF ") + s.name + ".",
                         "AN ANCIENT BEING DIED FIGHTING HERE.",
                         "NINTH REMEMBERS. MASTERY +30. HEALED.",
                         "AGE " + std::to_string(age()) + ". THE WAY UP IS CLOSER."});
                } else {
                    hp = maxHp(); mp = maxMp();
                    say({std::string("SHRINE OF ") + s.name + ".", "RESTED. HP AND MP RESTORED."});
                }
                return;
            }
        }
        for (size_t i = 0; i < portals.size(); ++i) {
            if (dist2(px, py, portals[i].first, portals[i].second) < 110.0f * 110.0f) {
                auto dest = portals[(i + 1) % portals.size()];
                px = dest.first + 120; py = dest.second;
                showToast("RIFT PORTAL - " + std::string(regionName(px, py)));
                return;
            }
        }
        if (dist2(px, py, kThroneX, kThroneY) < 260.0f * 260.0f) {
            if (bossDefeated) { say({"THE THRONE IS EMPTY.", "PEACE, AT LAST, FOR THE RIFTERS."}); return; }
            say({"THE RIFT KING RISES.", "ONLY THE SWORD OF BANE CAN HURT HIM."});
            startBattle(true);
            return;
        }
    }

    void updateWorld(float dt, const Input& in) {
        if (toastTimer > 0) toastTimer -= dt;
        if (invuln > 0) invuln -= dt;
        mpRegen += dt;
        if (mpRegen > 0.6f) { mpRegen = 0; mp = std::min(maxMp(), mp + 1); }

        if (!dialogue.empty()) {
            if (in.confirm) {
                if (++dialogueIdx >= dialogue.size()) dialogue.clear();
            }
            return;
        }
        if (in.menu) { state = State::Menu; return; }
        if (in.confirm) { interact(); if (!dialogue.empty() || state != State::World) return; }

        float mx = 0, my = 0;
        const Uint8* keys = SDL_GetKeyboardState(nullptr);
        if (keys[SDL_SCANCODE_LEFT] || keys[SDL_SCANCODE_A]) mx -= 1;
        if (keys[SDL_SCANCODE_RIGHT] || keys[SDL_SCANCODE_D]) mx += 1;
        if (keys[SDL_SCANCODE_UP] || keys[SDL_SCANCODE_W]) my -= 1;
        if (keys[SDL_SCANCODE_DOWN] || keys[SDL_SCANCODE_S]) my += 1;
        if (pad) {
            if (SDL_GameControllerGetButton(pad, SDL_CONTROLLER_BUTTON_DPAD_LEFT)) mx -= 1;
            if (SDL_GameControllerGetButton(pad, SDL_CONTROLLER_BUTTON_DPAD_RIGHT)) mx += 1;
            if (SDL_GameControllerGetButton(pad, SDL_CONTROLLER_BUTTON_DPAD_UP)) my -= 1;
            if (SDL_GameControllerGetButton(pad, SDL_CONTROLLER_BUTTON_DPAD_DOWN)) my += 1;
            float ax = SDL_GameControllerGetAxis(pad, SDL_CONTROLLER_AXIS_LEFTX) / 32767.0f;
            float ay = SDL_GameControllerGetAxis(pad, SDL_CONTROLLER_AXIS_LEFTY) / 32767.0f;
            if (std::fabs(ax) > 0.25f) mx += ax;
            if (std::fabs(ay) > 0.25f) my += ay;
        }
        float len = std::sqrt(mx * mx + my * my);
        if (len > 1) { mx /= len; my /= len; }
        if (mx != 0) facing = mx > 0 ? 1 : -1;
        const float speed = 330.0f;
        float nx = std::clamp(px + mx * speed * dt, 40.0f, kWorldPx - 40.0f);
        float ny = std::clamp(py + my * speed * dt, 40.0f, kWorldPx - 40.0f);
        if (canStand(nx, py)) px = nx;
        if (canStand(px, ny)) py = ny;

        // roaming nightmares
        spawnTimer -= dt;
        bool inVillage = dist2(px, py, kSpawnX, kSpawnY) < 1100.0f * 1100.0f;
        if (spawnTimer <= 0) {
            spawnTimer = 3.5f;
            if (!inVillage && roamers.size() < 6) {
                float a = (rng() % 628) / 100.0f;
                Roamer r{px + std::cos(a) * 560, py + std::sin(a) * 560,
                         float(rng() % 100) / 10.0f, int(rng() % 3)};
                if (canStand(r.x, r.y)) roamers.push_back(r);
            }
        }
        for (size_t i = 0; i < roamers.size();) {
            auto& r = roamers[i];
            float d = std::sqrt(dist2(px, py, r.x, r.y));
            if (d > 1600) { roamers.erase(roamers.begin() + i); continue; }
            if (d < 460 && d > 1) {
                r.x += (px - r.x) / d * 105 * dt;
                r.y += (py - r.y) / d * 105 * dt;
            }
            if (d < 46 && invuln <= 0) {
                roamers.erase(roamers.begin() + i);
                startBattle(false);
                return;
            }
            ++i;
        }
    }

    void drawNinth(int cx, int cy, int scale) {
        int h = (44 + (age() - 12) * 4) * scale / 2;
        // shadow + cloak
        fillCircle(cx, cy + h / 2, 20 * scale / 2, {10, 8, 26});
        rect(cx - 16 * scale / 2, cy - h / 4, 32 * scale / 2, h * 3 / 4, {42, 34, 96});
        rect(cx - 16 * scale / 2, cy + h / 4, 32 * scale / 2, 8 * scale / 2, {90, 60, 180});
        // head, black hair with tiny white streaks
        fillCircle(cx, cy - h / 2, 17 * scale / 2, {242, 199, 160});
        fillCircle(cx, cy - h / 2 - 6 * scale / 2, 18 * scale / 2, {18, 16, 24});
        rect(cx - 18 * scale / 2, cy - h / 2 - 4 * scale / 2, 36 * scale / 2, 10 * scale / 2, {18, 16, 24});
        line(cx - 8 * scale / 2, cy - h / 2 - 16 * scale / 2, cx - 4 * scale / 2, cy - h / 2 - 2, kWhite);
        line(cx + 6 * scale / 2, cy - h / 2 - 17 * scale / 2, cx + 10 * scale / 2, cy - h / 2 - 3, kWhite);
        fillCircle(cx + facing * 6 * scale / 2, cy - h / 2 + 3 * scale / 2, 2, {20, 20, 30});
        // stylus in hand, glowing tip
        int hx = cx + facing * 20 * scale / 2, hy = cy;
        line(hx, hy, hx + facing * 22 * scale / 2, hy - 20 * scale / 2, {200, 210, 230});
        fillCircle(hx + facing * 23 * scale / 2, hy - 21 * scale / 2, 4, kCyan);
    }
    void drawNightmare(int cx, int cy, int scale, int kind) {
        int bob = int(std::sin(ticks / 240.0f + cx) * 5);
        cy += bob;
        Colour body = kind == 2 ? Colour{52, 20, 70} : Colour{34, 22, 62};
        fillCircle(cx, cy, 30 * scale / 2, body);
        fillCircle(cx - 24 * scale / 2, cy + 14 * scale / 2, 18 * scale / 2, body);
        fillCircle(cx + 24 * scale / 2, cy + 14 * scale / 2, 18 * scale / 2, body);
        // horns
        line(cx - 18 * scale / 2, cy - 22 * scale / 2, cx - 30 * scale / 2, cy - 44 * scale / 2, {120, 80, 190});
        line(cx + 18 * scale / 2, cy - 22 * scale / 2, cx + 30 * scale / 2, cy - 44 * scale / 2, {120, 80, 190});
        fillCircle(cx - 11 * scale / 2, cy - 4, 5, {255, 80, 220});
        fillCircle(cx + 11 * scale / 2, cy - 4, 5, {255, 80, 220});
        rect(cx - 12 * scale / 2, cy + 12 * scale / 2, 24 * scale / 2, 4, {255, 120, 230});
    }

    void renderWorld() {
        float camX = std::clamp(px - kScreenW / 2.0f, 0.0f, kWorldPx - kScreenW);
        float camY = std::clamp(py - kScreenH / 2.0f, 0.0f, kWorldPx - kScreenH);
        auto SX = [&](float wx) { return int(wx - camX); };
        auto SY = [&](float wy) { return int(wy - camY); };

        rect(0, 0, kScreenW, kScreenH, {14, 10, 38});
        int tx0 = int(camX / kTile), ty0 = int(camY / kTile);
        for (int ty = ty0; ty < ty0 + kScreenH / kTile + 2; ++ty) {
            for (int tx = tx0; tx < tx0 + kScreenW / kTile + 2; ++tx) {
                Tile t = tileAt(tx, ty, shrines);
                int x = SX(tx * kTile), y = SY(ty * kTile);
                Colour c;
                switch (t) {
                    case Tile::Void: c = {16, 11, 44}; break;
                    case Tile::Meadow: c = {46, 92, 74}; break;
                    case Tile::Crystal: c = {52, 62, 118}; break;
                    case Tile::Ash: c = {74, 58, 62}; break;
                    case Tile::Snow: c = {150, 165, 205}; break;
                    case Tile::Path: c = {104, 92, 76}; break;
                    case Tile::Bridge: c = {96, 70, 48}; break;
                    case Tile::Corrupt: c = {62, 30, 92}; break;
                }
                if ((tx + ty) % 2) { c.r = Uint8(c.r * 0.92f); c.g = Uint8(c.g * 0.92f); c.b = Uint8(c.b * 0.92f); }
                rect(x, y, kTile, kTile, c);
                uint32_t h = hash2(tx, ty);
                if (t == Tile::Void && h % 7 == 0) rect(x + int(h % 40), y + int(h % 37), 2, 2, kWhite);
                if (t != Tile::Void && t != Tile::Bridge && h % 23 == 0) {
                    // crystal / tree / rock decoration
                    if (t == Tile::Crystal || t == Tile::Corrupt) {
                        line(x + 24, y + 38, x + 18, y + 12, kCyan);
                        line(x + 24, y + 38, x + 30, y + 16, kPink);
                    } else if (t == Tile::Snow) {
                        fillCircle(x + 24, y + 24, 11, {220, 232, 250});
                    } else {
                        rect(x + 21, y + 26, 6, 14, {70, 48, 34});
                        fillCircle(x + 24, y + 18, 14, {34, 110, 70});
                    }
                }
            }
        }
        // village houses
        for (int i = 0; i < 6; ++i) {
            int hx = SX(kSpawnX + (i - 3) * 260.0f + 90), hy = SY(kSpawnY - 420.0f + (i % 2) * 620.0f);
            if (hx < -160 || hy < -160 || hx > kScreenW + 160 || hy > kScreenH + 160) continue;
            rect(hx - 62, hy - 30, 124, 86, {112, 84, 62});
            for (int k = 0; k < 34; ++k) rect(hx - 70 + k, hy - 64 + k, 140 - k * 2, 2, {86, 44, 96});
            rect(hx - 14, hy + 8, 28, 48, {58, 38, 30});
            rect(hx - 44, hy - 8, 20, 20, kGold); rect(hx + 26, hy - 8, 20, 20, kGold);
        }
        // portals
        for (auto& p : portals) {
            int x = SX(p.first), y = SY(p.second);
            if (x < -120 || y < -160 || x > kScreenW + 120 || y > kScreenH + 160) continue;
            int pulse = int(std::sin(ticks / 200.0f) * 6);
            for (int ring = 3; ring >= 1; --ring)
                circleOutline(x, y - 40, ring * 18 + pulse, ring == 1 ? kWhite : kCyan);
            fillCircle(x, y - 40, 12, {170, 240, 255});
            textCenter("RIFT PORTAL", x, y + 34, 2, kCyan);
        }
        // shrines
        for (auto& s : shrines) {
            int x = SX(s.x), y = SY(s.y);
            if (x < -160 || y < -200 || x > kScreenW + 160 || y > kScreenH + 200) continue;
            rect(x - 70, y + 42, 140, 18, {88, 84, 110});
            rect(x - 58, y - 70, 22, 116, {104, 100, 130});
            rect(x + 36, y - 70, 22, 116, {104, 100, 130});
            rect(x - 66, y - 88, 132, 20, {88, 84, 110});
            fillCircle(x, y - 18, 20, s.visited ? kGold : Colour{120, 110, 160});
            textCenter(s.numeral, x, y - 26, 3, {20, 16, 40});
            textCenter(std::string("SHRINE OF ") + s.name, x, y + 70, 2, s.visited ? kGold : kWhite);
        }
        // throne
        {
            int x = SX(kThroneX), y = SY(kThroneY);
            if (x > -320 && y > -340 && x < kScreenW + 320 && y < kScreenH + 340) {
                rect(x - 130, y + 70, 260, 26, {40, 26, 70});
                rect(x - 70, y - 170, 140, 250, {30, 20, 58});
                for (int i = -2; i <= 2; ++i)
                    line(x + i * 34, y - 170, x + i * 44, y - 250 - (2 - std::abs(i)) * 26, {150, 90, 230});
                fillCircle(x, y - 90, 34, {22, 14, 44});
                fillCircle(x - 13, y - 96, 6, {255, 80, 220});
                fillCircle(x + 13, y - 96, 6, {255, 80, 220});
                textCenter(bossDefeated ? "EMPTY THRONE" : "RIFT KING THRONE", x, y + 112, 3, kPink);
            }
        }
        // npcs + roamers + Ninth (simple y-sort: npcs, roamers, player)
        for (auto& n : npcs) {
            int x = SX(n.x), y = SY(n.y + std::sin(ticks / 500.0f + n.phase) * 8);
            if (x < -80 || y < -80 || x > kScreenW + 80 || y > kScreenH + 80) continue;
            rect(x - 15, y - 6, 30, 42, n.cloak);
            fillCircle(x, y - 20, 14, {242, 199, 160});
            fillCircle(x, y - 28, 15, n.cloak);
            textCenter("RIFTER", x, y + 44, 2, kWhite);
        }
        for (auto& r : roamers) drawNightmare(SX(r.x), SY(r.y), 2, r.kind);
        if (!(invuln > 0 && (ticks / 120) % 2)) drawNinth(SX(px), SY(py), 2);

        // HUD
        panel(18, 16, 330, 104);
        text("NINTH  AGE " + std::to_string(age()) + "  LV " + std::to_string(level), 34, 28, 3, kWhite);
        text("HP", 34, 56, 2, kDim); bar(74, 54, 190, 14, hp, maxHp(), {90, 220, 120});
        text(std::to_string(hp) + "/" + std::to_string(maxHp()), 272, 54, 2, kWhite);
        text("MP", 34, 78, 2, kDim); bar(74, 76, 190, 14, mp, maxMp(), {80, 170, 255});
        text("MASTERY " + std::to_string(masteryLevel()), 34, 98, 2, kGold);

        // objective
        float ox = kThroneX, oy = kThroneY;
        std::string obj = "DEFEAT THE RIFT KING";
        float best = 1e18f;
        for (auto& s : shrines) if (!s.visited) {
            float d = dist2(px, py, s.x, s.y);
            if (d < best) { best = d; ox = s.x; oy = s.y; obj = std::string("SHRINE OF ") + s.name; }
        }
        int distTiles = int(std::sqrt(dist2(px, py, ox, oy)) / kTile);
        panel(kScreenW - 398, 16, 380, 76);
        text("OBJECTIVE", kScreenW - 378, 26, 2, kGold);
        text(obj, kScreenW - 378, 46, 3, kWhite);
        text(std::to_string(distTiles) + " TILES - " + regionName(px, py), kScreenW - 378, 72, 2, kDim);

        // minimap (whole massive world)
        int mx0 = kScreenW - 218, my0 = kScreenH - 218, ms = 196;
        panel(mx0 - 8, my0 - 8, ms + 16, ms + 16);
        rect(mx0, my0, ms, ms, {24, 34, 58});
        auto mapPt = [&](float wx, float wy, Colour c, int sz) {
            rect(mx0 + int(wx / kWorldPx * ms) - sz / 2, my0 + int(wy / kWorldPx * ms) - sz / 2, sz, sz, c);
        };
        mapPt(kSpawnX, kSpawnY, kGold, 6);
        for (auto& s : shrines) mapPt(s.x, s.y, s.visited ? kGold : kDim, 5);
        mapPt(kThroneX, kThroneY, {255, 80, 220}, 8);
        mapPt(px, py, kWhite, 6);
        text("WORLD 1024X1024", mx0, my0 - 26, 2, kDim);

        text("A TALK/USE   X MASTERY/CLASS", 22, kScreenH - 34, 2, kDim);
        if (toastTimer > 0) {
            panel(290, 104, 700, 46);
            textCenter(toast, kScreenW / 2, 118, 3, kGold);
        }
        if (!dialogue.empty()) {
            panel(90, kScreenH - 176, kScreenW - 180, 132);
            text(dialogue[dialogueIdx], 130, kScreenH - 138, 4, kWhite);
            text("A >", kScreenW - 190, kScreenH - 76, 3, kCyan);
        }
    }

    void renderTitle() {
        rect(0, 0, kScreenW, kScreenH, {16, 10, 44});
        for (int i = 0; i < 180; ++i) {
            uint32_t h = hash2(i, 77);
            rect(int(h % kScreenW), int((h >> 8) % kScreenH), 2, 2, kWhite);
        }
        for (int ring = 5; ring >= 1; --ring)
            circleOutline(kScreenW / 2, 330, ring * 46 + int(std::sin(ticks / 260.0f) * 8),
                          ring % 2 ? Colour{90, 60, 190} : kCyan);
        textCenter("RETROSAMA", kScreenW / 2, 128, 14, kWhite);
        textCenter("A MASSIVE OPEN WORLD RIFT RPG", kScreenW / 2, 222, 4, kCyan);
        drawNinth(kScreenW / 2, 392, 4);
        textCenter("NINTH, AGE 12. FIND A WAY BACK UP.", kScreenW / 2, 512, 4, kWhite);
        textCenter("DEFEAT THE RIFT KING. FREE THE RIFTERS.", kScreenW / 2, 552, 3, kDim);
        if ((ticks / 500) % 2 == 0)
            textCenter("PRESS A TO WAKE UP", kScreenW / 2, 626, 4, kGold);
    }

    void updateMenu(const Input& in) {
        if (toastTimer > 0) toastTimer -= 0.016f;
        if (in.back || in.menu) { state = State::World; return; }
        if (in.confirm && classPoints > 0) {
            --classPoints; ++classRank;
            hp = std::min(maxHp(), hp + 20);
            showToast("CLASS UPGRADED! RANK " + std::to_string(classRank));
        }
    }
    void renderMenu() {
        rect(0, 0, kScreenW, kScreenH, {16, 10, 44});
        textCenter("MASTERY AND CLASS", kScreenW / 2, 42, 6, kWhite);
        panel(90, 118, 500, 500);
        text("NINTH - AGE " + std::to_string(age()), 126, 142, 4, kWhite);
        text("LEVEL " + std::to_string(level) + "   CLASS RANK " + std::to_string(classRank), 126, 196, 3, kCyan);
        text("MASTERY LV " + std::to_string(masteryLevel()) + "  XP " + std::to_string(masteryXp), 126, 238, 3, kGold);
        text("SHRINES " + std::to_string(shrinesVisited()) + "/8", 126, 280, 3, kWhite);
        text("CLASS POINTS " + std::to_string(classPoints), 126, 322, 3, kPink);
        text("PRESS A TO UPGRADE CLASS", 126, 386, 3, classPoints ? kGold : kDim);
        text("EACH RANK: +HP +DAMAGE +DEFENSE", 126, 428, 2, kDim);
        text("WEAPONS UNLOCK BY MASTERY.", 126, 500, 3, kWhite);
        text("B BACK", 126, 556, 3, kCyan);
        drawNinth(340, 500, 3);
        panel(640, 118, 550, 500);
        text("DRAWABLE WEAPONS", 676, 142, 4, kWhite);
        auto atk = attacks();
        for (size_t i = 0; i < atk.size(); ++i) {
            int y = 206 + int(i) * 56;
            bool un = unlocked(atk[i]);
            text(un ? "*" : "-", 676, y, 3, un ? kGold : kDim);
            text(atk[i].name, 706, y, 3, un ? kWhite : kDim);
            text(un ? "UNLOCKED" : "MASTERY " + std::to_string(atk[i].masteryReq),
                 706, y + 26, 2, un ? kCyan : kDim);
        }
        if (toastTimer > 0) textCenter(toast, kScreenW / 2, 652, 3, kGold);
    }

    // ---- battle ----
    void resolvePlayerAttack() {
        auto atk = attacks();
        int menuCount = int(atk.size()) + 1;  // + RUN
        (void)menuCount;
        if (selAttack == int(atk.size())) {  // RUN
            if (battleBoss) {
                battleMsg = "NO RUNNING FROM THE RIFT KING!";
                battlePhase = 1; battleTimer = 1.2f;
            } else {
                battleMsg = "NINTH RIFTS AWAY!";
                battleWon = false; battlePhase = 3; battleTimer = 1.0f;
            }
            return;
        }
        const Attack& a = atk[selAttack];
        if (!unlocked(a)) {
            battleMsg = std::string(a.name) + " LOCKED - MASTERY " + std::to_string(a.masteryReq);
            battlePhase = 5; battleTimer = 1.1f; return;
        }
        if (mp < a.mp) {
            battleMsg = "NOT ENOUGH MP TO DRAW THAT!";
            battlePhase = 5; battleTimer = 1.1f; return;
        }
        mp -= a.mp;
        bool correct = (selAttack == promptAttack) &&
                       (a.shield || selTarget == promptTarget);
        if (a.shield) {
            shieldTier = selAttack == 3 ? 0 : (selAttack == 4 ? 1 : 2);
            battleMsg = std::string("NINTH DRAWS THE ") + a.name + "!";
            if (correct) { gainMastery(6); mp = std::min(maxMp(), mp + 4); }
        } else {
            BattleEnemy& e = enemies[selTarget];
            if (e.boss && std::string(a.name) != "SWORD OF BANE") {
                battleMsg = "IT DOES NOTHING! ONLY THE SWORD OF BANE HURTS HIM!";
            } else {
                int dmg = a.power + level * 2 + classRank * 3 + int(rng() % 8);
                if (correct) dmg = dmg * 16 / 10;
                else dmg = dmg * 7 / 10;
                e.hp -= dmg;
                battleMsg = std::string(correct ? "PERFECT! " : "") + a.name +
                            " HITS " + e.name + " FOR " + std::to_string(dmg) + "!";
                if (correct) { gainMastery(8); mp = std::min(maxMp(), mp + 4); }
                else gainMastery(2);
                if (e.hp <= 0) battleMsg += " " + e.name + " IS FREED!";
            }
        }
        bool allDead = true;
        for (auto& e : enemies) if (e.hp > 0) allDead = false;
        if (allDead) {
            battleWon = true; battlePhase = 3; battleTimer = 1.6f;
            if (battleBoss) {
                bossDefeated = true;
                battleMsg = "THE RIFT KING IS SEALED! PEACE FOR THE RIFTERS!";
                gainMastery(60); gainXp(120);
            } else {
                battleMsg += " VICTORY!";
                gainMastery(10); gainXp(24 + level * 4);
            }
        } else {
            battlePhase = 1; battleTimer = 1.25f;
        }
    }
    void resolveEnemyTurn() {
        int total = 0;
        for (auto& e : enemies) if (e.hp > 0) total += e.atk + int(rng() % 5);
        total = std::max(1, total - classRank * 2);
        if (shieldTier == 0) total = total / 2;
        if (shieldTier == 1) total = total * 3 / 10;
        if (shieldTier == 2) total = std::max(1, total / 10);
        hp -= total;
        battleMsg = shieldTier >= 0
            ? "THE SHIELD HOLDS! NINTH TAKES " + std::to_string(total) + "."
            : "THE NIGHTMARES STRIKE FOR " + std::to_string(total) + "!";
        shieldTier = -1;
        mp = std::min(maxMp(), mp + 4);
        if (hp <= 0) {
            hp = maxHp() / 2;
            battleWon = false; battlePhase = 3; battleTimer = 1.8f;
            battleMsg = "NINTH FALLS... AND WAKES IN THE VILLAGE.";
            px = kSpawnX; py = kSpawnY + 200;
        } else {
            battlePhase = 1; battleTimer = 1.15f;
            // after this message, back to choosing with a fresh prompt
            battleTimer = 1.15f;
        }
    }
    void updateBattle(float dt, const Input& in) {
        if (toastTimer > 0) toastTimer -= dt;
        if (battlePhase == 1) {
            battleTimer -= dt;
            if (battleTimer <= 0) {
                // alternate: if shield/enemy message just shown, decide by flag
                // We use battleMsg content-free state: phase 1 -> enemy turn
                // unless the last actor was the enemy (tracked by shieldTier
                // reset + a static toggle via promptAttack sign is fragile),
                // so use a dedicated step counter in battlePhase values:
                battlePhase = 2;
                resolveEnemyTurn();
                if (battlePhase != 3) battlePhase = 4;  // show enemy message
                battleTimer = 1.15f;
            }
            return;
        }
        if (battlePhase == 5) {
            battleTimer -= dt;
            if (battleTimer <= 0) battlePhase = 0;
            return;
        }
        if (battlePhase == 4) {
            battleTimer -= dt;
            if (battleTimer <= 0) { battlePhase = 0; newPrompt(); }
            return;
        }
        if (battlePhase == 3) {
            battleTimer -= dt;
            if (battleTimer <= 0) {
                invuln = 2.5f;
                state = (battleBoss && battleWon) ? State::Victory : State::World;
            }
            return;
        }
        // choosing
        auto atk = attacks();
        int menuCount = int(atk.size()) + 1;
        if (in.up) selAttack = (selAttack + menuCount - 1) % menuCount;
        if (in.down) selAttack = (selAttack + 1) % menuCount;
        if (in.left || in.right) {
            int dir = in.right ? 1 : -1;
            for (int tries = 0; tries < int(enemies.size()); ++tries) {
                selTarget = (selTarget + dir + int(enemies.size())) % int(enemies.size());
                if (enemies[selTarget].hp > 0) break;
            }
        }
        if (in.confirm) resolvePlayerAttack();
    }

    void drawWeaponIcon(int cx, int cy, int attackIdx) {
        // simple glowing drawn-weapon glyphs
        switch (attackIdx) {
            case 0: line(cx - 14, cy + 16, cx + 16, cy - 18, kCyan);
                    fillCircle(cx + 17, cy - 19, 4, kWhite); break;
            case 1: circleOutline(cx - 6, cy, 24, kGold);
                    line(cx - 30, cy - 24, cx - 30, cy + 24, kWhite);
                    line(cx - 30, cy, cx + 30, cy, kCyan); break;
            case 2: line(cx - 6, cy + 26, cx + 4, cy - 24, {190, 160, 120});
                    circleOutline(cx + 18, cy - 18, 20, {220, 230, 255}); break;
            case 3: case 4: case 5: {
                Colour c = attackIdx == 3 ? Colour{150,170,210}
                         : attackIdx == 4 ? Colour{90,230,210} : Colour{200,120,255};
                for (int i = 0; i < 34; ++i) {
                    int w = 30 - std::abs(i - 14);
                    rect(cx - w / 2, cy - 24 + i, w, 1, c);
                }
                break;
            }
            case 6: line(cx - 20, cy + 22, cx + 22, cy - 24, {170, 240, 255});
                    line(cx - 26, cy + 10, cx - 8, cy + 26, kGold);
                    fillCircle(cx + 23, cy - 25, 5, kWhite); break;
            default: textCenter("RUN", cx, cy - 8, 3, kWhite); break;
        }
    }

    void renderBattle() {
        rect(0, 0, kScreenW, kScreenH, {24, 14, 58});
        for (int i = 0; i < 130; ++i) {
            uint32_t h = hash2(i, 31);
            rect(int(h % kScreenW), int((h >> 8) % 430), 2, 2, kWhite);
        }
        fillCircle(1060, 120, 70, {70, 40, 130});
        fillCircle(1060, 120, 46, {110, 60, 190});
        rect(0, 470, kScreenW, 250, {38, 28, 74});
        for (int x = 0; x < kScreenW; x += 64) line(x, 470, x - 90, 720, {58, 42, 104});

        auto atk = attacks();
        // prompt banner: the game tells you what to use and on whom
        panel(240, 22, 800, 64);
        std::string prompt;
        if (atk[promptAttack].shield)
            prompt = std::string("DRAW THE ") + atk[promptAttack].name + " TO GUARD!";
        else
            prompt = std::string("USE ") + atk[promptAttack].name + " ON " +
                     enemies[promptTarget].name + "!";
        textCenter(prompt, kScreenW / 2, 42, 4, kGold);

        // Ninth + drawn weapon
        drawNinth(250, 400, 5);
        drawWeaponIcon(360, 330, selAttack);
        if (shieldTier >= 0) {
            Colour c = shieldTier == 0 ? Colour{150,170,210}
                     : shieldTier == 1 ? Colour{90,230,210} : Colour{200,120,255};
            circleOutline(330, 380, 86, c);
            circleOutline(330, 380, 76, c);
        }
        panel(70, 500, 330, 92);
        text("NINTH AGE " + std::to_string(age()) + " LV " + std::to_string(level), 92, 514, 3, kWhite);
        text("HP", 92, 544, 2, kDim); bar(132, 542, 170, 14, hp, maxHp(), {90, 220, 120});
        text("MP", 92, 566, 2, kDim); bar(132, 564, 170, 14, mp, maxMp(), {80, 170, 255});

        // enemies
        for (size_t i = 0; i < enemies.size(); ++i) {
            auto& e = enemies[i];
            int ex = enemies.size() == 1 ? 920 : 760 + int(i) * 210;
            int ey = 360 + (i % 2) * 56;
            if (e.hp <= 0) {
                textCenter("FREED", ex, ey, 3, kCyan);
                continue;
            }
            if (e.boss) {
                fillCircle(ex, ey - 60, 86, {26, 16, 52});
                rect(ex - 84, ey - 60, 168, 190, {30, 20, 60});
                for (int k = -2; k <= 2; ++k)
                    line(ex + k * 30, ey - 140, ex + k * 40, ey - 220 - (2 - std::abs(k)) * 22, kGold);
                fillCircle(ex - 28, ey - 74, 9, {255, 80, 220});
                fillCircle(ex + 28, ey - 74, 9, {255, 80, 220});
            } else {
                drawNightmare(ex, ey, 5, int(i % 3));
            }
            if (int(i) == selTarget && battlePhase == 0) {
                int bounce = int(std::sin(ticks / 140.0f) * 7);
                textCenter("V", ex, ey - 190 + bounce, 5, kGold);
                circleOutline(ex, ey, e.boss ? 150 : 96, kGold);
            }
            if (int(i) == promptTarget && !atk[promptAttack].shield)
                textCenter("TARGET", ex, ey - 150, 2, kPink);
            textCenter(e.name, ex, ey + 104, 3, kWhite);
            bar(ex - 90, ey + 132, 180, 13, std::max(0, e.hp), e.maxHp, {230, 90, 200});
        }

        // attack / draw-weapon menu
        panel(440, 492, 560, 208);
        text("DRAW A WEAPON  (UP/DOWN, LEFT/RIGHT TARGET, A USE)", 466, 504, 2, kDim);
        for (size_t i = 0; i <= atk.size(); ++i) {
            int col = int(i % 2), row = int(i / 2);
            int x = 466 + col * 272, y = 532 + row * 40;
            bool isRun = i == atk.size();
            bool un = isRun || unlocked(atk[i]);
            if (int(i) == selAttack) rect(x - 8, y - 5, 262, 34, {74, 52, 150});
            std::string label = isRun ? "RUN" : atk[i].name;
            if (!isRun && !un) label += " - M" + std::to_string(atk[i].masteryReq);
            text(label, x, y, 3, un ? (int(i) == selAttack ? kGold : kWhite) : kDim);
        }
        panel(1024, 492, 222, 208);
        text("MASTERY " + std::to_string(masteryLevel()), 1046, 514, 3, kGold);
        text("CLASS RANK " + std::to_string(classRank), 1046, 552, 3, kCyan);
        text("FOLLOW THE", 1046, 602, 2, kDim);
        text("PROMPT FOR", 1046, 626, 2, kDim);
        text("BONUS DAMAGE", 1046, 650, 2, kDim);

        if (!battleMsg.empty() && battlePhase != 0) {
            panel(190, 108, 900, 58);
            textCenter(battleMsg, kScreenW / 2, 126, 3, kWhite);
        }
        if (toastTimer > 0) textCenter(toast, kScreenW / 2, 176, 3, kGold);
    }

    void renderVictory() {
        rect(0, 0, kScreenW, kScreenH, {18, 24, 52});
        for (int i = 0; i < 220; ++i) {
            uint32_t h = hash2(i, 99);
            rect(int(h % kScreenW), int((h >> 8) % kScreenH), 2, 2, kGold);
        }
        textCenter("THE EVIL IS SEALED", kScreenW / 2, 150, 8, kWhite);
        drawNinth(kScreenW / 2, 380, 5);
        textCenter("NINTH, AGE " + std::to_string(age()) + ", FOUND THE WAY BACK UP.",
                   kScreenW / 2, 500, 4, kCyan);
        textCenter("PEACE FOR THE RIFTERS. THE NIGHTMARES ARE PEOPLE AGAIN.",
                   kScreenW / 2, 546, 3, kWhite);
        textCenter("PRESS A TO KEEP EXPLORING THE OPEN WORLD", kScreenW / 2, 626, 3, kGold);
    }

    void frame(float dt, const Input& in) {
        switch (state) {
            case State::Title:
                renderTitle();
                if (in.confirm) {
                    state = State::World;
                    say({"NINTH WAKES IN AN UNKNOWN DIMENSION.",
                         "HE IS 12. FIRST THROUGH EIGHTH DIED HERE.",
                         "FIND THEIR SHRINES. MASTER THE STYLUS.",
                         "DEFEAT THE RIFT KING. FIND A WAY BACK UP."});
                }
                break;
            case State::World: updateWorld(dt, in); if (state == State::World) renderWorld(); else if (state == State::Battle) renderBattle(); else renderMenu(); break;
            case State::Battle: updateBattle(dt, in); renderBattle(); break;
            case State::Menu: updateMenu(in); if (state == State::Menu) renderMenu(); else renderWorld(); break;
            case State::Victory:
                renderVictory();
                if (in.confirm) state = State::World;
                break;
        }
        SDL_RenderPresent(r);
    }
};

} // namespace

int main(int argc, char* argv[]) {
    (void)argc; (void)argv;
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMECONTROLLER) != 0) {
        std::fprintf(stderr, "SDL_Init failed: %s\n", SDL_GetError());
        return 1;
    }
    SDL_Window* window = SDL_CreateWindow("Retrosama", SDL_WINDOWPOS_CENTERED,
        SDL_WINDOWPOS_CENTERED, kScreenW, kScreenH, SDL_WINDOW_FULLSCREEN);
    if (!window) { std::fprintf(stderr, "window: %s\n", SDL_GetError()); SDL_Quit(); return 1; }
    SDL_Renderer* renderer = SDL_CreateRenderer(window, -1,
        SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    if (!renderer) {
        renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_SOFTWARE);
    }
    if (!renderer) { std::fprintf(stderr, "renderer: %s\n", SDL_GetError()); SDL_Quit(); return 1; }
    SDL_RenderSetLogicalSize(renderer, kScreenW, kScreenH);
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);

    Game game;
    game.r = renderer;
    game.rng.seed(SDL_GetTicks());
    for (int i = 0; i < SDL_NumJoysticks(); ++i) {
        if (SDL_IsGameController(i)) { game.pad = SDL_GameControllerOpen(i); if (game.pad) break; }
    }

    bool running = true;
    Uint32 last = SDL_GetTicks();
    while (running) {
        Input in;
        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            if (e.type == SDL_QUIT) running = false;
            if (e.type == SDL_KEYDOWN && !e.key.repeat) {
                switch (e.key.keysym.sym) {
                    case SDLK_RETURN: case SDLK_SPACE: case SDLK_z: in.confirm = true; break;
                    case SDLK_ESCAPE: case SDLK_BACKSPACE: in.back = true; break;
                    case SDLK_x: case SDLK_m: case SDLK_TAB: in.menu = true; break;
                    case SDLK_UP: case SDLK_w: in.up = true; break;
                    case SDLK_DOWN: case SDLK_s: in.down = true; break;
                    case SDLK_LEFT: case SDLK_a: in.left = true; break;
                    case SDLK_RIGHT: case SDLK_d: in.right = true; break;
                    default: break;
                }
            }
            if (e.type == SDL_CONTROLLERBUTTONDOWN) {
                switch (e.cbutton.button) {
                    case SDL_CONTROLLER_BUTTON_A: in.confirm = true; break;
                    case SDL_CONTROLLER_BUTTON_B: in.back = true; break;
                    case SDL_CONTROLLER_BUTTON_X: case SDL_CONTROLLER_BUTTON_Y: in.menu = true; break;
                    case SDL_CONTROLLER_BUTTON_DPAD_UP: in.up = true; break;
                    case SDL_CONTROLLER_BUTTON_DPAD_DOWN: in.down = true; break;
                    case SDL_CONTROLLER_BUTTON_DPAD_LEFT: in.left = true; break;
                    case SDL_CONTROLLER_BUTTON_DPAD_RIGHT: in.right = true; break;
                    default: break;
                }
            }
            if (e.type == SDL_MOUSEBUTTONDOWN || e.type == SDL_FINGERDOWN) in.confirm = true;
        }
        Uint32 now = SDL_GetTicks();
        float dt = std::min((now - last) / 1000.0f, 0.05f);
        last = now;
        game.ticks = now;
        game.frame(dt, in);
    }
    if (game.pad) SDL_GameControllerClose(game.pad);
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}
