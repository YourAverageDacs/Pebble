// Pebble's start screens. A game opens to a page of its own first: its picture,
// one gear for its options, and Start. With the Recents Tab those pages wait to
// the right of HOME (home and dots along the top) until their corner is peeled
// away. Included from PebbleHome.inc, after PebbleLock.inc.

namespace {
const nxui::Rect kStartPage{74.f, 54.f, 1132.f, 654.f};
constexpr float kStartRadius = 10.f;
const nxui::Vec2 kStartRest{-94.f, 80.f};
const nxui::Rect kStartGear{606.f, 54.f, 68.f, 62.f};
const nxui::Rect kStartCard{448.f, 242.f, 384.f, 226.f};
const nxui::Rect kStartButton{545.f, 418.f, 190.f, 38.f};
constexpr size_t kRecentsKept = 10;
}

std::string CardsActivity::startKeyOf(const Game& g) { return g.path.empty() ? idText(g.id) : g.path; }

// Where it is now: the page you're on first.
bool CardsActivity::startFind(const std::string& key, int& page, int& index) {
    for (int n = -1; n < pageCount(); ++n) {
        const int p = n < 0 ? m_page : n;
        const auto& list = pageGames(p);
        for (size_t i = 0; i < list.size(); ++i)
            if (list[i].action.empty() && startKeyOf(list[i]) == key) {
                page = p;
                index = static_cast<int>(i);
                return true;
            }
    }
    return false;
}

// The start screens beside HOME, newest first.
std::vector<std::string> CardsActivity::startList() {
    std::vector<std::string> out;
    int page = 0, index = 0;
    if (!m_settings.recentsTab) {
        if (!m_startKey.empty() && startFind(m_startKey, page, index)) out.push_back(m_startKey);
        return out;
    }
    for (const std::string& key : m_settings.recents)
        if (startFind(key, page, index)) out.push_back(key);
    return out;
}

bool CardsActivity::startShown() const { return pebble() && (m_startAt > 0 || m_startPos > 0.001f); }

void CardsActivity::startRemember(const Game& g) {
    m_startKey = startKeyOf(g);
    auto& list = m_settings.recents;
    list.erase(std::remove(list.begin(), list.end(), m_startKey), list.end());
    list.insert(list.begin(), m_startKey);
    if (list.size() > kRecentsKept) list.resize(kRecentsKept);
    m_settings.save();
}

// The game shown becomes the chosen one, so Start and the options act on it.
void CardsActivity::startFocus() {
    const std::vector<std::string> list = startList();
    if (m_startAt < 1 || m_startAt > static_cast<int>(list.size())) return;
    int page = 0, index = 0;
    if (!startFind(list[(size_t)m_startAt - 1], page, index)) return;
    if (page == m_page && index == sel()) return;
    m_page = page;
    m_sels[page] = index;
    m_scroll = static_cast<float>(index);
    m_screen = index / perScreen();
    m_screenPos = static_cast<float>(m_screen);
    m_chosen = index;
    m_chosenPage = page;
    m_zone = Zone::Cards;
}

// HOME as it was left.
void CardsActivity::startHomeAgain() {
    const auto& list = pageGames(m_homePage);
    int index = -1;
    for (size_t i = 0; i < list.size(); ++i)
        if (list[i].id == m_homeId) index = static_cast<int>(i);
    m_page = m_homePage;
    if (index >= 0) m_sels[m_page] = index;
    m_sels[m_page] = std::clamp(m_sels[m_page], 0, std::max(0, static_cast<int>(list.size()) - 1));
    m_scroll = static_cast<float>(sel());
    m_screen = games().empty() ? 0 : sel() / perScreen();
    m_screenPos = static_cast<float>(m_screen);
    m_chosen = sel();
    m_chosenPage = m_page;
}

void CardsActivity::goStart(int to) {
    const int count = static_cast<int>(startList().size());
    to = std::clamp(to, 0, count);
    if (to == m_startAt) return;
    if (m_startAt == 0) {
        m_homePage = m_page;
        const Game* g = current();
        m_homeId = g ? g->id : 0;
    }
    m_startAt = to;
    peelReset(m_startPeel, kStartPage, false, kStartRest);
    m_startAsk = m_startClose = false;
    if (!m_settings.motion) m_startPos = static_cast<float>(to);
    if (to) startFocus();
    else startHomeAgain();
    m_openAt = -10.f;
    m_sideDrag = false;
    wantArt();
    m_audio.play("tab_transition");
}

