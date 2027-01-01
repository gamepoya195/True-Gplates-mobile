/*
 * GlobeRenderer.cpp — OpenGL ES 3 globe renderer (QQuickFramebufferObject).
 *
 * GPlates is Copyright (C) 2003-2024 The University of Sydney, Australia and
 * other contributors, licensed GPL-2.0. This Android port is likewise GPL-2.0.
 */
#include "GlobeRenderer.h"

#include <QOpenGLContext>
#include <QOpenGLFunctions>
#include <QtMath>

#include "CameraController.h"
#include "GPlatesMobileApp.h"
#include "GlobeCanvas.h"

#include <cmath>

namespace GPlatesMobile {

namespace {
const char *kVertexShader = R"GLSL(
#version 300 es
layout(location = 0) in vec3 aPosition;
uniform mat4 uMvp;
void main() { gl_Position = uMvp * vec4(aPosition, 1.0); }
)GLSL";

const char *kFragmentShader = R"GLSL(
#version 300 es
precision mediump float;
uniform vec4 uColour;
uniform float uAlpha;
out vec4 fragColour;
void main() { fragColour = vec4(uColour.rgb, uColour.a * uAlpha); }
)GLSL";

QVector3D latLonToXyz(float latDeg, float lonDeg)
{
    const float phi = qDegreesToRadians(90.0f - latDeg);
    const float theta = qDegreesToRadians(lonDeg);
    return QVector3D(std::sin(phi) * std::cos(theta),
                      std::cos(phi),
                      std::sin(phi) * std::sin(theta));
}
} // namespace

GlobeRenderer::~GlobeRenderer()
{
    if (QOpenGLContext *ctx = QOpenGLContext::currentContext())
    {
        auto *f = ctx->functions();
        if (m_program) f->glDeleteProgram(m_program);
        if (m_globeVbo) f->glDeleteBuffers(1, &m_globeVbo);
        if (m_graticuleVbo) f->glDeleteBuffers(1, &m_graticuleVbo);
    }
}

void GlobeRenderer::ensureGlObjects()
{
    if (m_program) return;
    auto *f = QOpenGLContext::currentContext()->functions();

    const auto compile = [&](GLenum type, const char *src) -> unsigned {
        const unsigned sh = f->glCreateShader(type);
        f->glShaderSource(sh, 1, &src, nullptr);
        f->glCompileShader(sh);
        return sh;
    };
    const unsigned vs = compile(GL_VERTEX_SHADER, kVertexShader);
    const unsigned fs = compile(GL_FRAGMENT_SHADER, kFragmentShader);
    m_program = f->glCreateProgram();
    f->glAttachShader(m_program, vs);
    f->glAttachShader(m_program, fs);
    f->glLinkProgram(m_program);
    f->glDetachShader(m_program, vs);
    f->glDetachShader(m_program, fs);
    f->glDeleteShader(vs);
    f->glDeleteShader(fs);

    m_mvpLoc = f->glGetUniformLocation(m_program, "uMvp");
    m_colourLoc = f->glGetUniformLocation(m_program, "uColour");
    m_alphaLoc = f->glGetUniformLocation(m_program, "uAlpha");

    buildStaticMeshes();
}

void GlobeRenderer::buildStaticMeshes()
{
    auto *f = QOpenGLContext::currentContext()->functions();

    // --- Globe sphere (lat/lon grid, 48 x 96) as a triangle soup.
    std::vector<float> sphereTris;
    const int latBands = 48, lonSectors = 96;
    for (int i = 0; i < latBands; ++i)
    {
        for (int j = 0; j < lonSectors; ++j)
        {
            const QVector3D a = latLonToXyz(-90.0f + 180.0f * i / latBands,
                                            -180.0f + 360.0f * j / lonSectors);
            const QVector3D b = latLonToXyz(-90.0f + 180.0f * (i + 1) / latBands,
                                            -180.0f + 360.0f * j / lonSectors);
            const QVector3D c = latLonToXyz(-90.0f + 180.0f * (i + 1) / latBands,
                                            -180.0f + 360.0f * (j + 1) / lonSectors);
            const QVector3D d = latLonToXyz(-90.0f + 180.0f * i / latBands,
                                            -180.0f + 360.0f * (j + 1) / lonSectors);
            sphereTris.insert(sphereTris.end(),
                              {a.x(), a.y(), a.z(), b.x(), b.y(), b.z(), c.x(), c.y(), c.z(),
                               a.x(), a.y(), a.z(), c.x(), c.y(), c.z(), d.x(), d.y(), d.z()});
        }
    }
    m_globeIndexCount = sphereTris.size() / 3;

    f->glGenBuffers(1, &m_globeVbo);
    f->glBindBuffer(GL_ARRAY_BUFFER, m_globeVbo);
    f->glBufferData(GL_ARRAY_BUFFER, sphereTris.size() * sizeof(float),
                    sphereTris.data(), GL_STATIC_DRAW);

    // --- Graticule (15° lines, 2° segments) as GL_LINES.
    std::vector<float> grat;
    for (int lon = -180; lon < 180; lon += 15)
    {
        for (int lat = -88; lat < 88; lat += 2)
        {
            const QVector3D p = latLonToXyz(lat, lon);
            const QVector3D q = latLonToXyz(lat + 2, lon);
            grat.insert(grat.end(), {p.x(), p.y(), p.z(), q.x(), q.y(), q.z()});
        }
    }
    for (int lat = -75; lat <= 75; lat += 15)
    {
        for (int lon = -180; lon < 180; lon += 2)
        {
            const QVector3D p = latLonToXyz(lat, lon);
            const QVector3D q = latLonToXyz(lat, lon + 2);
            grat.insert(grat.end(), {p.x(), p.y(), p.z(), q.x(), q.y(), q.z()});
        }
    }
    m_graticuleVertexCount = grat.size() / 3;

    f->glGenBuffers(1, &m_graticuleVbo);
    f->glBindBuffer(GL_ARRAY_BUFFER, m_graticuleVbo);
    f->glBufferData(GL_ARRAY_BUFFER, grat.size() * sizeof(float),
                    grat.data(), GL_STATIC_DRAW);
    f->glBindBuffer(GL_ARRAY_BUFFER, 0);
}

