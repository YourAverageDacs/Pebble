// Pebble: Settings > Look > Style. Glossy bubbles in two staggered heights over
// sky and water, a frosted glass bar below. Included at the end of CardsActivity.cpp.

namespace {
constexpr float kPebbleSize = 236.f, kPebblePitch = 250.f, kPebbleLeft = 22.f;

void pebbleGlass(nxui::Renderer& r, const nxui::Rect& rect, float radius, float a) {
    r.drawRoundedRect({rect.x, rect.y + 8.f, rect.width, rect.height}, nxui::Color(0.01f, 0.16f, 0.24f, 0.28f * a), radius);
    r.drawRoundedRect(rect, nxui::Color(0.94f, 0.98f, 1.f, 0.82f * a), radius);
    r.drawRoundedRect({rect.x + 4.f, rect.y + 3.f, rect.width - 8.f, rect.height * 0.45f}, nxui::Color(1.f, 1.f, 1.f, 0.6f * a), radius * 0.8f);
    r.drawRoundedRectOutline(rect, nxui::Color(1.f, 1.f, 1.f, 0.95f * a), radius, 1.5f);
}
}

bool CardsActivity::pebble() const { return m_settings.style == 5 && !m_settings.gameStyle; }
bool CardsActivity::pebbleGrid() const { return pebble() && m_settings.layout == 1; }

namespace {
// A steady "random" number for one bubble, 0..1.
float pebbleSeed(int index, float k) {
    const float v = static_cast<float>(index + 1) * 0.6180339f * k;
    return v - std::floor(v);
}
// A frosted blue pane, lighter in its upper half.
void aeroPane(nxui::Renderer& r, const nxui::Rect& b, float radius, float a) {
    r.drawRoundedRect({b.x, b.y + 4.f, b.width, b.height}, nxui::Color(0.f, 0.08f, 0.2f, 0.25f * a), radius);
    r.drawRoundedRect(b, nxui::Color(0.45f, 0.66f, 0.88f, 0.72f * a), radius);
    r.drawRoundedRect({b.x + 2.f, b.y + 2.f, b.width - 4.f, b.height * 0.46f}, nxui::Color(1.f, 1.f, 1.f, 0.42f * a), radius * 0.8f);
    r.drawRoundedRectOutline(b, nxui::Color(1.f, 1.f, 1.f, 0.85f * a), radius, 1.5f);
}
}

void CardsActivity::drawPebbleSky(nxui::Renderer& r) {
    r.drawGradientRect({0.f, 0.f, 1280.f, 420.f}, nxui::Color(0.18f, 0.66f, 0.92f, 1.f), nxui::Color(0.91f, 0.99f, 1.f, 1.f));
    r.drawGradientRect({0.f, 420.f, 1280.f, 300.f}, nxui::Color(0.25f, 0.78f, 0.86f, 1.f), nxui::Color(0.04f, 0.44f, 0.66f, 1.f));
    // Ripples on the water.
    const float drift = m_settings.motion ? std::sin(m_decoTime * 0.6f) * 14.f : 0.f;
    for (int i = 0; i < 8; ++i) {
        const float x = 60.f + static_cast<float>((i * 317) % 1100), y = 444.f + static_cast<float>((i * 53) % 130);
        r.drawRoundedRect({x + (i % 2 ? drift : -drift), y, 70.f + static_cast<float>((i * 29) % 80), 3.f},
                          nxui::Color(1.f, 1.f, 1.f, 0.4f), 1.5f);
    }
    // Sun, streak and lens flare.
    for (int i = 0; i < 8; ++i) r.drawCircle({1140.f, 70.f}, 190.f - 22.f * static_cast<float>(i), nxui::Color(1.f, 1.f, 0.93f, 0.09f), 64);
    r.drawCircle({1140.f, 70.f}, 30.f, nxui::Color(1.f, 1.f, 1.f, 0.95f), 48);
    r.drawRect({880.f, 69.f, 400.f, 3.f}, nxui::Color(1.f, 1.f, 1.f, 0.45f));
    r.drawCircle({980.f, 170.f}, 30.f, nxui::Color(1.f, 1.f, 1.f, 0.18f), 40);
    r.drawCircle({880.f, 232.f}, 12.f, nxui::Color(0.72f, 1.f, 0.85f, 0.45f), 24);
    r.drawCircle({760.f, 300.f}, 52.f, nxui::Color(1.f, 0.85f, 0.66f, 0.16f), 48);
    r.drawCircle({640.f, 372.f}, 18.f, nxui::Color(0.85f, 0.77f, 1.f, 0.35f), 32);
}

