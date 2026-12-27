// Pebble's lock screen: your picture on a page in a dark frame, its top-right
// corner lifted. Peel it (a finger, or any button) and the wallpaper is under
// it; then the password, if there is one. Included from PebbleHome.inc.

namespace {
const nxui::Rect kPage{36.f, 28.f, 1208.f, 664.f};
constexpr float kPageRadius = 26.f;
constexpr float kPi = 3.14159265f;
constexpr float kRevealFor = 1.3f; // HOME's parts appearing, all done by then
const nxui::Vec2 kRestPull{-128.f, 104.f}; // from the page's corner to where its tip lies

nxui::Vec2 unit(const nxui::Vec2& v) {
    const float len = std::sqrt(v.x * v.x + v.y * v.y);
    return len > 0.001f ? nxui::Vec2{v.x / len, v.y / len} : nxui::Vec2{-0.776f, 0.631f};
}

// The page only comes away towards the left and down, and never quite to nothing.
nxui::Vec2 heldPull(nxui::Vec2 v) {
    v.x = std::min(v.x, -30.f);
    v.y = std::max(v.y, 0.f);
    const float len = std::sqrt(v.x * v.x + v.y * v.y);
    if (len < 60.f) v = {v.x * 60.f / len, v.y * 60.f / len};
    return v;
}

// How far that way the corner has to go for the whole page to be off.
float fullPull(const nxui::Vec2& dir) {
    return 2.f * (std::abs(dir.x) * kPage.width + std::abs(dir.y) * kPage.height) - kPi * 64.f + 40.f;
}

// 0 at rest .. 1 off.
float peeled(const nxui::Vec2& pull) {
    const float rest = std::sqrt(kRestPull.x * kRestPull.x + kRestPull.y * kRestPull.y);
    const float len = std::sqrt(pull.x * pull.x + pull.y * pull.y);
    const float q = (len - rest) / (fullPull(unit(pull)) - rest);
    return q > 0.999f ? 1.f : std::max(0.f, q);
}

using Poly = std::vector<nxui::Vec2>;

// The page's outline, round corners, clockwise from the top left.
Poly pageOutline() {
    Poly out;
    const float l = kPage.x + kPageRadius, t = kPage.y + kPageRadius;
    const float rt = kPage.x + kPage.width - kPageRadius, b = kPage.y + kPage.height - kPageRadius;
    const nxui::Vec2 mids[4] = {{l, t}, {rt, t}, {rt, b}, {l, b}};
    for (int c = 0; c < 4; ++c)
        for (int i = 0; i <= 6; ++i) {
            const float at = kPi + kPi * 0.5f * (static_cast<float>(c) + static_cast<float>(i) / 6.f);
            out.push_back({mids[c].x + kPageRadius * std::cos(at), mids[c].y + kPageRadius * std::sin(at)});
        }
    return out;
}

// What of a convex shape lies where sign * (dot(p, n) - at) >= 0.
Poly clipPoly(const Poly& in, const nxui::Vec2& n, float at, float sign) {
    Poly out;
    for (size_t i = 0; i < in.size(); ++i) {
        const nxui::Vec2 a = in[i], b = in[(i + 1) % in.size()];
        const float da = sign * (a.x * n.x + a.y * n.y - at), db = sign * (b.x * n.x + b.y * n.y - at);
        if (da >= 0.f) out.push_back(a);
        if ((da < 0.f) != (db < 0.f)) {
            const float k = da / (da - db);
            out.push_back({a.x + (b.x - a.x) * k, a.y + (b.y - a.y) * k});
        }
    }
    return out;
}

// A convex shape, each corner asked where it is drawn, what it samples and its colour.
template <class At>
void fillPoly(nxui::Renderer& r, const nxui::Texture* tex, const Poly& poly, At at) {
    if (poly.size() < 3) return;
    nxui::Vec2 p[3], uv[3];
    nxui::Color c[3] = {nxui::Color::white(), nxui::Color::white(), nxui::Color::white()};
    at(poly[0], p[0], uv[0], c[0]);
    for (size_t i = 1; i + 1 < poly.size(); ++i) {
        at(poly[i], p[1], uv[1], c[1]);
        at(poly[i + 1], p[2], uv[2], c[2]);
        r.drawTriangleEx(tex, p, uv, c);
    }
}
}

