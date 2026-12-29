#pragma once
// Pebble user pages: achievements, profile ranks, rewards and each user's saved
// customisation. Plain C++ (no libnx), so tools/test_pebble_profile.cpp runs it on a PC.

#include <algorithm>
#include <array>
#include <cctype>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

namespace cards::profile {

inline constexpr int kTiers = 7;
inline constexpr const char* kTierNames[kTiers] = {"Rookie", "Bronze", "Silver", "Gold", "Platinum", "Diamond", "Mythical"};
inline constexpr int kTierPoints[kTiers] = {10, 20, 35, 55, 80, 120, 200};
// Profile rank: the points each one starts at.
inline constexpr int kRankAt[kTiers] = {0, 100, 300, 700, 1400, 2600, 4500};

struct GameStat {
    std::uint64_t id = 0;
    std::string name;
    std::uint64_t seconds = 0;
    std::uint32_t launches = 0;
};

enum class Metric { Hours, Installed, Played, Launches, TopHours, Over5, Over25, Over100, Title };

struct Track {
    const char* id;    // saved: never rename
    const char* name;
    const char* about;
    const char* unit;
    Metric metric;
    std::array<int, kTiers> at;
    const char* match; // Title: in the game's name, lower case
    std::uint32_t colour, colour2;
};

inline constexpr std::array<int, kTiers> kGameHours{1, 5, 20, 50, 100, 200, 400};

inline const std::vector<Track>& tracks() {
    static const std::vector<Track> list{
        {"time", "Time Traveller", "Total play time", "h", Metric::Hours, {1, 10, 50, 150, 300, 750, 1500}, "", 0x2FA8FF, 0x0B2E6F},
        {"collect", "Collector", "Games installed", "games", Metric::Installed, {1, 5, 10, 20, 35, 60, 100}, "", 0xFFB02E, 0x7A3B00},
        {"explore", "Explorer", "Different games played", "games", Metric::Played, {1, 3, 8, 15, 25, 45, 75}, "", 0x35D07F, 0x06402B},
        {"starts", "Press Start", "Times a game was started", "starts", Metric::Launches, {10, 50, 150, 400, 800, 1500, 3000}, "", 0xFF5C8A, 0x5A0F33},
        {"devoted", "Devoted", "Hours in your top game", "h", Metric::TopHours, {2, 10, 30, 80, 150, 300, 600}, "", 0xB57BFF, 0x2D1366},
        {"round", "Well Rounded", "Games played 5 hours or more", "games", Metric::Over5, {1, 3, 6, 10, 16, 25, 40}, "", 0x3FE0D0, 0x0A4A55},
        {"deep", "Deep Diver", "Games played 25 hours or more", "games", Metric::Over25, {1, 2, 4, 7, 11, 16, 25}, "", 0x4C6FFF, 0x0A0F4A},
        {"century", "Centurion", "Games played 100 hours or more", "games", Metric::Over100, {1, 2, 3, 4, 6, 8, 12}, "", 0xFFD447, 0x6B1E00},
        {"zelda", "Hero of Time Spent", "Hours in Zelda games", "h", Metric::Title, kGameHours, "zelda", 0xD8C25A, 0x1E4D3A},
        {"kart", "Drift King", "Hours in Mario Kart", "h", Metric::Title, kGameHours, "mario kart", 0xFF4B3E, 0x1B2A6B},
        {"mario", "Jump Master", "Hours in Mario games", "h", Metric::Title, kGameHours, "mario", 0xFF3B30, 0x1565C0},
        {"poke", "Pocket Trainer", "Hours in Pokemon games", "h", Metric::Title, kGameHours, "pokemon", 0xFFD23F, 0x2B4C9B},
        {"smash", "Arena Legend", "Hours in Super Smash Bros.", "h", Metric::Title, kGameHours, "smash bros", 0xFF7A1A, 0x26122E},
        {"island", "Island Life", "Hours in Animal Crossing", "h", Metric::Title, kGameHours, "animal crossing", 0x8FD96B, 0x2A7F8E},
        {"ink", "Ink Artist", "Hours in Splatoon games", "h", Metric::Title, kGameHours, "splatoon", 0xC8FF2E, 0x6A1BD1},
        {"block", "Block Builder", "Hours in Minecraft", "h", Metric::Title, kGameHours, "minecraft", 0x6FBF4A, 0x4A2F1B},
        {"metroid", "Bounty Hunter", "Hours in Metroid games", "h", Metric::Title, kGameHours, "metroid", 0xFF9D2E, 0x10343F},
        {"kirby", "Star Warrior", "Hours in Kirby games", "h", Metric::Title, kGameHours, "kirby", 0xFF8FC7, 0x3D4FB5},
        {"hunter", "Great Hunt", "Hours in Monster Hunter", "h", Metric::Title, kGameHours, "monster hunter", 0xE0A35B, 0x4A0E0E},
        {"farm", "Green Thumb", "Hours in Stardew Valley", "h", Metric::Title, kGameHours, "stardew", 0x9BE15D, 0x7A4A12},
    };
    return list;
}

inline std::string plainName(const std::string& s) {
    std::string out;
    for (size_t i = 0; i < s.size(); ++i) {
        const auto c = static_cast<unsigned char>(s[i]);
        if (c == 0xC3 && i + 1 < s.size() && (static_cast<unsigned char>(s[i + 1]) == 0xA9 || static_cast<unsigned char>(s[i + 1]) == 0x89)) {
            out += 'e'; // Pokémon
            ++i;
        } else {
            out += static_cast<char>(std::tolower(c));
        }
    }
    return out;
}

// Every installed game's stats in, each track's value out.
inline std::vector<int> values(const std::vector<GameStat>& games) {
    std::uint64_t total = 0, top = 0, launches = 0;
    int played = 0, over5 = 0, over25 = 0, over100 = 0;
    for (const GameStat& g : games) {
        total += g.seconds;
        top = std::max(top, g.seconds);
        launches += g.launches;
        played += g.seconds > 0 || g.launches > 0 ? 1 : 0;
        over5 += g.seconds >= 5 * 3600 ? 1 : 0;
        over25 += g.seconds >= 25 * 3600 ? 1 : 0;
        over100 += g.seconds >= 100 * 3600 ? 1 : 0;
    }
    std::vector<int> out;
    for (const Track& t : tracks()) {
        std::uint64_t v = 0;
        switch (t.metric) {
            case Metric::Hours: v = total / 3600; break;
            case Metric::Installed: v = games.size(); break;
            case Metric::Played: v = static_cast<std::uint64_t>(played); break;
            case Metric::Launches: v = launches; break;
            case Metric::TopHours: v = top / 3600; break;
            case Metric::Over5: v = static_cast<std::uint64_t>(over5); break;
            case Metric::Over25: v = static_cast<std::uint64_t>(over25); break;
            case Metric::Over100: v = static_cast<std::uint64_t>(over100); break;
            case Metric::Title: {
                std::uint64_t seconds = 0;
                for (const GameStat& g : games)
                    if (plainName(g.name).find(t.match) != std::string::npos) seconds += g.seconds;
                v = seconds / 3600;
                break;
            }
        }
        out.push_back(static_cast<int>(std::min<std::uint64_t>(v, 1000000)));
    }
    return out;
}

// The highest tier reached, -1: none yet.
inline int tierOf(const Track& t, int value) {
    int tier = -1;
    for (int i = 0; i < kTiers; ++i)
        if (value >= t.at[(size_t)i]) tier = i;
    return tier;
}
inline int trackPoints(int tier) {
    int sum = 0;
    for (int i = 0; i <= tier && i < kTiers; ++i) sum += kTierPoints[i];
    return sum;
}
inline int points(const std::vector<int>& best) {
    int sum = 0;
    for (size_t i = 0; i < tracks().size() && i < best.size(); ++i) sum += trackPoints(tierOf(tracks()[i], best[i]));
    return sum;
}
inline int rankOf(int pts) {
    int rank = 0;
    for (int i = 0; i < kTiers; ++i)
        if (pts >= kRankAt[i]) rank = i;
    return rank;
}

// ---- rewards. A track's tiers give, in turn, a border and a background (Mythical: both).
// Ids: "t<track id>.<tier>" from a track, "r<rank>" from the profile rank.
inline bool givesBackground(int tier) { return tier % 2 == 1 || tier == kTiers - 1; }
inline bool givesBorder(int tier) { return tier % 2 == 0; }

struct Reward {
    std::string id, name, how;
    int tier = 0, pattern = 0;
    std::uint32_t colour = 0x2FA8FF, colour2 = 0x0B2E6F;
    bool unlocked = false;
};

inline std::vector<Reward> rewards(bool background, const std::vector<int>& best) {
    std::vector<Reward> out;
    out.push_back({"", background ? "Pebble Blue" : "Clear Glass", "Yours from the start", 0, 0, 0x1E7BE0, 0x041B52, true});
    static constexpr std::uint32_t kRankColour[kTiers][2] = {{0x9AA7B5, 0x2B3440}, {0xD08A4E, 0x3D1F0C}, {0xDCE6F2, 0x46566B},
        {0xFFD45A, 0x5C3A00}, {0x7FF0DC, 0x0C4750}, {0x9BD4FF, 0x1B1F6E}, {0xFF6BD6, 0x2A0A5E}};
    const int rank = rankOf(points(best));
    for (int i = 1; i < kTiers; ++i)
        out.push_back({"r" + std::to_string(i), std::string(kTierNames[i]) + (background ? " Sky" : " Crest"),
                       std::string("Reach ") + kTierNames[i] + " profile rank", i, 6 + i % 2, kRankColour[i][0], kRankColour[i][1], rank >= i});
    for (size_t t = 0; t < tracks().size(); ++t) {
        const Track& track = tracks()[t];
        const int reached = tierOf(track, t < best.size() ? best[t] : 0);
        for (int tier = 0; tier < kTiers; ++tier) {
            if (background ? !givesBackground(tier) : !givesBorder(tier)) continue;
            out.push_back({std::string("t") + track.id + "." + std::to_string(tier), std::string(track.name) + " " + kTierNames[tier],
                           std::string(track.about) + ": " + std::to_string(track.at[(size_t)tier]) + " " + track.unit,
                           tier, static_cast<int>(t % 6), track.colour, track.colour2, reached >= tier});
        }
    }
    return out;
}

// ---- one user's saved page
inline constexpr int kStickerKinds = 10;
inline constexpr const char* kStickerNames[kStickerKinds] = {"Star", "Heart", "Pebble", "Crown", "Bolt", "Music", "Moon", "Flower", "Paw", "Controller"};
inline constexpr size_t kMaxStickers = 24, kMaxPins = 3;

struct Sticker {
    int kind = 0, x = 640, y = 360, size = 64;
};

struct Data {
    std::string background, border; // reward ids, "sd:<path>" or "art:<title id>"
    std::string accent;             // six HEX digits, "" = Pebble's blue
    std::string photo;              // a picture on the SD card, "" = the account's
    std::vector<std::string> pins;  // "<track id>"
    std::vector<Sticker> stickers;
    std::vector<int> best;          // each track's best value: ranks never drop

