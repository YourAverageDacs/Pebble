// Pebble: the user selection page (after power on, or Log out) and each user's own page
// (Me, Achievements, Customization, Settings). Included at the end of CardsActivity.cpp.

namespace {
constexpr const char* kUserDir = "sdmc:/config/CardsNX/users";
constexpr const char* kImportedDir = "sdmc:/config/CardsNX/users/backgrounds"; // imported pictures
constexpr const char* kImportFrom = "sdmc:/PebblesNX/backgrounds";             // where you put them
constexpr size_t kMaxImports = 40;
constexpr const char* kUserTabs[4] = {"Me", "Achievements", "Customization", "Settings"};
constexpr std::uint32_t kProfileAccents[] = {0x45B8FF, 0xFF5C8A, 0x35D07F, 0xFFB02E, 0xB57BFF, 0xFF4B3E, 0x3FE0D0, 0xFFFFFF};

nxui::Color rgb(std::uint32_t c, float a = 1.f) {
    return nxui::Color(((c >> 16) & 255) / 255.f, ((c >> 8) & 255) / 255.f, (c & 255) / 255.f, a);
}
std::string uidText(AccountUidLike u) {
    char buf[40];
    std::snprintf(buf, sizeof(buf), "%016llX%016llX", static_cast<unsigned long long>(u.uid[0]),
                  static_cast<unsigned long long>(u.uid[1]));
    return buf;
}
std::string profilePath(AccountUidLike u) { return std::string(kUserDir) + "/" + uidText(u) + ".txt"; }
bool sameUser(AccountUidLike a, AccountUidLike b) { return a.uid[0] == b.uid[0] && a.uid[1] == b.uid[1]; }

std::vector<std::string> importedPictures() {
    std::vector<std::string> out;
    std::error_code ec;
    for (std::filesystem::directory_iterator it(kImportedDir, ec), end; !ec && it != end; it.increment(ec))
        out.push_back(it->path().string());
    std::sort(out.begin(), out.end());
    return out;
}

// A glass panel.
void glass(nxui::Renderer& r, const nxui::Rect& b, float radius, float a) {
    r.drawRoundedRect({b.x, b.y + 5.f, b.width, b.height}, nxui::Color(0.f, 0.02f, 0.08f, 0.28f * a), radius);
    r.drawRoundedRect(b, nxui::Color(0.03f, 0.09f, 0.2f, 0.58f * a), radius);
    r.drawRoundedRect({b.x + 14.f, b.y + 3.f, b.width - 28.f, std::min(26.f, b.height * 0.28f)},
                      nxui::Color(1.f, 1.f, 1.f, 0.07f * a), 13.f);
    r.drawRoundedRectOutline(b, nxui::Color(0.85f, 0.93f, 1.f, 0.28f * a), radius, 1.5f);
}

// ---- a reward's background
void rewardBack(nxui::Renderer& r, const nxui::Rect& b, const profile::Reward& w, float t, float a) {
    r.drawGradientRect(b, rgb(w.colour, a), rgb(w.colour2, a));
    const float k = b.width / 1280.f; // the same picture, small or full screen
    const int rich = w.tier;
    const nxui::Color light(1.f, 1.f, 1.f, 1.f);
    r.pushClipRect(b);
    auto at = [&](float x, float y) { return nxui::Vec2{b.x + x * k, b.y + y * b.height / 720.f}; };
    switch (w.pattern) {
    case 0: // ribbons of light
        for (int n = 0; n < 2 + rich / 2; ++n) {
            const float base = 250.f + 75.f * static_cast<float>(n), wide = 46.f + 8.f * static_cast<float>(n);
            auto y = [&](int i) { return base + 70.f * std::sin(i * 0.26f + t * (0.35f + 0.07f * n) + n * 1.7f); };
            for (int i = 0; i < 24; ++i) {
                const float x0 = 1280.f * i / 24.f, x1 = 1280.f * (i + 1) / 24.f;
                const nxui::Color c = light.withAlpha(0.075f * a);
                r.drawTriangle(at(x0, y(i)), at(x1, y(i + 1)), at(x1, y(i + 1) + wide), c);
                r.drawTriangle(at(x0, y(i)), at(x1, y(i + 1) + wide), at(x0, y(i) + wide), c);
            }
        }
        break;
    case 1: // bubbles
        for (int i = 0; i < 12 + rich * 3; ++i) {
            const float x = std::fmod(137.f * i + 90.f, 1280.f), y = 780.f - std::fmod(t * (10.f + i % 5 * 4.f) + 97.f * i, 840.f);
            r.drawCircle(at(x, y), (14.f + i % 6 * 9.f) * k, light.withAlpha(0.09f * a), 24);
        }
        break;
    case 2: // slanted stripes
        for (int i = -4; i < 14 + rich; ++i) {
            const float x = i * 130.f + std::fmod(t * 14.f, 130.f), wide = 38.f + rich * 4.f;
            const nxui::Color c = light.withAlpha(0.06f * a);
            r.drawTriangle(at(x, 0), at(x + wide, 0), at(x + wide - 260.f, 720), c);
            r.drawTriangle(at(x, 0), at(x + wide - 260.f, 720), at(x - 260.f, 720), c);
        }
        break;
    case 3: // a night of stars
        for (int i = 0; i < 40 + rich * 14; ++i) {
            const float x = std::fmod(211.f * i + 33.f, 1280.f), y = std::fmod(131.f * i + 57.f, 720.f);
            r.drawCircle(at(x, y), (1.4f + i % 3) * k * 1.3f, light.withAlpha((0.35f + 0.3f * std::sin(t * 1.6f + i)) * a), 8);
        }
        break;
    case 4: // a floor of lines running to the horizon
        for (int i = -8; i <= 8; ++i) r.drawLine(at(640.f + i * 45.f, 390), at(640.f + i * 190.f, 720), light.withAlpha(0.16f * a), 2.f);
        for (int i = 0; i < 9; ++i) {
            const float u = std::fmod(i / 9.f + t * 0.04f, 1.f);
            r.drawLine(at(0, 390 + u * u * 330), at(1280, 390 + u * u * 330), light.withAlpha(0.16f * u * a), 2.f);
        }
        r.drawCircle(at(640, 390), (70.f + rich * 8.f) * k, light.withAlpha(0.14f * a), 48);
        break;
    case 5: // rays
        for (int i = 0; i < 9 + rich; ++i) {
            const float ang = 3.14159f * (i + 0.5f) / (9 + rich) + 0.03f * std::sin(t * 0.5f);
            const float half = 0.045f;
            r.drawTriangle(at(640, 780), at(640 - std::cos(ang - half) * 1200, 780 - std::sin(ang - half) * 1200),
                           at(640 - std::cos(ang + half) * 1200, 780 - std::sin(ang + half) * 1200), light.withAlpha(0.07f * a));
        }
        break;
    case 6: // rank: aurora
        for (int i = 0; i < 22; ++i) {
            const float x = i * 62.f, high = 200.f + 110.f * std::sin(i * 0.7f + t * 0.5f);
            r.drawGradientRect({at(x, 60).x, at(x, 60).y, 48.f * k, high * b.height / 720.f},
                               light.withAlpha(0.f), light.withAlpha((0.05f + 0.012f * rich) * a));
        }
        for (int i = 0; i < rich * 12; ++i)
            r.drawCircle(at(std::fmod(173.f * i, 1280.f), std::fmod(89.f * i, 640.f)), 2.f * k,
                         light.withAlpha((0.4f + 0.3f * std::sin(t * 2.f + i)) * a), 8);
        break;
    default: // rank: rings
        for (int i = 0; i < 4 + rich; ++i)
            r.drawRoundedRectOutline({at(1040, 150).x - (70.f + 75.f * i) * k, at(1040, 150).y - (70.f + 75.f * i) * k,
                                      (140.f + 150.f * i) * k, (140.f + 150.f * i) * k},
                                     light.withAlpha(0.13f * a), (70.f + 75.f * i) * k, std::max(1.f, 5.f * k));
        break;
    }
    r.popClipRect();
}

// ---- a reward's profile border, round a picture of radius `rad`
void rewardBorder(nxui::Renderer& r, nxui::Vec2 c, float rad, const profile::Reward& w, float t, float a) {
    auto ring = [&](float radius, const nxui::Color& col, float thick) {
        r.drawRoundedRectOutline({c.x - radius, c.y - radius, radius * 2.f, radius * 2.f}, col, radius, thick);
    };
    if (w.id.empty()) {
        ring(rad + 3.f, nxui::Color(1.f, 1.f, 1.f, 0.65f * a), 3.f);
        return;
    }
    const float thick = rad * (0.07f + 0.012f * w.tier), mid = rad + thick * 0.5f, turn = 6.2831853f;
    ring(rad + thick, rgb(w.colour2, a), thick);
    ring(rad + thick * 0.8f, rgb(w.colour, a), thick * 0.55f);
    if (w.tier >= 2) ring(rad + 2.f, nxui::Color(1.f, 1.f, 1.f, 0.7f * a), 2.f);
    if (w.tier >= 4) {
        ring(rad + thick + rad * 0.07f, rgb(w.colour, 0.55f * a), 2.f);
        ring(rad + thick + rad * 0.13f, rgb(w.colour, 0.22f * a), 2.f);
    }
    if (w.tier >= 1) { // studs, by the pattern
        const int n = 4 + w.tier * 2;
        const float spin = w.tier >= 5 ? t * 0.5f : 0.f;
        for (int i = 0; i < n; ++i) {
            const float g = turn * i / n + spin, s = thick * (w.tier >= 6 && i % 2 == 0 ? 1.05f : 0.6f);
            const nxui::Vec2 out{std::cos(g), std::sin(g)}, side{-out.y, out.x}, p = c + out * mid;
            const nxui::Color light(1.f, 1.f, 1.f, 0.92f * a);
            if (w.pattern % 3 == 0) r.drawCircle(p, s * 0.55f, light, 12);
            else if (w.pattern % 3 == 1) {
                r.drawTriangle(p + out * s, p + side * (s * 0.6f), p - side * (s * 0.6f), light);
                r.drawTriangle(p - out * s, p - side * (s * 0.6f), p + side * (s * 0.6f), light);
            } else r.drawTriangle(p + out * (s * 1.3f), p + side * (s * 0.6f), p - side * (s * 0.6f), rgb(w.colour, a));
        }
    }
    if (w.tier >= 5) // sparks going round
        for (int i = 0; i < w.tier; ++i) {
            const float g = -t * 0.9f + turn * i / w.tier;
            r.drawCircle(c + nxui::Vec2{std::cos(g), std::sin(g)} * (rad + thick + rad * 0.12f),
                         2.f + 1.2f * std::sin(t * 3.f + i), nxui::Color(1.f, 1.f, 1.f, 0.9f * a), 10);
        }
}

// ---- stickers (drawn here, so they're Pebble's own)
void stickerShape(nxui::Renderer& r, int kind, nxui::Vec2 c, float s, const nxui::Color& col, const nxui::Color& detail) {
    auto p = [&](float x, float y) { return nxui::Vec2{c.x + x * s, c.y + y * s}; };
    auto dot = [&](float x, float y, float rad, const nxui::Color& k) { r.drawCircle(p(x, y), rad * s, k, 24); };
    auto tri = [&](float x0, float y0, float x1, float y1, float x2, float y2) { r.drawTriangle(p(x0, y0), p(x1, y1), p(x2, y2), col); };
    switch (kind) {
    case 0: // star
        for (int i = 0; i < 10; ++i) {
            const float g0 = -1.5708f + 0.62832f * i, g1 = g0 + 0.62832f, a0 = i % 2 ? 0.22f : 0.5f, a1 = i % 2 ? 0.5f : 0.22f;
            tri(0, 0, std::cos(g0) * a0, std::sin(g0) * a0, std::cos(g1) * a1, std::sin(g1) * a1);
        }
        break;
    case 1: // heart
        dot(-0.2f, -0.13f, 0.25f, col);
        dot(0.2f, -0.13f, 0.25f, col);
        tri(-0.43f, -0.03f, 0.43f, -0.03f, 0.f, 0.45f);
        tri(-0.3f, -0.2f, 0.3f, -0.2f, 0.f, 0.3f);
        break;
    case 2: // pebble
        dot(0, 0, 0.45f, col);
        dot(-0.13f, -0.19f, 0.13f, detail);
        break;
    case 3: // crown
        tri(-0.45f, 0.25f, -0.45f, -0.3f, -0.1f, 0.25f);
        tri(-0.28f, 0.25f, 0.f, -0.42f, 0.28f, 0.25f);
        tri(0.1f, 0.25f, 0.45f, -0.3f, 0.45f, 0.25f);
        r.drawRect({p(-0.45f, 0.2f).x, p(-0.45f, 0.2f).y, 0.9f * s, 0.18f * s}, col);
        break;
    case 4: // bolt
        tri(0.14f, -0.5f, -0.3f, 0.08f, 0.06f, 0.08f);
        tri(-0.14f, 0.5f, 0.3f, -0.08f, -0.06f, -0.08f);
        break;
    case 5: // note
        dot(-0.14f, 0.27f, 0.2f, col);
        r.drawRect({p(0.f, -0.45f).x, p(0.f, -0.45f).y, 0.1f * s, 0.73f * s}, col);
        tri(0.08f, -0.45f, 0.38f, -0.18f, 0.08f, -0.18f);
        break;
    case 6: // moon
        for (int i = 0; i < 16; ++i) {
            auto outer = [&](int k) { const float g = 0.7f + 4.9f * k / 16.f; return p(std::cos(g) * 0.45f, std::sin(g) * 0.45f); };
            auto inner = [&](int k) {
                const float u = k / 16.f, g = 0.7f + 4.9f * u, deep = 0.45f - 0.24f * std::sin(3.14159f * u);
                return p(std::cos(g) * deep, std::sin(g) * deep);
            };
            r.drawTriangle(outer(i), outer(i + 1), inner(i + 1), col);
            r.drawTriangle(outer(i), inner(i + 1), inner(i), col);
        }
        break;
    case 7: // flower
        for (int i = 0; i < 5; ++i) {
            const float g = -1.5708f + 1.25664f * i;
            dot(std::cos(g) * 0.27f, std::sin(g) * 0.27f, 0.2f, col);
        }
        dot(0, 0, 0.15f, detail);
        break;
    case 8: // paw
        dot(0, 0.17f, 0.25f, col);
        dot(-0.31f, -0.08f, 0.12f, col);
        dot(-0.12f, -0.29f, 0.13f, col);
        dot(0.12f, -0.29f, 0.13f, col);
        dot(0.31f, -0.08f, 0.12f, col);
        break;
    default: // controller
        r.drawRoundedRect({p(-0.5f, -0.24f).x, p(-0.5f, -0.24f).y, s, 0.5f * s}, col, 0.22f * s);
        r.drawRect({p(-0.34f, -0.03f).x, p(-0.34f, -0.03f).y, 0.22f * s, 0.08f * s}, detail);
        r.drawRect({p(-0.27f, -0.1f).x, p(-0.27f, -0.1f).y, 0.08f * s, 0.22f * s}, detail);
        dot(0.2f, 0.07f, 0.065f, detail);
        dot(0.33f, -0.06f, 0.065f, detail);
        break;
    }
}
void drawSticker(nxui::Renderer& r, const profile::Sticker& st, float a) {
    static constexpr std::uint32_t kColours[profile::kStickerKinds] = {0xFFD23F, 0xFF4D7A, 0x35B7FF, 0xFFB02E, 0xFFE14A,
                                                                       0xB57BFF, 0xFFF1A8, 0xFF8FC7, 0xC98A5B, 0x35D07F};
    const nxui::Vec2 c{static_cast<float>(st.x), static_cast<float>(st.y)};
    const float s = static_cast<float>(st.size);
    stickerShape(r, st.kind, {c.x, c.y + 3.f}, s * 1.16f, nxui::Color(0.f, 0.f, 0.05f, 0.25f * a), nxui::Color(0.f, 0.f, 0.f, 0.f));
    stickerShape(r, st.kind, c, s * 1.14f, nxui::Color(1.f, 1.f, 1.f, a), nxui::Color(1.f, 1.f, 1.f, a));
    stickerShape(r, st.kind, c, s, rgb(kColours[std::clamp(st.kind, 0, profile::kStickerKinds - 1)], a), nxui::Color(1.f, 1.f, 1.f, a));
}

std::string countedTime(std::uint64_t seconds) {
    const std::uint64_t h = seconds / 3600, m = seconds / 60 % 60;
    return h ? std::to_string(h) + "h " + std::to_string(m) + "m" : std::to_string(m) + "m";
}
} // namespace

