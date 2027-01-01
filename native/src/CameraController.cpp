/*
 * CameraController.cpp — orbit camera implementation.
 *
 * GPlates is Copyright (C) 2003-2024 The University of Sydney, Australia and
 * other contributors, licensed GPL-2.0. This Android port is likewise GPL-2.0.
 */
#include "CameraController.h"

#include <QtMath>

namespace GPlatesMobile {

CameraController::CameraController(QObject *parent)
    : QObject(parent)
{
}

void CameraController::setZoom(float zoom)
{
    const float clamped = qBound(kMinZoom, zoom, kMaxZoom);
    if (!qFuzzyCompare(clamped, m_zoom))
    {
        m_zoom = clamped;
        emit cameraChanged();
    }
}

void CameraController::rotate(float dYawDegrees, float dPitchDegrees)
{
    m_yawDegrees = std::fmod(m_yawDegrees + dYawDegrees, 360.0f);
    if (m_yawDegrees < 0) m_yawDegrees += 360.0f;
    m_pitchDegrees = qBound(-89.0f, m_pitchDegrees + dPitchDegrees, 89.0f);
    emit cameraChanged();
}

void CameraController::roll(float degrees)
{
    m_rollDegrees = std::fmod(m_rollDegrees + degrees, 360.0f);
    if (m_rollDegrees < 0) m_rollDegrees += 360.0f;
    emit cameraChanged();
}

void CameraController::resetView()
{
    m_zoom = 1.0f;
    m_yawDegrees = 0.0f;
    m_pitchDegrees = 20.0f;
    m_rollDegrees = 0.0f;
    emit cameraChanged();
}

QVector3D CameraController::eyePosition() const
{
    // Distance chosen so the whole globe frames nicely at zoom 1 with the fov.
    const float distance = 3.4f / m_zoom;
    const float yawRad = qDegreesToRadians(m_yawDegrees);
    const float pitchRad = qDegreesToRadians(m_pitchDegrees);
    const float cp = qCos(pitchRad);
    return QVector3D(cp * qCos(yawRad), qSin(pitchRad), cp * qSin(yawRad)) * distance;
}

QMatrix4x4 CameraController::viewMatrix() const
{
    QMatrix4x4 m;
    m.lookAt(eyePosition(), QVector3D(0, 0, 0), upVector());
    if (!qFuzzyIsNull(m_rollDegrees))
    {
        QMatrix4x4 roll;
        roll.rotate(m_rollDegrees, 0, 0, 1);
        m = roll * m;
    }
    return m;
}

QVector3D CameraController::upVector() const
{
    // Approximate "north up" relative to view centre latitude.
    const float pitchRad = qDegreesToRadians(m_pitchDegrees);
    return QVector3D(0, 1, 0);
}

QVector3D CameraController::screenPointOnGlobe(
        float x, float y, float viewportW, float viewportH) const
{
    // Normalised device coordinates.
    const float ndcX = 2.0f * x / viewportW - 1.0f;
    const float ndcY = 1.0f - 2.0f * y / viewportH;

    const float fovRad = qDegreesToRadians(m_fovDegrees);
    const float halfH = qTan(fovRad / 2.0f);
    const float aspect = viewportW / viewportH;

    // Ray in camera space.
    const QVector3D dirCam(ndcX * halfH * aspect, ndcY * halfH, -1.0f);
    const QVector3D origin(0, 0, 0);

    // Camera-space -> world-space.
    const QMatrix4x4 view = viewMatrix();
    QMatrix4x4 invView = view.inverted();
    const QVector3D ro = invView.map(origin);
    const QVector3D rd = (invView.map(origin + dirCam) - ro).normalized();

    // Ray-sphere (unit sphere) intersection.
    const float b = QVector3D::dotProduct(ro, rd);
    const float c = QVector3D::dotProduct(ro, ro) - 1.0f;
    const float disc = b * b - c;
    if (disc < 0.0f)
    {
        return QVector3D(); // miss
    }
    const float t = -b - std::sqrt(disc);
    if (t < 0.0f)
    {
        return QVector3D(); // sphere behind camera
    }
    return (ro + rd * t).normalized();
}

} // namespace GPlatesMobile