void GlobeRenderer::rebuildSceneBatches(const GPlatesMobileApp *app)
{
    m_batches.clear();
    if (!app) return;

    // Each ReconstructedGeometry is one draw batch. Polylines are tessellated
    // along great circles; polygons are fan-triangulated around their centroid
    // (the approach GPlates' GLFilledPolygonsGlobeView uses for plate fills).
    for (const auto &rg : app->reconstructedGeometries())
    {
        if (rg.positions.size() < 6) continue;

        Batch batch;
        batch.mode = (rg.kind == 1) ? 1 : (rg.kind == 2 ? 2 : 0);
        const float *c = rg.colour;

        if (batch.mode == 0)
        {
            const float maxChord = 2.0f * float(M_PI) / 180.0f;
            for (size_t i = 0; i + 6 <= rg.positions.size(); i += 3)
            {
                const QVector3D a(rg.positions[i], rg.positions[i + 1], rg.positions[i + 2]);
                const QVector3D b(rg.positions[i + 3], rg.positions[i + 4], rg.positions[i + 5]);
                const float angle = std::acos(qBound(-1.0f, QVector3D::dotProduct(a, b), 1.0f));
                if (angle < maxChord)
                {
                    batch.positions.insert(batch.positions.end(),
                                            {a.x(), a.y(), a.z(), b.x(), b.y(), b.z()});
                    continue;
                }
                const int steps = int(angle / maxChord) + 1;
                QVector3D prev = a;
                for (int s = 1; s <= steps; ++s)
                {
                    const float t = float(s) / steps;
                    const QVector3D mid = (a * (1 - t) + b * t).normalized();
                    batch.positions.insert(batch.positions.end(),
                                            {prev.x(), prev.y(), prev.z(), mid.x(), mid.y(), mid.z()});
                    prev = mid;
                }
            }
        }
        else if (batch.mode == 1)
        {
            QVector3D centroid(0, 0, 0);
            for (size_t i = 0; i + 3 <= rg.positions.size(); i += 3)
            {
                centroid += QVector3D(rg.positions[i], rg.positions[i + 1], rg.positions[i + 2]);
            }
            if (centroid.lengthSquared() > 0) centroid.normalize();

            const size_t n = rg.positions.size() / 3;
            for (size_t i = 0; i < n; ++i)
            {
                const size_t j = (i + 1) % n;
                batch.positions.insert(batch.positions.end(),
                                        {centroid.x(), centroid.y(), centroid.z(),
                                         rg.positions[i * 3], rg.positions[i * 3 + 1], rg.positions[i * 3 + 2],
                                         rg.positions[j * 3], rg.positions[j * 3 + 1], rg.positions[j * 3 + 2]});
            }
        }
        else
        {
            batch.positions = rg.positions;
        }

        if (!batch.positions.empty())
        {
            batch.colours = {c[0], c[1], c[2], c[3]}; // one rgba uniform per batch
            m_batches.push_back(std::move(batch));
        }
    }
}

void GlobeRenderer::synchronize(QQuickFramebufferObject *fbo)
{
    // Copy view state from the UI thread before rendering (Qt Quick pattern).
    if (qobject_cast<const GlobeCanvas *>(fbo))
    {
        if (const auto *app = GPlatesMobileApp::instance())
        {
            m_viewMatrix = app->camera()->viewMatrix();
            rebuildSceneBatches(app);
        }
    }
}