bool CardsActivity::pebbleRect(int index, nxui::Rect& card, float& chosen) {
    const bool grid = pebbleGrid();
    float x = 0.f, y = 0.f, size = kPebbleSize, slot = 0.f;
    if (grid) { // nine to a screen: five over four
        if (index / 9 != sel() / 9) return false;
        const int at = index % 9;
        size = 206.f;
        slot = static_cast<float>(at < 5 ? at : at - 5);
        x = (at < 5 ? 65.f : 183.f) + slot * 236.f;
        y = at < 5 ? 118.f : 358.f;
    } else { // the row holds still while the choice moves across it, then follows
        const float last = std::max(0.f, static_cast<float>(games().size()) - 5.f);
        const float first = std::clamp(m_scroll - 2.f, 0.f, last);
        slot = static_cast<float>(index) - first;
        x = kPebbleLeft + (static_cast<float>(index) - first) * kPebblePitch;
        y = index % 2 ? 290.f : 164.f;
    }
    // A new page: all travel together; each one wobbles its own way as it arrives.
    const float since = m_settings.motion ? std::max(0.f, m_time - m_pebblePageAt) : 2.f;
    const float travel = easeOut(clamp01(since / 0.45f));
    x += (1.f - travel) * 320.f * static_cast<float>(m_pageDir);
    const float ring = since < 1.3f ? std::exp(-3.2f * since) * clamp01((1.3f - since) * 4.f) : 0.f;
    const float phase = 6.28318f * pebbleSeed(index, 3.7f);
    x += 16.f * ring * std::sin(since * (11.f + 6.f * pebbleSeed(index, 5.1f)) + phase);
    y += 20.f * ring * std::sin(since * (13.f + 5.f * pebbleSeed(index, 2.3f)) + phase * 1.7f);
    if (x > 1290.f || x + size < -10.f) return false;
    chosen = clamp01(1.f - std::abs(static_cast<float>(index) - (grid ? static_cast<float>(sel()) : m_scroll)));
    const float bob = m_settings.motion ? 7.f * std::sin(m_decoTime * (1.5f + 0.7f * pebbleSeed(index, 2.9f)) - 0.9f * static_cast<float>(index)) : 0.f;
    const float wobble = 0.12f * ring * std::sin(since * (14.f + 5.f * pebbleSeed(index, 4.3f)) + phase);
    card = scaled({x, y + bob + 60.f * (1.f - easeOut(m_intro)), size, size}, 1.f + 0.07f * chosen + wobble);
    return true;
}

