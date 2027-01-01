/*
 * FileLoadController.cpp — file loading through GPlates' real registry.
 *
 * The load path is identical to the desktop app's (minus its dialog feedback):
 *   File::create_file(FileInfo) -> registry.read_feature_collection(...).
 *
 * GPlates is Copyright (C) 2003-2024 The University of Sydney, Australia and
 * other contributors, licensed GPL-2.0. This Android port is likewise GPL-2.0.
 */
#include "FileLoadController.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QStandardPaths>
#include <QtConcurrent/QtConcurrentRun>
#include <QFutureWatcher>

#include <sstream>

#include "AndroidBridge.h"
#include "GPlatesMobileApp.h"

#include "file-io/FeatureCollectionFileFormatRegistry.h"
#include "file-io/FileInfo.h"
#include "global/GPlatesException.h"
#include "model/FeatureCollectionHandle.h"

namespace GPlatesMobile {

FileLoadController::FileLoadController(GPlatesMobileApp *app, QObject *parent)
    : QObject(parent),
      m_app(app)
{
}

void FileLoadController::setLoading(bool loading)
{
    if (m_loading != loading)
    {
        m_loading = loading;
        emit loadingChanged();
    }
}

void FileLoadController::pickFiles()
{
    AndroidBridge::instance()->openFilePicker();
}

void FileLoadController::loadFiles(const QStringList &localPaths)
{
    setLoading(true);

    // Parse off the UI thread; GPlates' readers are synchronous.
    auto *watcher = new QFutureWatcher<bool>(this);
    connect(watcher, &QFutureWatcher<bool>::finished, this, [this, watcher]() {
        watcher->deleteLater();
        setLoading(false);
        emit filesLoaded();
    });

    watcher->setFuture(QtConcurrent::run([this, localPaths]() {
        GPlatesFileIO::ReadErrorAccumulation errors;
        int ok = 0;
        for (const QString &path : localPaths)
        {
            if (loadOne(path, errors)) ++ok;
        }
        // ReadErrorAccumulation exposes counts (details render via ReadErrorMessages
        // on desktop; mobile shows a summary — PORTING.md §Error reporting).
        m_lastReport = tr("%1 warning(s), %2 recoverable error(s), %3 fatal error(s)")
                           .arg(errors.d_warnings.size())
                           .arg(errors.d_recoverable_errors.size())
                           .arg(errors.d_terminating_errors.size() + errors.d_failures_to_begin.size());
        emit readReport(m_lastReport);
        if (ok == 0 && !localPaths.isEmpty())
        {
            emit loadFailed(tr("None of the files could be loaded."));
        }
        return ok > 0;
    }));
}

bool FileLoadController::loadOne(const QString &path, GPlatesFileIO::ReadErrorAccumulation &errors)
{
    try
    {
        const QFileInfo info(path);
        if (!info.exists())
        {
            emit loadFailed(tr("File does not exist: %1").arg(path));
            return false;
        }

        const GPlatesFileIO::FileInfo file_info(path);
        auto file = GPlatesFileIO::File::create_file(file_info);

        bool contains_unsaved_changes = false;
        m_app->m_registry.read_feature_collection(
            file->get_reference(), errors, contains_unsaved_changes);

        m_app->m_loadedFiles.push_back(file);
        return true;
    }
    catch (const GPlatesGlobal::Exception &e)
    {
        std::ostringstream os;
        e.write_message(os);
        emit loadFailed(tr("GPlates could not read %1: %2")
                            .arg(QFileInfo(path).fileName(), QString::fromStdString(os.str())));
    }
    catch (const std::exception &e)
    {
        emit loadFailed(tr("Could not read %1: %2").arg(QFileInfo(path).fileName(), e.what()));
    }
    return false;
}

void FileLoadController::loadDemoData()
{
    // Demo data ships in the APK assets (see native/CMakeLists.txt) and is
    // extracted to app storage on first run.
    const QString demoDir =
        QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + "/gplates-sample";
    QDir().mkpath(demoDir);

    QStringList files;
    const QDir assetsRoot = demoDir;
    // Qt for Android deploys assets under <prefix>/../assets; AndroidBridge
    // provides the extracted copy path so the GPlates file readers (plain QFile)
    // can open them.
    const QString extracted = AndroidBridge::instance()->extractAssetsDir(
        QStringLiteral("gplates-sample"), demoDir);
    if (!extracted.isEmpty())
    {
        QDir dir(extracted);
        const auto entries = dir.entryList(
            QStringList() << "*.gpml" << "*.rot" << "*.dat" << "*.geojson" << "*.json" << "*.shp",
            QDir::Files, QDir::Name);
        for (const QString &name : entries)
        {
            files << dir.filePath(name);
        }
    }
    if (files.isEmpty())
    {
        emit loadFailed(tr("No bundled demo data found (assets/gplates-sample)."));
        return;
    }
    loadFiles(files);
}

void FileLoadController::clearAll()
{
    m_app->m_loadedFiles.clear();
    emit filesLoaded();
}

} // namespace GPlatesMobile
