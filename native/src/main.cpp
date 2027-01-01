/*
 * main.cpp — Qt for Android entry point for the GPlates mobile port.
 *
 * GPlates is Copyright (C) 2003-2024 The University of Sydney, Australia and
 * other contributors, licensed GPL-2.0. This Android port is likewise GPL-2.0
 * (see LICENSE). https://www.gplates.org
 */
#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickWindow>
#include <QSurfaceFormat>
#include <QDebug>

#include "GPlatesMobileApp.h"
#include "AndroidBridge.h"

int main(int argc, char *argv[])
{
    // OpenGL ES 3.0 context for the globe renderer (GPlates desktop needs desktop GL;
    // the mobile renderer targets GLES 3 which every Android 8+ device supports).
    QSurfaceFormat format;
    format.setVersion(3, 0);
    format.setProfile(QSurfaceFormat::NoProfile);
    format.setDepthBufferSize(24);
    format.setStencilBufferSize(8);
    format.setSamples(4); // MSAA globe edge
    QSurfaceFormat::setDefaultFormat(format);

    QGuiApplication app(argc, argv);
    QGuiApplication::setApplicationName(QStringLiteral("GPlates"));
    QGuiApplication::setOrganizationName(QStringLiteral("GPlates Mobile"));
    QGuiApplication::setApplicationVersion(QStringLiteral("2.5.0-android.1"));

    qmlRegisterType<GPlatesMobile::GlobeCanvas>("org.gplates.mobile", 1, 0, "GlobeCanvas");

    GPlatesMobile::GPlatesMobileApp gplatesApp;

    QQmlApplicationEngine engine;
    engine.rootContext()->setContextProperty(QStringLiteral("GPlates"), &gplatesApp);
    engine.rootContext()->setContextProperty(QStringLiteral("AndroidBridge"), GPlatesMobile::AndroidBridge::instance());

    QObject::connect(
        &engine, &QQmlApplicationEngine::objectCreationFailed,
        &app, []() { QCoreApplication::exit(1); },
        Qt::QueuedConnection);
    engine.loadFromModule("org.gplates.mobile", "Main");

    return app.exec();
}
