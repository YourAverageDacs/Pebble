// Two more styles (Settings > Look > Style). Bubble: fourteen round bubbles a
// screen in rows of 5, 4 and 5, over blue water. Aero Glass: a row of glass
// tiles standing on a reflecting floor under an aurora. Included at the end of
// CardsActivity.cpp, after PebbleHome.inc.

namespace {
constexpr int kBubbleScreen = 14;
constexpr float kBubbleSize = 124.f;

// Where a bubble sits on its screen: rows of 5, 4, 5.
nxui::Vec2 bubbleSpot(int slot) {
    if (slot < 5) return {228.f + 206.f * static_cast<float>(slot), 237.f};
    if (slot < 9) return {331.f + 206.f * static_cast<float>(slot - 5), 394.f};
    return {228.f + 206.f * static_cast<float>(slot - 9), 550.f};
}

// A dark see-through capsule with a light rim.
void smokePill(nxui::Renderer& r, const nxui::Rect& b, float a) {
    const float radius = b.height * 0.5f;
    r.drawRoundedRect({b.x, b.y + 4.f, b.width, b.height}, nxui::Color(0.f, 0.05f, 0.1f, 0.22f * a), radius);
    r.drawRoundedRect(b, nxui::Color(0.06f, 0.16f, 0.26f, 0.5f * a), radius);
    r.drawRoundedRect({b.x + 14.f, b.y + 2.f, b.width - 28.f, b.height * 0.34f}, nxui::Color(1.f, 1.f, 1.f, 0.1f * a), b.height * 0.17f);
    r.drawRoundedRectOutline(b, nxui::Color(0.8f, 0.92f, 1.f, 0.35f * a), radius, 1.5f);
}

// The shine and shade that make a flat disc look like a ball of glass.
void glassBall(nxui::Renderer& r, const nxui::Rect& b, float a) {
    const float radius = std::min(b.width, b.height) * 0.5f;
    for (int i = 0; i < 4; ++i) {
        const float in = static_cast<float>(i) * 2.5f;
        r.drawRoundedRectOutline({b.x + in, b.y + in, b.width - in * 2.f, b.height - in * 2.f},
                                 nxui::Color(0.f, 0.08f, 0.16f, (0.2f - 0.045f * static_cast<float>(i)) * a), radius - in, 3.f);
    }
    for (int i = 0; i < 3; ++i) {
        const float w = b.width * (0.72f - 0.06f * static_cast<float>(i)), h = b.height * (0.38f - 0.06f * static_cast<float>(i));
        r.drawRoundedRect({b.x + (b.width - w) * 0.5f, b.y + b.height * 0.04f, w, h}, nxui::Color(1.f, 1.f, 1.f, 0.11f * a), h * 0.5f);
    }
    r.drawRoundedRectOutline(b, nxui::Color(1.f, 1.f, 1.f, 0.55f * a), radius, 1.5f);
}

void aeroTileFrame(nxui::Renderer& r, const nxui::Rect& b, float radius, float a) {
    r.drawRoundedRect({b.x, b.y + 8.f, b.width, b.height}, nxui::Color(0.f, 0.05f, 0.08f, 0.3f * a), radius);
    r.drawRoundedRect(b, nxui::Color(0.75f, 0.94f, 1.f, 0.42f * a), radius);
    r.drawRoundedRectOutline(b, nxui::Color(1.f, 1.f, 1.f, 0.9f * a), radius, 1.5f);
}
}

bool CardsActivity::bubble() const { return m_settings.style == 6 && !m_settings.gameStyle; }
bool CardsActivity::aero() const { return m_settings.style == 7 && !m_settings.gameStyle; }
bool CardsActivity::ownStyle() const { return pebble() || bubble() || aero(); }
int CardsActivity::bubbleLead() const { return m_page == kGames ? 2 : 0; } // Settings and Music come first

// ---------------------------------------------------------------- backgrounds

