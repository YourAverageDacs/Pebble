// g++ -std=c++20 -I projects/cards/src tools/test_pebble_profile.cpp -o /tmp/t && /tmp/t
#include "PebbleProfile.hpp"
#include <cassert>
#include <iostream>
#include <set>
using namespace cards::profile;
int main() {
    std::vector<GameStat> games{{1, "The Legend of Zelda", 60 * 3600, 30}, {2, "Pok\xC3\xA9mon Violet", 6 * 3600, 4}, {3, "Unplayed", 0, 0}};
    const auto v = values(games);
    assert(v.size() == tracks().size());
    assert(v[0] == 66 && v[1] == 3 && v[2] == 2 && v[3] == 34 && v[4] == 60);
    for (size_t i = 0; i < tracks().size(); ++i) {
        const std::string id = tracks()[i].id;
        if (id == "zelda") assert(v[i] == 60 && tierOf(tracks()[i], v[i]) == 3);
        if (id == "poke") assert(v[i] == 6);
        for (int k = 1; k < kTiers; ++k) assert(tracks()[i].at[k] > tracks()[i].at[k - 1]);
    }
    assert(points(std::vector<int>(tracks().size(), 0)) == 0);
    assert(points(std::vector<int>(tracks().size(), 1000000)) >= kRankAt[6]);
    for (bool bg : {true, false}) {
        std::set<std::string> ids;
        for (const auto& r : rewards(bg, v)) assert(ids.insert(r.id).second);
        std::cout << (bg ? "backgrounds " : "borders ") << ids.size() << "\n";
    }
    Data d = Data::parse("");
    d.accent = "FF8800";
    assert(d.togglePin("time") && d.togglePin("kart") && d.togglePin("mario") && !d.togglePin("poke") && d.togglePin("kart"));
    d.stickers.push_back({3, 100, 200, 80});
    d.keepBest(v);
    d.keepBest(std::vector<int>(tracks().size(), 0));
    Data e = Data::parse(d.save());
    assert(e.accent == "FF8800" && e.pins.size() == 2 && e.stickers.size() == 1 && e.stickers[0].size == 80 && e.best == d.best && e.best[0] == 66);
    assert(Data::parse("accent=zz\nsticker=junk\nbest=nope:5\n").accent.empty());
    assert(store("/tmp/pp.txt", e) && load("/tmp/pp.txt").save() == e.save());
    assert(std::rename("/tmp/pp.txt", "/tmp/pp.txt.bak") == 0);
    assert(load("/tmp/pp.txt").save() == e.save());
    std::remove("/tmp/pp.txt.bak");
    for (int tier = 0; tier < kTiers; ++tier) {
        assert(rankOf(kRankAt[tier]) == tier);
        if (tier) assert(rankOf(kRankAt[tier] - 1) == tier - 1);
        for (const auto& track : tracks()) {
            assert(tierOf(track, track.at[tier]) == tier);
            assert(tierOf(track, track.at[tier] - 1) == tier - 1);
        }
    }
    std::cout << "points " << points(e.best) << " OK\n";
}
