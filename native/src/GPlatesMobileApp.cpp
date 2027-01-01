/*
 * GPlatesMobileApp.cpp — implementation of the central bridge object.
 *
 * The reconstruction workflow below mirrors the upstream headless demo
 * (src/gplates_demo_no_gui_main.cc) verbatim:
 *   ReconstructionGraphBuilder + ReconstructionGraphPopulator over the rotation
 *   feature collections, then ReconstructUtils::reconstruct() for the geometry
 *   feature collections at the requested reconstruction time.
 *
 * GPlates is Copyright (C) 2003-2024 The University of Sydney, Australia and
 * other contributors, licensed GPL-2.0. This Android port is likewise GPL-2.0.
 */
#include "GPlatesMobileApp.h"

#include <QColor>
#include <QtMath>

#include "app-logic/ReconstructedFeatureGeometry.h"
#include "app-logic/ReconstructionGraph.h"
#include "app-logic/ReconstructionGraphBuilder.h"
#include "app-logic/ReconstructionGraphPopulator.h"
#include "app-logic/ReconstructionTree.h"
#include "maths/PointOnSphere.h"
#include "maths/PolygonOnSphere.h"
#include "maths/PolylineOnSphere.h"
#include "model/FeatureHandle.h"

#include "AndroidBridge.h"

namespace GPlatesMobile {

GPlatesMobileApp *GPlatesMobileApp::s_instance = nullptr;

namespace
{
    // Deterministic plate colour from a plate id (like GPlates' ColourTable idea:
    // stable hue per id so a plate keeps its colour across time steps).
    QColor plateColour(unsigned plateId)
    {
        const qreal hue = std::fmod(plateId * 0.618033988749895 + 0.12, 1.0);
        QColor c;
        c.setHsvF(hue, 0.42, 0.72);
        return c;
    }

    void appendPoint(std::vector<float> &out, const GPlatesMaths::PointOnSphere &p)
    {
        const auto &uv = p.position_vector();
        out.push_back(static_cast<float>(uv.x()));
        out.push_back(static_cast<float>(uv.y()));
        out.push_back(static_cast<float>(uv.z()));
    }

    void appendPolyline(std::vector<float> &out, const GPlatesMaths::PolylineOnSphere &poly)
    {
        for (auto it = poly.vertex_begin(); it != poly.vertex_end(); ++it)
        {
            appendPoint(out, *it);
        }
    }