void CardsActivity::drawStyleSky(nxui::Renderer& r) {
    if (const nxui::Texture* wall = wallFrame()) { // your own picture or GIF
        drawCover(r, wall, {0.f, 0.f, 1280.f, 720.f}, 0.f, kWhite);
        return;
    }
    const float time = m_settings.motion && m_settings.bgMotion ? m_decoTime : 0.f;
    // A ribbon of light: short overlapping strokes along two summed waves.
    auto ribbon = [&](float base, float swing, float length, float shift, float thick, const nxui::Color& c) {
        auto at = [&](float x) {
            return base + swing * std::sin(x / length + shift) + swing * 0.45f * std::sin(x / (length * 0.47f) - shift * 1.3f);
        };
        for (float x = 0.f; x < 1280.f; x += 16.f) r.drawLine({x, at(x)}, {x + 16.f, at(x + 16.f)}, c, thick);
    };
    if (bubble()) {
        r.drawGradientRect({0.f, 0.f, 1280.f, 360.f}, nxui::Color(0.13f, 0.27f, 0.44f, 1.f), nxui::Color(0.08f, 0.49f, 0.69f, 1.f));
        r.drawGradientRect({0.f, 360.f, 1280.f, 360.f}, nxui::Color(0.08f, 0.49f, 0.69f, 1.f), nxui::Color(0.11f, 0.42f, 0.47f, 1.f));
        for (int i = 3; i >= 1; --i)
            ribbon(455.f, 38.f, 190.f, time * 0.35f, 14.f * static_cast<float>(i), nxui::Color(0.6f, 0.95f, 1.f, 0.07f));
        ribbon(455.f, 38.f, 190.f, time * 0.35f, 3.f, nxui::Color(0.92f, 1.f, 1.f, 0.7f));
        ribbon(492.f, 30.f, 150.f, 2.1f - time * 0.27f, 2.f, nxui::Color(0.8f, 0.97f, 1.f, 0.35f));
        for (int i = 0; i < 18; ++i) { // bubbles drifting up
            const float s = 6.f + static_cast<float>((i * 37) % 36);
            const float x = static_cast<float>((i * 263) % 1280);
            const float y = 760.f - std::fmod(static_cast<float>((i * 149) % 800) + time * (5.f + static_cast<float>(i % 5) * 2.f), 800.f);
            r.drawCircle({x, y}, s, nxui::Color(0.75f, 0.93f, 1.f, 0.07f), 40);
            r.drawRoundedRectOutline({x - s, y - s, s * 2.f, s * 2.f}, nxui::Color(0.85f, 0.97f, 1.f, 0.2f), s, 1.5f);
        }
        return;
    }
    r.drawGradientRect({0.f, 0.f, 1280.f, 500.f}, nxui::Color(0.02f, 0.09f, 0.19f, 1.f), nxui::Color(0.03f, 0.42f, 0.47f, 1.f));
    r.drawGradientRect({0.f, 500.f, 1280.f, 220.f}, nxui::Color(0.05f, 0.24f, 0.29f, 1.f), nxui::Color(0.01f, 0.07f, 0.11f, 1.f));
    for (int i = 4; i >= 1; --i) {
        ribbon(250.f, 66.f, 230.f, time * 0.22f, 26.f * static_cast<float>(i), nxui::Color(0.36f, 1.f, 0.66f, 0.035f));
        ribbon(330.f, 50.f, 170.f, 1.8f - time * 0.18f, 18.f * static_cast<float>(i), nxui::Color(0.3f, 0.75f, 1.f, 0.04f));
    }
    ribbon(250.f, 66.f, 230.f, time * 0.22f, 2.f, nxui::Color(0.82f, 1.f, 0.92f, 0.45f));
    for (int i = 0; i < 26; ++i) { // motes of light
        const float x = static_cast<float>((i * 211) % 1280);
        const float y = 500.f - std::fmod(static_cast<float>((i * 97) % 440) + time * (4.f + static_cast<float>(i % 4) * 2.f), 440.f);
        const float s = 1.5f + static_cast<float>(i % 3);
        r.drawCircle({x, y}, s * 3.f, nxui::Color(0.7f, 1.f, 0.9f, 0.07f), 16);
        r.drawCircle({x, y}, s, nxui::Color(0.92f, 1.f, 0.97f, 0.6f), 12);
    }
    r.drawRect({0.f, 500.f, 1280.f, 2.f}, nxui::Color(0.75f, 1.f, 0.95f, 0.45f)); // the floor's edge
}

// ---------------------------------------------------------------- where things sit