// Peeled away: off the Recents Tab, and the next one takes its place.
void CardsActivity::startForget(const std::string& key) {
    auto& list = m_settings.recents;
    list.erase(std::remove(list.begin(), list.end(), key), list.end());
    if (!m_settings.recentsTab) m_startKey.clear();
    m_settings.save();
    const int count = static_cast<int>(startList().size()), was = m_startAt;
    m_startAt = std::min(was, count);
    peelReset(m_startPeel, kStartPage, false, kStartRest);
    if (!m_startAt) {
        m_startPos = 0.f;
        startHomeAgain();
        if (!count) { // the last one: HOME comes back to life
            m_returnAt = m_time;
            // Random: any of the five, never the same one twice running.
            m_returnKind = m_settings.returnAnim ? m_settings.returnAnim
                : 1 + (m_returnKind + static_cast<int>(armGetSystemTick() % 4)) % 5;
            m_bodies.clear();
        }
    } else { // it slides in from the side it was waiting on
        m_startPos = static_cast<float>(m_startAt) + (was > count ? 1.f : -1.f);
        if (!m_settings.motion) m_startPos = static_cast<float>(m_startAt);
        startFocus();
    }
    wantArt();
}

// The page is off. Peeling a running game closes it: no question.
void CardsActivity::startPeeled() {
    const std::vector<std::string> list = startList();
    if (m_startAt < 1 || m_startAt > static_cast<int>(list.size())) return;
    const std::string key = list[(size_t)m_startAt - 1];
    const Game* g = current();
    if (g && isRunning(g->id)) {
#ifdef SWITCHU_MENU
        m_launcher.terminateApplication();
#endif
        say(trf("Closing {game}...", {g->name}));
    }
    startForget(key);
}

// The pictures for the start pages are read ahead: the newest three, and the
// game the cursor rests on, so a page opens with its art already there.
void CardsActivity::preloadStartArt() {
    if (!m_settings.startScreen || !m_settings.startArt || m_dragging || m_leaving) return;
    std::vector<Job> jobs;
    auto add = [&](const Game& g) {
        if (!g.action.empty()) return;
        Art& art = m_art[g.id];
        art.lastAccess = ++m_artAccess;
        if (art.bg || art.bgAsked || m_time < art.retryAt) return;
        art.bgAsked = true;
        jobs.push_back({g, kBackground, m_artGen});
    };
    if (app().gpu().imageMemoryUsed() + (16ull << 20) >= kArtworkBudget) return;
    if (m_zone == Zone::Cards && m_time - m_chosenAt > 0.12f)
        if (const Game* g = current()) add(*g);
    if (m_settings.recentsTab && m_time > 2.f) {
        const std::vector<std::string> list = startList();
        for (size_t i = 0; i < list.size() && i < 3; ++i) {
            int page = 0, index = 0;
            if (startFind(list[i], page, index)) add(pageGames(page)[(size_t)index]);
        }
    }
    if (jobs.empty()) return;
    {
        std::lock_guard<std::mutex> lk(m_mu);
        for (Job& j : jobs) m_jobs.push_front(std::move(j));
    }
    m_cv.notify_all();
}

// Every frame: the glide, and the corner.
void CardsActivity::updateStartScreens(float dt) {
    if (m_settings.recentsTab || m_startAt > 0) { // the title pictures of the screens nearby, ready
        const std::vector<std::string> near = startList();
        for (int i = std::max(1, m_startAt - 1); i <= std::min(static_cast<int>(near.size()), m_startAt + 1); ++i) {
            int page = 0, index = 0;
            if (!startFind(near[(size_t)i - 1], page, index)) continue;
            const Game& g = pageGames(page)[(size_t)index];
            Art& a = m_art[g.id];
            a.lastAccess = ++m_artAccess;
            if (!a.iconAsked && m_time >= a.retryAt && (!a.icon || (a.iconAgain && m_titleArt))) wantPanelIcon(g);
        }
    }
    if (m_startAt <= 0 && m_startPos <= 0.001f) {
        m_startPos = 0.f;
        return;
    }
    if (m_moving) { // Options > Move: that's done on HOME
        m_startAt = 0;
        m_startPos = 0.f;
        return;
    }
    const int count = static_cast<int>(startList().size());
    if (m_startAt > count) { // (deleted or hidden from its options)
        m_startAt = count;
        peelReset(m_startPeel, kStartPage, false, kStartRest);
        if (!m_startAt) startHomeAgain();
    }
    const float target = static_cast<float>(m_startAt);
    if (!m_settings.motion) m_startPos = target;
    else if (!m_sideDrag) m_startPos += (target - m_startPos) * (1.f - std::exp(-15.f * dt));
    if (!m_sideDrag && std::abs(target - m_startPos) < 0.001f) m_startPos = target;
    if (!m_startAt) return;
    if (!m_leaving && !m_locked) startFocus();
    peelSettle(m_startPeel, kStartPage, dt, m_settings.motion);
    if (m_settings.rumble && (m_startPeel.drag || m_startPeel.open) && m_startPeel.q < 1.f) m_rumble.peel(m_startPeel.q, dt);
    if (m_startPeel.open && m_startPeel.q >= 1.f && m_menu.empty() && !m_optOpen && !m_leaving) startPeeled();
}

