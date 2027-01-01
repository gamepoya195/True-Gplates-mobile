/*
 * AndroidBridge.h — JNI services between libgplates_qt.so and
 * org.gplates.android.GPlatesActivity: SAF file picker, asset extraction,
 * toast/haptics/keep-screen-on.
 *
 * GPlates is Copyright (C) 2003-2024 The University of Sydney, Australia and
 * other contributors, licensed GPL-2.0. This Android port is likewise GPL-2.0.
 */
#ifndef GPLATES_MOBILE_AndroidBridge_H
#define GPLATES_MOBILE_AndroidBridge_H

#include <QObject>
#include <QString>
#include <QStringList>

namespace GPlatesMobile {

class AndroidBridge : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString statusMessage READ statusMessage NOTIFY statusMessageChanged)

public:
    static AndroidBridge *instance();

    QString statusMessage() const { return m_status; }

public slots:
    /** Launch the system file picker (Activity.openFilePicker via JNI). */
    bool openFilePicker();

    /** Show a transient toast. */
    void showToast(const QString &message);

    /** Haptic tick (time scrubber steps, like Krita's canvas). */
    void hapticTick();

    /** Keep screen on while animations play. */
    void setKeepScreenOn(bool enabled);

    /**
     * Extract a directory from the APK assets to writable storage and return
     * the extraction path (or QString() on failure). Used for bundled demo data.
     */
    QString extractAssetsDir(const QString &assetsPath, const QString &targetDir);

signals:
    void filesPicked(const QStringList &localPaths);
    void pickerCancelled();
    void statusMessageChanged();

private:
    explicit AndroidBridge(QObject *parent = nullptr);

    void setStatus(const QString &s);

    QString m_status;

    // JNI callbacks (registered as Java native methods in GPlatesActivity).
    friend void Java_org_gplates_android_GPlatesActivity_nativeFilesPicked(
        JNIEnv *, jobject, jobjectArray);
    friend void Java_org_gplates_android_GPlatesActivity_nativePickerCancelled(
        JNIEnv *, jobject);
    friend void Java_org_gplates_android_GPlatesActivity_nativeViewIntentFiles(
        JNIEnv *, jobject, jobjectArray);
};

} // namespace GPlatesMobile

#endif // GPLATES_MOBILE_AndroidBridge_H