bool CardsActivity::styleRect(int index, nxui::Rect& card, float& chosen) {
    const float since = m_settings.motion ? std::max(0.f, m_time - m_pebblePageAt) : 2.f;
    const float ring = since < 1.3f ? std::exp(-3.2f * since) * clamp01((1.3f - since) * 4.f) : 0.f;
    const float travel = easeOut(clamp01(since / 0.45f));
    const float phase = 6.28318f * pebbleSeed(index, 3.7f);
    const float clock = m_settings.motion ? m_decoTime : 0.f;
    if (bubble()) {
        const int slot = index + bubbleLead(), picked = sel() + bubbleLead();
        const bool onSystem = m_zone == Zone::Top;
        const int screen = onSystem ? 0 : picked / kBubbleScreen;
        if (slot / kBubbleScreen != screen) return false;
        nxui::Vec2 mid = bubbleSpot(slot % kBubbleScreen);
        chosen = !onSystem && index == sel() ? 1.f : 0.f;
        // All travel together on a new screen, then each wobbles its own way.
        mid.x += (1.f - travel) * 320.f * static_cast<float>(m_pageDir);
        mid.x += 14.f * ring * std::sin(since * (11.f + 6.f * pebbleSeed(index, 5.1f)) + phase);
        mid.y += 18.f * ring * std::sin(since * (13.f + 5.f * pebbleSeed(index, 2.3f)) + phase * 1.7f);
        // At rest: a slow sway and a jelly-like squash.
        mid.x += 2.f * std::sin(clock * (0.9f + 0.5f * pebbleSeed(index, 6.1f)) + phase);
        mid.y += 3.5f * std::sin(clock * (1.4f + 0.7f * pebbleSeed(index, 2.9f)) + phase * 2.f);
        float squash = 0.018f * std::sin(clock * (2.1f + pebbleSeed(index, 4.9f)) + phase)
                       + 0.14f * ring * std::sin(since * (15.f + 5.f * pebbleSeed(index, 4.3f)) + phase);
        // The one just chosen jiggles.
        const float since2 = m_settings.motion ? std::max(0.f, m_time - m_chosenAt) : 2.f;
        if (chosen > 0.f && since2 < 1.f) squash += 0.13f * std::exp(-4.f * since2) * std::sin(since2 * 19.f);
        const float size = kBubbleSize * (chosen > 0.f ? 1.13f : 1.f);
        const float w = size * (1.f + squash), h = size * (1.f - squash);
        card = {mid.x - w * 0.5f, mid.y - h * 0.5f + 60.f * (1.f - easeOut(m_intro)), w, h};
        return true;
    }
    // Aero Glass: the chosen tile stands in the middle, the row slides under it.
    const float rel = static_cast<float>(index) - m_scroll;
    if (std::abs(rel) > 3.6f) return false;
    chosen = clamp01(1.f - std::abs(rel));
    const float size = 184.f + 76.f * easeOut(chosen);
    const float cx = 640.f + rel * 214.f + std::clamp(rel, -1.f, 1.f) * 44.f;
    // A new page: the tiles rise one after another and settle.
    const float late = clamp01((since - 0.05f * std::min(8.f, std::abs(rel) * 2.f)) / 0.4f);
    float bottom = 488.f + (1.f - easeOut(late)) * 150.f + 14.f * ring * std::sin(since * 12.f + phase);
    bottom += 2.5f * std::sin(clock * 1.3f + static_cast<float>(index)) * (1.f - chosen) + 60.f * (1.f - easeOut(m_intro));
    card = {cx - size * 0.5f, bottom - size, size, size};
    return true;
}

// ---------------------------------------------------------------- cards