// ---------------------------------------------------------------- the people and their numbers

int CardsActivity::personAt(AccountUidLike uid) const {
    for (size_t i = 0; i < m_people.size(); ++i)
        if (sameUser(m_people[i].uid, uid)) return static_cast<int>(i);
    return -1;
}

void CardsActivity::loadPeople() {
    app().gpu().waitIdle(); // (last time's pictures may still be drawing)
    m_people.clear();
    std::error_code ec;
    std::filesystem::create_directories(kImportedDir, ec);
    for (const User& u : listUsers()) {
        Person p;
        p.uid = u.uid;
        p.name = u.name;
        p.icon = u.picture;
        p.data = profile::load(profilePath(u.uid));
        p.data.best.resize(profile::tracks().size(), 0);
        loadPhoto(p);
        m_people.push_back(std::move(p));
    }
    takePeople();
}

// Their own picture from the SD card, else the Switch account's icon (which can be a Mii).
void CardsActivity::loadPhoto(Person& p) {
    if (p.pic) app().gpu().waitIdle();
    p.pic.reset();
    auto tex = std::make_unique<nxui::Texture>();
    if (!p.data.photo.empty()) {
        const Pixels px = readPicture(p.data.photo, 384);
        if (!px.rgba.empty() && tex->loadFromPixels(app().gpu(), app().renderer(), px.rgba.data(), px.w, px.h)) {
            p.pic = std::move(tex);
            return;
        }
    }
    if (!p.icon.empty() && tex->loadFromMemory(app().gpu(), app().renderer(), p.icon.data(), p.icon.size(), 256))
        p.pic = std::move(tex);
}

