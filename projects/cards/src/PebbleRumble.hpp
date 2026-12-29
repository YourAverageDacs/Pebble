#pragma once
#include <switch.h>
#include <algorithm>
#include <cmath>

namespace cards {

// Pebble's rumble (Pebble Settings > Rumble): a short tap, and a low hum that
// follows a page while it's peeled. Never blocks: update() once a frame, and
// the motors are stopped as soon as nothing asks for them.
class PebbleRumble {
public:
    ~PebbleRumble() { stop(); }

    void tap() { m_tapFor = 0.035f; }

    // q: how far the page is peeled (0..1). Call each frame it's held or going.
    void peel(float q, float dt) {
        const float speed = m_peelFor > 0.f && dt > 0.f ? std::abs(q - m_lastQ) / dt : 0.f;
        m_lastQ = q;
        m_peelFor = 0.06f;
        // Silent under a still finger; stronger the faster the page moves.
        m_peelAmp = speed > 0.02f ? std::min(0.55f, 0.14f + speed * 0.3f) : 0.f;
    }

    void update(float dt) {
        const bool tapping = m_tapFor > 0.f;
        const bool peeling = m_peelFor > 0.f && m_peelAmp > 0.f;
        if (tapping) send({0.25f, 160.f, 0.5f, 320.f});
        else if (peeling) send({m_peelAmp, 70.f, m_peelAmp * 0.12f, 140.f});
        else if (m_on) stop();
        m_tapFor = std::max(0.f, m_tapFor - dt);
        m_peelFor = std::max(0.f, m_peelFor - dt);
    }

    void stop() {
        if (!m_on) return;
        write({0.f, 160.f, 0.f, 320.f});
        m_on = false;
    }

private:
    void send(const HidVibrationValue& v) {
        if (!m_on) connect(); // (controllers come and go between rumbles)
        if (m_count == 0) return;
        write(v);
        m_on = true;
    }

    void write(const HidVibrationValue& v) {
        HidVibrationValue all[18];
        for (int i = 0; i < m_count; ++i) all[i] = v;
        if (m_count > 0) hidSendVibrationValues(m_handles, all, m_count);
    }

    void connect() {
        static const HidNpadIdType ids[] = {
            HidNpadIdType_Handheld, HidNpadIdType_No1, HidNpadIdType_No2, HidNpadIdType_No3,
            HidNpadIdType_No4, HidNpadIdType_No5, HidNpadIdType_No6, HidNpadIdType_No7, HidNpadIdType_No8,
        };
        m_count = 0;
        for (HidNpadIdType id : ids) {
            const u32 styles = hidGetNpadStyleSet(id);
            HidNpadStyleTag style;
            int n = 2;
            if (styles & HidNpadStyleTag_NpadHandheld) style = HidNpadStyleTag_NpadHandheld;
            else if (styles & HidNpadStyleTag_NpadFullKey) style = HidNpadStyleTag_NpadFullKey;
            else if (styles & HidNpadStyleTag_NpadJoyDual) style = HidNpadStyleTag_NpadJoyDual;
            else if (styles & HidNpadStyleTag_NpadJoyLeft) { style = HidNpadStyleTag_NpadJoyLeft; n = 1; }
            else if (styles & HidNpadStyleTag_NpadJoyRight) { style = HidNpadStyleTag_NpadJoyRight; n = 1; }
            else continue;
            if (m_count + n > 18) break;
            if (R_SUCCEEDED(hidInitializeVibrationDevices(m_handles + m_count, n, id, style))) m_count += n;
        }
    }

    HidVibrationDeviceHandle m_handles[18]{};
    int m_count = 0;
    bool m_on = false;
    float m_tapFor = 0.f, m_peelFor = 0.f, m_peelAmp = 0.f, m_lastQ = 0.f;
};

} // namespace cards