void CardsActivity::drawStyleCards(nxui::Renderer& r) {
    auto& page = games();
    const float making = othersAlpha();
    const float a = easeOut(m_pageIn) * easeOut(m_intro) * making;
    auto artOf = [this](const Game& g, float& trim) -> const nxui::Texture* {
        auto it = m_art.find(g.id);
        if (it == m_art.end() || !it->second.card || !it->second.card->valid()) return nullptr;
        trim = it->second.kind == ArtKind::Box ? 0.125f : 0.f;
        return it->second.card.get();
    };
    auto nameIn = [&](const Game& g, const nxui::Rect& b) {
        const std::string name = fit(m_fBody, g.name, b.width - 22.f);
        textMid(r, m_fBody, name, b.x + (b.width - measured(m_fBody, name).x) * 0.5f, b.y + b.height * 0.5f, nxui::Color(1.f, 1.f, 1.f, a));
    };
    if (m_chosen != sel() || m_chosenPage != m_page) { // for the jiggle
        m_chosen = sel();
        m_chosenPage = m_page;
        m_chosenAt = m_time;
    }
    if (bubble()) {
        const int screen = m_zone == Zone::Top ? 0 : (sel() + bubbleLead()) / kBubbleScreen;
        if (screen != m_bubbleScreen || m_page != m_bubblePage) {
            if (m_page == m_bubblePage) { // another screenful: they float in again
                m_pageDir = screen > m_bubbleScreen ? 1 : -1;
                m_pebblePageAt = m_time;
            }
            m_bubbleScreen = screen;
            m_bubblePage = m_page;
        }
        if (screen == 0 && bubbleLead()) drawSystemBubbles(r, a);
    }
    // The chosen one is drawn last, over its neighbours.
    for (int pass = 0; pass < 2; ++pass)
        for (int i = 0; i < static_cast<int>(page.size()); ++i) {
            if ((i == sel()) != (pass == 1) || (m_leaving && i == m_leaveIndex)) continue;
            nxui::Rect b;
            float t = 0.f;
            if (!styleRect(i, b, t)) continue;
            float trim = 0.f;
            const nxui::Texture* tex = artOf(page[(size_t)i], trim);
            if (bubble()) {
                const float radius = std::min(b.width, b.height) * 0.5f;
                if (t > 0.01f)
                    for (int j = 4; j >= 1; --j) {
                        const float out = 4.f + 4.f * static_cast<float>(j);
                        r.drawRoundedRect({b.x - out, b.y - out, b.width + out * 2.f, b.height + out * 2.f},
                                          nxui::Color(0.35f, 0.82f, 1.f, 0.13f * t * a), radius + out);
                    }
                r.drawRoundedRect({b.x, b.y + 6.f, b.width, b.height}, nxui::Color(0.f, 0.08f, 0.14f, 0.3f * a), radius);
                const float rim = t > 0.01f ? 5.f : 2.f;
                r.drawRoundedRect({b.x - rim, b.y - rim, b.width + rim * 2.f, b.height + rim * 2.f},
                                  nxui::Color(1.f, 1.f, 1.f, (t > 0.01f ? 1.f : 0.6f) * a), radius + rim);
                r.drawRoundedRect(b, nxui::Color(0.1f, 0.42f, 0.56f, a), radius);
                if (tex) drawCover(r, tex, b, radius, kWhite.withAlpha(a), trim, 0.f);
                else nameIn(page[(size_t)i], b);
                glassBall(r, b, a);
                continue;
            }
            const float radius = b.width * 0.13f, edge = b.width * 0.045f;
            const nxui::Rect in{b.x + edge, b.y + edge, b.width - edge * 2.f, b.height - edge * 2.f};
            if (t > 0.01f)
                for (int j = 4; j >= 1; --j) {
                    const float out = 4.f * static_cast<float>(j);
                    r.drawRoundedRect({b.x - out, b.y - out, b.width + out * 2.f, b.height + out * 2.f},
                                      nxui::Color(0.42f, 1.f, 0.8f, 0.11f * t * a), radius + out);
                }
            // Its reflection on the floor, fading as it goes down.
            const float floor = 504.f + (488.f - (b.y + b.height));
            for (int s = 0; s < 8; ++s) {
                const float h = in.height * 0.045f;
                const nxui::Rect strip{in.x, floor + h * static_cast<float>(s), in.width, h};
                const float fade = 0.34f * (1.f - static_cast<float>(s) / 8.f) * a;
                if (tex) {
                    const float tw = static_cast<float>(tex->width()), th = static_cast<float>(tex->height());
                    const float side = std::min(tw, th * (1.f - trim * 2.f));
                    const float low = th * 0.5f + side * 0.5f;
                    r.drawTextureSub(tex, {(tw - side) * 0.5f, low - side * 0.045f * static_cast<float>(s), side, -side * 0.045f},
                                     strip, kWhite.withAlpha(fade));
                } else {
                    r.drawRect(strip, nxui::Color(0.6f, 0.9f, 1.f, fade * 0.5f));
                }
            }
            aeroTileFrame(r, b, radius, a);
            r.drawRoundedRect(in, nxui::Color(0.05f, 0.3f, 0.4f, a), radius * 0.75f);
            if (tex) drawCover(r, tex, in, radius * 0.75f, kWhite.withAlpha(a), trim, 0.f);
            else nameIn(page[(size_t)i], in);
            for (int s = 0; s < 3; ++s)
                r.drawRoundedRect({in.x + 2.f, in.y + 2.f, in.width - 4.f, in.height * (0.46f - 0.08f * static_cast<float>(s))},
                                  nxui::Color(1.f, 1.f, 1.f, 0.07f * a), radius * 0.7f);
        }
}

