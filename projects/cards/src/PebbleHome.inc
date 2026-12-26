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
    // The row holds still while the choice moves across it, then follows.
    const float last = std::max(0.f, static_cast<float>(games().size()) - 5.f);
    const float first = std::clamp(m_scroll - 2.f, 0.f, last);
    const float slot = static_cast<float>(index) - first;
    // A new page: the bubbles float in one after another, overshoot and wobble to rest.
    const float since = m_time - m_pebblePageAt - 0.06f * std::clamp(slot, 0.f, 5.f);
    const float k = m_settings.motion ? clamp01(since / 0.75f) : 1.f;
    const float away = 1.f - easeOutBack(k);
    const float x = kPebbleLeft + slot * kPebblePitch + away * 260.f * static_cast<float>(m_pageDir);
    if (x > 1290.f || x + kPebbleSize < -10.f) return false;
    chosen = clamp01(1.f - std::abs(static_cast<float>(index) - m_scroll));
    const float bob = m_settings.motion ? 7.f * std::sin(m_decoTime * 1.85f - 0.9f * static_cast<float>(index)) : 0.f;
    const float drift = away * (index % 2 ? 70.f : -70.f);
    const float wobble = 0.12f * std::sin(k * 9.42478f) * (1.f - k);
    const float y = (index % 2 ? 290.f : 164.f) + bob + drift + 60.f * (1.f - easeOut(m_intro));
    card = scaled({x, y, kPebbleSize, kPebbleSize}, 1.f + 0.07f * chosen + wobble);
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
    // The shine.
    const float w = b.width * 0.62f, h = b.height * 0.26f;
    r.drawRoundedRect({mid.x - w * 0.5f, b.y + 8.f, w, h}, nxui::Color(1.f, 1.f, 1.f, 0.38f * a), h * 0.5f);
}

void CardsActivity::drawPebbles(nxui::Renderer& r) {
    auto& page = games();
    const float making = othersAlpha();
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

// Opening: the bubble floats to the middle, swells, and pops into rings of water.
void CardsActivity::drawPebbleLaunch(nxui::Renderer& r) {
    const float t = clamp01(m_leaveT);
    const Game* g = m_leaveIndex >= 0 && m_leaveIndex < static_cast<int>(games().size()) ? &games()[(size_t)m_leaveIndex] : nullptr;
    if (g) {
        const float go = easeInOut(t / 0.45f), pop = smoothstep(0.45f, 0.6f, t);
        const nxui::Rect middle{640.f - 150.f, 360.f - 150.f, 300.f, 300.f};
        if (pop < 1.f)
            drawBubble(r, *g, scaled(lerpRect(m_leaveFrom, middle, go), 1.f + 0.35f * pop), 1.f - pop);
        for (int i = 0; i < 3; ++i) {
            const float k = clamp01((t - 0.48f - 0.08f * static_cast<float>(i)) / 0.4f);
            if (k <= 0.f || k >= 1.f) continue;
            const float d = 300.f + 900.f * easeOut(k);
            r.drawRoundedRectOutline({640.f - d * 0.5f, 360.f - d * 0.5f, d, d}, nxui::Color(1.f, 1.f, 1.f, 0.8f * (1.f - k)), d * 0.5f, 5.f);
        }
    }
    const float black = m_left ? 1.f : smoothstep(0.75f, 1.f, t);
    if (black > 0.f) r.drawRect({0.f, 0.f, 1280.f, 720.f}, nxui::Color(0.f, 0.f, 0.f, black));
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