void CardsActivity::updateStartInput(float dt) {
    auto& in = app().input();
    using B = nxui::Button;
    if (!m_startAt) return; // (still gliding back to HOME)
    const int count = static_cast<int>(startList().size());
    const float tipX = kStartPage.x + kStartPage.width + m_startPeel.pull.x, tipY = kStartPage.y + m_startPeel.pull.y;
    const bool atCorner = in.touchDown() && in.touchY() >= kStartPage.y
                          && std::hypot(in.touchX() - tipX, in.touchY() - tipY) < 230.f
                          && !kStartGear.contains(in.touchX(), in.touchY()) && !kStartCard.contains(in.touchX(), in.touchY());
    if (peelFinger(m_startPeel, kStartPage, in, dt, atCorner)) m_audio.play("peel");
    // Anywhere else, the screens follow the finger sideways.
    if (in.isTouching() && !m_startPeel.drag && !m_startPeel.open) {
        const float dx = in.touchDeltaX();
        if (!m_sideDrag && std::abs(dx) > 18.f && std::abs(dx) > std::abs(in.touchDeltaY())) m_sideDrag = true;
        if (m_sideDrag)
            m_startPos = std::clamp(static_cast<float>(m_startAt) - dx / kPageStep, 0.f, static_cast<float>(count) + 0.15f);
    }
    if (in.touchUp() && !m_startPeel.drag && !m_startPeel.open) {
        const float x = in.touchX(), y = in.touchY(), dx = in.touchDeltaX(), dy = in.touchDeltaY();
        if (m_sideDrag) {
            m_sideDrag = false;
            if (std::abs(dx) > 90.f) goStart(m_startAt + (dx < 0.f ? 1 : -1));
            return;
        }
        if (std::abs(dx) < 24.f && std::abs(dy) < 24.f) {
            const float first = 640.f - kDotStep * static_cast<float>(count) * 0.5f; // the home icon
            if (classicBar() && x > 1192.f && y < 62.f) { // the user bubble
                if (m_settings.rumble) m_rumble.tap();
                openUserPage();
            } else if (y < 50.f) {
                if (x > first - 24.f && x < first + kDotStep * (count + 0.5f))
                    goStart(static_cast<int>(std::lround((x - first) / kDotStep)));
            } else if (x < kStartPage.x + 8.f) {
                goStart(m_startAt - 1);
            } else if (x > kStartPage.x + kStartPage.width - 8.f) {
                if (m_startAt < count) goStart(m_startAt + 1);
            } else if (kStartGear.contains(x, y)) {
                openOptions();
            } else if (kStartCard.contains(x, y)) {
                startLaunch();
            }
            return;
        }
    }
    if (!in.isTouching()) m_sideDrag = false;
    if (in.isDown(B::DLeft) || in.isDown(B::LStickL) || in.isDown(B::RStickL)) {
        goStart(m_startAt - 1);
    } else if (in.isDown(B::DRight) || in.isDown(B::LStickR) || in.isDown(B::RStickR)) {
        if (m_startAt < count) goStart(m_startAt + 1);
    } else if (in.isDown(B::B)) {
        goStart(0);
    } else if (in.isDown(B::A) && !m_startPeel.open) {
        startLaunch();
    } else if (in.isDown(B::Y) && !m_startPeel.open) {
        m_startPeel.open = true;
        m_startPeel.drag = false;
        m_startPeel.fling = 600.f;
        m_audio.play("activation");
    }
    if (in.isDown(B::Plus)) openOptions();
    if (in.isDown(B::X)) askClose();
    if (in.isDown(B::Minus)) openNotifications();
    if (m_settings.buttonL && in.isDown(B::L)) openDiscord();
    if (m_settings.buttonR && in.isDown(B::R)) openQuick();
}

// A on a bubble.
void CardsActivity::pebblePress() {
    const Game* g = current();
    if (!g) return;
    if (m_settings.rumble) m_rumble.tap();
    if (!g->action.empty()) { // (CardsNX's own cards open straight away)
        play();
        return;
    }
    startRemember(Game(*g));
    if (!m_settings.startScreen) {
        play();
        return;
    }
    // The pebble flips over into its screen.
    nxui::Rect from{};
    float chosen = 0.f;
    const bool seen = pebbleRect(sel(), from, chosen);
    m_startAt = 0; // (from HOME, or HOME again on its way back)
    goStart(1);
    m_startPos = 1.f;
    if (seen && m_settings.motion) {
        m_openFrom = from;
        m_openAt = m_time;
    }
}

// Start: it's the newest again, then it opens.
void CardsActivity::startLaunch() {
    const Game* g = current();
    if (!g) return;
    if (m_settings.rumble) m_rumble.tap();
    if (m_settings.recentsTab) {
        startRemember(Game(*g));
        m_startAt = 1;
        m_startPos = 1.f;
    }
    play();
}

// The chosen bubble ends its row.
bool CardsActivity::startRowEnd() {
    const auto& list = pageGames(m_page);
    if (list.empty()) return true;
    const int at = m_sels[m_page], slot = at % perScreen();
    return slot == rowStart(rowOf(slot)) + rowLength(rowOf(slot)) - 1 || at == static_cast<int>(list.size()) - 1;
}