// Bubble's Settings and Music: two bubbles ahead of the games.
void CardsActivity::drawSystemBubbles(nxui::Renderer& r, float a) {
    const float since = m_settings.motion ? std::max(0.f, m_time - m_pebblePageAt) : 2.f;
    const float ring = since < 1.3f ? std::exp(-3.2f * since) * clamp01((1.3f - since) * 4.f) : 0.f;
    const float travel = easeOut(clamp01(since / 0.45f));
    for (int k = 0; k < 2; ++k) {
        const int which = k == 0 ? kTopGear : kTopMusic;
        const bool on = m_zone == Zone::Top && m_topSel == which;
        nxui::Vec2 mid = bubbleSpot(k);
        mid.x += (1.f - travel) * 320.f * static_cast<float>(m_pageDir) + 12.f * ring * std::sin(since * 14.f + static_cast<float>(k));
        const float clock = m_settings.motion ? m_decoTime : 0.f;
        mid.y += 16.f * ring * std::sin(since * 16.f + 2.f * static_cast<float>(k)) + 3.5f * std::sin(clock * 1.7f + 2.4f * static_cast<float>(k));
        const float squash = 0.018f * std::sin(clock * 2.4f + static_cast<float>(k) * 3.f);
        const float size = kBubbleSize * (on ? 1.13f : 1.f);
        const nxui::Rect b{mid.x - size * (1.f + squash) * 0.5f, mid.y - size * (1.f - squash) * 0.5f, size * (1.f + squash), size * (1.f - squash)};
        const float radius = std::min(b.width, b.height) * 0.5f;
        if (on)
            for (int j = 4; j >= 1; --j) {
                const float out = 4.f + 4.f * static_cast<float>(j);
                r.drawRoundedRect({b.x - out, b.y - out, b.width + out * 2.f, b.height + out * 2.f},
                                  nxui::Color(0.35f, 0.82f, 1.f, 0.13f * a), radius + out);
            }
        r.drawRoundedRect({b.x, b.y + 6.f, b.width, b.height}, nxui::Color(0.f, 0.08f, 0.14f, 0.3f * a), radius);
        const float rim = on ? 5.f : 2.f;
        r.drawRoundedRect({b.x - rim, b.y - rim, b.width + rim * 2.f, b.height + rim * 2.f}, nxui::Color(1.f, 1.f, 1.f, (on ? 1.f : 0.6f) * a), radius + rim);
        const nxui::Color white(1.f, 1.f, 1.f, a);
        r.drawRoundedRect(b, k == 0 ? nxui::Color(0.21f, 0.6f, 0.1f, a) : nxui::Color(0.13f, 0.4f, 0.82f, a), radius);
        if (k == 0) { // three sliders
            for (int s = 0; s < 3; ++s) {
                const float y = mid.y - 20.f + 20.f * static_cast<float>(s);
                r.drawRoundedRect({mid.x - 29.f, y - 2.5f, 58.f, 5.f}, white, 2.5f);
                r.drawCircle({mid.x + (s == 1 ? 12.f : -12.f), y}, 8.5f, white, 24);
            }
        } else {
            icon(r, "music", mid.x, mid.y, 62.f, white);
        }
        glassBall(r, b, a);
    }
}

// ---------------------------------------------------------------- what's chosen

std::string CardsActivity::playedLine(const Game& g) const {
    return g.playSeconds ? playTime(g.playSeconds) + " played" : std::string("Not played yet");
}