void CardsActivity::savePerson(const Person& p) {
    std::error_code ec;
    std::filesystem::create_directories(kUserDir, ec);
    if (!profile::store(profilePath(p.uid), p.data)) say("That couldn't be saved to the SD card.");
}

// What's been counted, onto the people shown.
void CardsActivity::takePeople() {
    for (Person& p : m_people) {
        const auto it = m_playOf.find(uidText(p.uid));
        if (it == m_playOf.end()) continue;
        p.games = it->second;
        p.counted = true;
        p.seconds = 0;
        for (const auto& g : p.games) p.seconds += g.seconds;
        const std::vector<int> before = p.data.best;
        p.data.keepBest(profile::values(p.games));
        p.backgrounds.clear();
        p.borders.clear();
        if (p.data.best != before) savePerson(p);
    }
}

// Each user's play time of every installed game, counted off the screen's thread.
void CardsActivity::updatePeople() {
    if (m_peopleJob.valid()) {
        if (m_peopleJob.wait_for(std::chrono::seconds(0)) != std::future_status::ready) return;
        for (auto& [who, list] : m_peopleJob.get()) m_playOf[who] = std::move(list);
        takePeople();
    }
    std::vector<AccountUidLike> missing;
    for (const Person& p : m_people)
        if (!p.counted && !m_playOf.count(uidText(p.uid))) missing.push_back(p.uid);
    if (missing.empty() || m_leaving) return;
    std::vector<std::pair<std::uint64_t, std::string>> games;
    for (const Game& g : m_pages[kGames])
        if (g.path.empty() && g.action.empty() && !g.homebrew) games.push_back({g.id, g.name});
    if (games.empty()) return; // The library may still be loading.
    std::atomic<bool>* const stop = &m_jobsStop;
    m_peopleJob = std::async(std::launch::async, [missing, games, stop]() {
        offScreenCore();
        std::vector<std::pair<std::string, std::vector<profile::GameStat>>> out;
        for (const AccountUidLike& who : missing) {
            if (stop->load()) break;
            std::map<std::uint64_t, PlayTotal> totals;
            const bool have = playTotals(who, totals, stop);
            std::vector<profile::GameStat> list;
            for (const auto& [id, name] : games) {
                profile::GameStat s{id, name, 0, 0};
                if (have) {
                    const auto t = totals.find(id);
                    if (t != totals.end()) s.seconds = t->second.seconds, s.launches = t->second.launches;
                } else {
                    if (stop->load()) break;
                    PlayStatistics st; // (not perUser: everyone's, which isn't this user's)
                    if (playStatistics(id, who, st) && st.perUser) s.seconds = st.seconds, s.launches = st.launches;
                }
                list.push_back(std::move(s));
            }
            out.push_back({uidText(who), std::move(list)});
        }
        threadDone();
        return out;
    });
}

// ---------------------------------------------------------------- who's playing

void CardsActivity::openSelect() {
    loadPeople();
    if (m_people.empty()) return; // (no account service: HOME as usual)
    m_userOpen = false;
    m_selectOpen = true;
    m_selectAt = std::max(0, personAt(m_user));
    m_selectScroll = static_cast<float>(m_selectAt);
    m_selectIn = m_settings.motion ? 0.f : 1.f;
}

void CardsActivity::selectPerson(int i) {
    if (i < 0 || i >= static_cast<int>(m_people.size())) return;
    if (!sameUser(m_people[(size_t)i].uid, m_user)) setUser(m_people[(size_t)i].uid);
    m_selectOpen = false;
    m_zone = Zone::Cards;
    m_audio.play("activation");
    if (m_settings.rumble) m_rumble.tap();
}

