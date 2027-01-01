/*
 * GlobeCanvas.h — the touch canvas hosting the globe renderer.
 *
 * Gesture mapping mirrors Krita's Android canvas:
 *   one finger drag  -> drag the globe (Krita: pan canvas)
 *   pinch            -> zoom + roll the view (Krita: zoom & rotate canvas)
 *   two-finger drag  -> rotate globe (Krita: pan)
 *   tap              -> hit-test features (Krita: tool invocation)
 *   long press       -> open the touch HUD (Krita: brush HUD)
 *   stylus hover     -> live cursor coordinates (S Pen / DeX mouse)
 *
 * Rendering uses QQuickFramebufferObject: GlobeRenderer (GlobeRenderer.h) draws
 * the reconstructed GPlates geometries with raw OpenGL ES 3 inside Qt Quick's
 * scene graph thread.
 *
 * GPlates is Copyright (C) 2003-2024 The University of Sydney, Australia and
 * other contributors, licensed GPL-2.0. This Android port is likewise GPL-2.0.
 */
#ifndef GPLATES_MOBILE_GLOBECANVAS_H
#define GPLATES_MOBILE_GLOBECANVAS_H

#include <QQuickFramebufferObject>
#include <QTimer>

namespace GPlatesMobile {

class GlobeCanvas : public QQuickFramebufferObject
{
    Q_OBJECT
    Q_PROPERTY(bool canvasOnly READ canvasOnly WRITE setCanvasOnly NOTIFY canvasOnlyChanged)

public:
    GlobeCanvas(QQuickItem *parent = nullptr);

    Renderer *createRenderer() const override;

    bool canvasOnly() const { return m_canvasOnly; }
    void setCanvasOnly(bool only);

signals:
    void canvasOnlyChanged();
    /** Feature hit by a tap: onGlobe, lat, lon (plus name/plateId once wired). */
    void featurePicked(const QVariantMap &info);
    void longPressHudRequested(qreal screenX, qreal screenY);
    void cameraGestureOccurred();
    void cursorMoved(const QString &positionText);

protected:
    bool event(QEvent *ev) override;
    void mousePressEvent(QMouseEvent *ev) override;
    void mouseMoveEvent(QMouseEvent *ev) override;
    void mouseReleaseEvent(QMouseEvent *ev) override;
    void wheelEvent(QWheelEvent *ev) override;
    void hoverMoveEvent(QHoverEvent *ev) override;

private:
    struct TouchPoint
    {
        qint64 id = -1;
        QPointF pos;
    };
    void touchEvent(QTouchEvent *ev);
    void emitDragRotate(const QPointF &delta, float degPerPixel);
    void emitPinchZoom(qreal scaleFactor);
    void emitPinchRoll(float degrees);
    void startLongPressTimer(const QPointF &pos);
    void cancelLongPress();
    void handleTap(const QPointF &pos);
    void updateHoverCoordinates(const QPointF &pos);
    QVector3D pointOnGlobe(const QPointF &pos) const;

    bool m_canvasOnly = false;
    bool m_oneFingerDrag = false;
    bool m_twoFingerDrag = false;
    qreal m_lastPinchDist = -1.0;
    qreal m_lastPinchAngle = 0.0;
    bool m_haveLastPinchAngle = false;
    QPointF m_lastDragPos;
    QPointF m_lastTwoFingerCenter;
    QVector<TouchPoint> m_touches;
    QTimer m_longPressTimer;
    QPointF m_longPressPos;
    bool m_longPressFired = false;
};

} // namespace GPlatesMobile

#endif // GPLATES_MOBILE_GLOBECANVAS_H