void CardsActivity::drawBubble(nxui::Renderer& r, const Game& g, const nxui::Rect& b, float a) {
    const nxui::Vec2 mid{b.x + b.width * 0.5f, b.y + b.height * 0.5f};
    const float radius = b.width * 0.5f;
    r.drawCircle({mid.x, mid.y + 12.f}, radius, nxui::Color(0.01f, 0.16f, 0.24f, 0.28f * a), 64);
    r.drawCircle(mid, radius + 3.f, nxui::Color(1.f, 1.f, 1.f, 0.9f * a), 64);
    r.drawCircle(mid, radius, nxui::Color(0.21f, 0.82f, 0.73f, a), 64);
    auto it = m_art.find(g.id);
    const nxui::Texture* tex = it != m_art.end() && it->second.card && it->second.card->valid() ? it->second.card.get() : nullptr;
    if (tex) {
        drawCover(r, tex, b, radius, kWhite.withAlpha(a), it->second.kind == ArtKind::Box ? 0.125f : 0.f, 0.f);
    } else {
        const std::string name = fit(m_fBody, g.name, b.width - 36.f);
        textMid(r, m_fBody, name, mid.x - measured(m_fBody, name).x * 0.5f, mid.y, nxui::Color(0.02f, 0.23f, 0.33f, a));
    }
    // Depth: the edge falls into shade, light gathers low down, a shine and a glint sit on top.
    for (int i = 0; i < 6; ++i) {
        const float in = static_cast<float>(i) * 3.f;
        r.drawRoundedRectOutline({b.x + in, b.y + in, b.width - in * 2.f, b.height - in * 2.f},
                                 nxui::Color(0.01f, 0.12f, 0.24f, (0.24f - 0.036f * static_cast<float>(i)) * a), radius - in, 3.5f);
    }
    for (int i = 0; i < 4; ++i) {
        const float w = b.width * (0.56f - 0.09f * static_cast<float>(i)), h = b.height * (0.15f - 0.022f * static_cast<float>(i));
        r.drawRoundedRect({mid.x - w * 0.5f, b.y + b.height * 0.87f - h * 0.5f, w, h}, nxui::Color(1.f, 1.f, 1.f, 0.07f * a), h * 0.5f);
    }
    for (int i = 0; i < 4; ++i) {
        const float w = b.width * (0.68f - 0.05f * static_cast<float>(i)), h = b.height * (0.33f - 0.05f * static_cast<float>(i));
        r.drawRoundedRect({mid.x - w * 0.5f, b.y + b.height * 0.045f, w, h}, nxui::Color(1.f, 1.f, 1.f, 0.13f * a), h * 0.5f);
    }
    r.drawCircle({b.x + b.width * 0.30f, b.y + b.height * 0.21f}, b.width * 0.045f, nxui::Color(1.f, 1.f, 1.f, 0.85f * a), 24);
}

void CardsActivity::drawPebbles(nxui::Renderer& r) {
    auto& page = games();
    const float making = othersAlpha();
    if (pebbleGrid() && sel() / 9 != m_gridPage) { // another screenful: they float in again
        m_pageDir = sel() / 9 > m_gridPage ? 1 : -1;
        m_gridPage = sel() / 9;
        m_pebblePageAt = m_time;
    }
    for (int i = 0; i < static_cast<int>(page.size()); ++i) {
        if (m_leaving && i == m_leaveIndex) continue; // drawn by drawPebbleLaunch
        nxui::Rect b;
        float t = 0.f;
        if (!pebbleRect(i, b, t)) continue;
        const float a = easeOut(m_pageIn) * easeOut(m_intro) * making;
        if (t > 0.01f)
            for (int j = 3; j >= 1; --j)
                r.drawCircle({b.x + b.width * 0.5f, b.y + b.height * 0.5f}, b.width * 0.5f + 7.f * static_cast<float>(j),
                             nxui::Color(1.f, 1.f, 1.f, 0.22f * t * a), 64);
        drawBubble(r, page[(size_t)i], b, a);
    }
}

void CardsActivity::drawPebblePanel(nxui::Renderer& r, float a) {
    const Game* g = current();
    if (!g || a <= 0.01f) return;
    if (pebbleGrid()) return drawPebbleName(r, a);
    const nxui::Rect bar{40.f, 588.f, 1200.f, 104.f};
    pebbleGlass(r, bar, 28.f, a);
    const nxui::Color ink(0.02f, 0.23f, 0.33f, a);
    const float cy = bar.y + bar.height * 0.5f;
    float nameX = bar.x + 24.f;
    if (const nxui::Texture* icon = gameIconTexture()) {
        const float aspect = icon->height() > 0 ? static_cast<float>(icon->width()) / static_cast<float>(icon->height()) : 1.f;
        float h = bar.height - 10.f, w = h * aspect;
        if (w > 240.f) { // a very wide logo: the width is the limit
            w = 240.f;
            h = w / aspect;
        }
        const nxui::Rect at{bar.x + 12.f, cy - h * 0.5f, w, h};
        r.drawTextureRounded(icon, at, std::abs(aspect - 1.f) < 0.05f ? 14.f : 0.f, kWhite.withAlpha(a));
        nameX = at.x + at.width + 18.f;
    }
    const std::string name = fit(m_fTitle, g->name, 760.f - nameX);
    textMid(r, m_fTitle, name, nameX, cy, ink);
    auto column = [&](float right, const std::string& label, const std::string& value) {
        textMid(r, m_fBody, label, right - measured(m_fBody, label).x * 0.75f, cy - 18.f, ink, 0.75f);
        textMid(r, m_fBody, value, right - measured(m_fBody, value).x, cy + 14.f, ink);
    };
    std::string when = lastPlayed(g->lastPlayed);
    const std::string said = "Last played "; // the heading says it already
    if (when.rfind(said, 0) == 0) when.erase(0, said.size());
    column(950.f, "TOTAL PLAYED", g->playSeconds ? playTime(g->playSeconds) : std::string("-"));
    column(1220.f, "LAST PLAYED", fit(m_fBody, when, 230.f));
}