void CardsActivity::updateSelect(float dt) {
    auto& in = app().input();
    using B = nxui::Button;
    const int count = static_cast<int>(m_people.size());
    int move = 0;
    if (in.isDown(B::DLeft) || in.isDown(B::LStickL) || in.isDown(B::RStickL)) move = -1;
    if (in.isDown(B::DRight) || in.isDown(B::LStickR) || in.isDown(B::RStickR)) move = 1;
    const int to = std::clamp(m_selectAt + move, 0, count - 1);
    if (to != m_selectAt) {
        m_selectAt = to;
        m_audio.play("navigation");
    }
    m_selectScroll += (static_cast<float>(m_selectAt) - m_selectScroll) * (1.f - std::exp(-14.f * dt));
    if (in.isDown(B::A)) selectPerson(m_selectAt);
}

namespace {
// Where person i stands: centred while they all fit, else following the cursor.
nxui::Vec2 personSpot(int i, int count, float scroll) {
    constexpr float step = 236.f;
    const float middle = count <= 5 ? (count - 1) * 0.5f : std::clamp(scroll, 2.f, count - 3.f);
    return {640.f + (static_cast<float>(i) - middle) * step, 344.f};
}
} // namespace

void CardsActivity::drawFace(nxui::Renderer& r, const Person& p, nxui::Vec2 c, float rad, float a) {
    r.drawCircle(c, rad, nxui::Color(0.2f, 0.45f, 0.75f, a), 48);
    const nxui::Rect face{c.x - rad, c.y - rad, rad * 2.f, rad * 2.f};
    if (p.pic && p.pic->valid()) r.drawTextureRounded(p.pic.get(), face, rad, kWhite.withAlpha(a));
    else icon(r, "friends", c.x, c.y, rad * 1.1f, kWhite.withAlpha(a));
}

void CardsActivity::drawSelect(nxui::Renderer& r) {
    if (!m_selectOpen || m_introOpen) return;
    m_selectIn = std::min(1.f, m_selectIn + 0.05f);
    const float a = easeOut(m_selectIn), t = m_settings.motion ? m_decoTime : 0.f;
    r.drawRect({0.f, 0.f, 1280.f, 720.f}, nxui::Color(0.01f, 0.04f, 0.14f, a));
    rewardBack(r, {0.f, 0.f, 1280.f, 720.f}, {"", "", "", 2, 0, 0x2397F0, 0x03124A, true}, t, a);
    textMid(r, m_fPill, m_clock, 1236.f - measured(m_fPill, m_clock).x, 36.f, kWhite.withAlpha(a));
    const std::string head = "Who's playing?";
    textMid(r, m_fTitle, head, 640.f - measured(m_fTitle, head).x * 0.5f, 132.f, kWhite.withAlpha(a));
    const int count = static_cast<int>(m_people.size());
    for (int i = 0; i < count; ++i) {
        const Person& p = m_people[(size_t)i];
        const bool chosen = i == m_selectAt;
        nxui::Vec2 c = personSpot(i, count, m_selectScroll);
        if (c.x < -120.f || c.x > 1400.f) continue;
        c.y += 7.f * std::sin(t * 1.5f + i * 1.3f) + 60.f * (1.f - a);
        const float rad = chosen ? 88.f : 72.f;
        if (m_orbShadow) r.drawTexture(m_orbShadow.get(), {c.x - rad * 1.14f, c.y - rad * 0.95f, rad * 2.28f, rad * 2.28f}, kWhite.withAlpha(a));
        drawFace(r, p, c, rad, a);
        if (m_orbGloss) r.drawTexture(m_orbGloss.get(), {c.x - rad, c.y - rad, rad * 2.f, rad * 2.f}, kWhite.withAlpha(0.75f * a));
        if (chosen && m_orbRing)
            r.drawTexture(m_orbRing.get(), {c.x - rad * 1.16f, c.y - rad * 1.16f, rad * 2.32f, rad * 2.32f}, kWhite.withAlpha(a));
        const std::string name = fit(m_fLabel, p.name, 216.f);
        textMid(r, m_fLabel, name, c.x - measured(m_fLabel, name).x * 0.5f, c.y + 128.f, kWhite.withAlpha((chosen ? 1.f : 0.75f) * a));
        if (!chosen) continue;
        const std::string time = p.counted ? "Total play time  " + countedTime(p.seconds) : std::string("Counting play time...");
        const float w = measured(m_fBody, time).x + 40.f;
        const nxui::Rect pill{std::clamp(c.x - w * 0.5f, 20.f, 1260.f - w), c.y + 154.f, w, 40.f};
        glass(r, pill, 20.f, a);
        textMid(r, m_fBody, time, pill.x + 20.f, pill.y + 20.f, kWhite.withAlpha(a));
    }
    drawHints(r, 1240.f, 690.f, {{"A", "Log in"}}, a);
}

// ---------------------------------------------------------------- the user page

void CardsActivity::openUserPage() {
    loadPeople();
    const int me = personAt(m_user);
    if (m_people.empty()) {
        say("No users could be read from this console.");
        return;
    }
    if (me < 0) setUser(m_people.front().uid);
    m_userOpen = true;
    m_userScroll = 0.f;
    m_userTab = 0;
    m_userRow = 0;
    m_picker = 0;
    m_placing = false;
    m_userIn = m_settings.motion ? 0.f : 1.f;
    m_audio.play("show_modal");
}

const std::vector<profile::Reward>& CardsActivity::rewardList(const Person& p, bool background) const {
    auto& out = background ? p.backgrounds : p.borders;
    if (!out.empty()) return out;
    out = profile::rewards(background, p.data.best);
    if (!background) return out;
    // Art of your own installed games, once that game's track is Silver.
    const auto& tracks = profile::tracks();
    for (size_t t = 0; t < tracks.size(); ++t) {
        if (tracks[t].metric != profile::Metric::Title || profile::tierOf(tracks[t], p.data.best[t]) < 2) continue;
        for (const Game& g : m_pages[kGames])
            if (g.path.empty() && g.action.empty() && profile::plainName(g.name).find(tracks[t].match) != std::string::npos) {
                char id[24];
                std::snprintf(id, sizeof(id), "art:%016llX", static_cast<unsigned long long>(g.id));
                out.push_back({id, g.name + " art", std::string(tracks[t].name) + " Silver", 2, 0, tracks[t].colour, tracks[t].colour2, true});
            }
    }
    for (const std::string& path : importedPictures())
        out.push_back({"sd:" + path, std::filesystem::path(path).stem().string(), "Imported", 0, 0, 0x1E7BE0, 0x041B52, true});
    return out;
}

profile::Reward CardsActivity::worn(const Person& p, bool background) const {
    const std::string& id = background ? p.data.background : p.data.border;
    const auto& list = rewardList(p, background);
    for (const profile::Reward& w : list)
        if (w.id == id && w.unlocked) return w;
    return list.front();
}

