/*
 * GlobeCanvas.cpp — touch canvas implementation (Krita-style gestures).
 *
 * GPlates is Copyright (C) 2003-2024 The University of Sydney, Australia and
 * other contributors, licensed GPL-2.0. This Android port is likewise GPL-2.0.
 */
#include "GlobeCanvas.h"

#include <QMouseEvent>
#include <QQuickWindow>
#include <QTouchEvent>
#include <QtMath>

#include "CameraController.h"
#include "GPlatesMobileApp.h"
#include "GlobeRenderer.h"

namespace GPlatesMobile {

GlobeCanvas::GlobeCanvas(QQuickItem *parent)
    : QQuickFramebufferObject(parent)
{
    setAcceptTouchEvents(true);
    setAcceptHoverEvents(true);
    setAcceptedMouseButtons(Qt::AllButtons);

    m_longPressTimer.setSingleShot(true);
    m_longPressTimer.setInterval(450); // Krita's tap-hold interval
    connect(&m_longPressTimer, &QTimer::timeout, this, [this]() {
        m_longPressFired = true;
        emit longPressHudRequested(m_longPressPos.x(), m_longPressPos.y());
    });
}

QQuickFramebufferObject::Renderer *GlobeCanvas::createRenderer() const
{
    return new GlobeRenderer();
}

void GlobeCanvas::setCanvasOnly(bool only)
{
    if (m_canvasOnly != only)
    {
        m_canvasOnly = only;
        emit canvasOnlyChanged();
    }
}

// ---------------------------------------------------------------------------
// Touch
// ---------------------------------------------------------------------------

void GlobeCanvas::touchEvent(QTouchEvent *ev)
{
    const auto points = ev->points();

    switch (ev->type())
    {
    case QEvent::TouchBegin:
        m_touches.clear();
        for (const auto &p : points) m_touches.append({p.id(), p.position()});
        if (m_touches.size() == 1)
        {
            m_oneFingerDrag = true;
            m_lastDragPos = m_touches.first().pos;
            startLongPressTimer(m_touches.first().pos);
        }
        else
        {
            cancelLongPress();
            m_oneFingerDrag = false;
        }
        m_twoFingerDrag = points.size() >= 2;
        m_haveLastPinchAngle = false;
        m_lastPinchDist = -1.0;
        if (points.size() == 2)
        {
            m_lastTwoFingerCenter = (points[0].position() + points[1].position()) / 2.0;
        }
        ev->accept();
        break;

    case QEvent::TouchUpdate:
    {
        m_touches.clear();
        for (const auto &p : points) m_touches.append({p.id(), p.position()});

        if (points.size() == 1 && m_oneFingerDrag)
        {
            const QPointF pos = points.first().position();
            const QPointF delta = pos - m_lastDragPos;
            m_lastDragPos = pos;
            if (!qFuzzyIsNull(delta.x()) || !qFuzzyIsNull(delta.y()))
            {
                cancelLongPress(); // movement cancels tap-hold (like Krita)
                emitDragRotate(delta, 60.0f / float(height()));
            }
        }
        else if (points.size() == 2)
        {
            const QPointF &a = points[0].position();
            const QPointF &b = points[1].position();
            const QLineF line(a, b);

            if (m_twoFingerDrag)
            {
                const QPointF center = (a + b) / 2.0;
                const QPointF delta = center - m_lastTwoFingerCenter;
                m_lastTwoFingerCenter = center;
                emitDragRotate(delta, 45.0f / float(height()));
            }

            if (m_lastPinchDist > 0 && line.length() > 0)
            {
                emitPinchZoom(line.length() / m_lastPinchDist);
            }
            if (m_haveLastPinchAngle)
            {
                emitPinchRoll(float(m_lastPinchAngle - line.angle()));
            }
            m_lastPinchDist = line.length();
            m_lastPinchAngle = line.angle();
            m_haveLastPinchAngle = true;
        }
        ev->accept();
        break;
    }

    case QEvent::TouchEnd:
    case QEvent::TouchCancel:
        if (m_touches.size() == 1 && !m_longPressFired)
        {
            handleTap(m_touches.first().pos);
        }
        m_oneFingerDrag = false;
        m_twoFingerDrag = false;
        m_touches.clear();
        m_longPressFired = false;
        cancelLongPress();
        ev->accept();
        break;

    default:
        break;
    }
}

// ---------------------------------------------------------------------------
// Mouse / stylus / trackpad (DeX and One UI desktop mode)
// ---------------------------------------------------------------------------

void GlobeCanvas::mousePressEvent(QMouseEvent *ev)
{
    if (ev->button() == Qt::LeftButton)
    {
        m_lastDragPos = ev->position();
        startLongPressTimer(ev->position());
    }
    ev->accept();
}

void GlobeCanvas::mouseMoveEvent(QMouseEvent *ev)
{
    if (ev->buttons() & Qt::LeftButton)
    {
        const QPointF delta = ev->position() - m_lastDragPos;
        m_lastDragPos = ev->position();
        cancelLongPress();
        emitDragRotate(delta, 60.0f / float(height()));
    }
    ev->accept();
}

void GlobeCanvas::mouseReleaseEvent(QMouseEvent *ev)
{
    if (ev->button() == Qt::LeftButton && !m_longPressFired)
    {
        handleTap(ev->position());
    }
    m_longPressFired = false;
    cancelLongPress();
    ev->accept();
}

void GlobeCanvas::wheelEvent(QWheelEvent *ev)
{
    const float steps = ev->angleDelta().y() / 120.0f;
    emitPinchZoom(1.0 + 0.12 * steps);
    ev->accept();
}

void GlobeCanvas::hoverMoveEvent(QHoverEvent *ev)
{
    updateHoverCoordinates(ev->position());
    ev->accept();
}

// ---------------------------------------------------------------------------
// Gesture plumbing
// ---------------------------------------------------------------------------

void GlobeCanvas::emitDragRotate(const QPointF &delta, float degPerPixel)
{
    if (auto *app = GPlatesMobileApp::instance())
    {
        app->camera()->rotate(float(delta.x()) * degPerPixel,
                              float(delta.y()) * degPerPixel);
        emit cameraGestureOccurred();
    }
}

void GlobeCanvas::emitPinchZoom(qreal scaleFactor)
{
    if (auto *app = GPlatesMobileApp::instance())
    {
        app->camera()->setZoom(app->camera()->zoom() * float(scaleFactor));
        emit cameraGestureOccurred();
    }
}

void GlobeCanvas::emitPinchRoll(float degrees)
{
    if (auto *app = GPlatesMobileApp::instance())
    {
        app->camera()->roll(degrees);
        emit cameraGestureOccurred();
    }
}

void GlobeCanvas::startLongPressTimer(const QPointF &pos)
{
    m_longPressPos = pos;
    m_longPressFired = false;
    m_longPressTimer.start();
}

void GlobeCanvas::cancelLongPress()
{
    m_longPressTimer.stop();
}

QVector3D GlobeCanvas::pointOnGlobe(const QPointF &pos) const
{
    if (auto *app = GPlatesMobileApp::instance())
    {
        return app->camera()->screenPointOnGlobe(
            float(pos.x()), float(pos.y()), float(width()), float(height()));
    }
    return QVector3D();
}

void GlobeCanvas::handleTap(const QPointF &pos)
{
    QVariantMap info;
    const QVector3D hit = pointOnGlobe(pos);
    if (!hit.isNull())
    {
        const float lat = qRadiansToDegrees(qAsin(qBound(-1.0f, hit.y(), 1.0f)));
        const float lon = qRadiansToDegrees(qAtan2(hit.z(), hit.x()));
        info[QStringLiteral("onGlobe")] = true;
        info[QStringLiteral("lat")] = lat;
        info[QStringLiteral("lon")] = lon;
    }
    else
    {
        info[QStringLiteral("onGlobe")] = false;
    }
    emit featurePicked(info);
}

void GlobeCanvas::updateHoverCoordinates(const QPointF &pos)
{
    const QVector3D hit = pointOnGlobe(pos);
    if (!hit.isNull())
    {
        const float lat = qRadiansToDegrees(qAsin(qBound(-1.0f, hit.y(), 1.0f)));
        const float lon = qRadiansToDegrees(qAtan2(hit.z(), hit.x()));
        emit cursorMoved(QStringLiteral("%1°, %2°")
                             .arg(lat, 0, 'f', 1)
                             .arg(lon, 0, 'f', 1));
    }
    else
    {
        emit cursorMoved(QString());
    }
}

bool GlobeCanvas::event(QEvent *ev)
{
    switch (ev->type())
    {
    case QEvent::TouchBegin:
    case QEvent::TouchUpdate:
    case QEvent::TouchEnd:
    case QEvent::TouchCancel:
        touchEvent(static_cast<QTouchEvent *>(ev));
        return true;
    default:
        return QQuickFramebufferObject::event(ev);
    }
}

} // namespace GPlatesMobile
