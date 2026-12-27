// Pebble's start screens. A game opens to a page of its own first: its picture,
// one gear for its options, and Start. With the Recents Tab those pages wait to
// the right of HOME (home and dots along the top) until their corner is peeled
// away. Included from PebbleHome.inc, after PebbleLock.inc.

namespace {
const nxui::Rect kStartPage{74.f, 80.f, 1132.f, 620.f};
constexpr float kStartRadius = 22.f;
const nxui::Rect kStartGear{606.f, 94.f, 68.f, 64.f};
const nxui::Rect kStartCard{446.f, 230.f, 388.f, 236.f};
const nxui::Rect kStartArt{569.f, 246.f, 142.f, 142.f};
const nxui::Rect kStartButton{545.f, 402.f, 190.f, 48.f};
constexpr size_t kRecentsKept = 10;
constexpr float kDotStep = 26.f;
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
    m_screen = index / kPebbleScreen;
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
    m_screen = games().empty() ? 0 : sel() / kPebbleScreen;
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
    peelReset(m_startPeel, kStartPage, false);
    m_startAsk = m_startClose = false;
    if (!m_settings.motion) m_startPos = static_cast<float>(to);
    if (to) startFocus();
    else startHomeAgain();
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
    peelReset(m_startPeel, kStartPage, false);
    if (!m_startAt) {
        m_startPos = 0.f;
        startHomeAgain();
    } else { // it slides in from the side it was waiting on
        m_startPos = static_cast<float>(m_startAt) + (was > count ? 1.f : -1.f);
        if (!m_settings.motion) m_startPos = static_cast<float>(m_startAt);
        startFocus();
    }
    wantArt();
}

// The page is off. A game that's still running is asked about first.
void CardsActivity::startPeeled() {
    const std::vector<std::string> list = startList();
    if (m_startAt < 1 || m_startAt > static_cast<int>(list.size())) return;
    const std::string key = list[(size_t)m_startAt - 1];
    const Game* g = current();
    if (g && isRunning(g->id)) {
        m_startAsk = true;
        m_startClose = false;
        openMenu(trf("Close {game}?", {g->name}), {
            action("Close it", [this, name = g->name]() {
                m_startClose = true;
#ifdef SWITCHU_MENU
                m_launcher.terminateApplication();
#endif
                say(trf("Closing {game}...", {name}));
            }, true),
            action("Cancel", [] {}),
        });
        return;
    }
    startForget(key);
}