    void keepBest(const std::vector<int>& now) {
        best.resize(tracks().size(), 0);
        for (size_t i = 0; i < best.size() && i < now.size(); ++i) best[i] = std::max(best[i], now[i]);
    }
    bool pinned(const std::string& id) const { return std::find(pins.begin(), pins.end(), id) != pins.end(); }
    bool togglePin(const std::string& id) { // false: three are pinned already
        const auto it = std::find(pins.begin(), pins.end(), id);
        if (it != pins.end()) pins.erase(it);
        else if (pins.size() >= kMaxPins) return false;
        else pins.push_back(id);
        return true;
    }
    void resetLook() { // achievements and pins stay
        background.clear();
        border.clear();
        accent.clear();
        photo.clear();
        stickers.clear();
    }
    std::string save() const {
        std::ostringstream out;
        out << "background=" << background << "\nborder=" << border << "\naccent=" << accent << "\nphoto=" << photo << "\n";
        for (const auto& p : pins) out << "pin=" << p << "\n";
        for (const Sticker& s : stickers) out << "sticker=" << s.kind << "," << s.x << "," << s.y << "," << s.size << "\n";
        for (size_t i = 0; i < best.size() && i < tracks().size(); ++i) out << "best=" << tracks()[i].id << ":" << best[i] << "\n";
        return out.str();
    }
    static Data parse(const std::string& text) {
        Data d;
        d.best.assign(tracks().size(), 0);
        std::istringstream in(text);
        std::string line;
        while (std::getline(in, line)) {
            if (!line.empty() && line.back() == '\r') line.pop_back();
            const size_t eq = line.find('=');
            if (eq == std::string::npos) continue;
            const std::string key = line.substr(0, eq), v = line.substr(eq + 1);
            if (key == "background") d.background = v;
            else if (key == "border") d.border = v;
            else if (key == "accent") d.accent = v.size() == 6 && v.find_first_not_of("0123456789ABCDEFabcdef") == std::string::npos ? v : "";
            else if (key == "photo") d.photo = v;
            else if (key == "pin") {
                if (!d.pinned(v) && d.pins.size() < kMaxPins) d.pins.push_back(v);
            } else if (key == "sticker") {
                Sticker s;
                if (d.stickers.size() < kMaxStickers && std::sscanf(v.c_str(), "%d,%d,%d,%d", &s.kind, &s.x, &s.y, &s.size) == 4) {
                    s.kind = std::clamp(s.kind, 0, kStickerKinds - 1);
                    s.x = std::clamp(s.x, 0, 1280);
                    s.y = std::clamp(s.y, 0, 720);
                    s.size = std::clamp(s.size, 32, 160);
                    d.stickers.push_back(s);
                }
            } else if (key == "best") {
                const size_t colon = v.find(':');
                if (colon == std::string::npos) continue;
                for (size_t i = 0; i < tracks().size(); ++i)
                    if (v.compare(0, colon, tracks()[i].id) == 0) d.best[i] = std::atoi(v.c_str() + colon + 1);
            }
        }
        return d;
    }
};

inline Data load(const std::string& path) {
    std::ifstream in(path, std::ios::binary);
    std::ostringstream text;
    if (!in) in.open(path + ".bak", std::ios::binary);
    if (in) text << in.rdbuf();
    return Data::parse(text.str());
}
inline bool store(const std::string& path, const Data& d) {
    const std::string tmp = path + ".tmp";
    {
        std::ofstream out(tmp, std::ios::binary | std::ios::trunc);
        if (!out) return false;
        out << d.save();
        out.close();
        if (!out.good()) return false;
    }
    // FAT cannot replace an existing file with rename. Keep a recoverable
    // copy until the new profile has been successfully installed.
    if (std::rename(tmp.c_str(), path.c_str()) == 0) return true;
    const std::string backup = path + ".bak";
    std::ifstream current(path, std::ios::binary);
    if (!current) return false;
    current.close();
    std::remove(backup.c_str());
    if (std::rename(path.c_str(), backup.c_str()) != 0) return false;
    if (std::rename(tmp.c_str(), path.c_str()) != 0) {
        std::rename(backup.c_str(), path.c_str());
        return false;
    }
    std::remove(backup.c_str());
    return true;
}

} // namespace cards::profile