// ---------------------------------------------------------------- pictures

// What's on screen is asked for first: the start screens' art, then this
// screenful of bubbles and the ones above and below. Nothing is cancelled.
void CardsActivity::startWantArt() {
    std::vector<Job> jobs;
    auto add = [&](const Game& g, int what) {
        Art& a = m_art[g.id];
        a.lastAccess = ++m_artAccess;
        const bool have = what == kBackground ? static_cast<bool>(a.bg) : static_cast<bool>(a.card);
        bool& asked = what == kBackground ? a.bgAsked : a.cardAsked;
        if (have || asked || m_time < a.retryAt) return;
        asked = true;
        jobs.push_back({g, what, m_artGen});
    };
    if (m_startAt > 0) {
        const std::vector<std::string> list = startList();
        for (int d : {0, 1, -1}) {
            const int i = m_startAt - 1 + d;
            int page = 0, index = 0;
            if (i < 0 || i >= static_cast<int>(list.size()) || !startFind(list[(size_t)i], page, index)) continue;
            if (m_settings.startArt) add(pageGames(page)[(size_t)index], kBackground);
            add(pageGames(page)[(size_t)index], kCard);
        }
    }
    const auto& page = games();
    const int count = static_cast<int>(page.size());
    const int screen = count ? std::clamp(sel(), 0, count - 1) / perScreen() : 0;
    for (int d : {0, 1, -1}) {
        const int first = (screen + d) * perScreen();
        for (int i = std::max(0, first); i < std::min(count, first + perScreen()); ++i) add(page[(size_t)i], kCard);
    }
    if (jobs.empty()) return;
    {
        std::lock_guard<std::mutex> lk(m_mu);
        for (auto it = jobs.rbegin(); it != jobs.rend(); ++it) m_jobs.push_front(std::move(*it));
        while (m_jobs.size() > 80) {
            const auto& job = m_jobs.back();
            auto& a = m_art[job.game.id];
            (job.what == kBackground ? a.bgAsked : job.what == kIcon ? a.iconAsked : a.cardAsked) = false;
            m_jobs.pop_back();
        }
    }
    m_cv.notify_all();
}

// The rest of every page's pictures, a few at a time while there's room, so a
// page or a category shows at once.
void CardsActivity::preloadArt() {
    if (app().gpu().imageMemoryUsed() + (10ull << 20) >= kArtworkBudget) return;
    size_t queued = 0;
    {
        std::lock_guard<std::mutex> lk(m_mu);
        queued = m_jobs.size();
    }
    if (queued >= 3) return;
    std::vector<Job> jobs;
    for (int n = -1; n < pageCount() && jobs.size() < 4; ++n) {
        const int p = n < 0 ? m_page : n;
        for (const Game& g : pageGames(p)) {
            Art& a = m_art[g.id];
            // (one with no picture to be had waits a good while: not asked over and over)
            if (a.card || a.cardAsked || (a.retryAt > 0.f && m_time < a.retryAt + 120.f)) continue;
            a.cardAsked = true;
            a.lastAccess = ++m_artAccess;
            jobs.push_back({g, kCard, m_artGen});
            if (jobs.size() >= 4) break;
        }
    }
    if (jobs.empty()) return;
    {
        std::lock_guard<std::mutex> lk(m_mu);
        for (Job& j : jobs) m_jobs.push_back(std::move(j));
    }
    m_cv.notify_all();
}

// The game's own Start button picture, read off the screen's thread.
const nxui::Texture* CardsActivity::startPicture(std::uint64_t id) {
    if (m_startPicJob.valid() && m_startPicJob.wait_for(std::chrono::seconds(0)) == std::future_status::ready) {
        const Pixels px = m_startPicJob.get();
        auto tex = std::make_unique<nxui::Texture>();
        if (px.rgba.empty() || !tex->loadFromPixels(app().gpu(), app().renderer(), px.rgba.data(), px.w, px.h)) tex.reset();
        m_startPics[m_startPicFor] = std::move(tex);
    }
    const auto it = m_startPics.find(id);
    if (it != m_startPics.end()) return it->second && it->second->valid() ? it->second.get() : nullptr;
    if (!m_startPicJob.valid()) {
        m_startPicFor = id;
        const std::string path = startArtPath(id);
        m_startPicJob = std::async(std::launch::async, [path]() {
            offScreenCore();
            std::error_code ec;
            Pixels px;
            if (std::filesystem::exists(path, ec)) px = readPicture(path, 420);
            return px;
        });
    }
    return nullptr;
}

// ---------------------------------------------------------------- drawing