// The background picture, when it's one (an imported picture or a game's art).
const nxui::Texture* CardsActivity::userPicture(const std::string& id) {
    if (id.rfind("art:", 0) == 0) {
        const std::uint64_t game = std::strtoull(id.c_str() + 4, nullptr, 16);
        m_userArtId = game;
        Art& art = m_art[game];
        art.lastAccess = ++m_artAccess;
        if (art.bg && art.bg->valid()) return art.bg.get();
        if (!art.bgAsked && m_time >= art.retryAt)
            for (const Game& g : m_pages[kGames])
                if (g.id == game) {
                    art.bgAsked = true;
                    {
                        std::lock_guard<std::mutex> lk(m_mu);
                        m_jobs.push_front({g, kBackground, m_artGen});
                    }
                    m_cv.notify_all();
                    break;
                }
        return nullptr;
    }
    if (id.rfind("sd:", 0) != 0) return nullptr;
    if (m_userBgFor != id) {
        if (m_userBg) app().gpu().waitIdle();
        m_userBg.reset();
        m_userBgFor = id;
        const Pixels px = readPicture(id.substr(3), 1280);
        auto tex = std::make_unique<nxui::Texture>();
        if (!px.rgba.empty() && tex->loadFromPixels(app().gpu(), app().renderer(), px.rgba.data(), px.w, px.h))
            m_userBg = std::move(tex);
    }
    return m_userBg && m_userBg->valid() ? m_userBg.get() : nullptr;
}

nxui::Color CardsActivity::userAccent(float a) const {
    const int me = personAt(m_user);
    if (me < 0 || m_people[(size_t)me].data.accent.empty()) return rgb(kProfileAccents[0], a);
    return rgb(static_cast<std::uint32_t>(std::strtoul(m_people[(size_t)me].data.accent.c_str(), nullptr, 16)), a);
}

void CardsActivity::choosePhoto() {
    const int me = personAt(m_user);
    if (me < 0) return;
    std::vector<MenuItem> items;
    auto use = [this](const std::string& path) {
        const int i = personAt(m_user);
        if (i < 0) return;
        m_people[(size_t)i].data.photo = path;
        savePerson(m_people[(size_t)i]);
        loadPhoto(m_people[(size_t)i]);
        m_audio.play("toggle_on");
    };
    items.push_back(action("Switch user icon or Mii", [use]() { use(""); }));
    items.back().detail = "Pick a Mii as your icon in System Settings > Users";
    for (const std::string& path : importedPictures())
        items.push_back(action(std::filesystem::path(path).stem().string(), [use, path]() { use(path); }));
    items.push_back(action("Cancel", [] {}));
    openMenu("Profile photo", std::move(items));
}

void CardsActivity::importPictures() {
    std::error_code ec;
    std::filesystem::create_directories(kImportFrom, ec);
    std::filesystem::create_directories(kImportedDir, ec);
    size_t have = importedPictures().size(), got = 0;
    for (std::filesystem::directory_iterator it(kImportFrom, ec), end; !ec && it != end && have < kMaxImports; it.increment(ec)) {
        const std::string ext = lower(it->path().extension().string());
        if (ext != ".jpg" && ext != ".jpeg" && ext != ".png" && ext != ".webp") continue;
        const auto to = std::filesystem::path(kImportedDir) / it->path().filename();
        std::error_code e;
        if (std::filesystem::exists(to, e)) continue;
        if (std::filesystem::copy_file(it->path(), to, e)) ++got, ++have;
    }
    if (got) for (Person& person : m_people) person.backgrounds.clear();
    say(got ? trf("{n} pictures imported.", {std::to_string(got)})
            : std::string("Nothing new. Put .jpg or .png files in /PebblesNX/backgrounds on the SD card."));
}

void CardsActivity::askDeleteUser() {
    if (m_people.size() < 2) {
        say("The console needs at least one user.");
        return;
    }
    std::vector<MenuItem> who;
    for (const Person& p : m_people) {
        const AccountUidLike uid = p.uid;
        const std::string name = p.name;
        who.push_back(action(name, [this, uid, name]() {
            openMenu(trf("Delete {user}?", {name}), {
                info("This also erases their save data", [] { return std::string(); }),
                action("Cancel", [] {}),
                action(trf("Delete {user} for good", {name}), [this, uid, name]() {
                    std::string error;
                    if (!deleteUser(uid, error)) {
                        say(error);
                        return;
                    }
                    const auto path = profilePath(uid);
                    std::remove(path.c_str());
                    std::remove((path + ".bak").c_str());
                    std::remove((path + ".tmp").c_str());
                    m_playOf.erase(uidText(uid));
                    say(trf("{user} was removed.", {name}));
                    if (sameUser(uid, m_user)) {
                        const std::vector<User> left = listUsers();
                        setUser(left.empty() ? AccountUidLike{} : left.front().uid);
                        openSelect();
                    } else {
                        loadPeople();
                    }
                }, true),
            });
        }, true));
    }
    who.push_back(action("Cancel", [] {}));
    openMenu("Delete which user?", std::move(who));
}

void CardsActivity::userSettingsRow(int row) {
    switch (row) {
    case 0:
        openMenu("Log out?", {action("Cancel", [] {}), action("Log out", [this]() { openSelect(); })});
        break;
    case 1:
#ifdef SWITCHU_MENU
        leave(-1, 0.4f, [this]() { m_launcher.launchUserCreator(); });
        m_userOpen = false;
#else
        m_audio.pause();
        if (R_FAILED(pselShowUserCreator())) say("Adding users works when CardsNX runs over a game.");
        m_audio.resume();
        loadPeople();
#endif
        break;
    case 2: askDeleteUser(); break;
    case 3:
        openMenu("Reset customizations?", {action("Cancel", [] {}), action("Reset", [this]() {
            const int me = personAt(m_user);
            if (me < 0) return;
            m_people[(size_t)me].data.resetLook();
            savePerson(m_people[(size_t)me]);
            loadPhoto(m_people[(size_t)me]);
            say("Your page is back to how it started.");
        }, true)});
        break;
    default: importPictures(); break;
    }
}

void CardsActivity::userLookRow(int row, int dir) {
    const int me = personAt(m_user);
    if (me < 0) return;
    Person& p = m_people[(size_t)me];
    switch (row) {
    case 0:
    case 1:
        if (dir) return;
        m_picker = row + 1;
        m_pickerAt = 0;
        {
            const auto& list = rewardList(p, row == 0);
            const std::string& id = row == 0 ? p.data.background : p.data.border;
            for (size_t i = 0; i < list.size(); ++i)
                if (list[i].id == id) m_pickerAt = static_cast<int>(i);
        }
        break;
    case 2: {
        if (!dir) {
            askText("Accent colour", "Six characters, such as 45B8FF", p.data.accent, 7, [this](const std::string& text) {
                std::string hex;
                for (char c : text)
                    if (std::isxdigit(static_cast<unsigned char>(c))) hex += static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
                const int i = personAt(m_user);
                if (hex.size() != 6) say("A HEX code has six characters: 0 to 9 and A to F.");
                else if (i >= 0) m_people[(size_t)i].data.accent = hex, savePerson(m_people[(size_t)i]);
            });
            return;
        }
        constexpr int n = static_cast<int>(std::size(kProfileAccents));
        int at = 0;
        for (int i = 0; i < n; ++i) {
            char hex[8];
            std::snprintf(hex, sizeof(hex), "%06X", kProfileAccents[i]);
            if (p.data.accent == hex) at = i;
        }
        char hex[8];
        std::snprintf(hex, sizeof(hex), "%06X", kProfileAccents[(at + dir + n) % n]);
        p.data.accent = hex;
        savePerson(p);
        break;
    }
    case 3:
        if (dir) {
            m_stickerKind = (m_stickerKind + dir + profile::kStickerKinds) % profile::kStickerKinds;
        } else if (p.data.stickers.size() >= profile::kMaxStickers) {
            say("The page is full of stickers. Remove one first.");
        } else {
            m_placing = true;
            m_stickerPos = {640.f, 360.f};
        }
        break;
    case 4:
        if (!dir && !p.data.stickers.empty()) p.data.stickers.pop_back(), savePerson(p);
        break;
    default:
        if (!dir) choosePhoto();
        break;
    }
}