QOpenGLFramebufferObject *GlobeRenderer::createFramebufferObject(const QSize &size)
{
    QOpenGLFramebufferObjectFormat format;
    format.setAttachment(QOpenGLFramebufferObject::CombinedDepthStencil);
    format.setSamples(4);
    return new QOpenGLFramebufferObject(size, format);
}

void GlobeRenderer::drawBatch(const Batch &b, const QMatrix4x4 &mvp, float alphaScale)
{
    if (b.positions.empty()) return;
    auto *f = QOpenGLContext::currentContext()->functions();
    Q_UNUSED(mvp)

    unsigned vbo = 0;
    f->glGenBuffers(1, &vbo);
    f->glBindBuffer(GL_ARRAY_BUFFER, vbo);
    f->glBufferData(GL_ARRAY_BUFFER, b.positions.size() * sizeof(float),
                    b.positions.data(), GL_STREAM_DRAW);
    f->glEnableVertexAttribArray(0);
    f->glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 0, nullptr);

    if (b.colours.size() >= 4)
    {
        f->glUniform4f(m_colourLoc, b.colours[0], b.colours[1], b.colours[2],
                       b.colours[3] * alphaScale);
    }
    else
    {
        f->glUniform4f(m_colourLoc, 1.0f, 1.0f, 1.0f, alphaScale);
    }

    const GLenum mode = b.mode == 1 ? GL_TRIANGLES : GL_LINES;
    f->glDrawArrays(mode, 0, GLsizei(b.positions.size() / 3));

    f->glDisableVertexAttribArray(0);
    f->glBindBuffer(GL_ARRAY_BUFFER, 0);
    f->glDeleteBuffers(1, &vbo);
}

void GlobeRenderer::drawSphere(const QMatrix4x4 &mvp)
{
    Q_UNUSED(mvp)
    auto *f = QOpenGLContext::currentContext()->functions();
    f->glBindBuffer(GL_ARRAY_BUFFER, m_globeVbo);
    f->glEnableVertexAttribArray(0);
    f->glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 0, nullptr);

    f->glUniform4f(m_colourLoc,
                   m_oceanColour.redF(), m_oceanColour.greenF(),
                   m_oceanColour.blueF(), 1.0f);
    f->glUniform1f(m_alphaLoc, 1.0f);
    f->glDrawArrays(GL_TRIANGLES, 0, GLsizei(m_globeIndexCount));

    f->glDisableVertexAttribArray(0);
    f->glBindBuffer(GL_ARRAY_BUFFER, 0);
}

void GlobeRenderer::drawGraticule(const QMatrix4x4 &mvp)
{
    Q_UNUSED(mvp)
    auto *f = QOpenGLContext::currentContext()->functions();
    f->glBindBuffer(GL_ARRAY_BUFFER, m_graticuleVbo);
    f->glEnableVertexAttribArray(0);
    f->glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 0, nullptr);

    f->glUniform4f(m_colourLoc,
                   m_graticuleColour.redF(), m_graticuleColour.greenF(),
                   m_graticuleColour.blueF(), 0.30f);
    f->glUniform1f(m_alphaLoc, 0.35f);
    f->glDrawArrays(GL_LINES, 0, GLsizei(m_graticuleVertexCount));

    f->glDisableVertexAttribArray(0);
    f->glBindBuffer(GL_ARRAY_BUFFER, 0);
}

void GlobeRenderer::render(const QQuickFramebufferObject *fbo)
{
    ensureGlObjects();
    auto *f = QOpenGLContext::currentContext()->functions();

    const QSize size = fbo ? fbo->size() : QSize(1, 1);
    f->glViewport(0, 0, size.width(), size.height());
    f->glClearColor(0.012f, 0.02f, 0.035f, 1.0f);
    f->glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    if (!m_program)
    {
        return;
    }
    f->glUseProgram(m_program);

    QMatrix4x4 proj;
    const float aspect = size.width() / float(qMax(1, size.height()));
    proj.perspective(m_fovDegrees, aspect, 0.05f, 100.0f);
    const QMatrix4x4 mvp = proj * m_viewMatrix;
    f->glUniformMatrix4fv(m_mvpLoc, 1, GL_FALSE, mvp.constData());

    f->glEnable(GL_DEPTH_TEST);
    f->glEnable(GL_BLEND);
    f->glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    drawSphere(mvp);
    drawGraticule(mvp);
    for (const Batch &b : m_batches)
    {
        drawBatch(b, mvp, 1.0f);
    }

    f->glUseProgram(0);
    // Reset GL state for the Qt scene graph continuation.
    f->glDisable(GL_DEPTH_TEST);
    f->glDisable(GL_BLEND);
}

} // namespace GPlatesMobile