// HOME's sign that there are recent games: dots along the bottom, or an arrow at the right.
void CardsActivity::drawRecentHint(nxui::Renderer& r, float a) {
    const int count = m_settings.recentsTab ? static_cast<int>(startList().size()) : 0;
    if (!count || a <= 0.001f) return;
    if (m_settings.recentsHint == 0) drawRecentDots(r, 692.f, count, 0, a);
    if (m_settings.recentsHint != 1) return;
    const float bob = m_settings.motion ? 4.f * std::sin(m_decoTime * 3.f) : 0.f;
    const float x = 1234.f + bob, y = 394.f;
    r.drawTriangle({x + 4.f, y - 26.f + 4.f}, {x + 30.f, y + 4.f}, {x + 4.f, y + 26.f + 4.f}, nxui::Color(0.f, 0.05f, 0.15f, 0.3f * a));
    r.drawTriangle({x, y - 26.f}, {x + 26.f, y}, {x, y}, nxui::Color(1.f, 1.f, 1.f, 0.95f * a));
    r.drawTriangle({x, y}, {x + 26.f, y}, {x, y + 26.f}, nxui::Color(0.72f, 0.82f, 0.92f, 0.95f * a));
}

// The home icon and a dot for each start screen, the one you're on a white bubble.
void CardsActivity::drawRecentDots(nxui::Renderer& r, float cy, int count, int at, float a) {
    if (count <= 0 || a <= 0.001f) return;
    const float first = 640.f - kDotStep * static_cast<float>(count) * 0.5f;
    const nxui::Rect pill{first - 22.f, cy - 13.f, kDotStep * static_cast<float>(count) + 44.f, 26.f};
    smokePill(r, pill, a);
    for (int i = 0; i <= count; ++i) {
        const float x = first + kDotStep * static_cast<float>(i);
        const bool on = i == at;
        if (on) r.drawCircle({x, cy}, 11.f, nxui::Color(1.f, 1.f, 1.f, 0.95f * a), 28);
        const nxui::Color ink = on ? nxui::Color(0.08f, 0.3f, 0.52f, a) : nxui::Color(0.85f, 0.92f, 1.f, 0.85f * a);
        if (i == 0) icon(r, "home", x, cy, on ? 16.f : 18.f, ink);
        else r.drawCircle({x, cy}, on ? 4.f : 5.f, ink, 16);
    }
}