void CardsActivity::updateUserPage(float dt) {
    auto& in = app().input();
    using B = nxui::Button;
    const int me = personAt(m_user);
    if (me < 0) {
        m_userOpen = false;
        return;
    }
    Person& p = m_people[(size_t)me];
    const bool aDown = in.isDown(B::A), bDown = in.isDown(B::B);
    int dx = 0, dy = 0;
    if (in.isDown(B::DLeft) || in.isDown(B::LStickL) || in.isDown(B::RStickL)) dx = -1;
    if (in.isDown(B::DRight) || in.isDown(B::LStickR) || in.isDown(B::RStickR)) dx = 1;
    if (in.isDown(B::DUp) || in.isDown(B::LStickU) || in.isDown(B::RStickU)) dy = -1;
    if (in.isDown(B::DDown) || in.isDown(B::LStickD) || in.isDown(B::RStickD)) dy = 1;

    if (m_placing) { // the sticker follows the d-pad or a stick
        const float step = 420.f * dt;
        if (in.isHeld(B::DLeft) || in.isHeld(B::LStickL)) m_stickerPos.x -= step;
        if (in.isHeld(B::DRight) || in.isHeld(B::LStickR)) m_stickerPos.x += step;
        if (in.isHeld(B::DUp) || in.isHeld(B::LStickU)) m_stickerPos.y -= step;
        if (in.isHeld(B::DDown) || in.isHeld(B::LStickD)) m_stickerPos.y += step;
        m_stickerPos = {std::clamp(m_stickerPos.x, 0.f, 1280.f), std::clamp(m_stickerPos.y, 0.f, 720.f)};
        if (in.isDown(B::L)) m_stickerSize = std::max(32, m_stickerSize - 16);
        if (in.isDown(B::R)) m_stickerSize = std::min(160, m_stickerSize + 16);
        if (aDown) {
            p.data.stickers.push_back({m_stickerKind, static_cast<int>(m_stickerPos.x), static_cast<int>(m_stickerPos.y), m_stickerSize});
            savePerson(p);
            m_placing = false;
            m_audio.play("activation");
        } else if (bDown) {
            m_placing = false;
        }
        return;
    }
    if (m_picker) {
        const auto& list = rewardList(p, m_picker == 1);
        const int count = static_cast<int>(list.size());
        const int to = std::clamp(m_pickerAt + dx + dy * 4, 0, count - 1);
        if (to != m_pickerAt) m_pickerAt = to, m_audio.play("navigation");
        if (bDown) m_picker = 0;
        else if (aDown) {
            const profile::Reward& w = list[(size_t)m_pickerAt];
            if (!w.unlocked) say(trf("Locked. {how}.", {w.how}));
            else {
                (m_picker == 1 ? p.data.background : p.data.border) = w.id;
                savePerson(p);
                m_picker = 0;
                m_audio.play("toggle_on");
            }
        }
        return;
    }
    if (bDown) {
        m_userOpen = false;
        m_audio.play("hide_modal");
        return;
    }
    const int tab = (m_userTab + (in.isDown(B::R) || in.isDown(B::ZR) ? 1 : 0) - (in.isDown(B::L) || in.isDown(B::ZL) ? 1 : 0) + 4) % 4;
    if (tab != m_userTab) {
        m_userTab = tab;
        m_userRow = 0;
        m_audio.play("navigation");
        return;
    }
    const int rows = m_userTab == 0 ? 1 : m_userTab == 1 ? static_cast<int>(profile::tracks().size()) : m_userTab == 2 ? 6 : 5;
    // Up / down repeat while held (the achievements are a long list).
    const bool held = in.isHeld(B::DUp) || in.isHeld(B::LStickU) || in.isHeld(B::DDown) || in.isHeld(B::LStickD);
    if (dy) m_repeat = 0.32f;
    else if (held && (m_repeat -= dt) <= 0.f) {
        dy = in.isHeld(B::DUp) || in.isHeld(B::LStickU) ? -1 : 1;
        m_repeat = 0.09f;
    }
    const int row = std::clamp(m_userRow + dy, 0, rows - 1);
    if (row != m_userRow) m_userRow = row, m_audio.play("navigation");
    if (m_userTab == 0) {
        if (aDown) choosePhoto();
    } else if (m_userTab == 1) {
        if (aDown) {
            if (p.data.togglePin(profile::tracks()[(size_t)m_userRow].id)) savePerson(p), m_audio.play("toggle_on");
            else say("Three achievements are pinned already. Unpin one first.");
        }
    } else if (m_userTab == 2) {
        if (dx) userLookRow(m_userRow, dx);
        else if (aDown) userLookRow(m_userRow, 0);
    } else if (aDown) {
        userSettingsRow(m_userRow);
    }
}

namespace {
nxui::Rect userTabRect(int i) { return {224.f + 208.f * static_cast<float>(i), 26.f, 208.f, 46.f}; }
nxui::Rect userRowRect(int i) { return {240.f, 108.f + 84.f * static_cast<float>(i), 800.f, 72.f}; }
nxui::Rect trackRect(int i, float scroll) { return {90.f, 100.f + 92.f * (static_cast<float>(i) - scroll), 1100.f, 82.f}; }
nxui::Rect tileRect(int i, int first) {
    const int at = i - first * 4;
    return {84.f + 282.f * static_cast<float>(at % 4), 102.f + 188.f * static_cast<float>(at / 4), 266.f, 172.f};
}
const nxui::Rect kPhotoButton{100.f, 576.f, 280.f, 52.f};
} // namespace

bool CardsActivity::userTouch() {
    auto& in = app().input();
    if (!in.touchUp()) return in.isTouching();
    const float x = in.touchX(), y = in.touchY();
    if (m_selectOpen) {
        for (int i = 0; i < static_cast<int>(m_people.size()); ++i) {
            const nxui::Vec2 c = personSpot(i, static_cast<int>(m_people.size()), m_selectScroll);
            if (std::abs(x - c.x) > 100.f || std::abs(y - c.y) > 130.f) continue;
            if (i == m_selectAt) selectPerson(i);
            else m_selectAt = i, m_audio.play("navigation");
            break;
        }
        return true;
    }
    const int me = personAt(m_user);
    if (me < 0) return true;
    Person& p = m_people[(size_t)me];
    if (m_placing) {
        m_stickerPos = {x, y};
        return true;
    }
    if (m_picker) {
        const auto& list = rewardList(p, m_picker == 1);
        const int first = std::max(0, m_pickerAt / 4 - 1);
        for (int i = first * 4; i < std::min(static_cast<int>(list.size()), first * 4 + 12); ++i)
            if (tileRect(i, first).contains(x, y)) {
                m_pickerAt = i;
                const profile::Reward& w = list[(size_t)i];
                if (!w.unlocked) say(trf("Locked. {how}.", {w.how}));
                else {
                    (m_picker == 1 ? p.data.background : p.data.border) = w.id;
                    savePerson(p);
                    m_picker = 0;
                }
                return true;
            }
        if (y < 90.f || y > 676.f) m_picker = 0;
        return true;
    }
    for (int i = 0; i < 4; ++i)
        if (userTabRect(i).contains(x, y)) {
            m_userTab = i;
            m_userRow = 0;
            m_audio.play("navigation");
            return true;
        }
    if (m_userTab == 0 && kPhotoButton.contains(x, y)) choosePhoto();
    if (m_userTab == 1)
        for (int i = 0; i < static_cast<int>(profile::tracks().size()); ++i)
            if (y > 92.f && y < 660.f && trackRect(i, m_userScroll).contains(x, y)) {
                if (i != m_userRow) m_userRow = i;
                else if (p.data.togglePin(profile::tracks()[(size_t)i].id)) savePerson(p);
                else say("Three achievements are pinned already. Unpin one first.");
            }
    if (m_userTab >= 2)
        for (int i = 0; i < (m_userTab == 2 ? 6 : 5); ++i)
            if (userRowRect(i).contains(x, y)) {
                m_userRow = i;
                if (m_userTab == 3) userSettingsRow(i);
                else userLookRow(i, i >= 2 && i <= 3 && x < 640.f ? -1 : 0); // (left half: the one before)
            }
    return true;
}

