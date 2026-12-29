// Pebble's lock screen: your picture on a page in a dark frame, its top-right
// corner lifted. Peel it (a finger, or any button) and the wallpaper is under
// it; then the password, if there is one. Included from PebbleHome.inc.

namespace {
const nxui::Rect kPage{36.f, 28.f, 1208.f, 664.f};
constexpr float kPageRadius = 26.f;
constexpr float kPi = 3.14159265f;
constexpr float kRevealFor = 0.9f; // HOME's parts appearing, all done by then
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
float fullPull(const nxui::Rect& page, const nxui::Vec2& dir) {
    return 2.f * (std::abs(dir.x) * page.width + std::abs(dir.y) * page.height) - kPi * 64.f + 40.f;
}

// 0 at rest .. 1 off.
float peeled(const nxui::Rect& page, const nxui::Vec2& pull, const nxui::Vec2& at) {
    const float rest = std::sqrt(at.x * at.x + at.y * at.y);
    const float len = std::sqrt(pull.x * pull.x + pull.y * pull.y);
    const float q = (len - rest) / (fullPull(page, unit(pull)) - rest);
    return q > 0.999f ? 1.f : std::max(0.f, q);
}

void peelReset(PebblePeel& p, const nxui::Rect& page, bool open, const nxui::Vec2& rest = kRestPull) {
    p = PebblePeel{};
    p.rest = p.pull = rest;
    p.q = open ? 1.f : 0.f;
    p.open = open;
    if (open) {
        const nxui::Vec2 dir = unit(p.rest);
        const float full = fullPull(page, dir);
        p.pull = {dir.x * full, dir.y * full};
    }
}

// The finger: where it pulls is where the corner goes, as fast as it goes.
// true: just let go far enough (or with a flick, or a tap on the corner).
template <class In>
bool peelFinger(PebblePeel& p, const nxui::Rect& page, In& in, float dt, bool canGrab) {
    const float right = page.x + page.width, top = page.y;
    if (canGrab && in.touchDown()) { // grab it, wherever it is (also on its way off or back)
        p.drag = true;
        p.open = false;
        p.finger = {in.touchX(), in.touchY()};
        p.grab = {right + p.pull.x - p.finger.x, top + p.pull.y - p.finger.y};
        p.grabbed = std::sqrt(p.grab.x * p.grab.x + p.grab.y * p.grab.y) < 280.f;
        p.vel = {0.f, 0.f};
    }
    if (p.drag && in.isTouching()) {
        const nxui::Vec2 finger{in.touchX(), in.touchY()};
        const nxui::Vec2 step{finger.x - p.finger.x, finger.y - p.finger.y};
        p.finger = finger;
        if (p.grabbed) { // caught near the corner: it settles right under the finger
            const float keep = std::exp(-std::sqrt(step.x * step.x + step.y * step.y) / 90.f);
            p.grab = {p.grab.x * keep, p.grab.y * keep};
        }
        const nxui::Vec2 was = p.pull;
        p.pull = heldPull({finger.x + p.grab.x - right, finger.y + p.grab.y - top});
        if (dt > 0.f) { // how fast the finger has it going
            const float mix = std::min(1.f, dt * 25.f);
            p.vel = {p.vel.x + ((p.pull.x - was.x) / dt - p.vel.x) * mix, p.vel.y + ((p.pull.y - was.y) / dt - p.vel.y) * mix};
        }
    }
    if (p.drag && (in.touchUp() || !in.isTouching())) {
        p.drag = false;
        const nxui::Vec2 dir = unit(p.pull);
        const float along = p.vel.x * dir.x + p.vel.y * dir.y;
        const float reach = std::sqrt(p.pull.x * p.pull.x + p.pull.y * p.pull.y);
        const bool tapped = std::abs(in.touchDeltaX()) < 20.f && std::abs(in.touchDeltaY()) < 20.f
                            && in.touchStartX() > right - 240.f && in.touchStartY() < top + 230.f;
        if (tapped || (along > -350.f && reach + along * 0.22f > 440.f)) {
            p.open = true;
            p.fling = std::clamp(along, tapped ? 300.f : 900.f, 5000.f);
            return true;
        }
    }
    return false;
}

// Let go: it carries on off, gathering speed, or falls back.
void peelSettle(PebblePeel& p, const nxui::Rect& page, float dt, bool motion) {
    if (!p.drag) {
        if (p.open) {
            const nxui::Vec2 dir = unit(p.pull);
            const float full = fullPull(page, dir);
            float reach = std::sqrt(p.pull.x * p.pull.x + p.pull.y * p.pull.y);
            p.fling = std::min(5000.f, p.fling + 4500.f * dt);
            reach = motion ? std::min(full, reach + p.fling * dt) : full;
            p.pull = {dir.x * reach, dir.y * reach};
        } else if (!motion) {
            p.pull = p.rest;
            p.vel = {0.f, 0.f};
        } else { // falls back, keeping the speed it was let go with
            for (float left = std::min(dt, 0.1f); left > 0.f; left -= 1.f / 120.f) {
                const float h = std::min(left, 1.f / 120.f);
                p.vel.x += ((p.rest.x - p.pull.x) * 121.f - p.vel.x * 22.f) * h;
                p.vel.y += ((p.rest.y - p.pull.y) * 121.f - p.vel.y * 22.f) * h;
                p.pull = heldPull({p.pull.x + p.vel.x * h, p.pull.y + p.vel.y * h});
            }
        }
    }
    p.q = peeled(page, p.pull, p.rest);
}

using Poly = std::vector<nxui::Vec2>;

// The page's outline, round corners, clockwise from the top left.
Poly pageOutline(const nxui::Rect& rect, float radius) {
    Poly out;
    const float l = rect.x + radius, t = rect.y + radius;
    const float rt = rect.x + rect.width - radius, b = rect.y + rect.height - radius;
    const nxui::Vec2 mids[4] = {{l, t}, {rt, t}, {rt, b}, {l, b}};
    for (int c = 0; c < 4; ++c)
        for (int i = 0; i <= 6; ++i) {
            const float at = kPi + kPi * 0.5f * (static_cast<float>(c) + static_cast<float>(i) / 6.f);
            out.push_back({mids[c].x + radius * std::cos(at), mids[c].y + radius * std::sin(at)});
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

// A page with its corner at `pull`: the picture still flat, what's printed on
// it, then the part curling over a roller and lying back.
struct PeelFace {
    nxui::Rect page;
    float radius;
    const nxui::Texture* pic; // nullptr: deep blue
    float zoom, panX, panY;
    nxui::Color paper{0.8f, 0.83f, 0.87f, 1.f}; // the page's back
    nxui::Color tone{0.08f, 0.24f, 0.45f, 1.f}; // with no picture
    nxui::Color dye{1.f, 1.f, 1.f, 1.f};       // the picture's tint (the suede)
};

template <class Print>
void drawPeeled(nxui::Renderer& r, const PeelFace& f, const PebblePeel& peel, float breathe, Print print) {
    const nxui::Rect& rect = f.page;
    const float q = clamp01(peel.q);
    const Poly page = pageOutline(rect, f.radius);
    const nxui::Vec2 corner{rect.x + rect.width, rect.y};
    const nxui::Vec2 tip{corner.x + peel.pull.x - breathe, corner.y + peel.pull.y + breathe * 0.8f};
    const float dx = corner.x - tip.x, dy = corner.y - tip.y;
    const float length = std::max(1.f, std::sqrt(dx * dx + dy * dy));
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

    const nxui::Texture* pic = f.pic;
    const float tw = pic ? static_cast<float>(pic->width()) : 1.f, th = pic ? static_cast<float>(pic->height()) : 1.f;
    const float fill = (pic ? std::max(rect.width / tw, rect.height / th) : 1.f) * f.zoom;
    const float offX = f.panX * std::max(0.f, tw - rect.width / fill), offY = f.panY * std::max(0.f, th - rect.height / fill);
    auto face = [&](const nxui::Vec2& p, nxui::Vec2& uv, nxui::Color& c, float light) {
        if (pic) {
            uv = {((p.x - (rect.x + rect.width * 0.5f)) / fill + tw * 0.5f + offX) / tw,
                  ((p.y - (rect.y + rect.height * 0.5f)) / fill + th * 0.5f + offY) / th};
            c = nxui::Color(f.dye.r * light, f.dye.g * light, f.dye.b * light, 1.f);
        } else { // no picture: deep blue
            const float k = clamp01((p.y - rect.y) / rect.height);
            uv = {0.f, 0.f};
            const float fall = (1.f - 0.62f * k) * light;
            c = nxui::Color(f.tone.r * fall, f.tone.g * fall, f.tone.b * fall, 1.f);
        }
    };

    // The part still lying flat.
    const Poly flat = clipPoly(page, n, fold, -1.f);
    constexpr int kSlices = 8;
    for (int i = 0; i < kSlices; ++i) {
        const float left = rect.x + rect.width * i / kSlices, right = rect.x + rect.width * (i + 1) / kSlices;
        fillPoly(r, pic, clipPoly(clipPoly(flat, {1.f, 0.f}, left, 1.f), {1.f, 0.f}, right, -1.f),
                 [&](const nxui::Vec2& s, nxui::Vec2& p, nxui::Vec2& uv, nxui::Color& c) {
                     p = s;
                     face(s, uv, c, 1.f);
                 });
    }
    print();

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
        auto back = [&](float light) { return nxui::Color(f.paper.r * light, f.paper.g * light, f.paper.b * light, 1.f); };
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

}
}

namespace {
nxui::Rect lockPage(int border) { return border == 2 ? nxui::Rect{0.f, 0.f, 1280.f, 720.f} : kPage; }

// Where the edge colours are taken, clockwise from the top left.
constexpr int kEdgeX = 24, kEdgeY = 14;
nxui::Vec2 edgePoint(const nxui::Rect& b, int i, int& side) {
    if (i <= kEdgeX) return side = 0, nxui::Vec2{b.x + b.width * i / kEdgeX, b.y};
    i -= kEdgeX + 1;
    if (i <= kEdgeY) return side = 1, nxui::Vec2{b.x + b.width, b.y + b.height * i / kEdgeY};
    i -= kEdgeY + 1;
    if (i <= kEdgeX) return side = 2, nxui::Vec2{b.x + b.width * (kEdgeX - i) / kEdgeX, b.y + b.height};
    i -= kEdgeX + 1;
    return side = 3, nxui::Vec2{b.x, b.y + b.height * (kEdgeY - i) / kEdgeY};
}
constexpr int kEdgePoints = 2 * (kEdgeX + 1) + 2 * (kEdgeY + 1);
}

// The colours just inside the lock picture's edge, as it lies on the page.
void CardsActivity::readLockEdge(const std::uint8_t* rgba, int w, int h) {
    m_lockEdge.clear();
    if (!rgba || w <= 0 || h <= 0) return;
    const float fill = std::max(kPage.width / w, kPage.height / h);
    const int reach = std::max(2, static_cast<int>(28.f / fill));
    for (int i = 0; i < kEdgePoints; ++i) {
        int side = 0;
        const nxui::Vec2 p = edgePoint(kPage, i, side);
        const int cx = static_cast<int>((p.x - (kPage.x + kPage.width * 0.5f)) / fill + w * 0.5f);
        const int cy = static_cast<int>((p.y - (kPage.y + kPage.height * 0.5f)) / fill + h * 0.5f);
        long long sum[3] = {0, 0, 0}, count = 0;
        for (int dy = -reach; dy <= reach; dy += 2)
            for (int dx = -reach; dx <= reach; dx += 2) {
                const size_t at = (static_cast<size_t>(std::clamp(cy + dy, 0, h - 1)) * w + std::clamp(cx + dx, 0, w - 1)) * 4;
                for (int c = 0; c < 3; ++c) sum[c] += rgba[at + c];
                ++count;
            }
        const float k = 1.f / (255.f * static_cast<float>(count));
        m_lockEdge.push_back(nxui::Color(sum[0] * k, sum[1] * k, sum[2] * k, 1.f));
    }
}

void CardsActivity::resetPeel(bool open) {
    peelReset(m_lockPeel, lockPage(m_settings.lockBorder), open);
    m_revealAt = -100.f;
}

// The page follows the finger. Let go far enough (or with a flick) and it
// carries on off; otherwise it falls back.
bool CardsActivity::pebbleLockGate(float dt) {
    auto& in = app().input();
    using B = nxui::Button;
    bool password = false;
#ifdef SWITCHU_MENU
    password = m_pwSet || m_pwSetup;
#endif
    if (password && m_lockPeel.open && m_lockPeel.q >= 1.f) return false; // the password's turn
    const nxui::Rect page = lockPage(m_settings.lockBorder);
    if (m_lockIn > 0.25f) {
        if (peelFinger(m_lockPeel, page, in, dt, true)) m_audio.play("peel");
        if (!m_lockPeel.open) {
            bool pressed = false;
            for (B b : {B::A, B::B, B::X, B::Y, B::L, B::R, B::ZL, B::ZR, B::Plus, B::Minus,
                        B::DUp, B::DDown, B::DLeft, B::DRight})
                pressed |= in.isDown(b);
            if (pressed) {
                m_lockPeel.open = true;
                m_lockPeel.drag = false;
                m_lockPeel.fling = 300.f;
                m_audio.play("peel");
            }
        }
    }
    peelSettle(m_lockPeel, page, dt, m_settings.motion);
    if (m_settings.rumble && (m_lockPeel.drag || m_lockPeel.open) && m_lockPeel.q < 1.f) m_rumble.peel(m_lockPeel.q, dt);
    if (!password && m_lockPeel.open && m_lockPeel.q >= 1.f && m_unlockT < 0.f) beginUnlock();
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

    const int border = m_settings.lockBorder;
    const nxui::Rect rect = lockPage(border);
    const float radius = border == 2 ? 0.f : kPageRadius;
    const float q = clamp01(m_lockPeel.q);
    const float cover = 1.f - smoothstep(0.7f, 1.f, q); // the frame, gone once the page is
    const float right = rect.x + rect.width, bottom = rect.y + rect.height;
    const nxui::Texture* pic = m_lockTex && m_lockTex->valid() ? m_lockTex.get() : nullptr;

    if (cover > 0.f && border != 2) { // the surround, its inside corners round
        const Poly page = pageOutline(rect, radius);
        const nxui::Vec2 corners[4] = {{rect.x, rect.y}, {right, rect.y}, {right, bottom}, {rect.x, bottom}};
        if (border == 1 && pic && static_cast<int>(m_lockEdge.size()) == kEdgePoints) {
            // The picture's own edge colours, run out to the screen's edge.
            auto out = [&](const nxui::Vec2& p) {
                return nxui::Vec2{(p.x - rect.x) * 1280.f / rect.width, (p.y - rect.y) * 720.f / rect.height};
            };
            const nxui::Vec2 none[3] = {{0.f, 0.f}, {0.f, 0.f}, {0.f, 0.f}};
            auto with = [&](int i, float light) {
                const nxui::Color& c = m_lockEdge[(size_t)i];
                return nxui::Color(c.r * light, c.g * light, c.b * light, cover);
            };
            for (int i = 0; i < kEdgePoints; ++i) {
                const int j = (i + 1) % kEdgePoints;
                int sideA = 0, sideB = 0;
                const nxui::Vec2 a = edgePoint(rect, i, sideA), b = edgePoint(rect, j, sideB);
                if (sideA != sideB) continue; // (a corner: the sides beside it meet there)
                const nxui::Vec2 one[3] = {a, b, out(b)}, two[3] = {a, out(b), out(a)};
                const nxui::Color c1[3] = {with(i, 1.f), with(j, 1.f), with(j, 0.82f)};
                const nxui::Color c2[3] = {with(i, 1.f), with(j, 0.82f), with(i, 0.82f)};
                r.drawTriangleEx(nullptr, one, none, c1);
                r.drawTriangleEx(nullptr, two, none, c2);
            }
            const int at[4] = {0, kEdgeX + 1, kEdgeX + kEdgeY + 2, 2 * kEdgeX + kEdgeY + 3};
            for (int c = 0; c < 4; ++c)
                for (int i = 0; i < 6; ++i)
                    r.drawTriangle(corners[c], page[(size_t)(c * 7 + i)], page[(size_t)(c * 7 + i + 1)], with(at[c], 1.f));
        } else {
            const nxui::Color dark(0.015f, 0.02f, 0.03f, cover);
            r.drawRect({0.f, 0.f, 1280.f, rect.y}, dark);
            r.drawRect({0.f, bottom, 1280.f, 720.f - bottom}, dark);
            r.drawRect({0.f, rect.y, rect.x, rect.height}, dark);
            r.drawRect({right, rect.y, 1280.f - right, rect.height}, dark);
            for (int c = 0; c < 4; ++c)
                for (int i = 0; i < 6; ++i)
                    r.drawTriangle(corners[c], page[(size_t)(c * 7 + i)], page[(size_t)(c * 7 + i + 1)], dark);
        }
    }

    const float breathe = m_settings.motion && !m_lockPeel.drag ? std::sin(m_decoTime * 2.f) * 7.f * (1.f - clamp01(q * 8.f)) : 0.f;
    drawPeeled(r, {rect, radius, pic, 1.f, 0.f, 0.f}, m_lockPeel, breathe, [&]() {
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
        if (cover > 0.f && border == 0) r.drawRoundedRectOutline(rect, nxui::Color(0.75f, 0.82f, 0.9f, 0.4f * cover), radius, 2.f);
    });

#ifdef SWITCHU_MENU
    if ((m_pwSet || m_pwSetup) && m_lockPeel.open) { // the password, over the wallpaper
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
    const float since = (m_time - m_revealAt) * 1.45f;
    const nxui::Vec2 spot = pebbleSpot(slot);
    const float column = clamp01((spot.x - (g_classicGrid ? 150.f : 228.f)) / (g_classicGrid ? 980.f : 824.f)); // left 0 .. right 1
    nxui::Vec2 mid{card.x + card.width * 0.5f, card.y + card.height * 0.5f};
    float w = card.width, h = card.height;
    switch (m_settings.unlockAnim) {
    case 5: { // Classic: out of the dark, each from its own depth into place
        const float u = clamp01((since - 0.16f - 0.14f * pebbleSeed(slot, 8.3f)) / 0.85f);
        const float rest = 1.f - u, k = 1.f - rest * rest * rest * rest;
        const float from = pebbleSeed(slot, 6.7f) < 0.3f ? 0.55f : 1.6f + 1.3f * pebbleSeed(slot, 9.1f);
        const float depth = from + (1.f - from) * k;
        mid = {640.f + (mid.x - 640.f) * depth, 394.f + (mid.y - 394.f) * depth};
        w *= depth;
        h *= depth;
        alpha = clamp01((since - 0.16f) * 4.f);
        break;
    }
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
        const float u = clamp01((since - 0.02f * static_cast<float>(slot - rowStart(rowOf(slot)))) / 0.7f);
        const float k = easeOutBack(u);
        mid = {640.f + (mid.x - 640.f) * k, 394.f + (mid.y - 394.f) * k};
        const float size = 0.15f + 0.85f * easeOut(u);
        w *= size;
        h *= size;
        alpha = clamp01(u * 3.f);
        break;
    }
    case 4: { // Flip: each turns to face you, left to right
        const float u = clamp01((since - 0.45f * column - 0.04f * static_cast<float>(rowOf(slot) == 1)) / 0.6f);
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