// Opening: the pebble floats to the middle, flips over, then its glass back fills the screen.
void CardsActivity::drawPebbleLaunch(nxui::Renderer& r) {
    const float t = clamp01(m_leaveT);
    const Game* g = m_leaveIndex >= 0 && m_leaveIndex < static_cast<int>(games().size()) ? &games()[(size_t)m_leaveIndex] : nullptr;
    if (g) {
        const float go = easeInOut(t / 0.35f);
        const nxui::Rect middle{640.f - 150.f, 360.f - 150.f, 300.f, 300.f};
        const nxui::Rect at = lerpRect(m_leaveFrom, middle, go);
        const float turn = easeInOut((t - 0.3f) / 0.42f) * 9.42478f; // one and a half turns: it ends on its back
        const float face = std::cos(turn);
        const float grow = smoothstep(0.7f, 0.92f, t);
        const float w = std::max(10.f, at.width * std::abs(face)) + grow * 1400.f, hgt = at.height + grow * 1100.f;
        const nxui::Vec2 mid{at.x + at.width * 0.5f, at.y + at.height * 0.5f};
        const nxui::Rect side{mid.x - w * 0.5f, mid.y - hgt * 0.5f, w, hgt};
        const float radius = std::min(w, hgt) * 0.5f;
        r.drawRoundedRect({side.x - 3.f, side.y - 3.f, side.width + 6.f, side.height + 6.f}, nxui::Color(1.f, 1.f, 1.f, 0.9f), radius + 3.f);
        auto it = m_art.find(g->id);
        const nxui::Texture* tex = it != m_art.end() && it->second.card && it->second.card->valid() ? it->second.card.get() : nullptr;
        r.drawRoundedRect(side, face >= 0.f ? nxui::Color(0.21f, 0.82f, 0.73f, 1.f) : nxui::Color(0.66f, 0.89f, 0.98f, 1.f), radius);
        if (face >= 0.f && tex)
            drawCover(r, tex, side, radius, kWhite, it->second.kind == ArtKind::Box ? 0.125f : 0.f, 0.f);
        r.drawRoundedRect({side.x + side.width * 0.18f, side.y + 10.f, side.width * 0.64f, side.height * 0.24f},
                          nxui::Color(1.f, 1.f, 1.f, 0.4f), std::min(side.width * 0.32f, side.height * 0.12f));
    }
    const float black = m_left ? 1.f : smoothstep(0.82f, 1.f, t);
    if (black > 0.f) r.drawRect({0.f, 0.f, 1280.f, 720.f}, nxui::Color(0.f, 0.f, 0.f, black));
}

void CardsActivity::drawPebbleName(nxui::Renderer& r, float a) {
    const Game* g = current();
    if (!g) return;
    const std::string name = fit(m_fTitle, g->name, 700.f);
    const float w = measured(m_fTitle, name).x + 64.f;
    const nxui::Rect label{640.f - w * 0.5f, 624.f, w, 60.f};
    aeroPane(r, label, 30.f, a);
    textMid(r, m_fTitle, name, label.x + 32.f, label.y + 30.f, nxui::Color(0.02f, 0.15f, 0.28f, a));
}