void CardsActivity::drawStartPage(nxui::Renderer& r, const Game& g, float x0, const PebblePeel& peel) {
    const auto art = m_art.find(g.id);
    const Art* have = art != m_art.end() ? &art->second : nullptr;
    // A game's wide picture fills the page; an app's small icon washed over it looked empty.
    const bool wide = have && have->bg && have->bg->valid() && have->bg->width() >= 320;
    const nxui::Texture* art_ = wide && m_settings.startArt ? have->bg.get() : nullptr;
    const bool suede = !m_settings.startArt;
    const nxui::Texture* back = suede ? m_suede.get() : art_;
    auto fitted = fitOf(g.id, true);
    if (!m_settings.startArt) fitted = {1.f, 0.f, 0.f};
    nxui::Rect rect = kStartPage;
    rect.x += x0;
    const float q = clamp01(peel.q);
    const float breathe = m_settings.motion && !peel.drag ? std::sin(m_decoTime * 2.f) * 5.f * (1.f - clamp01(q * 8.f)) : 0.f;
    nxui::Color seed = have && have->seed.a > 0.f ? have->seed : nxui::Color(0.1f, 0.4f, 0.75f, 1.f);
    if (q < 0.7f) r.drawRoundedRect({rect.x, rect.y + 9.f, rect.width, rect.height},
                                    nxui::Color(0.f, 0.05f, 0.12f, 0.32f * (1.f - q / 0.7f)), kStartRadius);
    PeelFace face{rect, kStartRadius, back, fitted.zoom, fitted.x, fitted.y};
    face.tone = nxui::Color(seed.r * 0.72f + 0.04f, seed.g * 0.72f + 0.06f, seed.b * 0.72f + 0.12f, 1.f);
    face.paper = nxui::Color(0.45f + 0.45f * seed.r, 0.48f + 0.45f * seed.g, 0.55f + 0.45f * seed.b, 1.f);
    if (suede) { // dyed, its underside paler, as split leather is
        const nxui::Color dye = suedeDye(seed);
        face.dye = face.tone = dye;
        face.paper = nxui::Color(0.35f + 0.55f * dye.r, 0.33f + 0.55f * dye.g, 0.3f + 0.55f * dye.b, 1.f);
    }
    drawPeeled(r, face, peel, breathe, [&]() {
        const float a = 1.f - smoothstep(0.03f, 0.22f, q); // printed on the page: gone as it lifts
        if (a <= 0.01f) return;
        auto at = [&](nxui::Rect b) {
            b.x += x0;
            return b;
        };
        if (!back) { // soft waves of light, and drifting specks
            const float t = m_settings.motion ? m_decoTime : 0.f;
            for (int wave = 0; wave < 3; ++wave) {
                const float base = 480.f + 62.f * static_cast<float>(wave);
                auto height = [&](int i) {
                    return base + 34.f * std::sin(i * 0.33f + t * (0.55f + 0.2f * wave) + wave * 2.1f);
                };
                constexpr int kParts = 24;
                const float step = (kStartPage.width - 2.f) / kParts, left = rect.x + 1.f, floor = rect.y + rect.height - 2.f;
                for (int i = 0; i < kParts; ++i) {
                    const nxui::Color crest(0.8f, 0.95f, 1.f, (0.2f - 0.04f * wave) * a), foot(0.8f, 0.95f, 1.f, 0.f);
                    const nxui::Vec2 p0{left + step * i, height(i)}, p1{left + step * (i + 1), height(i + 1)};
                    const nxui::Vec2 none[3] = {{0.f, 0.f}, {0.f, 0.f}, {0.f, 0.f}};
                    const nxui::Vec2 one[3] = {p0, p1, {p1.x, std::min(floor, p1.y + 90.f)}};
                    const nxui::Vec2 two[3] = {p0, {p1.x, std::min(floor, p1.y + 90.f)}, {p0.x, std::min(floor, p0.y + 90.f)}};
                    const nxui::Color c1[3] = {crest, crest, foot}, c2[3] = {crest, foot, foot};
                    r.drawTriangleEx(nullptr, one, none, c1);
                    r.drawTriangleEx(nullptr, two, none, c2);
                }
            }
            for (int i = 0; i < 18; ++i) {
                const float sx = pebbleSeed(i, 1.3f), sy = pebbleSeed(i, 2.7f);
                r.drawCircle({rect.x + 40.f + sx * 1040.f + 8.f * std::sin(t * 0.7f + i), 440.f + sy * 230.f},
                             2.f + 3.f * pebbleSeed(i, 4.1f), nxui::Color(1.f, 1.f, 1.f, 0.18f * a), 10);
            }
        }
        // The game's name, top left, on a shade that keeps it readable.
        r.drawGradientRect({rect.x + 2.f, rect.y + 2.f, 700.f, 70.f}, nxui::Color(0.f, 0.f, 0.f, 0.32f * a),
                           nxui::Color(0.f, 0.f, 0.f, 0.f));
        const std::string name = fit(m_fTitle, g.name, 470.f);
        textMid(r, m_fTitle, name, rect.x + 23.f, rect.y + 32.f, nxui::Color(0.f, 0.f, 0.f, 0.55f * a));
        textMid(r, m_fTitle, name, rect.x + 22.f, rect.y + 30.f, nxui::Color(0.93f, 0.96f, 1.f, a));

        // The one button on top: the game's options, hanging from the page's edge.
        const nxui::Rect gear = at(kStartGear);
        r.drawRoundedRect({gear.x + 2.f, gear.y + 6.f, gear.width, gear.height}, nxui::Color(0.f, 0.05f, 0.1f, 0.3f * a), 10.f);
        r.drawRoundedRect(gear, nxui::Color(0.93f, 0.95f, 0.98f, a), 10.f);
        r.drawRect({gear.x, gear.y, gear.width, 12.f}, nxui::Color(0.98f, 0.99f, 1.f, a));
        r.drawRect({gear.x + 2.f, gear.y + gear.height * 0.56f, gear.width - 4.f, gear.height * 0.34f},
                   nxui::Color(0.6f, 0.68f, 0.78f, 0.22f * a));
        icon(r, "gear", gear.x + gear.width * 0.5f, gear.y + gear.height * 0.5f, 40.f, nxui::Color(0.05f, 0.45f, 0.85f, a));

        // Start: a silver frame round the picture, lit blue.
        const nxui::Rect card = at(kStartCard);
        const float pulse = m_settings.motion ? 0.5f + 0.5f * std::sin(m_decoTime * 3.4f) : 0.5f;
        r.drawRoundedRect({card.x, card.y + 9.f, card.width, card.height}, nxui::Color(0.f, 0.03f, 0.1f, 0.4f * a), 16.f);
        r.drawRoundedRect(card, nxui::Color(0.83f, 0.86f, 0.9f, a), 16.f);
        r.drawRoundedRect({card.x + 2.f, card.y + 1.f, card.width - 4.f, card.height * 0.45f}, nxui::Color(1.f, 1.f, 1.f, 0.55f * a), 14.f);
        const nxui::Rect inner{card.x + 8.f, card.y + 8.f, card.width - 16.f, card.height - 16.f};
        r.drawRoundedRect(inner, nxui::Color(0.08f, 0.16f, 0.24f, a), 9.f);
        const nxui::Texture* tex = startPicture(g.id);
        // The game's title picture (+ > Title picture), whole, rather than its pebble's photo.
        const nxui::Texture* title = !tex && have && have->iconKind == ArtKind::Title && have->icon && have->icon->valid()
                                         ? have->icon.get() : nullptr;
        if (title) {
            if (art_) drawCover(r, art_, inner, 9.f, nxui::Color(0.5f, 0.56f, 0.66f, a), 0.f, 0.f);
            else r.drawRoundedRect(inner, nxui::Color(seed.r * 0.55f, seed.g * 0.55f, seed.b * 0.55f + 0.08f, a), 9.f);
            const float roomW = inner.width - 36.f, roomH = 150.f;
            const float s = std::min(roomW / title->width(), roomH / title->height());
            const float tw = title->width() * s, th = title->height() * s;
            const nxui::Rect box{inner.x + (inner.width - tw) * 0.5f, inner.y + 8.f + (roomH - th) * 0.5f, tw, th};
            r.drawTexture(title, {box.x + 2.f, box.y + 4.f, box.width, box.height}, nxui::Color(0.f, 0.f, 0.f, 0.45f * a));
            r.drawTexture(title, box, kWhite.withAlpha(a));
        }
        if (!title) {
            float trim = 0.f;
            bool fill = tex != nullptr;
            if (!tex && art_) {
                tex = art_;
                fill = true;
            }
            if (!tex && have && have->card && have->card->valid()) {
                tex = have->card.get();
                trim = have->kind == ArtKind::Box ? 0.125f : 0.f;
            }
            if (!tex) {
                const auto th = m_thumbs.find(g.id);
                if (th != m_thumbs.end() && th->second.tex && th->second.tex->valid()) tex = th->second.tex.get();
            }
            if (tex && fill) drawCover(r, tex, inner, 9.f, kWhite.withAlpha(a), trim, 0.f);
            else if (tex) drawCover(r, tex, {inner.x + (inner.width - inner.height) * 0.5f, inner.y, inner.height, inner.height}, 9.f,
                                    kWhite.withAlpha(a), trim, 0.f);
        }
        for (int ring = 0; ring < 3; ++ring) {
            const float in = 8.f - 1.5f * static_cast<float>(ring), more = 2.f * static_cast<float>(ring);
            r.drawRoundedRectOutline({card.x + in, card.y + in, card.width - in * 2.f, card.height - in * 2.f},
                                     nxui::Color(0.3f, 0.85f, 1.f, (0.85f - 0.28f * ring) * (0.6f + 0.4f * pulse) * a),
                                     10.f + more, 2.5f);
        }

        const nxui::Rect go = at(kStartButton);
        r.drawRoundedRect({go.x, go.y + 3.f, go.width, go.height}, nxui::Color(0.f, 0.05f, 0.15f, 0.4f * a), 19.f);
        r.drawRoundedRect(go, nxui::Color(0.02f, 0.52f, 0.92f, a), 19.f);
        r.drawRoundedRect({go.x + 10.f, go.y + 2.f, go.width - 20.f, 15.f}, nxui::Color(0.6f, 0.9f, 1.f, 0.55f * a), 7.5f);
        const std::string label = tr(isRunning(g.id) ? "Continue" : "Start");
        textMid(r, m_fLabel, label, go.x + (go.width - measured(m_fLabel, label).x) * 0.5f, go.y + go.height * 0.5f,
                nxui::Color(1.f, 1.f, 1.f, a));
    });
    if (q < 0.02f) r.drawRoundedRectOutline(rect, nxui::Color(1.f, 1.f, 1.f, 0.22f), kStartRadius, 1.5f);
}