void CardsActivity::drawStylePanel(nxui::Renderer& r, float a) {
    if (a <= 0.01f) return;
    const Game* g = current();
    const nxui::Color white(1.f, 1.f, 1.f, a);
    if (bubble()) {
        std::string name, detail, gold;
        if (m_zone == Zone::Top) {
            name = m_topSel == kTopMusic ? "Music" : "Settings";
            detail = "CardsNX";
        } else if (g) {
            name = g->name;
            if (!g->path.empty() || !g->action.empty()) {
                detail = g->author;
            } else {
                char id[24];
                std::snprintf(id, sizeof(id), "%016llX", static_cast<unsigned long long>(g->id));
                detail = id;
            }
            if (!g->version.empty()) detail += (detail.empty() ? "" : "   ") + g->version;
            gold = isRunning(g->id) ? std::string("Running") : playedLine(*g);
        }
        if (!name.empty()) {
            const std::string title = fit(m_fTitle, name, 860.f);
            textMid(r, m_fTitle, title, 49.f, 113.f, nxui::Color(0.f, 0.05f, 0.1f, 0.5f * a));
            textMid(r, m_fTitle, title, 48.f, 111.f, white);
            const std::string small = fit(m_fBody, detail, 520.f);
            textMid(r, m_fBody, small, 48.f, 144.f, nxui::Color(0.75f, 0.83f, 0.9f, a));
            if (!gold.empty()) {
                const float x = 48.f + measured(m_fBody, small).x + 22.f;
                const nxui::Color yellow(1.f, 0.83f, 0.33f, a);
                r.drawCircle({x, 144.f}, 5.f, yellow, 20);
                textMid(r, m_fBody, gold, x + 12.f, 144.f, yellow);
            }
        }
        // Page dots, one a screenful.
        const int screens = (static_cast<int>(games().size()) + bubbleLead() + kBubbleScreen - 1) / kBubbleScreen;
        for (int i = 0; i < screens && screens > 1 && screens <= 20; ++i) {
            const bool on = i == m_bubbleScreen;
            const float y = 368.f - 11.f * static_cast<float>(screens) + 22.f * static_cast<float>(i);
            r.drawCircle({1250.f, y}, on ? 6.5f : 4.f, nxui::Color(1.f, 1.f, 1.f, (on ? 1.f : 0.45f) * a), 24);
        }
        // What the buttons do.
        const std::pair<const char*, const char*> hints[] = {{"A", "Open"}, {"X", "Options"}, {"+", "Exit"}};
        float width = 34.f;
        for (const auto& h : hints) width += 36.f + measured(m_fPill, tr(h.second)).x + 24.f;
        const nxui::Rect pill{1240.f - width, 656.f, width, 44.f};
        smokePill(r, pill, a);
        float x = pill.x + 17.f;
        for (const auto& h : hints) {
            r.drawCircle({x + 13.f, 678.f}, 13.f, white, 32);
            textMid(r, m_fPill, h.first, x + 13.f - measured(m_fPill, h.first).x * 0.45f, 678.f, nxui::Color(0.08f, 0.14f, 0.2f, a), 0.9f);
            textMid(r, m_fPill, h.second, x + 36.f, 678.f, white);
            x += 36.f + measured(m_fPill, tr(h.second)).x + 24.f;
        }
        return;
    }
    if (!g) return;
    // Aero Glass: a pane of glass over the chosen tile, and a small count below.
    const nxui::Rect pane{330.f, 98.f, 620.f, 96.f};
    r.drawRoundedRect({pane.x, pane.y + 8.f, pane.width, pane.height}, nxui::Color(0.f, 0.04f, 0.08f, 0.25f * a), 20.f);
    r.drawRoundedRect(pane, nxui::Color(0.55f, 0.85f, 0.95f, 0.24f * a), 20.f);
    r.drawRoundedRect({pane.x + 3.f, pane.y + 3.f, pane.width - 6.f, pane.height * 0.44f}, nxui::Color(1.f, 1.f, 1.f, 0.14f * a), 17.f);
    r.drawRoundedRectOutline(pane, nxui::Color(1.f, 1.f, 1.f, 0.6f * a), 20.f, 1.5f);
    const std::string name = fit(m_fTitle, g->name, 580.f);
    textMid(r, m_fTitle, name, 640.f - measured(m_fTitle, name).x * 0.5f, 129.f, white);
    std::string line = playedLine(*g);
    if (g->lastPlayed) line += "   |   " + lastPlayed(g->lastPlayed);
    line = fit(m_fBody, line, 580.f);
    textMid(r, m_fBody, line, 640.f - measured(m_fBody, line).x * 0.5f, 170.f, nxui::Color(0.82f, 1.f, 0.94f, a));
    const std::string count = std::to_string(sel() + 1) + " / " + std::to_string(games().size());
    const float w = measured(m_fPill, count).x + 40.f;
    smokePill(r, {640.f - w * 0.5f, 660.f, w, 38.f}, a);
    textMid(r, m_fPill, count, 660.f - w * 0.5f, 679.f, white);
}

// ---------------------------------------------------------------- the top bar