void CardsActivity::resetPeel(bool open) {
    m_peel = open ? 1.f : 0.f;
    m_peelOpen = open;
    m_peelDrag = false;
    m_pull = kRestPull;
    if (open) {
        const nxui::Vec2 dir = unit(kRestPull);
        const float full = fullPull(dir);
        m_pull = {dir.x * full, dir.y * full};
    }
    m_pullVel = {0.f, 0.f};
    m_fling = 0.f;
    m_revealAt = -100.f;
}

// The page follows the finger: where it pulls is where the corner goes, as fast as it goes.
// Let go far enough (or with a flick) and it carries on off; otherwise it falls back.
bool CardsActivity::pebbleLockGate(float dt) {
    auto& in = app().input();
    using B = nxui::Button;
    bool password = false;
#ifdef SWITCHU_MENU
    password = m_pwSet || m_pwSetup;
#endif
    if (password && m_peelOpen && m_peel >= 1.f) return false; // the password's turn
    const float right = kPage.x + kPage.width, top = kPage.y;
    if (m_lockIn > 0.25f) {
        if (in.touchDown()) { // grab it, wherever it is (also on its way off or back)
            m_peelDrag = true;
            m_peelOpen = false;
            m_fingerAt = {in.touchX(), in.touchY()};
            m_grab = {right + m_pull.x - m_fingerAt.x, top + m_pull.y - m_fingerAt.y};
            m_grabbed = std::sqrt(m_grab.x * m_grab.x + m_grab.y * m_grab.y) < 280.f;
            m_pullVel = {0.f, 0.f};
        }
        if (m_peelDrag && in.isTouching()) {
            const nxui::Vec2 finger{in.touchX(), in.touchY()};
            const nxui::Vec2 step{finger.x - m_fingerAt.x, finger.y - m_fingerAt.y};
            m_fingerAt = finger;
            if (m_grabbed) { // caught near the corner: it settles right under the finger
                const float keep = std::exp(-std::sqrt(step.x * step.x + step.y * step.y) / 90.f);
                m_grab = {m_grab.x * keep, m_grab.y * keep};
            }
            const nxui::Vec2 was = m_pull;
            m_pull = heldPull({finger.x + m_grab.x - right, finger.y + m_grab.y - top});
            if (dt > 0.f) { // how fast the finger has it going
                const float mix = std::min(1.f, dt * 25.f);
                m_pullVel = {m_pullVel.x + ((m_pull.x - was.x) / dt - m_pullVel.x) * mix,
                             m_pullVel.y + ((m_pull.y - was.y) / dt - m_pullVel.y) * mix};
            }
        }
        if (m_peelDrag && (in.touchUp() || !in.isTouching())) {
            m_peelDrag = false;
            const nxui::Vec2 dir = unit(m_pull);
            const float along = m_pullVel.x * dir.x + m_pullVel.y * dir.y;
            const float reach = std::sqrt(m_pull.x * m_pull.x + m_pull.y * m_pull.y);
            const bool tapped = std::abs(in.touchDeltaX()) < 20.f && std::abs(in.touchDeltaY()) < 20.f
                                && in.touchStartX() > 1000.f && in.touchStartY() < 260.f;
            if (tapped || (along > -350.f && reach + along * 0.22f > 440.f)) {
                m_peelOpen = true;
                m_fling = std::clamp(along, tapped ? 300.f : 900.f, 5000.f);
                m_audio.play("activation");
            }
        }
        if (!m_peelOpen) {
            bool pressed = false;
            for (B b : {B::A, B::B, B::X, B::Y, B::L, B::R, B::ZL, B::ZR, B::Plus, B::Minus,
                        B::DUp, B::DDown, B::DLeft, B::DRight})
                pressed |= in.isDown(b);
            if (pressed) {
                m_peelOpen = true;
                m_peelDrag = false;
                m_fling = 300.f;
                m_audio.play("activation");
            }
        }
    }
    if (!m_peelDrag) {
        if (m_peelOpen) { // carries on the way it was going, gathering speed
            const nxui::Vec2 dir = unit(m_pull);
            const float full = fullPull(dir);
            float reach = std::sqrt(m_pull.x * m_pull.x + m_pull.y * m_pull.y);
            m_fling = std::min(5000.f, m_fling + 4500.f * dt);
            reach = m_settings.motion ? std::min(full, reach + m_fling * dt) : full;
            m_pull = {dir.x * reach, dir.y * reach};
        } else if (!m_settings.motion) {
            m_pull = kRestPull;
            m_pullVel = {0.f, 0.f};
        } else { // falls back, keeping the speed it was let go with
            for (float left = std::min(dt, 0.1f); left > 0.f; left -= 1.f / 120.f) {
                const float h = std::min(left, 1.f / 120.f);
                m_pullVel.x += ((kRestPull.x - m_pull.x) * 121.f - m_pullVel.x * 22.f) * h;
                m_pullVel.y += ((kRestPull.y - m_pull.y) * 121.f - m_pullVel.y * 22.f) * h;
                m_pull = heldPull({m_pull.x + m_pullVel.x * h, m_pull.y + m_pullVel.y * h});
            }
        }
    }
    m_peel = peeled(m_pull);
    if (!password && m_peelOpen && m_peel >= 1.f && m_unlockT < 0.f) beginUnlock();
    return true;
}