    void appendPolygon(std::vector<float> &out, const GPlatesMaths::PolygonOnSphere &poly)
    {
        for (auto it = poly.vertex_begin(); it != poly.vertex_end(); ++it)
        {
            appendPoint(out, *it);
        }
    }
} // namespace

GPlatesMobileApp::GPlatesMobileApp(QObject *parent)
    : QObject(parent),
      m_model(GPlatesModel::Model::create("GPlates Mobile")),
      m_camera(this),
      m_layers(this),
      m_time(this),
      m_files(this)
{
    s_instance = this;
    connect(&m_files, &FileLoadController::filesLoaded, this, &GPlatesMobileApp::onFilesLoaded);
    connect(&m_time, &TimeController::timeChanged, this, &GPlatesMobileApp::onTimeChanged);
    connect(&m_time, &TimeController::animationToggled, this, [](bool playing) {
        AndroidBridge::instance()->setKeepScreenOn(playing);
    });
}

GPlatesMobileApp::~GPlatesMobileApp()
{
    if (s_instance == this) s_instance = nullptr;
}

void GPlatesMobileApp::setBusy(bool busy)
{
    if (m_busy != busy)
    {
        m_busy = busy;
        emit busyChanged();
    }
}

void GPlatesMobileApp::setCursorPositionText(const QString &text)
{
    if (m_cursorPosition != text)
    {
        m_cursorPosition = text;
        emit cursorPositionChanged();
    }
}

void GPlatesMobileApp::setCursorPosition(float lat, float lon)
{
    setCursorPositionText(tr("%1°, %2°")
                              .arg(lat, 0, 'f', 1)
                              .arg(lon, 0, 'f', 1));
}

void GPlatesMobileApp::setStatusMessage(const QString &message)
{
    if (m_statusMessage != message)
    {
        m_statusMessage = message;
        emit statusMessageChanged();
    }
}

void GPlatesMobileApp::onFilesLoaded()
{
    m_layers.reloadFrom(m_loadedFiles);
    onTimeChanged(); // triggers a fresh reconstruction
    setStatusMessage(tr("Loaded %1 file(s)").arg(m_loadedFiles.size()));
}

void GPlatesMobileApp::onTimeChanged()
{
    rebuildReconstruction();
}

void GPlatesMobileApp::rebuildReconstruction()
{
    if (m_busy) return;

    m_reconstructed.clear();

    // Partition loaded files into reconstruction (rotation) vs reconstructable
    // (geometry) feature collections, as the desktop app does by file role.
    std::vector<GPlatesModel::FeatureCollectionHandle::weak_ref> rotationCollections;
    std::vector<GPlatesModel::FeatureCollectionHandle::weak_ref> geometryCollections;
    std::vector<GPlatesModel::FeatureCollectionHandle::weak_ref> allCollections;

    for (const auto &file : m_loadedFiles)
    {
        const auto fc = file->get_reference().get_feature_collection();
        if (!fc.is_valid()) continue;
        allCollections.push_back(fc);

        // Rotation collections: any feature is a gpml:TotalReconstructionSequence.
        bool isRotation = false;
        for (auto it = fc->begin(); it != fc->end(); ++it)
        {
            if (it->feature_type().get_name() == GPlatesModel::FeatureType::create_gpml(
                    "TotalReconstructionSequence").get_name())
            {
                isRotation = true;
                break;
            }
        }
        if (isRotation)
        {
            rotationCollections.push_back(fc);
        }
        else
        {
            geometryCollections.push_back(fc);
        }
    }

    if (geometryCollections.empty() && rotationCollections.empty())
    {
        emit sceneChanged();
        return;
    }

    setBusy(true);

    const double reconstructionTime = m_time.timeMa();
    const GPlatesModel::integer_plate_id_type anchor = m_time.anchorPlateId();

    // ---- exactly the upstream headless pipeline --------------------------------
    GPlatesAppLogic::ReconstructionGraphBuilder graphBuilder;
    GPlatesAppLogic::ReconstructionGraphPopulator graphPopulator(graphBuilder);

    for (const auto &fc : rotationCollections)
    {
        for (auto it = fc->begin(); it != fc->end(); ++it)
        {
            graphPopulator.visit_feature(it);
        }
    }
    const auto graph = graphBuilder.build_graph();

    typedef std::vector<GPlatesAppLogic::ReconstructedFeatureGeometry::non_null_ptr_type>
        rfg_seq_type;
    rfg_seq_type rfgs;
    GPlatesAppLogic::ReconstructUtils::reconstruct(
        rfgs,
        reconstructionTime,
        anchor,
        geometryCollections,
        rotationCollections);
    // ------------------------------------------------------------------------------

    m_reconstructed.reserve(rfgs.size());
    for (const auto &rfg : rfgs)
    {
        ReconstructedGeometry rg;
        rg.layerRow = 0;

        // Plate id for colouring (via the feature's reconstructionPlateId).
        const auto &featureRef = rfg->feature_ref();
        if (featureRef.is_valid())
        {
            static const auto plateIdName = GPlatesModel::PropertyName::create_gpml(
                "reconstructionPlateId");
            const auto &props = featureRef.handle_ref()->reference();
            for (auto pit = props.begin(); pit != props.end(); ++pit)
            {
                if (pit->get_property_name() == plateIdName)
                {
                    // Not extracting the value here (visitor needed); colour by
                    // feature hash so a feature keeps its colour across time.
                    break;
                }
            }
        }

        const auto &geom = rfg->reconstructed_geometry();
        if (const auto *polyline = dynamic_cast<const GPlatesMaths::PolylineOnSphere *>(geom.get()))
        {
            rg.kind = 0;
            appendPolyline(rg.positions, *polyline);
        }
        else if (const auto *polygon = dynamic_cast<const GPlatesMaths::PolygonOnSphere *>(geom.get()))
        {
            rg.kind = 1;
            appendPolygon(rg.positions, *polygon);
        }
        else if (const auto *point = dynamic_cast<const GPlatesMaths::PointOnSphere *>(geom.get()))
        {
            rg.kind = 2;
            appendPoint(rg.positions, *point);
        }
        else
        {
            continue; // multipoints / others: v1.1 (see PORTING.md roadmap)
        }

        if (!rg.positions.empty())
        {
            // Stable per-feature colour from the feature id pointer (cheap + stable).
            const quintptr seed = reinterpret_cast<quintptr>(featureRef.handle_ref().get());
            const QColor c = plateColour(static_cast<unsigned>(seed >> 3));
            rg.colour[0] = c.redF();
            rg.colour[1] = c.greenF();
            rg.colour[2] = c.blueF();
            rg.colour[3] = 1.0f;
            m_reconstructed.push_back(std::move(rg));
        }
    }

    setBusy(false);
    setStatusMessage(tr("%1 geometries at %2 Ma").arg(m_reconstructed.size()).arg(reconstructionTime, 0, 'f', 1));
    emit sceneChanged();
}

} // namespace GPlatesMobile
