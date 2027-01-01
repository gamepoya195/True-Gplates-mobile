/*
 * AndroidBridge.cpp — JNI glue for Android services (Qt 6 JNI API).
 *
 * GPlates is Copyright (C) 2003-2024 The University of Sydney, Australia and
 * other contributors, licensed GPL-2.0. This Android port is likewise GPL-2.0.
 */
#include "AndroidBridge.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QJniEnvironment>
#include <QJniObject>
#include <QNativeInterface/QAndroidApplication>

namespace GPlatesMobile {

AndroidBridge *AndroidBridge::instance()
{
    static AndroidBridge bridge;
    return &bridge;
}

AndroidBridge::AndroidBridge(QObject *parent)
    : QObject(parent)
{
}

void AndroidBridge::setStatus(const QString &s)
{
    if (m_status != s)
    {
        m_status = s;
        emit statusMessageChanged();
    }
}

namespace {
QJniObject activity()
{
    return QNativeInterface::QAndroidApplication::context();
}
} // namespace

bool AndroidBridge::openFilePicker()
{
    QJniObject act = activity();
    if (!act.isValid()) return false;
    act.callMethod<void>("openFilePicker", "()V");
    return true;
}

void AndroidBridge::showToast(const QString &message)
{
    QJniObject act = activity();
    if (!act.isValid()) return;
    QJniObject jmsg = QJniObject::fromString(message);
    act.callMethod<void>("toast", "(Ljava/lang/String;)V", jmsg.object<jstring>());
}

void AndroidBridge::hapticTick()
{
    QJniObject act = activity();
    if (!act.isValid()) return;
    act.callMethod<void>("performHaptic", "()V");
}

void AndroidBridge::setKeepScreenOn(bool enabled)
{
    QJniObject act = activity();
    if (!act.isValid()) return;
    act.callMethod<void>("setKeepScreenOn", "(Z)V", static_cast<jboolean>(enabled));
}

QString AndroidBridge::extractAssetsDir(const QString &assetsPath, const QString &targetDir)
{
    QDir target(targetDir);
    if (!target.mkpath(QStringLiteral(".")))
    {
        return QString();
    }

    // androiddeployqt deploys bundled assets under <prefix>/assets, and Qt's
    // resource engine can also expose them via ":/". Try both, plus the classic
    // "assets:/" scheme.
    const QString candidates[] = {
        QStringLiteral(":/assets/") + assetsPath,
        QStringLiteral("assets:/") + assetsPath,
        QCoreApplication::applicationDirPath() + QStringLiteral("/assets/") + assetsPath,
    };
    for (const QString &root : candidates)
    {
        QDir dir(root);
        if (dir.exists())
        {
            const auto entries = dir.entryList(QDir::Files | QDir::NoDotAndDotDot, QDir::Name);
            for (const QString &name : entries)
            {
                QFile src(dir.filePath(name));
                if (!src.open(QIODevice::ReadOnly)) continue;
                QFile dst(target.filePath(name));
                if (dst.open(QIODevice::WriteOnly))
                {
                    dst.write(src.readAll());
                }
            }
            return targetDir;
        }
    }
    return QString();
}

// ---------------------------------------------------------------------------
// JNI native-method implementations (called from GPlatesActivity.kt).
// ---------------------------------------------------------------------------

static void emitPicked(JNIEnv *env, jobjectArray paths)
{
    QStringList local;
    const jsize count = env->GetArrayLength(paths);
    for (jsize i = 0; i < count; ++i)
    {
        auto jstr = static_cast<jstring>(env->GetObjectArrayElement(paths, i));
        const char *chars = env->GetStringUTFChars(jstr, nullptr);
        local << QString::fromUtf8(chars);
        env->ReleaseStringUTFChars(jstr, chars);
    }
    // The JVM calls us on a Java thread; hop to the Qt event loop.
    QMetaObject::invokeMethod(
        AndroidBridge::instance(), [local]() {
            emit AndroidBridge::instance()->filesPicked(local);
        },
        Qt::QueuedConnection);
}

} // namespace GPlatesMobile

extern "C" {

JNIEXPORT void JNICALL
Java_org_gplates_android_GPlatesActivity_nativeFilesPicked(
    JNIEnv *env, jobject, jobjectArray paths)
{
    GPlatesMobile::emitPicked(env, paths);
}

JNIEXPORT void JNICALL
Java_org_gplates_android_GPlatesActivity_nativePickerCancelled(JNIEnv *, jobject)
{
    QMetaObject::invokeMethod(
        GPlatesMobile::AndroidBridge::instance(),
        []() { emit GPlatesMobile::AndroidBridge::instance()->pickerCancelled(); },
        Qt::QueuedConnection);
}

JNIEXPORT void JNICALL
Java_org_gplates_android_GPlatesActivity_nativeViewIntentFiles(
    JNIEnv *env, jobject, jobjectArray paths)
{
    GPlatesMobile::emitPicked(env, paths);
}

} // extern "C"