void CardsActivity::drawPebbleLock(nxui::Renderer& r) {
    if (!m_peelFonts) {
        m_peelFonts = true;
        const std::string fonts = std::string(kAssets) + "fonts/";
        m_fPeelTime.load(app().gpu(), app().renderer(), fonts + "Inter-500.ttf", 128);
        m_fPeelDate.load(app().gpu(), app().renderer(), fonts + "Inter-500.ttf", 40);
    }
    drawPebbleSky(r); // what's under the page

    const float q = clamp01(m_peel);
    const float cover = 1.f - smoothstep(0.7f, 1.f, q); // the frame, gone once the page is
    const Poly page = pageOutline();
    const float right = kPage.x + kPage.width, bottom = kPage.y + kPage.height;

    // The dark surround, its inside corners round.
    if (cover > 0.f) {
        const nxui::Color dark(0.015f, 0.02f, 0.03f, cover);
        r.drawRect({0.f, 0.f, 1280.f, kPage.y}, dark);
        r.drawRect({0.f, bottom, 1280.f, 720.f - bottom}, dark);
        r.drawRect({0.f, kPage.y, kPage.x, kPage.height}, dark);
        r.drawRect({right, kPage.y, 1280.f - right, kPage.height}, dark);
        const nxui::Vec2 corners[4] = {{kPage.x, kPage.y}, {right, kPage.y}, {right, bottom}, {kPage.x, bottom}};
        for (int c = 0; c < 4; ++c)
            for (int i = 0; i < 6; ++i)
                r.drawTriangle(corners[c], page[(size_t)(c * 7 + i)], page[(size_t)(c * 7 + i + 1)], dark);
    }

    // Where the corner has got to, and the fold that takes it there: the page
    // curls over a roller and lies back on itself.
    const float breathe = m_settings.motion && !m_peelDrag ? std::sin(m_decoTime * 2.f) * 7.f * (1.f - clamp01(q * 8.f)) : 0.f;
    const nxui::Vec2 corner{right, kPage.y};
    const nxui::Vec2 tip{corner.x + m_pull.x - breathe, corner.y + m_pull.y + breathe * 0.8f};
    const float dx = corner.x - tip.x, dy = corner.y - tip.y;
    const float length = std::sqrt(dx * dx + dy * dy);
    const nxui::Vec2 n{dx / length, dy / length};
    const float roll = std::min(14.f + length * 0.05f, std::min(64.f, length / (kPi * 1.6f)));
    const float fold = corner.x * n.x + corner.y * n.y - (length + kPi * roll) * 0.5f; // the fold line, along n
    auto depth = [&](const nxui::Vec2& p) { return p.x * n.x + p.y * n.y - fold; }; // past the fold
    auto band = [&](float from, float to) {
        return clipPoly(clipPoly(page, n, fold + from, 1.f), n, fold + to, -1.f);
    };
    auto moved = [&](const nxui::Vec2& p, float to) {
        const float by = to - depth(p);
        return nxui::Vec2{p.x + n.x * by, p.y + n.y * by};
    };

    const nxui::Texture* pic = m_lockTex && m_lockTex->valid() ? m_lockTex.get() : nullptr;
    const float tw = pic ? static_cast<float>(pic->width()) : 1.f, th = pic ? static_cast<float>(pic->height()) : 1.f;
    const float fill = pic ? std::max(kPage.width / tw, kPage.height / th) : 1.f;
    auto face = [&](const nxui::Vec2& p, nxui::Vec2& uv, nxui::Color& c, float light) {
        if (pic) {
            uv = {((p.x - (kPage.x + kPage.width * 0.5f)) / fill + tw * 0.5f) / tw,
                  ((p.y - (kPage.y + kPage.height * 0.5f)) / fill + th * 0.5f) / th};
            c = nxui::Color(light, light, light, 1.f);
        } else { // no picture chosen: deep blue
            const float k = clamp01((p.y - kPage.y) / kPage.height);
            uv = {0.f, 0.f};
            c = nxui::Color((0.05f - 0.03f * k) * light, (0.13f - 0.09f * k) * light, (0.26f - 0.18f * k) * light, 1.f);
        }
    };

    // The part still lying flat.
    fillPoly(r, pic, clipPoly(page, n, fold, -1.f), [&](const nxui::Vec2& s, nxui::Vec2& p, nxui::Vec2& uv, nxui::Color& c) {
        p = s;
        face(s, uv, c, 1.f);
    });

    // The clock and the date, bottom left, printed on the page: gone as it lifts.
    const float ink = easeOut(m_lockIn) * (1.f - smoothstep(0.04f, 0.3f, q));
    if (ink > 0.01f) {
        std::string time = m_clock, half;
        const size_t space = time.find(' ');
        if (space != std::string::npos) {
            half = time.substr(space + 1);
            time.erase(space);
        }
        char date[48] = "";
        const std::time_t now = std::time(nullptr);
        if (const std::tm* tm = std::localtime(&now)) {
            static const char* const kDays[] = {"Sunday", "Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday"};
            static const char* const kMonths[] = {"January", "February", "March", "April", "May", "June", "July",
                                                  "August", "September", "October", "November", "December"};
            std::snprintf(date, sizeof(date), "%s %d (%s)", tr(kMonths[tm->tm_mon]).c_str(), tm->tm_mday,
                          tr(kDays[tm->tm_wday]).c_str());
        }
        const float x = kPage.x + 52.f;
        const nxui::Color shade(0.f, 0.f, 0.f, 0.45f * ink), white(1.f, 1.f, 1.f, ink);
        textMid(r, m_fPeelDate, date, x + 7.f, 526.f + 2.f, shade);
        textMid(r, m_fPeelDate, date, x + 5.f, 526.f, white);
        textMid(r, m_fPeelTime, time, x + 2.f, 610.f + 3.f, shade);
        textMid(r, m_fPeelTime, time, x, 610.f, white);
        if (!half.empty()) {
            const float after = x + measured(m_fPeelTime, time).x + 16.f;
            textMid(r, m_fPeelDate, half, after + 2.f, 634.f + 2.f, shade);
            textMid(r, m_fPeelDate, half, after, 634.f, white);
        }
    }
    if (cover > 0.f) r.drawRoundedRectOutline(kPage, nxui::Color(0.75f, 0.82f, 0.9f, 0.4f * cover), kPageRadius, 2.f);

    if (q < 1.f) {
        // The shadow in the opening, under the curl.
        const float reach = roll * 2.6f + 28.f;
        fillPoly(r, nullptr, band(0.f, reach), [&](const nxui::Vec2& s, nxui::Vec2& p, nxui::Vec2& uv, nxui::Color& c) {
            p = s;
            uv = {0.f, 0.f};
            c = nxui::Color(0.f, 0.02f, 0.06f, 0.55f * (1.f - clamp01(depth(s) / reach)));
        });
        // And on the page, beside the fold.
        fillPoly(r, nullptr, band(-44.f, 0.f), [&](const nxui::Vec2& s, nxui::Vec2& p, nxui::Vec2& uv, nxui::Color& c) {
            p = s;
            uv = {0.f, 0.f};
            c = nxui::Color(0.f, 0.f, 0.f, 0.38f * clamp01(1.f + depth(s) / 44.f));
        });
        // The flap's own shadow, thrown a little down and left.
        const Poly flap = clipPoly(page, n, fold + kPi * roll, 1.f);
        for (int k = 1; k <= 3; ++k)
            fillPoly(r, nullptr, flap, [&](const nxui::Vec2& s, nxui::Vec2& p, nxui::Vec2& uv, nxui::Color& c) {
                p = moved(s, -(depth(s) - kPi * roll));
                p.x -= 6.f * static_cast<float>(k);
                p.y += 8.f * static_cast<float>(k);
                uv = {0.f, 0.f};
                c = nxui::Color(0.f, 0.f, 0.f, 0.09f);
            });
        // Up the roller: the picture, darkening as it turns away.
        constexpr int kSteps = 7;
        for (int i = 0; i < kSteps; ++i) {
            const float from = kPi * 0.5f * roll * i / kSteps, to = kPi * 0.5f * roll * (i + 1) / kSteps;
            fillPoly(r, pic, band(from, to), [&](const nxui::Vec2& s, nxui::Vec2& p, nxui::Vec2& uv, nxui::Color& c) {
                const float turn = std::clamp(depth(s) / roll, 0.f, kPi * 0.5f);
                p = moved(s, roll * std::sin(turn));
                const float s2 = std::sin(turn);
                face(s, uv, c, 1.f - 0.55f * s2 * s2);
            });
        }
        // Over the top: the page's glossy back.
        auto back = [](float light) { return nxui::Color(0.80f * light, 0.83f * light, 0.87f * light, 1.f); };
        for (int i = 0; i < kSteps; ++i) {
            const float from = kPi * roll * (0.5f + 0.5f * i / kSteps), to = kPi * roll * (0.5f + 0.5f * (i + 1) / kSteps);
            fillPoly(r, nullptr, band(from, to), [&](const nxui::Vec2& s, nxui::Vec2& p, nxui::Vec2& uv, nxui::Color& c) {
                const float turn = std::clamp(depth(s) / roll, kPi * 0.5f, kPi);
                p = moved(s, roll * std::sin(turn));
                uv = {0.f, 0.f};
                const float k = (turn - kPi * 0.5f) / (kPi * 0.5f); // 0 at the edge of the roll, 1 flat
                const float shine = std::exp(-18.f * (k - 0.6f) * (k - 0.6f));
                c = back(0.55f + 0.3f * k + 0.35f * shine);
            });
        }
        // Lying back over itself.
        fillPoly(r, nullptr, flap, [&](const nxui::Vec2& s, nxui::Vec2& p, nxui::Vec2& uv, nxui::Color& c) {
            const float past = depth(s) - kPi * roll;
            p = moved(s, -past);
            uv = {0.f, 0.f};
            c = back(0.85f + 0.22f * clamp01(past / 420.f));
        });
        // Its cut edges catch the light (and are softened by it).
        for (size_t i = 0; i < page.size(); ++i) {
            nxui::Vec2 a = page[i], b = page[(i + 1) % page.size()];
            const float from = kPi * roll;
            float da = depth(a) - from, db = depth(b) - from;
            if (da < 0.f && db < 0.f) continue;
            if (da < 0.f) a = {a.x + (b.x - a.x) * da / (da - db), a.y + (b.y - a.y) * da / (da - db)}, da = 0.f;
            if (db < 0.f) b = {b.x + (a.x - b.x) * db / (db - da), b.y + (a.y - b.y) * db / (db - da)}, db = 0.f;
            r.drawLine(moved(a, -std::max(0.f, depth(a) - from)), moved(b, -std::max(0.f, depth(b) - from)),
                       nxui::Color(1.f, 1.f, 1.f, 0.75f), 1.6f);
        }
    }

#ifdef SWITCHU_MENU
    if ((m_pwSet || m_pwSetup) && m_peelOpen) { // the password, over the wallpaper
        const float a = smoothstep(0.75f, 1.f, q);
        if (a > 0.01f) {
            const nxui::Rect panel{250.f, 236.f, 780.f, 250.f};
            r.drawRoundedRect(panel, nxui::Color(0.02f, 0.09f, 0.18f, 0.55f * a), 34.f);
            r.drawRoundedRectOutline(panel, nxui::Color(0.85f, 0.94f, 1.f, 0.4f * a), 34.f, 1.5f);
            const std::string prompt = m_pw.prompt();
            textMid(r, m_fLabel, prompt, 640.f - measured(m_fLabel, prompt).x * 0.5f, 292.f,
                    (m_pw.wrong > 0.f ? kRed : kWhite).withAlpha(a));
            switchu::lockpw::drawDots(r, m_pw, 362.f, a, m_decoTime);
            const std::string hint = m_pwSetup ? "A Done    B Clear (again to stop)" : "B Clear (again to go back)";
            textMid(r, m_fBody, hint, 640.f - measured(m_fBody, hint).x * 0.5f, 438.f, kMuted.withAlpha(a));
        }
    }
#endif
    if (m_lockIn < 1.f) r.drawRect({0.f, 0.f, 1280.f, 720.f}, nxui::Color(0.f, 0.f, 0.f, 1.f - easeOut(m_lockIn)));
}

