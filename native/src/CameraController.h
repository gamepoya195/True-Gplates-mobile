/*
 * CameraController.h — trackball/orbit camera for the mobile globe, driven by
 * Krita-style gestures (pinch = zoom+rotate, drag = pan/rotate view,
 * two-finger twist = roll). Matches gui/Globe + gui/ViewportZoom semantics.
 */
#ifndef GPLATES_MOBILE_CAMERACONTROLLER_H
#define GPLATES_MOBILE_CAMERACONTROLLER_H

#include <QObject>
#include <QMatrix4x4>
#include <QQuaternion>
#include <QVector3D>

namespace GPlatesMobile {

class CameraController : public QObject
{
    Q_OBJECT
    Q_PROPERTY(float zoom READ zoom WRITE setZoom NOTIFY cameraChanged)
    Q_PROPERTY(float rotationAngle READ rotationAngle NOTIFY cameraChanged)

public:
    explicit CameraController(QObject *parent = nullptr);

    float zoom() const { return m_zoom; }               // 1.0 = whole globe visible
    float rotationAngle() const { return m_rollDegrees; }

    void setZoom(float zoom);
    Q_INVOKABLE void rotate(float dYawDegrees, float dPitchDegrees);
    Q_INVOKABLE void roll(float degrees);
    Q_INVOKABLE void resetView();

    /** Camera position in world space (unit-sphere coords scaled by distance). */
    QVector3D eyePosition() const;

    /** Camera up vector (north-up at the view centre). */
    QVector3D upVector() const;

    /** Model-view matrix for QMatrix4x4-style GL upload. */
    QMatrix4x4 viewMatrix() const;

    /**
     * Unproject a screen point to a position on the globe (Krita "cursor on canvas").
     * Returns an invalid QVector3D when the ray misses the sphere.
     */
    Q_INVOKABLE QVector3D screenPointOnGlobe(float x, float y, float viewportW, float viewportH) const;

signals:
    void cameraChanged();

private:
    float m_zoom = 1.0f;            // >1 zoomed in
    float m_yawDegrees = 0.0f;      // longitude at view centre
    float m_pitchDegrees = 20.0f;   // latitude at view centre
    float m_rollDegrees = 0.0f;
    float m_fovDegrees = 32.0f;

    static constexpr float kMinZoom = 1.0f;   // whole globe
    static constexpr float kMaxZoom = 14.0f;  // city-scale
};

} // namespace GPlatesMobile

#endif // GPLATES_MOBILE_CAMERACONTROLLER_H