// The top bar: separate glass bubbles for category, time and battery, music and settings.
void CardsActivity::drawPebbleTop(nxui::Renderer& r, float a) {
    if (a <= 0.001f) return;
    const nxui::Color ink(0.02f, 0.15f, 0.28f, a);
    const bool top = m_zone == Zone::Top;
    auto focus = [&](const nxui::Rect& b, int which, float radius) {
        if (top && m_topSel == which)
            r.drawRoundedRectOutline({b.x - 5.f, b.y - 5.f, b.width + 10.f, b.height + 10.f}, accent(a), radius + 5.f, 3.f);
    };
    const nxui::Rect category{24.f, 19.f, 232.f, 52.f};
    pebbleGlass(r, category, 26.f, a);
    const std::string name = fit(m_fPill, pageName(m_page), 200.f);
    textMid(r, m_fPill, name, category.x + (category.width - measured(m_fPill, name).x) * 0.5f, 45.f, ink);
    focus(category, kTopSort, 26.f);

    const float wClock = measured(m_fPill, m_clock).x, wBattery = measured(m_fPill, m_battery).x;
    const nxui::Rect status{1096.f - (wClock + wBattery + 108.f), 19.f, wClock + wBattery + 108.f, 52.f};
    pebbleGlass(r, status, 26.f, a);
    textMid(r, m_fPill, m_clock, status.x + 18.f, 45.f, ink);
    switchu::battery_drawing::drawBattery(r, {status.x + 36.f + wClock, 34.f, 42.f, 22.f},
                                          m_battery.empty() ? -1 : std::atoi(m_battery.c_str()), m_charging, a);
    textMid(r, m_fPill, m_battery, status.x + 90.f + wClock, 45.f, ink);

    for (int which : {kTopMusic, kTopGear}) {
        const float cx = topX(which);
        const nxui::Rect b{cx - 30.f, 15.f, 60.f, 60.f};
        pebbleGlass(r, b, 30.f, a);
        icon(r, which == kTopMusic ? "music" : "gear", cx, 45.f, 32.f, ink);
        focus(b, which, 30.f);
    }
}

// ---------------------------------------------------------------- animated (GIF) wallpapers

namespace {
constexpr size_t kAnimFrames = 32;          // kept frames (longer ones are thinned out)
constexpr int kAnimWidth = 640;             // and their width, to fit HOME's memory
constexpr size_t kAnimDecodeLimit = 80u << 20;

// How many pictures a GIF holds, read from its blocks without decoding them.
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
            if (size <= 0 || size > (32 << 20)) return out;
            std::vector<std::uint8_t> data(static_cast<size_t>(size));
            in.seekg(0);
            if (!in.read(reinterpret_cast<char*>(data.data()), size)) return out;
            int w = 0, h = 0, n = 0, ch = 0;
            const size_t count = gifFrameCount(data);
            if (count < 2 || !stbi_info_from_memory(data.data(), static_cast<int>(data.size()), &w, &h, &ch)) return out;
            if (w <= 0 || h <= 0 || static_cast<size_t>(w) * h * 4 > kAnimDecodeLimit / count) return out; // too big: stays still
            int* delays = nullptr;
            const std::unique_ptr<stbi_uc, void (*)(void*)> all(
                stbi_load_gif_from_memory(data.data(), static_cast<int>(data.size()), &delays, &w, &h, &n, &ch, 4), stbi_image_free);
            const std::unique_ptr<int, void (*)(void*)> times(delays, stbi_image_free);
            if (!all || !times || n < 2) return out;
            const int step = static_cast<int>((static_cast<size_t>(n) + kAnimFrames - 1) / kAnimFrames);
            float end = 0.f;
            for (int i = 0; i < n; i += step) {
                const stbi_uc* src = all.get() + static_cast<size_t>(w) * h * 4 * i;
                Pixels px;
                int fw = w, fh = h;
                if (fw > kAnimWidth) px.rgba = scaledDown(src, fw, fh, kAnimWidth);
                else px.rgba.assign(src, src + static_cast<size_t>(fw) * fh * 4);
                px.w = fw;
                px.h = fh;
                for (int j = i; j < std::min(n, i + step); ++j) end += delays[j] > 10 ? static_cast<float>(delays[j]) / 1000.f : 0.1f;
                out.frames.push_back(std::move(px));
                out.ends.push_back(end);
            }
        } catch (const std::bad_alloc&) {
            out = {};
        }
        return out;
    });
}

// One frame is uploaded at a time, so loading never stalls the screen.
void CardsActivity::updateAnimation() {
    if (m_animJob.valid() && m_animJob.wait_for(std::chrono::seconds(0)) == std::future_status::ready) m_animPending = m_animJob.get();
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