// ---------------------------------------------------------------- HOME appearing

bool CardsActivity::pebbleRevealing() const {
    return pebble() && m_settings.motion && m_time - m_revealAt >= 0.f && m_time - m_revealAt < kRevealFor;
}

// One bubble (slot 0..13 of its screen) on its way in: moves and sizes `card`.
void CardsActivity::pebbleReveal(int slot, nxui::Rect& card, float& alpha) const {
    const float since = m_time - m_revealAt;
    const nxui::Vec2 spot = pebbleSpot(slot);
    const float column = clamp01((spot.x - 228.f) / 824.f); // left 0 .. right 1
    nxui::Vec2 mid{card.x + card.width * 0.5f, card.y + card.height * 0.5f};
    float w = card.width, h = card.height;
    switch (m_settings.unlockAnim) {
    case 1: { // Rain drop: they fall in, column by column, and bounce
        const float u = clamp01((since - 0.3f * column - 0.12f * pebbleSeed(slot, 2.1f)) / 0.75f);
        const float fall = u < 0.6f ? 1.f - (u / 0.6f) * (u / 0.6f) : -0.09f * std::sin((u - 0.6f) / 0.4f * kPi);
        mid.y -= 620.f * fall;
        const float splat = u > 0.6f ? 0.16f * std::sin((u - 0.6f) / 0.4f * kPi * 2.f) * (1.f - u) * 2.f : 0.f;
        w *= 1.f + splat;
        h *= 1.f - splat;
        alpha = clamp01(u * 5.f);
        break;
    }
    case 2: { // Float up: like bubbles from below
        const float u = clamp01((since - 0.35f * pebbleSeed(slot, 3.3f)) / 0.85f);
        mid.y += 560.f * (1.f - easeOutBack(u));
        mid.x += 34.f * (1.f - u) * std::sin(u * 9.f + 6.28318f * pebbleSeed(slot, 1.7f));
        alpha = clamp01(u * 3.f);
        break;
    }
    case 3: { // Burst: out of the middle of the screen
        const float u = clamp01((since - 0.02f * static_cast<float>(slot % 5)) / 0.7f);
        const float k = easeOutBack(u);
        mid = {640.f + (mid.x - 640.f) * k, 394.f + (mid.y - 394.f) * k};
        const float size = 0.15f + 0.85f * easeOut(u);
        w *= size;
        h *= size;
        alpha = clamp01(u * 3.f);
        break;
    }
    case 4: { // Flip: each turns to face you, left to right
        const float u = clamp01((since - 0.45f * column - 0.04f * static_cast<float>(slot >= 5 && slot < 9)) / 0.6f);
        w *= std::abs(std::sin(kPi * 0.5f * easeOutBack(u)));
        h *= 1.f + 0.12f * std::sin(kPi * u);
        alpha = u > 0.f ? clamp01(u * 4.f) : 0.f;
        break;
    }
    default: { // Bubble pop: one after another
        const float u = clamp01((since - 0.045f * static_cast<float>(slot)) / 0.5f);
        const float size = std::max(0.f, easeOutBack(u));
        const float wob = 0.14f * std::sin(u * kPi * 3.f) * (1.f - u);
        w *= size * (1.f + wob);
        h *= size * (1.f - wob);
        alpha = clamp01(u * 4.f);
        break;
    }
    }
    card = {mid.x - w * 0.5f, mid.y - h * 0.5f, w, h};
}