// Every frame: the glide, and the corner.
void CardsActivity::updateStartScreens(float dt) {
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
        peelReset(m_startPeel, kStartPage, false);
        if (!m_startAt) startHomeAgain();
    }
    const float target = static_cast<float>(m_startAt);
    if (!m_settings.motion) m_startPos = target;
    else m_startPos += (target - m_startPos) * std::min(1.f, dt * 11.f);
    if (std::abs(target - m_startPos) < 0.001f) m_startPos = target;
    if (!m_startAt) return;
    if (!m_leaving && !m_locked) startFocus();
    peelSettle(m_startPeel, kStartPage, dt, m_settings.motion);
    if (m_startAsk) {
        if (!m_menu.empty()) return;
        m_startAsk = false;
        if (m_startClose) {
            const std::vector<std::string> list = startList();
            startForget(list[(size_t)m_startAt - 1]);
        } else {
            m_startPeel.open = false; // the page back down
        }
        return;
    }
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
    if (peelFinger(m_startPeel, kStartPage, in, dt, atCorner)) m_audio.play("activation");
    if (in.touchUp() && !m_startPeel.drag && !m_startPeel.open) {
        const float x = in.touchX(), y = in.touchY(), dx = in.touchDeltaX(), dy = in.touchDeltaY();
        if (std::abs(dx) > 120.f && std::abs(dx) > 1.5f * std::abs(dy)) {
            goStart(m_startAt + (dx < 0.f ? 1 : -1));
            return;
        }
        if (std::abs(dx) < 24.f && std::abs(dy) < 24.f) {
            const float first = 640.f - kDotStep * static_cast<float>(count) * 0.5f; // the home icon
            if (y < 70.f) {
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
    if (in.isDown(B::L)) openDiscord();
    if (in.isDown(B::R)) openQuick();
}

// A on a bubble.
void CardsActivity::pebblePress() {
    const Game* g = current();
    if (!g) return;
    if (!g->action.empty()) { // (CardsNX's own cards open straight away)
        play();
        return;
    }
    startRemember(Game(*g));
    if (!m_settings.startScreen) {
        play();
        return;
    }
    m_startAt = 0; // (from HOME, or HOME again on its way back)
    goStart(1);
}

// Start: it's the newest again, then it opens.
void CardsActivity::startLaunch() {
    const Game* g = current();
    if (!g) return;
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
    const int at = m_sels[m_page], slot = at % kPebbleScreen;
    return slot == 4 || slot == 8 || slot == 13 || at == static_cast<int>(list.size()) - 1;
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
            add(pageGames(page)[(size_t)index], kBackground);
            add(pageGames(page)[(size_t)index], kCard);
        }
    }
    const auto& page = games();
    const int count = static_cast<int>(page.size());
    const int screen = count ? std::clamp(sel(), 0, count - 1) / kPebbleScreen : 0;
    for (int d : {0, 1, -1}) {
        const int first = (screen + d) * kPebbleScreen;
        for (int i = std::max(0, first); i < std::min(count, first + kPebbleScreen); ++i) add(page[(size_t)i], kCard);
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
    const nxui::Texture* back = have && have->bg && have->bg->valid() ? have->bg.get() : nullptr;
    const auto fitted = fitOf(g.id, true);
    nxui::Rect rect = kStartPage;
    rect.x += x0;
    const float q = clamp01(peel.q);
    const float breathe = m_settings.motion && !peel.drag ? std::sin(m_decoTime * 2.f) * 6.f * (1.f - clamp01(q * 8.f)) : 0.f;
    if (q < 0.7f) r.drawRoundedRect({rect.x, rect.y + 8.f, rect.width, rect.height},
                                    nxui::Color(0.f, 0.05f, 0.12f, 0.3f * (1.f - q / 0.7f)), kStartRadius);
    drawPeeled(r, {rect, kStartRadius, back, fitted.zoom, fitted.x, fitted.y}, peel, breathe, [&]() {
        const float a = 1.f - smoothstep(0.03f, 0.22f, q); // printed on the page: gone as it lifts
        if (a <= 0.01f) return;
        auto at = [&](nxui::Rect b) {
            b.x += x0;
            return b;
        };
        // The one button on top: the game's options.
        const nxui::Rect gear = at(kStartGear);
        r.drawRoundedRect({gear.x, gear.y + 5.f, gear.width, gear.height}, nxui::Color(0.f, 0.05f, 0.1f, 0.3f * a), 12.f);
        r.drawRoundedRect(gear, nxui::Color(0.95f, 0.97f, 0.99f, a), 12.f);
        r.drawRoundedRect({gear.x + 4.f, gear.y + 3.f, gear.width - 8.f, gear.height * 0.42f}, nxui::Color(1.f, 1.f, 1.f, 0.8f * a), 9.f);
        r.drawRoundedRectOutline(gear, nxui::Color(0.55f, 0.66f, 0.76f, 0.8f * a), 12.f, 1.5f);
        icon(r, "gear", gear.x + gear.width * 0.5f, gear.y + gear.height * 0.5f, 38.f, nxui::Color(0.05f, 0.45f, 0.82f, a));

        const nxui::Rect card = at(kStartCard);
        r.drawRoundedRect({card.x, card.y + 7.f, card.width, card.height}, nxui::Color(0.f, 0.03f, 0.08f, 0.34f * a), 20.f);
        r.drawRoundedRect({card.x - 5.f, card.y - 5.f, card.width + 10.f, card.height + 10.f},
                          nxui::Color(0.86f, 0.9f, 0.94f, a), 24.f);
        r.drawRoundedRect(card, nxui::Color(0.12f, 0.14f, 0.17f, a), 20.f);

        const nxui::Rect face = at(kStartArt);
        const nxui::Texture* tex = startPicture(g.id);
        float trim = 0.f;
        if (!tex && have && have->card && have->card->valid()) {
            tex = have->card.get();
            trim = have->kind == ArtKind::Box ? 0.125f : 0.f;
        }
        if (!tex) {
            const auto th = m_thumbs.find(g.id);
            if (th != m_thumbs.end() && th->second.tex && th->second.tex->valid()) tex = th->second.tex.get();
        }
        r.drawRoundedRect(face, nxui::Color(0.93f, 0.95f, 0.97f, a), 14.f);
        if (tex) drawCover(r, tex, face, 14.f, kWhite.withAlpha(a), trim, 0.f);

        const nxui::Rect go = at(kStartButton);
        r.drawRoundedRect(go, nxui::Color(0.02f, 0.38f, 0.83f, a), 24.f);
        r.drawRoundedRect({go.x + 8.f, go.y + 3.f, go.width - 16.f, 19.f}, nxui::Color(0.45f, 0.75f, 1.f, 0.55f * a), 9.5f);
        r.drawRoundedRectOutline(go, nxui::Color(0.75f, 0.9f, 1.f, 0.9f * a), 24.f, 2.f);
        const std::string label = tr(isRunning(g.id) ? "Continue" : "Start");
        textMid(r, m_fLabel, label, go.x + (go.width - measured(m_fLabel, label).x) * 0.5f, go.y + go.height * 0.5f,
                nxui::Color(1.f, 1.f, 1.f, a));

        const std::string name = fit(m_fTitle, g.name, 900.f);
        const float nx = x0 + 640.f - measured(m_fTitle, name).x * 0.5f;
        textMid(r, m_fTitle, name, nx + 1.f, 532.f + 2.f, nxui::Color(0.f, 0.05f, 0.1f, 0.65f * a));
        textMid(r, m_fTitle, name, nx, 532.f, nxui::Color(1.f, 1.f, 1.f, a));
    });
    if (q < 0.02f) r.drawRoundedRectOutline(rect, nxui::Color(1.f, 1.f, 1.f, 0.3f), kStartRadius, 1.5f);
}

// Over HOME: the screens come in from the right, one after another.
void CardsActivity::drawStartScreens(nxui::Renderer& r) {
    const std::vector<std::string> list = startList();
    const int count = static_cast<int>(list.size());
    const float x0 = 1280.f * (1.f - clamp01(m_startPos));
    if (const nxui::Texture* wall = wallFrame()) drawCover(r, wall, {x0, 0.f, 1280.f - x0, 720.f}, 0.f, kWhite);
    else if (x0 <= 0.5f) drawPebbleSky(r);
    else r.drawGradientRect({x0, 0.f, 1280.f - x0, 720.f}, nxui::Color(0.f, 0.07f, 0.36f, 1.f), nxui::Color(0.02f, 0.45f, 0.96f, 1.f));

    const float from = std::max(m_startPos, 1.f); // (the first one comes in with its backdrop)
    for (int i = 1; i <= count; ++i) {
        const float away = static_cast<float>(i) - from;
        if (std::abs(away) >= 0.999f) continue;
        int page = 0, index = 0;
        if (!startFind(list[(size_t)i - 1], page, index)) continue;
        PebblePeel flat;
        drawStartPage(r, pageGames(page)[(size_t)index], x0 + away * 1280.f, i == m_startAt ? m_startPeel : flat);
    }

    // The arrows at the sides.
    const nxui::Color white(1.f, 1.f, 1.f, 0.95f);
    r.drawTriangle({x0 + 24.f, 390.f}, {x0 + 50.f, 370.f}, {x0 + 50.f, 410.f}, white);
    if (m_startAt < count) r.drawTriangle({x0 + 1256.f, 390.f}, {x0 + 1230.f, 410.f}, {x0 + 1230.f, 370.f}, white);

    // The bar: home and dots in the middle, the time and battery on the right.
    r.drawRect({x0, 0.f, 1280.f - x0, 64.f}, nxui::Color(0.01f, 0.03f, 0.06f, 0.72f));
    r.drawRect({x0, 63.f, 1280.f - x0, 1.f}, nxui::Color(0.7f, 0.85f, 1.f, 0.3f));
    if (x0 > 0.5f) return;
    if (m_settings.recentsTab) drawRecentDots(r, 32.f, count, m_startAt, 1.f);
    else icon(r, "home", 640.f, 32.f, 24.f, white);
    const float cellX = 1202.f;
    const float wNow = measured(m_fBody, m_battery).x;
    switchu::battery_drawing::drawBattery(r, {cellX, 23.f, 34.f, 18.f}, m_battery.empty() ? -1 : std::atoi(m_battery.c_str()),
                                          m_charging, 1.f);
    textMid(r, m_fBody, m_battery, cellX - 12.f - wNow, 32.f, white);
    const float wClock = measured(m_fPill, m_clock).x;
    textMid(r, m_fPill, m_clock, cellX - 36.f - wNow - wClock, 32.f, white);
}