void CardsActivity::drawStyleTop(nxui::Renderer& r, float a) {
    if (a <= 0.001f) return;
    const nxui::Color white(1.f, 1.f, 1.f, a);
    // Two page tabs: the first two pages shown, the second gives way to the one you're on.
    int tabs[2] = {-1, -1};
    for (int i = 0, n = 0; i < pageCount() && n < 2; ++i)
        if (!pageHidden(m_settings.pageOrder[(size_t)i])) tabs[n++] = m_settings.pageOrder[(size_t)i];
    if (m_page != tabs[0]) tabs[1] = m_page;
    auto label = [this](int page) {
        return page < 0 ? std::string() : bubble() && page == kHomebrew ? std::string("Library") : fit(m_fPill, pageName(page), 130.f);
    };
    const nxui::Rect pill{40.f, 23.f, 333.f, 44.f};
    smokePill(r, pill, a);
    for (int key = 0; key < 2; ++key) { // L and R
        const float x = key ? 331.f : 50.f;
        r.drawRoundedRect({x, 35.f, 32.f, 20.f}, nxui::Color(0.8f, 0.87f, 0.93f, 0.85f * a), 6.f);
        textMid(r, m_fPill, key ? "R" : "L", x + 11.f, 45.f, nxui::Color(0.08f, 0.14f, 0.22f, a), 0.8f);
    }
    for (int i = 0; i < 2; ++i) {
        if (tabs[i] < 0) continue;
        const nxui::Rect tab{i ? 205.f : 94.f, 27.f, 110.f, 36.f};
        if (tabs[i] == m_page) {
            r.drawRoundedRect(tab, nxui::Color(0.22f, 0.47f, 0.68f, 0.95f * a), 18.f);
            r.drawRoundedRect({tab.x + 8.f, tab.y + 2.f, tab.width - 16.f, 14.f}, nxui::Color(1.f, 1.f, 1.f, 0.22f * a), 7.f);
            r.drawRoundedRectOutline(tab, nxui::Color(0.9f, 0.97f, 1.f, 0.85f * a), 18.f, 1.5f);
        }
        const std::string name = label(tabs[i]);
        textMid(r, m_fPill, name, tab.x + (tab.width - measured(m_fPill, name).x) * 0.5f, 45.f,
                nxui::Color(1.f, 1.f, 1.f, (tabs[i] == m_page ? 1.f : 0.65f) * a));
    }
    if (aero() && m_zone == Zone::Top && m_topSel == kTopSort)
        r.drawRoundedRectOutline({pill.x - 5.f, pill.y - 5.f, pill.width + 10.f, pill.height + 10.f}, accent(a), 27.f, 3.f);

    // Date, time, battery.
    char date[24] = "";
    const std::time_t now = std::time(nullptr);
    if (const std::tm* tm = std::localtime(&now)) std::strftime(date, sizeof(date), "%a %m/%d", tm);
    const float wDate = measured(m_fBody, date).x, wClock = measured(m_fPill, m_clock).x, wBattery = measured(m_fBody, m_battery).x;
    const float width = wDate + wClock + wBattery + 116.f, right = bubble() ? 1239.f : 1050.f;
    const nxui::Rect status{right - width, 23.f, width, 42.f};
    smokePill(r, status, a);
    float x = status.x + 20.f;
    textMid(r, m_fBody, date, x, 44.f, nxui::Color(0.82f, 0.89f, 0.95f, a));
    x += wDate + 14.f;
    textMid(r, m_fPill, m_clock, x, 44.f, white);
    x += wClock + 18.f;
    textMid(r, m_fBody, m_battery, x, 44.f, nxui::Color(0.82f, 0.89f, 0.95f, a));
    switchu::battery_drawing::drawBattery(r, {x + wBattery + 8.f, 35.f, 34.f, 18.f},
                                          m_battery.empty() ? -1 : std::atoi(m_battery.c_str()), m_charging, a);
    if (!aero()) return;
    for (int which : {kTopMusic, kTopPower, kTopGear}) {
        const float cx = topX(which);
        const nxui::Rect b{cx - 28.f, 16.f, 56.f, 56.f};
        r.drawCircle({cx, 44.f}, 28.f, which == kTopPower ? nxui::Color(0.85f, 0.34f, 0.26f, 0.85f * a) : nxui::Color(0.1f, 0.55f, 0.62f, 0.8f * a), 48);
        glassBall(r, b, a);
        icon(r, which == kTopMusic ? "music" : which == kTopPower ? "power" : "gear", cx, 44.f, 28.f, white);
        if (m_zone == Zone::Top && m_topSel == which)
            r.drawRoundedRectOutline({b.x - 5.f, b.y - 5.f, b.width + 10.f, b.height + 10.f}, accent(a), 33.f, 3.f);
    }
}

// ---------------------------------------------------------------- moving around Bubble

// Rows of 5, 4, 5. Settings and Music (the Top zone here) sit in the first two places.
void CardsActivity::bubbleNavigate(int move, bool up, bool down, bool a) {
    const int lead = bubbleLead(), count = static_cast<int>(games().size());
    if (m_zone == Zone::Bottom) m_zone = Zone::Cards;
    if (m_zone == Zone::Top && (!lead || (m_topSel != kTopGear && m_topSel != kTopMusic))) m_zone = Zone::Cards;
    const bool system = m_zone == Zone::Top;
    const int total = count + lead;
    if (total <= 0) return;
    const int from = system ? (m_topSel == kTopMusic ? 1 : 0) : sel() + lead;
    int to = from;
    if (move) to = from + move;
    else if (up || down) {
        const int base = from / kBubbleScreen * kBubbleScreen, slot = from - base;
        if (down && slot < 5) to = base + 5 + std::min(slot, 3);
        else if (down && slot < 9) to = base + 9 + (slot - 5);
        else if (up && slot >= 9) to = base + 5 + std::min(slot - 9, 3);
        else if (up && slot >= 5) to = base + slot - 5;
        // Past the last one: onto it, if it's on a row below.
        if (to >= total) to = total - 1 > base + (slot < 5 ? 4 : 8) ? total - 1 : from;
    }
    to = std::clamp(to, 0, total - 1);
    if (to != from) {
        if (to < lead) {
            m_zone = Zone::Top;
            m_topSel = to == 1 ? kTopMusic : kTopGear;
            m_chosenAt = m_time;
            m_audio.play("navigation");
        } else {
            m_zone = Zone::Cards;
            if (to - lead != sel()) select(to - lead);
            else m_audio.play("navigation");
        }
    }
    if (a) {
        if (m_zone == Zone::Top) activateTop(m_topSel);
        else if (count) {
            press(1, sel());
            play();
        }
    }
}