void CardsActivity::drawMedal(nxui::Renderer& r, nxui::Vec2 c, float rad, int tier, float a) {
    static constexpr std::uint32_t kTone[profile::kTiers] = {0x9AA7B5, 0xC9793A, 0xC9D4E0, 0xF2B62C, 0x56D9C3, 0x66B8FF, 0xE254D0};
    const std::uint32_t tone = tier < 0 ? 0x3A4658 : kTone[tier];
    r.drawCircle(c, rad, rgb(tone, a), 32);
    r.drawCircle(c, rad * 0.74f, nxui::Color(0.f, 0.f, 0.05f, 0.3f * a), 32);
    stickerShape(r, 0, c, rad * 1.15f, tier < 0 ? nxui::Color(1.f, 1.f, 1.f, 0.25f * a) : nxui::Color(1.f, 1.f, 1.f, a), kWhite);
}

void CardsActivity::drawUserPage(nxui::Renderer& r) {
    if (!m_userOpen) return;
    const int me = personAt(m_user);
    if (me < 0) return;
    Person& p = m_people[(size_t)me];
    m_userIn = std::min(1.f, m_userIn + 0.07f);
    const float a = easeOut(m_userIn), t = m_settings.motion ? m_decoTime : 0.f;
    const nxui::Rect screen{0.f, 0.f, 1280.f, 720.f};
    const nxui::Color white = kWhite.withAlpha(a), pale(0.82f, 0.89f, 0.96f, a);

    r.drawRect(screen, nxui::Color(0.01f, 0.04f, 0.14f, a));
    rewardBack(r, screen, worn(p, true), t, a);
    if (const nxui::Texture* pic = userPicture(p.data.background)) {
        drawCover(r, pic, screen, 0.f, kWhite.withAlpha(a));
        r.drawRect(screen, nxui::Color(0.f, 0.02f, 0.08f, 0.22f * a));
    }
    const profile::Reward border = worn(p, false);
    const int pts = profile::points(p.data.best), rank = profile::rankOf(pts);

    glass(r, {216.f, 20.f, 848.f, 58.f}, 29.f, a);
    for (int i = 0; i < 4; ++i) {
        const nxui::Rect b = userTabRect(i);
        if (i == m_userTab) r.drawRoundedRect(b, userAccent(0.75f * a), 23.f);
        textMid(r, m_fPill, kUserTabs[i], b.x + (b.width - measured(m_fPill, kUserTabs[i]).x) * 0.5f, b.y + 23.f,
                kWhite.withAlpha((i == m_userTab ? 1.f : 0.68f) * a));
    }
    textMid(r, m_fBody, "L", 190.f, 49.f, pale);
    textMid(r, m_fBody, "R", 1078.f, 49.f, pale);

    auto centred = [&](nxui::Font& font, const std::string& s, float cx, float cy, const nxui::Color& c) {
        textMid(r, font, s, cx - measured(font, s).x * 0.5f, cy, c);
    };
    auto bar = [&](const nxui::Rect& b, float f) {
        r.drawRoundedRect(b, nxui::Color(1.f, 1.f, 1.f, 0.16f * a), b.height * 0.5f);
        if (f > 0.01f) r.drawRoundedRect({b.x, b.y, std::max(b.height, b.width * clamp01(f)), b.height}, userAccent(a), b.height * 0.5f);
    };

    if (m_userTab == 0) { // ---- Me
        glass(r, {60.f, 100.f, 360.f, 552.f}, 24.f, a);
        const nxui::Vec2 face{240.f, 240.f};
        drawFace(r, p, face, 92.f, a);
        rewardBorder(r, face, 92.f, border, t, a);
        centred(m_fTitle, fit(m_fTitle, p.name, 320.f), 240.f, 390.f, white);
        drawMedal(r, {170.f, 444.f}, 22.f, rank, a);
        textMid(r, m_fLabel, std::string(profile::kTierNames[rank]) + " rank", 202.f, 444.f, white);
        const bool top = rank == profile::kTiers - 1;
        const int from = profile::kRankAt[rank], to = top ? pts : profile::kRankAt[rank + 1];
        bar({100.f, 492.f, 280.f, 12.f}, top ? 1.f : static_cast<float>(pts - from) / static_cast<float>(to - from));
        centred(m_fBody, top ? std::to_string(pts) + " rank points" : std::to_string(pts) + " / " + std::to_string(to) + " rank points",
                240.f, 530.f, pale);
        r.drawRoundedRect(kPhotoButton, userAccent(0.8f * a), 26.f);
        centred(m_fPill, "Change photo", 240.f, 602.f, white);

        const profile::GameStat* most = nullptr;
        for (const auto& g : p.games)
            if (g.seconds && (!most || g.seconds > most->seconds)) most = &g;
        glass(r, {444.f, 100.f, 376.f, 150.f}, 22.f, a);
        textMid(r, m_fBody, "Total play time", 470.f, 136.f, pale);
        textMid(r, m_fTitle, p.counted ? countedTime(p.seconds) : std::string("Counting..."), 470.f, 196.f, white);
        glass(r, {844.f, 100.f, 376.f, 150.f}, 22.f, a);
        textMid(r, m_fBody, "Most played game", 870.f, 136.f, pale);
        textMid(r, m_fLabel, most ? fit(m_fLabel, most->name, 326.f) : std::string(p.counted ? "Nothing yet" : "Counting..."), 870.f, 182.f, white);
        if (most) textMid(r, m_fBody, countedTime(most->seconds), 870.f, 222.f, pale);

        glass(r, {444.f, 274.f, 776.f, 378.f}, 22.f, a);
        textMid(r, m_fLabel, "Pinned achievements", 470.f, 312.f, white);
        for (size_t i = 0; i < profile::kMaxPins; ++i) {
            const nxui::Rect card{466.f + 248.f * static_cast<float>(i), 340.f, 236.f, 288.f};
            r.drawRoundedRect(card, nxui::Color(1.f, 1.f, 1.f, 0.09f * a), 18.f);
            const float cx = card.x + card.width * 0.5f;
            int at = -1;
            for (size_t k = 0; i < p.data.pins.size() && k < profile::tracks().size(); ++k)
                if (p.data.pins[i] == profile::tracks()[k].id) at = static_cast<int>(k);
            if (at < 0) {
                centred(m_fBody, "Empty", cx, card.y + 126.f, pale);
                centred(m_fBody, "Pin in Achievements", cx, card.y + 160.f, pale);
                continue;
            }
            const profile::Track& track = profile::tracks()[(size_t)at];
            const int tier = profile::tierOf(track, p.data.best[(size_t)at]);
            drawMedal(r, {cx, card.y + 84.f}, 52.f, tier, a);
            centred(m_fLabel, fit(m_fLabel, track.name, 216.f), cx, card.y + 176.f, white);
            centred(m_fBody, tier < 0 ? "Not earned yet" : profile::kTierNames[tier], cx, card.y + 214.f, userAccent(a));
            centred(m_fBody, std::to_string(p.data.best[(size_t)at]) + " " + track.unit, cx, card.y + 248.f, pale);
        }
    } else if (m_userTab == 1) { // ---- Achievements
        const int count = static_cast<int>(profile::tracks().size());
        const float want = static_cast<float>(std::clamp(m_userRow - 2, 0, count - 6));
        m_userScroll += (want - m_userScroll) * (m_settings.motion ? 0.25f : 1.f);
        r.pushClipRect({0.f, 94.f, 1280.f, 564.f});
        for (int i = 0; i < count; ++i) {
            const nxui::Rect b = trackRect(i, m_userScroll);
            if (b.y > 660.f || b.y + b.height < 90.f) continue;
            const profile::Track& track = profile::tracks()[(size_t)i];
            const int value = p.data.best[(size_t)i], tier = profile::tierOf(track, value);
            const bool done = tier == profile::kTiers - 1;
            const int next = done ? tier : tier + 1;
            glass(r, b, 18.f, a);
            if (i == m_userRow) r.drawRoundedRectOutline(b, userAccent(a), 18.f, 3.f);
            drawMedal(r, {b.x + 46.f, b.y + 41.f}, 30.f, tier, a);
            textMid(r, m_fLabel, track.name, b.x + 94.f, b.y + 28.f, white);
            textMid(r, m_fBody, track.about, b.x + 94.f, b.y + 59.f, pale);
            textMid(r, m_fBody, tier < 0 ? "Locked" : profile::kTierNames[tier], b.x + 500.f, b.y + 28.f, userAccent(a));
            if (p.data.pinned(track.id)) textMid(r, m_fBody, "PINNED", b.x + 500.f, b.y + 59.f, white);
            bar({b.x + 640.f, b.y + 22.f, 240.f, 12.f}, static_cast<float>(value) / static_cast<float>(track.at[(size_t)next]));
            textMid(r, m_fBody, std::to_string(value) + " / " + std::to_string(track.at[(size_t)next]) + " " + track.unit,
                    b.x + 640.f, b.y + 59.f, pale);
            const std::string prize = done ? std::string("Complete")
                                           : std::string(profile::givesBackground(next) ? (profile::givesBorder(next) ? "Both" : "Background") : "Border")
                                                 + "  +" + std::to_string(profile::kTierPoints[next]);
            textMid(r, m_fBody, prize, b.x + b.width - 20.f - measured(m_fBody, prize).x, b.y + 41.f, pale);
        }
        r.popClipRect();
    } else { // ---- Customization and Settings
        const bool look = m_userTab == 2;
        const char* const kLook[] = {"Background", "Profile border", "Accent colour", "Add a sticker", "Remove last sticker", "Profile photo"};
        const char* const kSet[] = {"Log out", "Add a user", "Delete a user", "Reset customizations", "Import backgrounds"};
        for (int i = 0; i < (look ? 6 : 5); ++i) {
            const nxui::Rect b = userRowRect(i);
            glass(r, b, 18.f, a);
            if (i == m_userRow) r.drawRoundedRectOutline(b, userAccent(a), 18.f, 3.f);
            textMid(r, m_fLabel, look ? kLook[i] : kSet[i], b.x + 26.f, b.y + 36.f,
                    !look && i == 2 ? nxui::Color(1.f, 0.55f, 0.5f, a) : white);
            std::string value;
            if (look && i == 0) {
                value = "Pebble Blue";
                for (const auto& w : rewardList(p, true))
                    if (w.id == p.data.background) value = w.name;
            } else if (look && i == 1) value = border.name;
            else if (look && i == 2) value = p.data.accent.empty() ? std::string("Pebble Blue") : "#" + p.data.accent;
            else if (look && i == 3) value = "<  " + std::string(profile::kStickerNames[m_stickerKind]) + "  >";
            else if (look && i == 4) value = std::to_string(p.data.stickers.size()) + " placed";
            if (value.empty()) continue;
            value = fit(m_fBody, value, 380.f);
            const float right = b.x + b.width - (i == 2 ? 72.f : 26.f);
            textMid(r, m_fBody, value, right - measured(m_fBody, value).x, b.y + 36.f, pale);
            if (look && i == 2) r.drawCircle({b.x + b.width - 42.f, b.y + 36.f}, 18.f, userAccent(a), 32);
        }
    }

    for (const profile::Sticker& s : p.data.stickers) drawSticker(r, s, a);

    if (m_picker) { // the rewards, four to a row
        const auto& list = rewardList(p, m_picker == 1);
        const int first = std::max(0, m_pickerAt / 4 - 1);
        r.drawRect(screen, nxui::Color(0.f, 0.02f, 0.07f, 0.88f * a));
        textMid(r, m_fTitle, m_picker == 1 ? "Background" : "Profile border", 84.f, 58.f, white);
        for (int i = first * 4; i < std::min(static_cast<int>(list.size()), first * 4 + 12); ++i) {
            const profile::Reward& w = list[(size_t)i];
            const nxui::Rect b = tileRect(i, first);
            if (m_picker == 1) {
                rewardBack(r, b, w, t, a);
            } else {
                glass(r, b, 14.f, a);
                const nxui::Vec2 c{b.x + b.width * 0.5f, b.y + 70.f};
                drawFace(r, p, c, 40.f, a);
                rewardBorder(r, c, 40.f, w, t, a);
            }
            if (!w.unlocked) r.drawRect(b, nxui::Color(0.f, 0.f, 0.03f, 0.55f * a));
            r.drawRect({b.x, b.y + b.height - 46.f, b.width, 46.f}, nxui::Color(0.f, 0.f, 0.05f, 0.6f * a));
            textMid(r, m_fBody, fit(m_fBody, w.name, 246.f), b.x + 10.f, b.y + b.height - 32.f, white);
            textMid(r, m_fBody, fit(m_fBody, w.unlocked ? std::string("Unlocked") : "Locked: " + w.how, 300.f, 0.82f), b.x + 10.f,
                    b.y + b.height - 12.f, w.unlocked ? userAccent(a) : pale, 0.82f);
            if (i == m_pickerAt) r.drawRoundedRectOutline({b.x - 4.f, b.y - 4.f, b.width + 8.f, b.height + 8.f}, userAccent(a), 16.f, 4.f);
        }
        drawHints(r, 1240.f, 694.f, {{"A", "Use it"}, {"B", "Back"}}, a);
    } else if (m_placing) {
        drawSticker(r, {m_stickerKind, static_cast<int>(m_stickerPos.x), static_cast<int>(m_stickerPos.y), m_stickerSize}, a);
        drawHints(r, 1240.f, 694.f, {{"L", "Smaller"}, {"R", "Bigger"}, {"A", "Stick"}, {"B", "Cancel"}}, a);
    } else {
        drawHints(r, 1240.f, 694.f, {{"A", m_userTab == 1 ? "Pin" : "Select"}, {"B", "Back"}}, a);
    }
}
