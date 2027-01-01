/*
 * TimeController.cpp — reconstruction time + animation controller.
 *
 * GPlates is Copyright (C) 2003-2024 The University of Sydney, Australia and
 * other contributors, licensed GPL-2.0. This Android port is likewise GPL-2.0.
 */
#include "TimeController.h"

#include <QDateTime>
#include <QtMath>

#include "AndroidBridge.h"

namespace GPlatesMobile {

TimeController::TimeController(QObject *parent)
    : QObject(parent)
{
    m_ticker.setInterval(16); // ~60 fps scrub
    connect(&m_ticker, &QTimer::timeout, this, &TimeController::onTick);
}

void TimeController::setTimeMa(double t)
{
    const double clamped = qBound(m_minMa, t, m_maxMa);
    if (!qFuzzyCompare(clamped, m_timeMa))
    {
        m_timeMa = clamped;
        emit timeChanged();
    }
}

void TimeController::setRange(double minMa, double maxMa)
{
    if (m_minMa != minMa || m_maxMa != maxMa)
    {
        m_minMa = minMa;
        m_maxMa = maxMa;
        setTimeMa(qBound(minMa, m_timeMa, maxMa));
        emit rangeChanged();
    }
}

void TimeController::setSpeedMaPerSecond(double s)
{
    if (s > 0.0 && !qFuzzyCompare(s, m_speedMaPerSecond))
    {
        m_speedMaPerSecond = s;
        emit speedChanged();
    }
}

void TimeController::setAnchorPlateId(int id)
{
    if (id >= 0 && id != m_anchorPlateId)
    {
        m_anchorPlateId = id;
        emit anchorChanged();
        emit timeChanged(); // forces a fresh reconstruction
    }
}

void TimeController::togglePlay()
{
    setPlaying(!m_playing);
}

void TimeController::setPlaying(bool playing)
{
    if (m_playing == playing) return;
    m_playing = playing;
    if (m_playing)
    {
        m_lastTickMs = QDateTime::currentMSecsSinceEpoch();
        m_ticker.start();
    }
    else
    {
        m_ticker.stop();
    }
    emit animationToggled(m_playing);
}

void TimeController::onTick()
{
    const qint64 now = QDateTime::currentMSecsSinceEpoch();
    const double dt = (now - m_lastTickMs) / 1000.0;
    m_lastTickMs = now;

    double next = m_timeMa + m_speedMaPerSecond * dt;
    if (next > m_maxMa)
    {
        next = m_minMa; // loop back to present day, like GPlates' animation loop
    }
    setTimeMa(next);
}

} // namespace GPlatesMobile
