/*
 * GlobeRenderer.h — OpenGL ES 3 renderer for the mobile globe (inside
 * QQuickFramebufferObject). Draws:
 *   - the sphere with graticule,
 *   - the reconstructed GPlates geometries (polylines / filled polygons / points)
 *     tessellated along great circles, exactly like GPlates' desktop
 *     GLFilledPolygonsGlobeView does for its filled-plate rendering.
 *
 * GPlates is Copyright (C) 2003-2024 The University of Sydney, Australia and
 * other contributors, licensed GPL-2.0. This Android port is likewise GPL-2.0.
 */
#ifndef GPLATES_MOBILE_GLOBERENDERER_H
#define GPLATES_MOBILE_GLOBERENDERER_H

#include <QQuickFramebufferObject>
#include <QColor>
#include <QVector3D>

namespace GPlatesMobile {

class GlobeRenderer : public QQuickFramebufferObject::Renderer
{
public:
    GlobeRenderer() = default;
    ~GlobeRenderer() override;

    void render(const QQuickFramebufferObject *fbo) override;
    QOpenGLFramebufferObject *createFramebufferObject(const QSize &size) override;
    void synchronize(QQuickFramebufferObject *fbo) override;

private:
    struct Batch
    {
        std::vector<float> positions; // xyz per vertex, lines as pairs, tris as triples
        std::vector<float> colours;   // rgba per vertex
        int mode = 0;                 // 0 lines, 1 triangles, 2 points
        float lineWidth = 2.0f;
    };

    void ensureGlObjects();
    void buildStaticMeshes();
    void rebuildSceneBatches(const class GPlatesMobileApp *app);
    void drawBatch(const Batch &b, const QMatrix4x4 &mvp, float alphaScale);
    void drawSphere(const QMatrix4x4 &mvp);
    void drawGraticule(const QMatrix4x4 &mvp);

    unsigned m_globeVbo = 0, m_globeVao = 0;
    unsigned m_graticuleVbo = 0, m_graticuleVao = 0;
    unsigned m_globeIndexCount = 0;
    unsigned m_graticuleVertexCount = 0;
    unsigned m_program = 0;
    int m_mvpLoc = -1, m_colourLoc = -1, m_alphaLoc = -1;

    // Per-frame scene batches mirrored from the app (sceneChanged -> synchronize).
    std::vector<Batch> m_batches;
    QMatrix4x4 m_viewMatrix;
    float m_fovDegrees = 32.0f;
    QColor m_oceanColour{0x0a, 0x1a, 0x28};
    QColor m_graticuleColour{0x5c, 0x7b, 0x90};
};

} // namespace GPlatesMobile

#endif // GPLATES_MOBILE_GLOBERENDERER_H