bool CardsActivity::styleTouch(float x, float y) {
    if (y <= 95.f) {
        if (x >= 40.f && x <= 373.f) { // L, the tabs, R
            if (x < 90.f) switchPage(-1);
            else if (x > 320.f) switchPage(1);
            else {
                int tabs[2] = {-1, -1};
                for (int i = 0, n = 0; i < pageCount() && n < 2; ++i)
                    if (!pageHidden(m_settings.pageOrder[(size_t)i])) tabs[n++] = m_settings.pageOrder[(size_t)i];
                if (m_page != tabs[0]) tabs[1] = m_page;
                const int page = tabs[x < 205.f ? 0 : 1];
                if (page >= 0) goToPage(page, 0);
            }
        } else if (aero()) {
            for (int which : {kTopMusic, kTopPower, kTopGear}) {
                if (std::abs(x - topX(which)) > 34.f) continue;
                m_zone = Zone::Top;
                m_topSel = which;
                activateTop(which);
            }
        }
        return true;
    }
    if (bubble() && bubbleLead() && m_bubbleScreen == 0) { // Settings and Music
        for (int k = 0; k < 2; ++k) {
            const nxui::Vec2 mid = bubbleSpot(k);
            if (std::abs(x - mid.x) > 70.f || std::abs(y - mid.y) > 70.f) continue;
            m_zone = Zone::Top;
            m_topSel = k ? kTopMusic : kTopGear;
            activateTop(m_topSel);
            return true;
        }
    }
    return false; // the games: as every style
}

// Opening: the chosen one hops to the middle, wobbles, then swells to fill the screen.
void CardsActivity::drawStyleLaunch(nxui::Renderer& r) {
    const float t = clamp01(m_leaveT);
    const Game* g = m_leaveIndex >= 0 && m_leaveIndex < static_cast<int>(games().size()) ? &games()[(size_t)m_leaveIndex] : nullptr;
    if (g) {
        const float go = easeInOut(t / 0.4f);
        const nxui::Rect middle{640.f - 150.f, 360.f - 150.f, 300.f, 300.f};
        nxui::Rect at = lerpRect(m_leaveFrom, middle, go);
        const float jelly = bubble() ? 0.12f * std::sin(t * 30.f) * clamp01((0.75f - t) * 3.f) : 0.f;
        const float grow = smoothstep(0.65f, 0.93f, t);
        const float w = at.width * (1.f + jelly) + grow * 1400.f, h = at.height * (1.f - jelly) + grow * 1100.f;
        const nxui::Rect face{at.x + (at.width - w) * 0.5f, at.y + (at.height - h) * 0.5f, w, h};
        const float radius = bubble() ? std::min(w, h) * 0.5f : std::min(w, h) * 0.13f;
        r.drawRoundedRect({face.x - 4.f, face.y - 4.f, face.width + 8.f, face.height + 8.f}, nxui::Color(1.f, 1.f, 1.f, 0.85f), radius + 4.f);
        r.drawRoundedRect(face, nxui::Color(0.07f, 0.35f, 0.47f, 1.f), radius);
        auto it = m_art.find(g->id);
        if (it != m_art.end() && it->second.card && it->second.card->valid())
            drawCover(r, it->second.card.get(), face, radius, kWhite, it->second.kind == ArtKind::Box ? 0.125f : 0.f, 0.f);
        if (bubble()) glassBall(r, face, 1.f - grow);
    }
    const float black = m_left ? 1.f : smoothstep(0.82f, 1.f, t);
    if (black > 0.f) r.drawRect({0.f, 0.f, 1280.f, 720.f}, nxui::Color(0.f, 0.f, 0.f, black));
}
