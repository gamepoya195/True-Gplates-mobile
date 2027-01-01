/*
 * FileLoadController.h — loads GPlates data files through the REAL
 * GPlates 2.5 file-io stack (FeatureCollectionFileFormat::Registry registers
 * the same readers the desktop app uses: GPML, GPMLZ, PLATES line/rotation,
 * Shapefile & GeoJSON via OGR).
 */
#ifndef GPLATES_MOBILE_FILELOADCONTROLLER_H
#define GPLATES_MOBILE_FILELOADCONTROLLER_H

#include <QObject>
#include <QStringList>

#include "file-io/File.h"
#include "file-io/ReadErrorAccumulation.h"

namespace GPlatesMobile {

class GPlatesMobileApp;

class FileLoadController : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool loading READ isLoading NOTIFY loadingChanged)

public:
    explicit FileLoadController(GPlatesMobileApp *app, QObject *parent = nullptr);

    bool isLoading() const { return m_loading; }

    /** Latest readable read-error report (warnings + errors), for the UI. */
    QString lastReadReport() const { return m_lastReport; }

public slots:
    /** Load files previously copied into the app cache by the SAF picker. */
    void loadFiles(const QStringList &localPaths);
    /** Open the Android SAF picker (routed through AndroidBridge -> Activity). */
    void pickFiles();
    /** Load the bundled demo data (copied from assets on first run). */
    void loadDemoData();
    /** Remove every loaded feature collection. */
    void clearAll();

signals:
    void loadingChanged();
    void filesLoaded();
    void readReport(const QString &report);
    void loadFailed(const QString &message);

private:
    void setLoading(bool loading);
    bool loadOne(const QString &path, GPlatesFileIO::ReadErrorAccumulation &errors);

    GPlatesMobileApp *m_app;
    bool m_loading = false;
    QString m_lastReport;
};

} // namespace GPlatesMobile

#endif // GPLATES_MOBILE_FILELOADCONTROLLER_H
