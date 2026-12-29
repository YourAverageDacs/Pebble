// Pebble: Settings > Customisation > Style. Fourteen glass bubbles a screen in
// rows of 5, 4 and 5 that scroll up and down, over a slowly moving wave of
// light (or your own picture or GIF). Included at the end of CardsActivity.cpp.

namespace {
#include "PebbleWallpaper.inc"

constexpr float kPebbleSize = 134.f;
constexpr float kDotStep = 26.f;           // between the open-screen dots


// Pebble Settings > Grid Layout: false "Pebble" (rows of 5, 4, 5), true "Classic" (3, 4, 3, larger).
bool g_classicGrid = false;
float screenStride() { return g_classicGrid ? 630.f : 560.f; } // keep the Classic row spacing across pages
int perScreen() { return g_classicGrid ? 10 : 14; } // (14: kPebbleScreen)
int rowLength(int row) { return g_classicGrid ? (row == 1 ? 4 : 3) : (row == 1 ? 4 : 5); }
int rowStart(int row) { return row == 0 ? 0 : row == 1 ? rowLength(0) : rowLength(0) + rowLength(1); }
int rowOf(int slot) { return slot < rowStart(1) ? 0 : slot < rowStart(2) ? 1 : 2; }
float pebbleSize() { return g_classicGrid ? 180.f : kPebbleSize; }

// Where a bubble sits on its screen.
nxui::Vec2 pebbleSpot(int slot) {
    if (g_classicGrid) {
        const int row = rowOf(slot);
        const float at = static_cast<float>(slot - rowStart(row));
        return {(row == 1 ? 150.f : 320.f) + (row == 1 ? 326.67f : 320.f) * at, 164.f + 210.f * static_cast<float>(row)};
    }
    if (slot < 5) return {228.f + 206.f * static_cast<float>(slot), 237.f};
    if (slot < 9) return {331.f + 206.f * static_cast<float>(slot - 5), 394.f};
    return {228.f + 206.f * static_cast<float>(slot - 9), 550.f};
}

// Pebble Settings > Wobble effect: off, low, medium (as it always was), high.
float wobbleStrength(int level) {
    constexpr float kStrength[] = {0.f, 0.45f, 1.f, 1.8f};
    return kStrength[std::clamp(level, 0, 3)];
}

// From 1 to 0 with a little bounce: how far a bubble still has to travel.
float pebbleSpring(float u) {
    if (u <= 0.f) return 1.f;
    if (u > 0.7f) return 0.f;
    return std::exp(-11.f * u) * (std::cos(12.f * u) + 0.92f * std::sin(12.f * u));
}

// A steady "random" number for one bubble, 0..1.
float pebbleSeed(int index, float k) {
    const float v = static_cast<float>(index + 1) * 0.6180339f * k;
    return v - std::floor(v);
}

// A dark see-through capsule with a light rim: the status bar and its buttons.
void smokePill(nxui::Renderer& r, const nxui::Rect& b, float a) {
    const float radius = b.height * 0.5f;
    r.drawRoundedRect({b.x, b.y + 4.f, b.width, b.height}, nxui::Color(0.f, 0.05f, 0.1f, 0.22f * a), radius);
    r.drawRoundedRect(b, nxui::Color(0.06f, 0.16f, 0.26f, 0.5f * a), radius);
    r.drawRoundedRect({b.x + b.width * 0.16f, b.y + 2.f, b.width * 0.68f, b.height * 0.34f}, nxui::Color(1.f, 1.f, 1.f, 0.1f * a),
                      b.height * 0.17f);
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

std::string shout(std::string s) {
    for (char& c : s)
        if (static_cast<unsigned char>(c) < 128) c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
    return s;
}
}

bool CardsActivity::pebble() const { return m_settings.style == 5 && !m_settings.gameStyle; }

// The stock wallpaper moves by itself.
bool CardsActivity::pebbleLive() const {
    return pebble() && !wallFrame() && m_settings.motion && m_settings.bgMotion;
}

// Still on the way somewhere: every frame is wanted.
bool CardsActivity::pebbleMoving() const {
    return pebble() && m_settings.motion && (pebbleRevealing() || pebbleReturning() || m_time - m_scrollAt < 0.8f);
}

// The screenful springs up or down to the one holding the chosen game.
void CardsActivity::updatePebble(float dt) {
    m_smallCards = pebble();
    const bool classicGrid = pebble() && m_settings.gridLayout == 1;
    if (classicGrid != g_classicGrid) {
        g_classicGrid = classicGrid;
        m_screen = games().empty() ? 0 : sel() / perScreen();
        m_screenPos = static_cast<float>(m_screen);
        m_bodyPage = -1;
    }
    syncMusicCard();
    app().setFrameCap(pebble() ? m_settings.frameRate : 0);
    m_rumble.update(dt);
    if (!pebble()) return;
    preloadStartArt();
    updateStartScreens(dt);
    updatePebbleBodies(dt);
    if ((m_preloadIn -= dt) <= 0.f) {
        m_preloadIn = 0.1f;
        preloadArt();
    }
    if (!m_pebbleWall) { // once (also what shows when your own picture can't be read)
        m_pebbleWall = std::make_unique<nxui::Texture>();
        if (m_pebbleWall->loadFromMemory(app().gpu(), app().renderer(), kPebbleWallPng, sizeof(kPebbleWallPng))) pictureArrived();
        makeOrbTextures();
    }
    if (!m_settings.startArt && !m_suede) makeSuede();
    const int want = games().empty() ? 0 : sel() / perScreen();
    if (want != m_screen) {
        m_screen = want;
        m_scrollFrom = m_screenPos;
        m_scrollAt = m_time;
    }
    if (m_chosen != sel() || m_chosenPage != m_page) { // for the jiggle
        m_chosen = sel();
        m_chosenPage = m_page;
        m_chosenAt = m_time;
    }
    // The cursor glides to the chosen one.
    const nxui::Vec2 to = pebbleSpot((games().empty() ? 0 : sel()) % perScreen());
    if (!m_settings.motion || std::hypot(to.x - m_ringAt.x, to.y - m_ringAt.y) > 480.f) m_ringAt = to;
    else {
        const float k = 1.f - std::exp(-24.f * dt);
        m_ringAt = {m_ringAt.x + (to.x - m_ringAt.x) * k, m_ringAt.y + (to.y - m_ringAt.y) * k};
    }
    if (m_dragging) return; // a finger has it
    const float target = static_cast<float>(m_screen);
    m_screenPos = m_settings.motion ? target + (m_scrollFrom - target) * pebbleSpring(m_time - m_scrollAt) : target;
}

// When each one sets off, by the way back chosen.
float CardsActivity::pebbleReturnDelay(int index) const {
    const int slot = index % perScreen();
    const float row = static_cast<float>(rowOf(slot));
    const float jitter = 0.09f * pebbleSeed(index, 4.3f);
    const nxui::Vec2 spot = pebbleSpot(slot);
    switch (m_returnKind) {
    case 1: return 0.07f * (2.f - row) + jitter;                     // drop: the bottom row first
    case 2: return 0.07f * row + jitter;                             // rise: the top row first
    case 5: return std::hypot(spot.x - 640.f, spot.y - 394.f) * 0.00065f; // pop: from the middle out
    default: return 2.f * jitter;
    }
}

void CardsActivity::kickPebble(int index, float vx, float vy, float spinYaw, float spinPitch) {
    if (!m_settings.motion || index < 0 || index >= static_cast<int>(m_bodies.size())) return;
    const float k = wobbleStrength(m_settings.wobble);
    PebbleBody& p = m_bodies[(size_t)index];
    p.vx += vx * k;
    p.vy += vy * k;
    p.spinYaw += spinYaw * k;
    p.spinPitch += spinPitch * k;
}

// Every frame, like the Vita's bubbles: each one is loosely held in its place
// and rocks in 3D in its own time. Scrolling leaves it behind for a moment, the
// cursor knocks it and its neighbours, and the wobble dies away by itself.
void CardsActivity::updatePebbleBodies(float dt) {
    const int count = static_cast<int>(games().size());
    if (m_bodyPage != m_page || static_cast<int>(m_bodies.size()) != count) {
        m_bodies.assign((size_t)count, PebbleBody{});
        m_bodyPage = m_page;
        m_bodyChosen = -1;
        m_bodyScreenPos = m_screenPos;
        m_bodyScrollVel = 0.f;
    }
    const float strength = wobbleStrength(m_settings.wobble), room = std::max(1.f, strength);
    if (!m_settings.motion || strength <= 0.f || !count || dt <= 0.f) {
        std::fill(m_bodies.begin(), m_bodies.end(), PebbleBody{});
        m_bodyScreenPos = m_screenPos;
        return;
    }
    const float step = std::min(dt, 0.05f);

    // The screen's change of speed is what throws them (inertia).
    const float raw = std::clamp(-(m_screenPos - m_bodyScreenPos) * screenStride() / std::max(step, 0.008f), -3200.f, 3200.f);
    const float vel = m_bodyScrollVel + (raw - m_bodyScrollVel) * std::min(1.f, step * 20.f);
    const float jolt = vel - m_bodyScrollVel;
    m_bodyScreenPos = m_screenPos;
    m_bodyScrollVel = vel;
    if (std::abs(jolt) > 1.f)
        for (int i = 0; i < count; ++i) {
            const float weight = 0.7f + 0.6f * pebbleSeed(i, 7.7f), side = pebbleSeed(i, 1.9f) - 0.5f;
            kickPebble(i, -jolt * side * 0.035f, -jolt * 0.11f * weight, jolt * side * 0.0035f, jolt * 0.0021f * weight);
        }

    // The cursor arriving: the chosen one is nudged, the ones beside it make room.
    const int chosen = m_zone == Zone::Top ? -1 : std::clamp(sel(), 0, count - 1);
    if (chosen != m_bodyChosen) {
        if (chosen >= 0 && m_bodyChosen >= 0 && m_bodyChosen < count) {
            const nxui::Vec2 to = pebbleSpot(chosen % perScreen()), from = pebbleSpot(m_bodyChosen % perScreen());
            const float len = std::max(1.f, std::hypot(to.x - from.x, to.y - from.y));
            const float dx = (to.x - from.x) / len, dy = (to.y - from.y) / len;
            kickPebble(chosen, dx * 90.f, dy * 90.f - 40.f, dx * 3.4f, -dy * 3.4f + 1.2f);
            for (int i = 0; i < count; ++i) {
                if (i == chosen || i / perScreen() != chosen / perScreen()) continue;
                const nxui::Vec2 at = pebbleSpot(i % perScreen());
                const float d = std::hypot(at.x - to.x, at.y - to.y);
                if (d < (g_classicGrid ? 340.f : 240.f))
                    kickPebble(i, (at.x - to.x) / d * 55.f, (at.y - to.y) / d * 55.f,
                               (at.x - to.x) / d * 1.1f, -(at.y - to.y) / d * 1.1f);
            }
        }
        m_bodyChosen = chosen;
    }

    // Landing after the last page was peeled.
    if (pebbleReturning())
        for (int i = 0; i < count; ++i) {
            const float land = m_returnAt + pebbleReturnDelay(i) + 0.2f;
            if (m_time >= land && m_time - dt < land)
                kickPebble(i, (pebbleSeed(i, 2.7f) - 0.5f) * 120.f, 190.f, (pebbleSeed(i, 8.9f) - 0.5f) * 6.f, 4.f);
        }

    const int parts = std::max(1, static_cast<int>(std::ceil(step * 120.f)));
    const float h = step / static_cast<float>(parts);
    for (int i = 0; i < count; ++i) {
        PebbleBody& p = m_bodies[(size_t)i];
        const float phase = 6.28318f * pebbleSeed(i, 3.7f), pace = 0.8f + 0.4f * pebbleSeed(i, 6.1f);
        const float t = m_decoTime * pace;
        // Where it drifts to when left alone: two slow waves each, so it never repeats evenly.
        const float x = 2.2f * std::sin(t * 0.83f + phase) + 1.1f * std::sin(t * 1.91f + phase * 2.3f);
        const float y = 3.4f * std::sin(t * 1.27f + phase * 1.7f) + 1.4f * std::sin(t * 2.33f + phase);
        const float yaw = 0.13f * std::sin(t * 0.97f + phase * 1.3f) + 0.06f * std::sin(t * 2.11f + phase);
        const float pitch = 0.10f * std::sin(t * 1.19f + phase * 2.1f) + 0.05f * std::sin(t * 1.73f + phase * 0.6f);
        for (int k = 0; k < parts; ++k) {
            p.vx += ((x * strength - p.x) * 110.f - p.vx * 5.f) * h;
            p.vy += ((y * strength - p.y) * 110.f - p.vy * 5.f) * h;
            p.spinYaw += ((yaw * strength - p.yaw) * 58.f - p.spinYaw * 2.6f) * h;
            p.spinPitch += ((pitch * strength - p.pitch) * 66.f - p.spinPitch * 2.8f) * h;
            p.x += p.vx * h;
            p.y += p.vy * h;
            p.yaw += p.spinYaw * h;
            p.pitch += p.spinPitch * h;
        }
        p.x = std::clamp(p.x, -24.f * room, 24.f * room);
        p.y = std::clamp(p.y, -30.f * room, 30.f * room);
        p.yaw = std::clamp(p.yaw, -0.55f, 0.55f);
        p.pitch = std::clamp(p.pitch, -0.5f, 0.5f);
    }
}

// ---------------------------------------------------------------- the wallpaper

// The stock picture, bent gently so its band of light rolls like water. A second,
// faint copy moving at another pace lets light drift across the band.
void CardsActivity::drawPebbleSky(nxui::Renderer& r) {
    if (const nxui::Texture* wall = wallFrame()) { // your own picture or GIF
        drawCover(r, wall, {0.f, 0.f, 1280.f, 720.f}, 0.f, kWhite);
        return;
    }
    if (!m_pebbleWall || !m_pebbleWall->valid()) { // (not up yet)
        r.drawGradientRect({0.f, 0.f, 1280.f, 720.f}, nxui::Color(0.f, 0.07f, 0.36f, 1.f), nxui::Color(0.02f, 0.45f, 0.96f, 1.f));
        return;
    }
    const bool moving = m_settings.motion && m_settings.bgMotion;
    const float time = moving ? m_decoTime : 0.f;
    const float move = moving ? 1.f : 0.f;
    const float scroll = m_screenPos * 0.012f; // the water follows the scrolling, a little
    constexpr float turn = 6.28318f;
    // How much a point moves: the sky hardly, the band of light fully, the very edges not.
    auto weight = [](float x, float y) {
        const float band = easeInOut((y - 0.34f) / 0.28f) * (1.f - easeInOut((y - 0.86f) / 0.14f));
        const float sky = 0.18f * clamp01(y * 6.f) * clamp01((1.f - y) * 6.f);
        return std::max(band, sky) * (0.65f + 0.35f * std::sin(x * 3.14159f));
    };
    auto bend = [&](float x, float y, float t, nxui::Vec2& uv) {
        const float w = weight(x, y);
        uv.x = x + move * 0.022f * std::sin(turn * (y * 1.3f + t * 0.045f)) * std::sin(3.14159f * x);
        uv.y = y + move * w * (0.032f * std::sin(turn * (x * 0.9f - t * 0.065f)) + 0.016f * std::sin(turn * (x * 1.9f + t * 0.097f) + 1.3f))
               + w * scroll;
        uv.x = clamp01(uv.x);
        uv.y = clamp01(uv.y);
    };
    r.drawTextureMesh(m_pebbleWall.get(), {0.f, 0.f, 1280.f, 720.f}, 32, 22,
                      [&](float x, float y, nxui::Vec2& uv, float&) { bend(x, y, time, uv); });
    if (!moving || m_gpuSlow) return; // (a slow GPU: the one layer still rolls)
    r.drawTextureMesh(m_pebbleWall.get(), {0.f, 0.f, 1280.f, 720.f}, 24, 16, [&](float x, float y, nxui::Vec2& uv, float& alpha) {
        bend(x, y, -time * 0.8f + 7.f, uv);
        alpha = 0.34f * weight(x, y) * (0.75f + 0.25f * std::sin(turn * (x * 0.7f - time * 0.05f)));
    });
}

// ---------------------------------------------------------------- the bubbles

// The shine, the shadow and the cursor ring, made once.
void CardsActivity::makeOrbTextures() {
    constexpr int n = 192;
    std::vector<std::uint8_t> gloss(n * n * 4), shade(n * n * 4), ring(n * n * 4);
    auto step = [](float a, float b, float x) {
        const float t = std::clamp((x - a) / (b - a), 0.f, 1.f);
        return t * t * (3.f - 2.f * t);
    };
    auto bell = [](float x) { return std::exp(-x * x); };
    for (int j = 0; j < n; ++j)
        for (int i = 0; i < n; ++i) {
            const float x = (i + 0.5f) / n * 2.f - 1.f, y = (j + 0.5f) / n * 2.f - 1.f;
            const float d = std::sqrt(x * x + y * y);
            float cr = 0.f, cg = 0.f, cb = 0.f, ca = 0.f; // premultiplied
            auto over = [&](float r, float g, float b, float a) {
                a = std::clamp(a, 0.f, 1.f);
                cr = r * a + cr * (1.f - a);
                cg = g * a + cg * (1.f - a);
                cb = b * a + cb * (1.f - a);
                ca = a + ca * (1.f - a);
            };
            auto put = [&](std::vector<std::uint8_t>& px, float fade) {
                const size_t at = static_cast<size_t>(j * n + i) * 4;
                const float k = ca > 0.001f ? 255.f / ca : 0.f;
                px[at] = static_cast<std::uint8_t>(std::min(255.f, cr * k));
                px[at + 1] = static_cast<std::uint8_t>(std::min(255.f, cg * k));
                px[at + 2] = static_cast<std::uint8_t>(std::min(255.f, cb * k));
                px[at + 3] = static_cast<std::uint8_t>(std::clamp(ca * fade, 0.f, 1.f) * 255.f);
                cr = cg = cb = ca = 0.f;
            };
            // A hard, polished ball: a shaded rim, one broad highlight high on
            // it, a sharp glint, and light bounced back along the bottom.
            over(0.f, 0.01f, 0.08f, 0.58f * std::pow(std::min(d, 1.f), 4.f) * (0.7f + 0.3f * std::max(0.f, -x * 0.6f + y * 0.4f)));
            over(0.82f, 0.97f, 1.f, 0.72f * step(0.25f, 0.85f, y) * bell((d - 0.89f) / 0.075f));
            const float ex = (x - 0.08f) / 0.66f, ey = (y + 0.54f) / 0.37f;
            const float e = std::sqrt(ex * ex + ey * ey);
            over(1.f, 1.f, 1.f, 0.7f * step(1.04f, 0.72f, e) * (0.12f + 0.88f * step(-0.2f, -0.9f, y)));
            const float gx = (x - 0.3f) / 0.17f, gy = (y + 0.57f) / 0.12f;
            over(1.f, 1.f, 1.f, 0.85f * bell(std::sqrt(gx * gx + gy * gy)));
            over(1.f, 1.f, 1.f, 0.3f * bell((d - 0.965f) / 0.022f) * (0.5f + 0.5f * std::abs(y)));
            put(gloss, step(1.f, 1.f - 3.f / n, d));
            over(0.f, 0.02f, 0.08f, 0.52f * step(1.f, 0.66f, d));
            put(shade, 1.f);
            over(0.05f, 0.7f, 1.f, 0.85f * bell((d - 0.87f) / 0.085f));
            over(0.55f, 0.98f, 1.f, bell((d - 0.865f) / 0.032f));
            put(ring, step(1.f, 0.95f, d));
        }
    auto load = [&](std::unique_ptr<nxui::Texture>& to, const std::vector<std::uint8_t>& px) {
        auto tex = std::make_unique<nxui::Texture>();
        if (tex->loadFromPixels(app().gpu(), app().renderer(), px.data(), n, n)) to = std::move(tex);
    };
    load(m_orbGloss, gloss);
    load(m_orbShadow, shade);
    load(m_orbRing, ring);
}

// One pebble: a domed 3D bubble with its picture on the front, under the glass
// shine. tilt is how far it is turned (x: left/right, y: up/down, radians).
// Seen head on the picture is flat and true; turning it moves the middle of the
// dome past the rim, the light across it, and shows its side.
void CardsActivity::drawOrb(nxui::Renderer& r, const Game& g, const nxui::Vec2& mid, float rx, float ry,
                            const nxui::Vec2& tilt, float light, float a) {
    const nxui::Texture* tex = nullptr;
    float trim = 0.f;
    nxui::Color seed(0.16f, 0.55f, 0.75f, 1.f);
    const auto it = m_art.find(g.id);
    const auto th = m_thumbs.find(g.id); // (its small copy, until the picture is here)
    if (it != m_art.end() && it->second.card && it->second.card->valid()) {
        tex = it->second.card.get();
        trim = it->second.kind == ArtKind::Box ? 0.125f : 0.f;
        if (it->second.seed.a > 0.f) seed = it->second.seed;
    } else if (th != m_thumbs.end() && th->second.tex && th->second.tex->valid()) {
        tex = th->second.tex.get();
        trim = th->second.kind == ArtKind::Box ? 0.125f : 0.f;
    }
    const float yaw = std::clamp(tilt.x, -0.6f, 0.6f), pitch = std::clamp(tilt.y, -0.55f, 0.55f);
    const float cy = std::cos(yaw), sy = std::sin(yaw), cp = std::cos(pitch), sp = std::sin(pitch);
    // The soft shadow stays put under the pebble while it wobbles.
    if (m_orbShadow) r.drawTexture(m_orbShadow.get(), {mid.x - rx * 1.14f, mid.y - ry * 1.14f + ry * 0.19f, rx * 2.28f, ry * 2.28f},
                                   kWhite.withAlpha(a));
    // The square of the picture on the face (+ > Resize and crop applies).
    float u = 0.5f, v = 0.5f, hu = 0.f, hv = 0.f;
    if (tex) {
        const auto fitted = fitOf(g.id, false);
        const float tw = static_cast<float>(tex->width()), full = static_cast<float>(tex->height());
        const float top = full * trim, h = full - top;
        const float side = std::min(tw, h) * 0.5f / std::max(1.f, fitted.zoom);
        u = (side + (tw - side * 2.f) * (0.5f + fitted.x)) / tw;
        v = (top + side + (h - side * 2.f) * (0.5f + fitted.y)) / full;
        hu = side / tw;
        hv = side / full;
    }
    // The mesh: rings on a dome. Fewer points for small ones, and while two
    // screenfuls are on the move (the renderer has a fixed room for points).
    const bool returning = pebbleReturning();
    const bool busy = returning || m_dragging || m_time - m_scrollAt < 0.8f;
    const int around = rx > 100.f && !returning ? 48 : rx < 30.f ? 18 : busy ? 22 : rx > 80.f ? 40 : 28;
    const int rings = rx < 30.f ? 2 : busy && (returning || rx <= 100.f) ? 2 : 3;
    constexpr float kDome = 0.38f;
    struct Point { nxui::Vec2 p; float x, y, bulge, light; };
    auto shape = [&](int ring, int k) {
        const float t = 6.2831853f * static_cast<float>(k % around) / static_cast<float>(around);
        // (rings crowd toward the rim, where the curve is strongest)
        const float u = static_cast<float>(ring) / static_cast<float>(rings), rad = u * (2.f - u) * 0.35f + u * 0.65f;
        const float x = std::cos(t) * rad, y = std::sin(t) * rad, bulge = 1.f - rad * rad, z = kDome * bulge;
        const float x1 = x * cy + z * sy, z1 = z * cy - x * sy;
        const float y1 = y * cp - z1 * sp, z2 = y * sp + z1 * cp;
        const float near = 1.f / (1.f - 0.1f * z2);
        // The light stays put, above and to the left, as the surface turns under it.
        float nx = 2.f * kDome * x, ny = 2.f * kDome * y, nz = 1.f;
        const float nx1 = nx * cy + nz * sy, nz1 = nz * cy - nx * sy;
        const float ny1 = ny * cp - nz1 * sp, nz2 = ny * sp + nz1 * cp;
        const float len = std::sqrt(nx1 * nx1 + ny1 * ny1 + nz2 * nz2);
        const float lit = std::max(0.f, (-0.35f * nx1 - 0.55f * ny1 + 0.76f * nz2) / len);
        return Point{{mid.x + x1 * rx * near, mid.y + y1 * ry * near}, x, y, bulge, 0.68f + 0.42f * lit};
    };
    std::array<Point, 4 * 48> points; // (rings 0..3, 48 around at most)
    for (int ring = 0; ring <= rings; ++ring)
        for (int k = 0; k < around; ++k) points[(size_t)(ring * around + k)] = shape(ring, k);
    auto point = [&](int ring, int k) -> const Point& { return points[(size_t)(ring * around + k % around)]; };
    const auto tone = [&](const nxui::Color& c, float k) {
        return nxui::Color(clamp01(c.r * k * light), clamp01(c.g * k * light), clamp01(c.b * k * light), a);
    };

    // Flipping only: the coin's edge. (No disc behind a pebble that is just wobbling.)
    const float thin = 1.f - clamp01(rx / std::max(1.f, ry));
    if (thin > 0.04f) {
        const nxui::Vec2 back{mid.x + ry * 0.2f * std::sqrt(thin), mid.y};
        for (int k = 0; k < around; ++k) {
            const float t0 = 6.2831853f * static_cast<float>(k) / around, t1 = 6.2831853f * static_cast<float>(k + 1) / around;
            const nxui::Vec2 p[3] = {back, {back.x + std::cos(t0) * rx * 0.99f, back.y + std::sin(t0) * ry * 0.99f},
                                     {back.x + std::cos(t1) * rx * 0.99f, back.y + std::sin(t1) * ry * 0.99f}};
            const nxui::Vec2 uv[3] = {};
            const nxui::Color c[3] = {tone(seed, 0.5f), tone(seed, 0.32f), tone(seed, 0.32f)};
            r.drawTriangleEx(nullptr, p, uv, c);
        }
    }
    // A solid body first: a see-through icon never shows the wallpaper through the ball.
    const Point top = point(0, 0);
    for (int k = 0; k < around; ++k) {
        const nxui::Vec2 p[3] = {top.p, point(rings, k).p, point(rings, k + 1).p};
        const nxui::Vec2 uv[3] = {};
        const nxui::Color c[3] = {tone(seed, 1.f), tone(seed, 0.6f), tone(seed, 0.6f)};
        r.drawTriangleEx(nullptr, p, uv, c);
    }
    // The picture, then the shine, on the same dome.
    const float roll = yaw * 0.16f, cs = std::cos(roll), sn = std::sin(roll);
    auto layer = [&](const nxui::Texture* face, bool shine) {
        auto uvOf = [&](const Point& q) {
            if (shine) return nxui::Vec2{0.5f + 0.5f * q.x + yaw * 0.2f * q.bulge, 0.5f + 0.5f * q.y - pitch * 0.2f * q.bulge};
            return nxui::Vec2{u + hu * (q.x * cs + q.y * sn), v + hv * (q.y * cs - q.x * sn)};
        };
        auto colourOf = [&](const Point& q) { return shine ? kWhite.withAlpha(a) : tone(kWhite, q.light); };
        auto tri = [&](const Point& i, const Point& j, const Point& k) {
            const nxui::Vec2 p[3] = {i.p, j.p, k.p};
            const nxui::Vec2 uv[3] = {uvOf(i), uvOf(j), uvOf(k)};
            const nxui::Color c[3] = {colourOf(i), colourOf(j), colourOf(k)};
            r.drawTriangleEx(face, p, uv, c);
        };
        for (int k = 0; k < around; ++k) {
            tri(top, point(1, k), point(1, k + 1));
            for (int ring = 1; ring < rings; ++ring) {
                const Point i = point(ring, k), j = point(ring + 1, k), l = point(ring + 1, k + 1), m = point(ring, k + 1);
                tri(i, j, l);
                tri(i, l, m);
            }
        }
    };
    if (tex) layer(tex, false);
    if (m_orbGloss) layer(m_orbGloss.get(), true);
    if (!tex) {
        const std::string name = fit(m_fBody, g.name, rx * 2.f - 22.f);
        textMid(r, m_fBody, name, mid.x - measured(m_fBody, name).x * 0.5f, mid.y, nxui::Color(1.f, 1.f, 1.f, a));
    }
}

// Where game `index` is now; fade: it dims as it scrolls out from under the title or off the bottom.
bool CardsActivity::pebbleRect(int index, nxui::Rect& card, float& chosen, float* fade) {
    const int screen = index / perScreen(), slot = index % perScreen();
    nxui::Vec2 mid = pebbleSpot(slot);
    // Each one follows the scroll in its own time: left to right, leading row first.
    float away = static_cast<float>(screen) - m_screenPos;
    const float since = m_time - m_scrollAt;
    if (m_settings.motion && !m_dragging && since < 0.8f) {
        const float target = static_cast<float>(m_screen), move = m_scrollFrom - target;
        const float row = static_cast<float>(rowOf(slot));
        const float delay = 0.022f * (move < 0.f ? row : 2.f - row) + 0.045f * pebbleSeed(index, 5.1f);
        const float pos = target + move * pebbleSpring(since - delay);
        away = static_cast<float>(screen) - pos;
    }
    if (std::abs(away) >= 1.1f) return false;
    mid.y += away * screenStride();
    const float shown = clamp01((mid.y - (g_classicGrid ? 70.f : 150.f)) / 65.f) * clamp01((720.f - mid.y) / 90.f);
    if (shown <= 0.01f) return false;
    if (fade) *fade = shown;
    chosen = m_zone != Zone::Top && index == sel() ? 1.f : 0.f;
    // Knocked about and drifting (updatePebbleBodies).
    if (index < static_cast<int>(m_bodies.size()) && m_bodyPage == m_page) {
        mid.x += m_bodies[(size_t)index].x;
        mid.y += m_bodies[(size_t)index].y;
    }
    float size = pebbleSize() * (chosen > 0.f ? 1.07f : 1.f);
    if (pebbleReturning()) { // back after the last page was peeled; left goes from 1 to 0 with a bounce
        const float since2 = m_time - m_returnAt - pebbleReturnDelay(index);
        const float left = pebbleSpring(since2 * 0.85f);
        const float dx = mid.x - 640.f, dy = mid.y - 394.f;
        switch (m_returnKind) {
        case 2: mid.y += 640.f * left; break;
        case 3: // fly in from close to your face
            mid = {640.f + dx * (1.f + 1.3f * left), 394.f + dy * (1.f + 1.3f * left)};
            size *= 1.f + 1.3f * left;
            break;
        case 4: { // swirl into place
            const float turn = 2.4f * left, far = 1.f + 1.1f * left, c = std::cos(turn), s = std::sin(turn);
            mid = {640.f + (dx * c - dy * s) * far, 394.f + (dx * s + dy * c) * far};
            break;
        }
        case 5: size *= std::max(0.f, 1.f - left); break;
        default: mid.y -= 720.f * left; break;
        }
        if (fade) *fade *= clamp01(since2 * 6.f);
    }
    card = {mid.x - size * 0.5f, mid.y - size * 0.5f + 60.f * (1.f - easeOut(m_intro)), size, size};
    if (pebbleRevealing()) {
        float shownNow = 1.f;
        pebbleReveal(slot, card, shownNow);
        if (fade) *fade *= shownNow;
    }
    return true;
}

void CardsActivity::drawPebbles(nxui::Renderer& r) {
    auto& page = games();
    if (page.empty()) {
        const std::string none = "Nothing on this page yet";
        textMid(r, m_fLabel, none, 640.f - measured(m_fLabel, none).x * 0.5f, 394.f, kWhite);
        return;
    }
    const float base = easeOut(m_intro) * othersAlpha();
    if (pebbleRevealing() && m_settings.unlockAnim == 5) // Classic: the screen comes up from black
        r.drawRect({0.f, 0.f, 1280.f, 720.f},
                   nxui::Color(0.f, 0.f, 0.02f, 1.f - smoothstep(0.08f, 0.5f, m_time - m_revealAt)));
    const bool opening = m_time - m_openAt < kOpenFor && m_startAt > 0;
    // The chosen one is drawn last, over its neighbours.
    for (int pass = 0; pass < 2; ++pass)
        for (int i = 0; i < static_cast<int>(page.size()); ++i) {
            if ((i == sel()) != (pass == 1) || (m_leaving && i == m_leaveIndex) || (opening && i == sel())) continue;
            nxui::Rect b;
            float t = 0.f, fade = 1.f;
            if (!pebbleRect(i, b, t, &fade) || fade <= 0.01f || b.width < 2.f) continue;
            const Game& g = page[(size_t)i];
            const float a = base * fade;
            const nxui::Vec2 mid{b.x + b.width * 0.5f, b.y + b.height * 0.5f};
            nxui::Vec2 tilt{0.f, 0.f};
            if (i < static_cast<int>(m_bodies.size())) tilt = {m_bodies[(size_t)i].yaw, m_bodies[(size_t)i].pitch};
            drawOrb(r, g, mid, b.width * 0.5f, b.height * 0.5f, tilt, t > 0.f ? 1.1f : 1.f, a);
            if (t > 0.f && m_orbRing) { // the cursor: a blue ring of light
                const nxui::Vec2 spot = pebbleSpot(i % perScreen());
                const float pulse = m_settings.motion ? std::sin(m_decoTime * 4.2f) : 0.f;
                const float rx = b.width * 0.5f * (1.14f + 0.02f * pulse), ry = b.height * 0.5f * (1.14f + 0.02f * pulse);
                const nxui::Vec2 at{mid.x + m_ringAt.x - spot.x, mid.y + m_ringAt.y - spot.y};
                r.drawTexture(m_orbRing.get(), {at.x - rx, at.y - ry, rx * 2.f, ry * 2.f}, kWhite.withAlpha((0.9f + 0.1f * pulse) * a));
            }
        }
}

// ---------------------------------------------------------------- the chosen game's name and times

void CardsActivity::drawPebbleTitle(nxui::Renderer& r, float a) {
    const Game* g = current();
    float slide = 0.f;
    if (pebbleRevealing()) {
        const float u = easeOut((m_time - m_revealAt - 0.25f) / 0.6f);
        a *= u;
        slide = -90.f * (1.f - u);
    }
    if (pebbleReturning()) a *= easeOut((m_time - m_returnAt - 0.3f) / 0.5f);
    if (a <= 0.01f || !g) return;
    drawRecentHint(r, a);
    if (g_classicGrid) return; // just the bubbles
    const std::string title = fit(m_fTitle, g->name, 860.f);
    textMid(r, m_fTitle, title, 49.f + slide, 113.f, nxui::Color(0.f, 0.05f, 0.1f, 0.5f * a));
    textMid(r, m_fTitle, title, 48.f + slide, 111.f, nxui::Color(1.f, 1.f, 1.f, a));

    std::string when = lastPlayed(g->lastPlayed);
    const std::string said = "Last played ";
    if (when.rfind(said, 0) == 0) when.erase(0, said.size());
    else if (!g->lastPlayed) when = "Never";
    const std::string total = shout("Total played: " + (g->playSeconds ? playTime(g->playSeconds) : std::string("0m")));
    const std::string last = shout("Last played: " + when);
    const nxui::Color yellow(1.f, 0.83f, 0.33f, a);
    r.drawCircle({53.f + slide, 144.f}, 5.f, yellow, 20);
    textMid(r, m_fBody, total, 66.f + slide, 144.f, yellow);
    float x = 66.f + slide + measured(m_fBody, total).x + 26.f;
    textMid(r, m_fBody, last, x, 144.f, nxui::Color(0.82f, 0.89f, 0.95f, a));
    if (isRunning(g->id)) textMid(r, m_fBody, "RUNNING", x + measured(m_fBody, last).x + 26.f, 144.f, yellow);
}

// ---------------------------------------------------------------- the top bar

// The two page tabs: the first two pages shown; the second gives way to the one you're on.
std::array<int, 2> CardsActivity::pebbleTabs() const {
    std::array<int, 2> tabs{-1, -1};
    for (int i = 0, n = 0; i < pageCount() && n < 2; ++i)
        if (!pageHidden(m_settings.pageOrder[(size_t)i])) tabs[(size_t)n++] = m_settings.pageOrder[(size_t)i];
    if (m_page != tabs[0]) tabs[1] = m_page;
    return tabs;
}

void CardsActivity::drawPebbleTop(nxui::Renderer& r, float a) {
    if (pebbleRevealing()) a *= easeOut((m_time - m_revealAt - 0.2f) / 0.6f);
    if (pebbleReturning()) a *= easeOut((m_time - m_returnAt) / 0.5f);
    if (a <= 0.001f) return;
    if (classicBar()) {
        drawClassicBar(r, a, m_settings.recentsTab ? static_cast<int>(startList().size()) : 0, 0);
        return;
    }
    const nxui::Color white(1.f, 1.f, 1.f, a), pale(0.82f, 0.89f, 0.95f, a);
    const nxui::Rect pill{40.f, 23.f, 340.f, 42.f};
    smokePill(r, pill, a);
    for (int key = 0; key < 2; ++key) { // ZL and ZR
        const float x = key ? 332.f : 50.f;
        r.drawRoundedRect({x, 34.f, 38.f, 20.f}, nxui::Color(0.8f, 0.87f, 0.93f, 0.85f * a), 6.f);
        const std::string cap = key ? "ZR" : "ZL";
        textMid(r, m_fPill, cap, x + 19.f - measured(m_fPill, cap).x * 0.4f, 44.f, nxui::Color(0.08f, 0.14f, 0.22f, a), 0.8f);
    }
    const std::array<int, 2> tabs = pebbleTabs();
    for (int i = 0; i < 2; ++i) {
        const int page = tabs[(size_t)i];
        if (page < 0) continue;
        const nxui::Rect tab{i ? 212.f : 96.f, 27.f, 112.f, 34.f};
        if (page == m_page) {
            r.drawRoundedRect(tab, nxui::Color(0.22f, 0.47f, 0.68f, 0.95f * a), 17.f);
            r.drawRoundedRect({tab.x + 8.f, tab.y + 2.f, tab.width - 16.f, 13.f}, nxui::Color(1.f, 1.f, 1.f, 0.22f * a), 6.5f);
            r.drawRoundedRectOutline(tab, nxui::Color(0.9f, 0.97f, 1.f, 0.85f * a), 17.f, 1.5f);
        }
        const std::string name = page == kHomebrew ? std::string("Library") : fit(m_fPill, pageName(page), 100.f);
        textMid(r, m_fPill, name, tab.x + (tab.width - measured(m_fPill, name).x) * 0.5f, 44.f,
                nxui::Color(1.f, 1.f, 1.f, (page == m_page ? 1.f : 0.65f) * a));
    }

    // Date | time | battery, then music and settings, round, the bar's own height.
    char date[24] = "";
    const std::time_t now = std::time(nullptr);
    if (const std::tm* tm = std::localtime(&now)) std::strftime(date, sizeof(date), "%a %m/%d", tm);
    const std::string percent = m_settings.batteryPct ? m_battery : std::string();
    const float wDate = measured(m_fBody, date).x, wClock = measured(m_fPill, m_clock).x, wNow = measured(m_fBody, percent).x;
    // The percentage has room for "100%", and ends a clear step before the battery.
    const float wCharge = m_settings.batteryPct ? std::max(wNow, measured(m_fBody, "100%").x) : 0.f;
    constexpr float pad = 20.f, split = 29.f, gap = 12.f, cell = 34.f, nub = 5.f;
    const float bolt = m_charging ? 18.f : 0.f;
    // The console's temperature (Settings > Customisation > Status bar).
    const bool showTemp = m_settings.showTemp && m_temp >= 0;
    const std::string temp = showTemp ? std::to_string(m_temp) + "\xC2\xB0" : std::string();
    const float wTemp = showTemp ? 22.f + measured(m_fBody, temp).x : 0.f;
    // Free space on the SD card, under the same Status bar menu.
    const bool showFree = m_settings.showFree && !m_free.empty();
    const float wFree = showFree ? 24.f + measured(m_fBody, m_free).x : 0.f;
    const float width = pad + wDate + split + wClock + split + (showTemp ? wTemp + split : 0.f) + (showFree ? wFree + split : 0.f) + bolt + wCharge + gap + cell + nub + pad;
    const nxui::Rect status{1137.f - width, 23.f, width, 42.f};
    smokePill(r, status, a);
    float x = status.x + pad;
    auto divide = [&](float at) { r.drawRect({at, 34.f, 1.f, 20.f}, nxui::Color(1.f, 1.f, 1.f, 0.22f * a)); };
    textMid(r, m_fBody, date, x, 44.f, pale);
    x += wDate;
    divide(x + split * 0.5f);
    x += split;
    textMid(r, m_fPill, m_clock, x, 44.f, white);
    x += wClock;
    divide(x + split * 0.5f);
    if (showTemp) {
        x += split;
        const nxui::Color heat = m_temp >= 60 ? nxui::Color(1.f, 0.45f, 0.42f, a) : m_temp >= 48 ? nxui::Color(1.f, 0.76f, 0.35f, a) : pale;
        icon(r, "thermo", x + 8.f, 44.f, 21.f, heat);
        textMid(r, m_fBody, temp, x + 22.f, 44.f, heat);
        x += wTemp;
        divide(x + split * 0.5f);
    }
    if (showFree) {
        x += split;
        icon(r, "sdcard", x + 8.f, 44.f, 20.f, pale);
        textMid(r, m_fBody, m_free, x + 24.f, 44.f, pale);
        x += wFree;
        divide(x + split * 0.5f);
    }
    const float cellX = status.x + status.width - pad - nub - cell;
    textMid(r, m_fBody, percent, cellX - gap - wNow, 44.f, pale);
    if (m_charging)
        switchu::battery_drawing::drawLightningBolt(r, {cellX - gap - wNow - 18.f, 36.f, 16.f, 16.f},
                                                    nxui::Color(0.3f, 0.9f, 0.45f, a), nxui::Color(0.f, 0.f, 0.f, 0.f), 0.f);
    switchu::battery_drawing::drawBattery(r, {cellX, 35.f, cell, 18.f},
                                          m_battery.empty() ? -1 : std::atoi(m_battery.c_str()), m_charging, a);
    for (int which : {kTopMusic, kTopGear}) {
        const float cx = topX(which);
        const nxui::Rect b{cx - 21.f, 23.f, 42.f, 42.f};
        smokePill(r, b, a);
        icon(r, which == kTopMusic ? "music" : "gear", cx, 44.f, 23.f, white);
        if (m_zone == Zone::Top && m_topSel == which)
            r.drawRoundedRectOutline({b.x - 3.f, b.y - 3.f, b.width + 6.f, b.height + 6.f}, nxui::Color(0.55f, 0.9f, 1.f, a), 24.f, 3.f);
    }
}

// The Classic battery: nub on the left, a glassy cell filling green from the
// right; charging, a bolt flashes and a light runs along the charge.
void CardsActivity::drawClassicBattery(nxui::Renderer& r, const nxui::Rect& b, float a) {
    const int level = m_battery.empty() ? 0 : std::clamp(std::atoi(m_battery.c_str()), 0, 100);
    const bool low = level <= 15 && !m_charging;
    const nxui::Rect body{b.x + 5.f, b.y, b.width - 5.f, b.height};
    r.drawRoundedRect({b.x, b.y + b.height * 0.27f, 8.f, b.height * 0.46f}, nxui::Color(0.83f, 0.93f, 0.25f, a), 2.5f);
    r.drawRoundedRect(body, nxui::Color(0.36f, 0.38f, 0.2f, a), 3.f);
    r.drawGradientRect({body.x + 1.f, body.y + 1.f, body.width - 2.f, body.height * 0.5f},
                       nxui::Color(0.8f, 0.82f, 0.66f, a), nxui::Color(0.93f, 0.94f, 0.82f, a));
    const float room = body.width - 2.f, full = room * static_cast<float>(level) / 100.f;
    const float left = body.x + 1.f + room - full, half = body.height * 0.5f;
    if (full > 0.5f) {
        r.drawGradientRect({left, body.y + 1.f, full, half - 1.f},
                           low ? nxui::Color(1.f, 0.62f, 0.55f, a) : nxui::Color(0.74f, 0.84f, 0.18f, a),
                           low ? nxui::Color(1.f, 0.86f, 0.8f, a) : nxui::Color(0.93f, 0.97f, 0.66f, a));
        r.drawGradientRect({left, body.y + half, full, half - 1.f},
                           low ? nxui::Color(0.9f, 0.18f, 0.12f, a) : nxui::Color(0.3f, 0.7f, 0.03f, a),
                           low ? nxui::Color(0.6f, 0.05f, 0.02f, a) : nxui::Color(0.19f, 0.52f, 0.f, a));
    }
    r.drawRect({body.x + 2.f, body.y + 2.f, body.width - 4.f, 2.f}, nxui::Color(1.f, 1.f, 1.f, 0.45f * a));
    r.drawRoundedRectOutline(body, nxui::Color(0.85f, 0.9f, 0.6f, 0.65f * a), 3.f, 1.f);
    if (!m_charging) return;
    const float t = m_settings.motion ? m_time : 0.f;
    const float run = std::fmod(t * 0.9f, 1.f); // right to left, as it fills
    const float sweep = body.x + body.width - 8.f - run * (body.width - 10.f);
    r.drawRect({sweep, body.y + 2.f, 6.f, body.height - 4.f}, nxui::Color(1.f, 1.f, 1.f, 0.4f * (1.f - run) * a));
    const float flash = m_settings.motion ? 0.65f + 0.35f * std::sin(t * 7.f) : 1.f;
    const nxui::Rect zap{body.x + body.width * 0.5f - 11.f, body.y - 1.f, 22.f, body.height + 2.f};
    switchu::battery_drawing::drawLightningBolt(r, {zap.x + 1.f, zap.y + 1.f, zap.width, zap.height},
                                                nxui::Color(0.f, 0.15f, 0.f, 0.6f * a), nxui::Color(0.f, 0.f, 0.f, 0.f), 0.f);
    switchu::battery_drawing::drawLightningBolt(r, zap, nxui::Color(1.f, 1.f, flash, a), nxui::Color(0.f, 0.f, 0.f, 0.f), 0.f);
}

// The Classic bar: black and glossy, with the home icon and the open games in
// the middle and the clock and battery at the right. Nothing else.
void CardsActivity::drawClassicBar(nxui::Renderer& r, float a, int count, int at) {
    if (a <= 0.001f) return;
    const nxui::Color white(1.f, 1.f, 1.f, a);
    r.drawGradientRect({0.f, 0.f, 1280.f, 44.f}, nxui::Color(0.13f, 0.13f, 0.14f, a), nxui::Color(0.f, 0.f, 0.f, a));
    r.drawRect({0.f, 0.f, 1280.f, 1.f}, nxui::Color(1.f, 1.f, 1.f, 0.12f * a));

    // Home, and a little pebble for each open screen.
    const std::vector<std::string> list = count > 0 ? startList() : std::vector<std::string>();
    const float first = 640.f - kDotStep * static_cast<float>(count) * 0.5f;
    icon(r, "home", first, 22.f, 26.f, nxui::Color(1.f, 1.f, 1.f, (at == 0 ? 1.f : 0.6f) * a));
    for (int i = 1; i <= static_cast<int>(list.size()); ++i) {
        int page = 0, index = 0;
        if (!startFind(list[(size_t)i - 1], page, index)) continue;
        const float x = first + kDotStep * static_cast<float>(i);
        const float rad = i == at ? 12.f : 10.f;
        drawOrb(r, pageGames(page)[(size_t)index], {x, 22.f}, rad, rad, {0.f, 0.f}, 1.f, (i == at || !at ? 1.f : 0.6f) * a);
    }


    drawClassicBattery(r, {1134.f, 11.f, 46.f, 22.f}, a);
    float x = 1122.f;
    if (m_settings.batteryPct) {
        x -= measured(m_fPill, m_battery).x;
        textMid(r, m_fPill, m_battery, x, 22.f, white);
        x -= 16.f;
    }
    textMid(r, m_fPill, m_clock, x - measured(m_fPill, m_clock).x, 22.f, white);

    // Who's playing: a big bubble hanging from the top corner, their photo in it.
    const nxui::Vec2 mid{1238.f, 16.f};
    const nxui::Rect ball{mid.x - 44.f, mid.y - 44.f, 88.f, 88.f};
    r.drawCircle({mid.x, mid.y + 3.f}, 45.f, nxui::Color(0.f, 0.02f, 0.08f, 0.45f * a), 48);
    r.drawCircle(mid, 44.f, nxui::Color(0.25f, 0.47f, 0.74f, a), 48);
    const nxui::Rect face{mid.x - 27.f, 3.f, 54.f, 54.f};
    const int me = personAt(m_user);
    const auto* photo = me >= 0 && m_people[(size_t)me].pic ? m_people[(size_t)me].pic.get() : m_avatar.get();
    if (photo && photo->valid()) r.drawTextureRounded(photo, face, 27.f, kWhite.withAlpha(a));
    else icon(r, "friends", mid.x, 30.f, 32.f, white);
    if (m_orbGloss) r.drawTexture(m_orbGloss.get(), ball, kWhite.withAlpha(0.8f * a));
    if (m_zone == Zone::Top && m_startAt == 0)
        r.drawRoundedRectOutline({ball.x - 3.f, ball.y - 3.f, 94.f, 94.f}, nxui::Color(0.55f, 0.9f, 1.f, a), 47.f, 3.f);
}

// ---------------------------------------------------------------- moving around

// Rows of 5, 4, 5; past the bottom row the next screenful scrolls up. Above the
// first screen's top row: music and settings.
void CardsActivity::pebbleNavigate(int move, bool up, bool down, bool a, bool b) {
    const int count = static_cast<int>(games().size());
    if (m_zone == Zone::Bottom) m_zone = Zone::Cards;
    if (classicBar() && m_zone == Zone::Top) { // the user bubble
        if (down || b) {
            m_zone = Zone::Cards;
            m_audio.play("navigation");
        } else if (a) {
            if (m_settings.rumble) m_rumble.tap();
            openUserPage();
        }
        return;
    }
    if (m_zone == Zone::Top) {
        if (m_topSel != kTopMusic && m_topSel != kTopGear) m_topSel = kTopGear;
        if (move) {
            const int next = move > 0 ? kTopGear : kTopMusic;
            if (next != m_topSel) m_audio.play("navigation");
            m_topSel = next;
        }
        if (down || b) {
            m_zone = Zone::Cards;
            m_audio.play("navigation");
        } else if (a) {
            activateTop(m_topSel);
        }
        return;
    }
    auto toTop = [this]() {
        m_zone = Zone::Top; // (Classic: the user bubble is all there is up there)
        m_topSel = kTopGear;
        m_audio.play("navigation");
    };
    if (!count) {
        if (up) toTop();
        return;
    }
    const int per = perScreen(), from = sel(), slot = from % per, base = from - slot, row = rowOf(slot);
    const int at = slot - rowStart(row);
    int to = from;
    if (move) {
        to = from + move;
    } else if (down) {
        const int lastInRow = base + rowStart(row) + rowLength(row) - 1;
        to = row < 2 ? base + rowStart(row + 1) + std::min(at, rowLength(row + 1) - 1) : base + per + at;
        if (to >= count) to = count - 1 > lastInRow ? count - 1 : from;
    } else if (up) {
        if (row > 0) to = base + rowStart(row - 1) + std::min(at, rowLength(row - 1) - 1);
        else if (base > 0) to = base - per + rowStart(2) + std::min(at, rowLength(2) - 1);
        else return toTop();
    }
    to = std::clamp(to, 0, count - 1);
    if (to != from) select(to);
    if (a) {
        press(1, sel());
        kickPebble(sel(), 0.f, 130.f, 0.f, 4.2f);
        pebblePress();
    }
}

bool CardsActivity::pebbleTouch(float x, float y) {
    const int recent = m_settings.recentsTab ? static_cast<int>(startList().size()) : 0;
    if (recent && ((m_settings.recentsHint == 0 && y >= 668.f && std::abs(x - 640.f) < 40.f + 13.f * recent)
                   || (m_settings.recentsHint == 1 && x > 1210.f && std::abs(y - 394.f) < 70.f))) { // the hint
        goStart(1);
        return true;
    }
    if (classicBar() && x > 1192.f && y < 62.f) { // the user bubble
        if (m_settings.rumble) m_rumble.tap();
        openUserPage();
        return true;
    }
    if (classicBar() && y < 48.f) {
        const float first = 640.f - kDotStep * static_cast<float>(recent) * 0.5f; // home and the open games
        if (recent && x > first - 16.f && x < first + kDotStep * (static_cast<float>(recent) + 0.5f)) {
            goStart(static_cast<int>(std::lround((x - first) / kDotStep)));
            return true;
        }
    }
    if (y > (g_classicGrid ? 68.f : 95.f)) return false; // the games: as every style
    if (classicBar()) return true;
    if (x >= 40.f && x <= 380.f) {
        if (x < 94.f) switchPage(-1);
        else if (x > 326.f) switchPage(1);
        else {
            const int page = pebbleTabs()[x < 210.f ? 0 : 1];
            if (page >= 0) goToPage(page, 0);
        }
        return true;
    }
    for (int which : {kTopMusic, kTopGear}) {
        if (std::abs(x - topX(which)) > 25.f) continue;
        m_zone = Zone::Top;
        m_topSel = which;
        activateTop(which);
    }
    return true;
}

// A finger drags the screenfuls up and down; letting go settles on one.
void CardsActivity::pebbleDrag(float dy, bool released) {
    if (games().empty()) return;
    const int last = (static_cast<int>(games().size()) - 1) / perScreen();
    if (!released) {
        m_screenPos = std::clamp(static_cast<float>(m_screen) - dy / screenStride(), -0.25f, static_cast<float>(last) + 0.25f);
        return;
    }
    const int to = std::clamp(m_screen + (dy < -60.f ? 1 : dy > 60.f ? -1 : 0), 0, last);
    m_scrollFrom = m_screenPos; // it springs on from where the finger left it
    m_scrollAt = m_time;
    if (to == m_screen) return;
    m_zone = Zone::Cards;
    select(std::min(to * perScreen() + sel() % perScreen(), static_cast<int>(games().size()) - 1));
}

// Starting: the chosen one hops to the middle, flips over, and swells to fill the screen.
void CardsActivity::drawPebbleLaunch(nxui::Renderer& r) {
    const float t = clamp01(m_leaveT);
    const Game* g = m_leaveIndex >= 0 && m_leaveIndex < static_cast<int>(games().size()) ? &games()[(size_t)m_leaveIndex] : nullptr;
    if (g) {
        const nxui::Rect from = m_startAt > 0 ? nxui::Rect{569.f, 248.f, 142.f, 142.f} : m_leaveFrom;
        const float go = easeInOut(t / 0.5f);
        const nxui::Rect at = lerpRect(from, {640.f - 150.f, 360.f - 150.f, 300.f, 300.f}, go);
        const float spin = std::cos(6.2831853f * easeInOut(t / 0.75f));
        const float grow = smoothstep(0.66f, 0.96f, t);
        const float w = at.width * (0.08f + 0.92f * std::abs(spin)) + grow * 1500.f, h = at.height + grow * 1500.f;
        drawOrb(r, *g, {at.x + at.width * 0.5f, at.y + at.height * 0.5f}, w * 0.5f, h * 0.5f, {spin * 0.3f, 0.f}, 1.f, 1.f);
    }
    const float black = m_left ? 1.f : smoothstep(0.8f, 1.f, t);
    if (black > 0.f) r.drawRect({0.f, 0.f, 1280.f, 720.f}, nxui::Color(0.f, 0.f, 0.f, black));
}

// Cards Pebble adds to the Nintendo page: Users, and Music with the Classic bar (beside Settings).
void CardsActivity::syncMusicCard() {
    syncPebbleCard("users", "Users", "Profiles and achievements", pebble());
    syncPebbleCard("music", "Music", "Songs and playlists", classicBar());
}

void CardsActivity::syncPebbleCard(const char* id, const char* title, const char* about, bool want) {
    auto& page = m_pages[kNintendo];
    if (page.empty()) return; // (not read yet)
    const auto it = std::find_if(page.begin(), page.end(), [id](const Game& g) { return g.action == id; });
    if (want && std::string(id) == "music") { // Settings is only there now: that page can't stay hidden
        auto& hidden = m_settings.hiddenPages;
        const auto gone = std::remove(hidden.begin(), hidden.end(), static_cast<int>(kNintendo));
        if (gone != hidden.end()) {
            hidden.erase(gone, hidden.end());
            m_settings.save();
        }
    }
    if (want == (it != page.end())) return;
    {
        LibraryEdit edit(*this);
        if (want) {
            Game g;
            g.action = id;
            g.name = title;
            g.author = about;
            g.homebrew = true;
            g.id = 0xFE00000000000000ULL | (std::hash<std::string>{}(g.action) & 0x0000FFFFFFFFFFFFULL);
            g.order = static_cast<int>(page.size());
            page.push_back(std::move(g));
            applyOrder(kNintendo);
        } else {
            page.erase(it);
        }
        rebuildCustomPages();
    }
    m_sels[kNintendo] = std::clamp(m_sels[kNintendo], 0, static_cast<int>(page.size()) - 1);
}

// ---------------------------------------------------------------- the suede page

// Grey suede, made once: soft mottling, short brushed streaks and a fine nap.
void CardsActivity::makeSuede() {
    constexpr int w = 896, h = 512;
    auto hash = [](int x, int y, int seed) {
        std::uint32_t v = static_cast<std::uint32_t>(x) * 374761393u + static_cast<std::uint32_t>(y) * 668265263u
                          + static_cast<std::uint32_t>(seed) * 2246822519u;
        v = (v ^ (v >> 13)) * 1274126177u;
        return static_cast<float>((v ^ (v >> 16)) & 0xFFFFu) / 65535.f - 0.5f;
    };
    auto noise = [&](float x, float y, int seed) {
        const int ix = static_cast<int>(std::floor(x)), iy = static_cast<int>(std::floor(y));
        float fx = x - ix, fy = y - iy;
        fx = fx * fx * (3.f - 2.f * fx);
        fy = fy * fy * (3.f - 2.f * fy);
        const float top = hash(ix, iy, seed) + (hash(ix + 1, iy, seed) - hash(ix, iy, seed)) * fx;
        const float low = hash(ix, iy + 1, seed) + (hash(ix + 1, iy + 1, seed) - hash(ix, iy + 1, seed)) * fx;
        return top + (low - top) * fy;
    };
    std::vector<std::uint8_t> px(w * h * 4);
    for (int y = 0; y < h; ++y)
        for (int x = 0; x < w; ++x) {
            const float fx = static_cast<float>(x), fy = static_cast<float>(y);
            const float streak = noise((fx + fy * 0.6f) / 11.f, (fy - fx * 0.35f) / 3.5f, 3);
            const float v = 0.8f + 0.16f * noise(fx / 90.f, fy / 70.f, 1) + 0.08f * noise(fx / 24.f, fy / 20.f, 2)
                            + 0.12f * streak + 0.1f * noise(fx / 1.6f, fy / 1.6f, 4) + 0.07f * hash(x, y, 5);
            const auto c = static_cast<std::uint8_t>(std::clamp(v, 0.f, 1.f) * 255.f);
            const size_t at = static_cast<size_t>(y * w + x) * 4;
            px[at] = px[at + 1] = px[at + 2] = c;
            px[at + 3] = 255;
        }
    auto tex = std::make_unique<nxui::Texture>();
    if (tex->loadFromPixels(app().gpu(), app().renderer(), px.data(), w, h)) m_suede = std::move(tex);
}

// Your colour, or the game card's (lifted a little if it's very dark).
nxui::Color CardsActivity::suedeDye(const nxui::Color& card) const {
    if (m_settings.suedeColor.size() == 6) {
        const long v = std::strtol(m_settings.suedeColor.c_str(), nullptr, 16);
        return nxui::Color(((v >> 16) & 255) / 255.f, ((v >> 8) & 255) / 255.f, (v & 255) / 255.f, 1.f);
    }
    const float top = std::max({card.r, card.g, card.b});
    const float k = top < 0.45f ? 0.45f / std::max(top, 0.05f) : 1.f;
    return nxui::Color(clamp01(card.r * k), clamp01(card.g * k), clamp01(card.b * k), 1.f);
}

void CardsActivity::setSuede(const std::string& hex) {
    m_settings.suedeColor = hex;
    m_settings.save();
}

// Type the HEX code, or slide hue, saturation and brightness; the swatch shows it.
void CardsActivity::openSuedePicker() {
    auto toHex = [](float hue, float sat, float val) {
        auto channel = [&](float n) {
            const float k = std::fmod(n + hue * 6.f, 6.f);
            return static_cast<int>(std::lround(255.f * val * (1.f - sat * std::clamp(std::min(k, 4.f - k), 0.f, 1.f))));
        };
        char out[8];
        std::snprintf(out, sizeof(out), "%02X%02X%02X", channel(5.f), channel(3.f), channel(1.f));
        return std::string(out);
    };
    const nxui::Color now = suedeDye(nxui::Color(0.69f, 0.44f, 0.25f, 1.f));
    const float top = std::max({now.r, now.g, now.b}), low = std::min({now.r, now.g, now.b}), span = top - low;
    float hue = 0.f;
    if (span > 0.001f) {
        if (top == now.r) hue = std::fmod((now.g - now.b) / span + 6.f, 6.f);
        else if (top == now.g) hue = (now.b - now.r) / span + 2.f;
        else hue = (now.r - now.g) / span + 4.f;
    }
    m_pickHue = hue / 6.f;
    m_pickSat = top > 0.f ? span / top : 0.f;
    m_pickVal = top;

    std::vector<MenuItem> items;
    MenuItem typed = action("Type a HEX code", [this]() {
        askText("Suede colour", "Six characters, such as B0713F", m_settings.suedeColor, 7, [this](const std::string& text) {
            std::string hex;
            for (char c : text)
                if (std::isxdigit(static_cast<unsigned char>(c))) hex += static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
            if (hex.size() == 6) setSuede(hex);
            else say("A HEX code has six characters: 0 to 9 and A to F.");
        });
    });
    typed.value = [this]() { return m_settings.suedeColor.empty() ? std::string("Game card") : "#" + m_settings.suedeColor; };
    typed.swatch = [this]() { return suedeDye(nxui::Color(0.69f, 0.44f, 0.25f, 1.f)); };
    items.push_back(std::move(typed));
    auto part = [this, toHex](const char* name, float CardsActivity::*field) {
        MenuItem item = slider(name, [this, field]() { return static_cast<int>(std::lround(this->*field * 100.f)); },
                      [this, field, toHex](int v) {
                          this->*field = static_cast<float>(v) / 100.f;
                          setSuede(toHex(m_pickHue, m_pickSat, m_pickVal));
                      });
        item.change = [this, field, toHex](int d) { // (finer steps than a volume's; the popup stays)
            this->*field = std::clamp(this->*field + 0.04f * static_cast<float>(d), 0.f, 1.f);
            setSuede(toHex(m_pickHue, m_pickSat, m_pickVal));
        };
        item.stay = true;
        return item;
    };
    items.push_back(part("Hue", &CardsActivity::m_pickHue));
    items.push_back(part("Saturation", &CardsActivity::m_pickSat));
    items.push_back(part("Brightness", &CardsActivity::m_pickVal));
    items.push_back(action("Use the game card's colour", [this]() { setSuede(""); }));
    openMenu("Suede colour", std::move(items));
}

#include "PebbleLock.inc"
#include "PebbleStart.inc"
#include "PebbleUsers.inc"

// ---------------------------------------------------------------- live (GIF) wallpapers

namespace {
constexpr size_t kAnimFrames = 32;   // kept frames (longer ones are thinned out)
constexpr int kAnimWidth = 640;      // and their width, to fit HOME's memory
constexpr int kGifMaxPixels = 4096 * 2160;

// A GIF read one picture at a time, so a long or large one needs no more memory
// than the picture being worked on. `keep` gets every composed picture.
template <class Keep>
bool readGif(const std::vector<std::uint8_t>& d, int& w, int& h, Keep keep) {
    if (d.size() < 14 || std::memcmp(d.data(), "GIF8", 4) != 0) return false;
    w = d[6] | d[7] << 8;
    h = d[8] | d[9] << 8;
    if (w <= 0 || h <= 0 || static_cast<long long>(w) * h > kGifMaxPixels) return false;
    size_t i = 13;
    const std::uint8_t* global = nullptr;
    int globalColours = 0;
    if (d[10] & 0x80) {
        globalColours = 2 << (d[10] & 7);
        global = d.data() + i;
        i += static_cast<size_t>(globalColours) * 3;
        if (i > d.size()) return false;
    }
    std::vector<std::uint8_t> canvas(static_cast<size_t>(w) * h * 4, 0), before, data, indexes;
    int disposal = 0, clear = -1, delay = 10;
    bool any = false;
    auto blocks = [&](std::vector<std::uint8_t>* into) {
        while (i < d.size() && d[i]) {
            const size_t n = std::min<size_t>(d[i], d.size() - i - 1);
            if (into) into->insert(into->end(), d.begin() + static_cast<long>(i) + 1, d.begin() + static_cast<long>(i + 1 + n));
            i += n + 1;
        }
        ++i;
    };
    while (i < d.size()) {
        const std::uint8_t kind = d[i++];
        if (kind == 0x21 && i < d.size()) { // an extension
            const std::uint8_t label = d[i++];
            if (label == 0xF9 && i + 5 < d.size() && d[i] == 4) { // how the next picture is shown
                disposal = (d[i + 1] >> 2) & 7;
                delay = d[i + 2] | d[i + 3] << 8;
                clear = (d[i + 1] & 1) ? d[i + 4] : -1;
            }
            blocks(nullptr);
            continue;
        }
        if (kind != 0x2C || i + 9 > d.size()) break; // the end
        const int left = d[i] | d[i + 1] << 8, top = d[i + 2] | d[i + 3] << 8;
        const int fw = d[i + 4] | d[i + 5] << 8, fh = d[i + 6] | d[i + 7] << 8;
        const std::uint8_t flags = d[i + 8];
        i += 9;
        const std::uint8_t* colours = global;
        int count = globalColours;
        if (flags & 0x80) {
            count = 2 << (flags & 7);
            if (i + static_cast<size_t>(count) * 3 > d.size()) break;
            colours = d.data() + i;
            i += static_cast<size_t>(count) * 3;
        }
        if (i >= d.size() || !colours || fw <= 0 || fh <= 0 || static_cast<long long>(fw) * fh > kGifMaxPixels) break;
        const int minBits = d[i++];
        if (minBits < 1 || minBits > 11) break;
        data.clear();
        blocks(&data);

        // LZW.
        const size_t need = static_cast<size_t>(fw) * fh;
        indexes.clear();
        indexes.reserve(need);
        std::uint16_t prefix[4096];
        std::uint8_t suffix[4096], stack[4097];
        const int reset = 1 << minBits, stop = reset + 1;
        for (int c = 0; c < reset; ++c) {
            prefix[c] = 0;
            suffix[c] = static_cast<std::uint8_t>(c);
        }
        int bits = minBits + 1, next = reset + 2, old = -1, first = 0;
        std::uint32_t buffer = 0;
        int held = 0;
        size_t at = 0;
        while (indexes.size() < need) {
            while (held < bits && at < data.size()) {
                buffer |= static_cast<std::uint32_t>(data[at++]) << held;
                held += 8;
            }
            if (held < bits) break;
            int code = static_cast<int>(buffer & ((1u << bits) - 1));
            buffer >>= bits;
            held -= bits;
            if (code == reset) {
                bits = minBits + 1;
                next = reset + 2;
                old = -1;
                continue;
            }
            if (code == stop) break;
            if (code > next || (old < 0 && code >= reset)) break; // damaged
            int n = 0;
            const int in = code;
            if (old >= 0 && code == next) {
                stack[n++] = static_cast<std::uint8_t>(first);
                code = old;
            }
            while (code >= reset && n < 4096) {
                stack[n++] = suffix[code];
                code = prefix[code];
            }
            first = suffix[code];
            stack[n++] = static_cast<std::uint8_t>(first);
            while (n > 0 && indexes.size() < need) indexes.push_back(stack[--n]);
            if (old >= 0 && next < 4096) {
                prefix[next] = static_cast<std::uint16_t>(old);
                suffix[next] = static_cast<std::uint8_t>(first);
                ++next;
                if (next == (1 << bits) && bits < 12) ++bits;
            }
            old = in;
        }

        // Onto the canvas.
        if (disposal == 3) before = canvas;
        const bool interlaced = flags & 0x40;
        size_t p = 0;
        const int starts[4] = {0, 4, 2, 1}, steps[4] = {8, 8, 4, 2};
        for (int pass = 0; pass < (interlaced ? 4 : 1); ++pass)
            for (int y = interlaced ? starts[pass] : 0; y < fh; y += interlaced ? steps[pass] : 1)
                for (int x = 0; x < fw; ++x, ++p) {
                    if (p >= indexes.size()) break;
                    const int c = indexes[p];
                    if (c == clear || c >= count || left + x >= w || top + y >= h) continue;
                    std::uint8_t* out = &canvas[(static_cast<size_t>(top + y) * w + left + x) * 4];
                    out[0] = colours[c * 3];
                    out[1] = colours[c * 3 + 1];
                    out[2] = colours[c * 3 + 2];
                    out[3] = 255;
                }
        keep(canvas, delay > 1 ? static_cast<float>(delay) / 100.f : 0.1f);
        any = true;
        if (disposal == 2) {
            for (int y = top; y < std::min(h, top + fh); ++y)
                if (left < w) std::memset(&canvas[(static_cast<size_t>(y) * w + left) * 4], 0, static_cast<size_t>(std::min(fw, w - left)) * 4);
        } else if (disposal == 3 && !before.empty()) {
            canvas = before;
        }
        disposal = 0;
        clear = -1;
        delay = 10;
    }
    return any;
}

// How many pictures it holds, read from its blocks without decoding them.
size_t gifFrameCount(const std::vector<std::uint8_t>& d) {
    if (d.size() < 14 || std::memcmp(d.data(), "GIF8", 4) != 0) return 0;
    size_t i = 13, frames = 0;
    if (d[10] & 0x80) i += static_cast<size_t>(3) << ((d[10] & 7) + 1);
    auto skipBlocks = [&]() {
        while (i < d.size() && d[i]) i += static_cast<size_t>(d[i]) + 1;
        ++i;
    };
    while (i < d.size()) {
        const std::uint8_t kind = d[i++];
        if (kind == 0x21) {
            ++i;
            skipBlocks();
        } else if (kind == 0x2C && i + 9 <= d.size()) {
            const std::uint8_t flags = d[i + 8];
            i += 9;
            if (flags & 0x80) i += static_cast<size_t>(3) << ((flags & 7) + 1);
            ++i;
            skipBlocks();
            ++frames;
        } else {
            break;
        }
    }
    return frames;
}
}

void CardsActivity::loadAnimation() {
    if (m_animJob.valid()) m_animJob.wait();
    m_animJob = {};
    if (!m_animTex.empty()) app().gpu().waitIdle(); // one may still be drawing
    m_animTex.clear();
    m_animPending = {};
    const std::string path = m_settings.wallpaper;
    if (lower(std::filesystem::path(path).extension().string()) != ".gif") return;
    m_animJob = std::async(std::launch::async, [path]() {
        offScreenCore();
        Anim out;
        try {
            std::ifstream in(path, std::ios::binary | std::ios::ate);
            const std::streamoff size = in ? static_cast<std::streamoff>(in.tellg()) : 0;
            if (size <= 0 || size > (48 << 20)) {
                out.failed = true;
                return out;
            }
            std::vector<std::uint8_t> data(static_cast<size_t>(size));
            in.seekg(0);
            if (!in.read(reinterpret_cast<char*>(data.data()), size)) return out;
            const size_t count = gifFrameCount(data);
            if (count < 2) return out; // a still GIF
            const size_t step = (count + kAnimFrames - 1) / kAnimFrames;
            size_t at = 0;
            float end = 0.f;
            int w = 0, h = 0;
            const bool ok = readGif(data, w, h, [&](const std::vector<std::uint8_t>& canvas, float seconds) {
                if (at++ % step == 0) {
                    Pixels px;
                    int fw = w, fh = h;
                    if (fw > kAnimWidth) px.rgba = scaledDown(canvas.data(), fw, fh, kAnimWidth);
                    else px.rgba = canvas;
                    px.w = fw;
                    px.h = fh;
                    out.frames.push_back(std::move(px));
                    out.ends.push_back(end);
                }
                end += seconds;
                if (!out.ends.empty()) out.ends.back() = end;
            });
            if (!ok) out.failed = true;
        } catch (const std::bad_alloc&) {
            out = {};
            out.failed = true;
        }
        return out;
    });
}

// One frame is uploaded at a time, so loading never stalls the screen.
void CardsActivity::updateAnimation() {
    if (m_animJob.valid() && m_animJob.wait_for(std::chrono::seconds(0)) == std::future_status::ready) {
        m_animPending = m_animJob.get();
        if (m_animPending.failed) say("That GIF couldn't be played: try a smaller one.");
    }
    const size_t at = m_animTex.size();
    if (at >= m_animPending.frames.size()) return;
    Pixels& px = m_animPending.frames[at];
    auto tex = std::make_unique<nxui::Texture>();
    if (!tex->loadFromPixels(app().gpu(), app().renderer(), px.rgba.data(), px.w, px.h)) { // no room: the still picture stays
        app().gpu().waitIdle();
        m_animTex.clear();
        m_animPending = {};
        return;
    }
    m_animTex.push_back(std::move(tex));
    std::vector<std::uint8_t>().swap(px.rgba);
    pictureArrived();
}

bool CardsActivity::animating() const {
    return m_settings.motion && m_animTex.size() > 1 && m_animTex.size() == m_animPending.frames.size();
}

// The wallpaper to draw now: the GIF's frame for this moment, else the still picture.
const nxui::Texture* CardsActivity::wallFrame() const {
    if (animating()) {
        const float t = std::fmod(m_time, m_animPending.ends.back());
        const size_t i = static_cast<size_t>(std::upper_bound(m_animPending.ends.begin(), m_animPending.ends.end(), t)
                                             - m_animPending.ends.begin());
        return m_animTex[std::min(i, m_animTex.size() - 1)].get();
    }
    return m_wallTex && m_wallTex->valid() ? m_wallTex.get() : nullptr;
}