// Over HOME's wallpaper: the screens side by side, turned in depth as they pass;
// opening, the pebble flips up and away while its page grows out of the middle.
void CardsActivity::drawStartScreens(nxui::Renderer& r) {
    const std::vector<std::string> list = startList();
    const int count = static_cast<int>(list.size());
    const float since = m_time - m_openAt;
    const bool opening = since < kOpenFor && m_startAt > 0 && m_startAt <= count;
    const float u = opening ? clamp01(since / kOpenFor) : 1.f;

    for (int i = 1; i <= count; ++i) {
        const float away = static_cast<float>(i) - m_startPos;
        if (opening ? i != m_startAt : std::abs(away) >= 1.05f) continue;
        int page = 0, index = 0;
        if (!startFind(list[(size_t)i - 1], page, index)) continue;
        const float d = std::clamp(away, -1.f, 1.f), far = std::abs(d);
        if (opening) {
            const float grow = easeOut((u - 0.16f) / 0.84f);
            if (grow <= 0.001f) continue;
            r.setWarp({640.f, 370.f}, 0.1f + 0.9f * grow, {0.f, 0.f}, 0.f);
        } else if (far > 0.001f) {
            r.setWarp({640.f, 381.f}, 1.f - 0.1f * far, {away * kPageStep, 0.f}, 0.13f * d);
        }
        PebblePeel still;
        still.pull = still.rest = kStartRest;
        drawStartPage(r, pageGames(page)[(size_t)index], 0.f, i == m_startAt ? m_startPeel : still);
        r.clearWarp();
    }

    if (opening) { // the pebble: up to the right, flipping, then through
        int page = 0, index = 0;
        if (startFind(list[(size_t)m_startAt - 1], page, index)) {
            const float go = easeOut(u), spin = std::cos(6.2831853f * 1.25f * easeInOut(u));
            const nxui::Vec2 from{m_openFrom.x + m_openFrom.width * 0.5f, m_openFrom.y + m_openFrom.height * 0.5f};
            const nxui::Vec2 mid{from.x + (930.f - from.x) * go, from.y + (190.f - from.y) * go - 60.f * std::sin(3.14159f * go)};
            const float radius = m_openFrom.width * 0.5f + 90.f * go;
            drawOrb(r, pageGames(page)[(size_t)index], mid, radius * (0.1f + 0.9f * std::abs(spin)), radius,
                    {0.4f * std::sin(6.2831853f * u), 0.f}, 1.f, 1.f - smoothstep(0.55f, 0.95f, u));
        }
    }

    // Silver arrows at the sides.
    const float bob = m_settings.motion ? 3.f * std::sin(m_decoTime * 3.f) : 0.f;
    const float shown = smoothstep(0.55f, 1.f, u) * clamp01(m_startPos);
    auto arrow = [&](float tip, float dir) {
        r.drawTriangle({tip, 395.f}, {tip + dir * 28.f, 373.f}, {tip + dir * 28.f, 395.f}, nxui::Color(1.f, 1.f, 1.f, 0.95f * shown));
        r.drawTriangle({tip, 395.f}, {tip + dir * 28.f, 395.f}, {tip + dir * 28.f, 417.f}, nxui::Color(0.66f, 0.78f, 0.9f, 0.95f * shown));
    };
    arrow(22.f - bob, 1.f);
    if (m_startAt < count) arrow(1258.f + bob, -1.f);

    // The bar.
    const float bar = clamp01(opening ? u * 3.f : m_startPos * 1.6f);
    if (classicBar()) {
        drawClassicBar(r, bar, m_settings.recentsTab ? count : 0, m_startAt);
        return;
    }
    // Pebble's: the time far left, the battery far right, its nub towards the number.
    const bool black = m_settings.startBarBlack;
    if (black) {
        r.drawGradientRect({0.f, 0.f, 1280.f, 44.f}, nxui::Color(0.08f, 0.09f, 0.11f, 0.97f * bar), nxui::Color(0.f, 0.f, 0.f, 0.97f * bar));
        r.drawRect({0.f, 44.f, 1280.f, 1.f}, nxui::Color(0.6f, 0.75f, 1.f, 0.28f * bar));
    }
    const nxui::Color white(1.f, 1.f, 1.f, bar), ink(0.f, 0.02f, 0.08f, 0.45f * bar);
    // Without the bar everything keeps a dark rim, readable on any picture.
    static const nxui::Vec2 kRim[8] = {{-2.f, 0.f}, {2.f, 0.f}, {0.f, -2.f}, {0.f, 2.f},
                                       {-1.5f, -1.5f}, {1.5f, -1.5f}, {-1.5f, 1.5f}, {1.5f, 1.5f}};
    auto say_ = [&](const std::string& text, float x) {
        if (!black)
            for (const nxui::Vec2& o : kRim) textMid(r, m_fPill, text, x + o.x, 22.f + o.y, ink);
        textMid(r, m_fPill, text, x, 22.f, white);
    };
    if (m_settings.recentsTab) drawRecentDots(r, 22.f, count, m_startAt, bar); // (on their own dark capsule)
    else {
        if (!black)
            for (const nxui::Vec2& o : kRim) icon(r, "home", 640.f + o.x, 22.f + o.y, 24.f, ink);
        icon(r, "home", 640.f, 22.f, 24.f, white);
    }
    say_(m_clock, 24.f);
    const nxui::Rect cell{1222.f, 13.f, 34.f, 18.f};
    const int level = m_battery.empty() ? 0 : std::clamp(std::atoi(m_battery.c_str()), 0, 100);
    const float nubX = cell.x - 4.f;
    if (!black) {
        r.drawRoundedRect({nubX - 2.f, cell.y - 3.f, cell.width + 9.f, cell.height + 6.f}, ink, 6.f);
    }
    r.drawRoundedRectOutline(cell, white, 4.f, 2.f);
    r.drawRect({nubX, cell.y + 5.f, 3.f, 8.f}, white);
    const float fill = (cell.width - 6.f) * static_cast<float>(level) / 100.f;
    const nxui::Color charge = level <= 15 && !m_charging ? nxui::Color(1.f, 0.3f, 0.3f, bar) : nxui::Color(0.3f, 0.9f, 0.45f, bar);
    if (fill > 0.5f) r.drawRect({cell.x + cell.width - 3.f - fill, cell.y + 3.f, fill, cell.height - 6.f}, charge);
    if (m_charging)
        switchu::battery_drawing::drawLightningBolt(r, {cell.x + 9.f, cell.y + 1.f, 16.f, 16.f}, white, ink, 1.f);
    if (m_settings.batteryPct) say_(m_battery, nubX - 12.f - measured(m_fPill, m_battery).x);
}
