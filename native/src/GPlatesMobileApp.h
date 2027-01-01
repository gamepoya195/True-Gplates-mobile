/*
 * GPlatesMobileApp.h — central application object bridging the real GPlates 2.5
 * core (model + file-io + app-logic reconstruction, exactly the stack used by
 * the upstream headless demo src/gplates_demo_no_gui_main.cc) to the Qt Quick
 * mobile UI.
 *
 * GPlates is Copyright (C) 2003-2024 The University of Sydney, Australia and
 * other contributors, licensed GPL-2.0. This Android port is likewise GPL-2.0.
 */
#ifndef GPLATES_MOBILE_GPLATESMOBILEAPP_H
#define GPLATES_MOBILE_GPLATESMOBILEAPP_H

#include <QObject>
#include <QStringList>
#include <QTimer>

#include "app-logic/ReconstructUtils.h"
#include "file-io/FeatureCollectionFileFormatRegistry.h"
#include "file-io/File.h"
#include "file-io/ReadErrorAccumulation.h"
#include "model/FeatureCollectionHandle.h"
#include "model/Model.h"
#include "model/ModelInterface.h"

#include "CameraController.h"
#include "FileLoadController.h"
#include "LayerListModel.h"
#include "TimeController.h"

namespace GPlatesMobile {

/**
 * Owns the GPlates model, the loaded feature collections, the reconstruction
 * pipeline and the render-facing controllers. Exposed to QML as `GPlates`.
 */
class GPlatesMobileApp : public QObject
{
    Q_OBJECT

    Q_PROPERTY(GPlatesMobile::CameraController *camera READ camera CONSTANT)
    Q_PROPERTY(GPlatesMobile::LayerListModel *layers READ layers CONSTANT)
    Q_PROPERTY(GPlatesMobile::TimeController *time READ time CONSTANT)
    Q_PROPERTY(GPlatesMobile::FileLoadController *files READ files CONSTANT)
    Q_PROPERTY(bool busy READ isBusy NOTIFY busyChanged)
    Q_PROPERTY(QString statusMessage READ statusMessage NOTIFY statusMessageChanged)
    Q_PROPERTY(QString cursorPosition READ cursorPosition NOTIFY cursorPositionChanged)

public:
    explicit GPlatesMobileApp(QObject *parent = nullptr);
    ~GPlatesMobileApp() override;

    /** Global accessor used by the canvas / renderer bridge classes. */
    static GPlatesMobileApp *instance() { return s_instance; }

    CameraController *camera() { return &m_camera; }
    LayerListModel *layers() { return &m_layers; }
    TimeController *time() { return &m_time; }
    FileLoadController *files() { return &m_files; }

    bool isBusy() const { return m_busy; }
    QString statusMessage() const { return m_statusMessage; }
    QString cursorPosition() const { return m_cursorPosition; }

    void setCursorPosition(float lat, float lon);
    void setCursorPositionNan() { setCursorPositionText(QString()); }

    /**
     * Snapshot of one reconstructed geometry (already moved to present-day
     * positions at the current reconstruction time). Filled by
     * rebuildReconstruction() and consumed by GlobeCanvas/GlobeRenderer.
     */
    struct ReconstructedGeometry
    {
        // Flat xyz positions on the unit sphere (great-circle arcs are
        // tessellated by the renderer).
        std::vector<float> positions;
        // 0 = polyline, 1 = filled polygon, 2 = point, 3 = velocity arrow...
        int kind = 0;
        int layerRow = 0;
        float colour[4] = {0.8f, 0.85f, 0.9f, 1.0f};
    };
    const std::vector<ReconstructedGeometry> &reconstructedGeometries() const
    {
        return m_reconstructed;
    }

public slots:
    /** Re-run the reconstruction pipeline at the current time (TimeController). */
    void rebuildReconstruction();

signals:
    void busyChanged();
    void statusMessageChanged();
    void cursorPositionChanged();
    /** Emitted after reconstructGeometries() changed — the canvas re-uploads VBOs. */
    void sceneChanged();
    void pickResult(const QVariantMap &info);

private slots:
    void onFilesLoaded();
    void onTimeChanged();

private:
    void setBusy(bool busy);
    void setStatusMessage(const QString &message);
    void setCursorPositionText(const QString &text);

    GPlatesModel::ModelInterface m_model;             // the GPlates transactional model
    GPlatesFileIO::FeatureCollectionFileFormat::Registry m_registry; // real readers/writers

    std::vector<GPlatesFileIO::File::non_null_ptr_type> m_loadedFiles;

    CameraController m_camera;
    LayerListModel m_layers;
    TimeController m_time;
    FileLoadController m_files;

    std::vector<ReconstructedGeometry> m_reconstructed;

    bool m_busy = false;
    QString m_statusMessage;
    QString m_cursorPosition;

    static GPlatesMobileApp *s_instance;

    friend class FileLoadController; // loads via app->m_registry/m_model
};

} // namespace GPlatesMobile

#endif // GPLATES_MOBILE_GPLATESMOBILEAPP_H
