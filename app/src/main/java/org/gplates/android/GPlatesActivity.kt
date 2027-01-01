/*
 * GPlates for Android — main activity.
 *
 * Hosts the Qt (libgplates_qt.so) UI and provides Android-native services to it:
 *  - Storage Access Framework file pickers (GPlates data lives in .gpml / .rot / .dat /
 *    .geojson / .shp files the user copies onto the device or picks from Drive),
 *  - a content:// → local cache copier so GPlates' Qt/C++ file readers can open SAF
 *    documents transparently (see PORTING.md §File access),
 *  - small JNI callbacks (toast, keep-screen-on, haptics).
 *
 * GPlates is Copyright (C) 2003-2024 The University of Sydney, Australia and other
 * contributors, licensed GPL-2.0. This port is likewise GPL-2.0.
 */
package org.gplates.android

import android.content.Intent
import android.net.Uri
import android.os.Bundle
import android.provider.OpenableColumns
import android.util.Log
import android.view.WindowManager
import android.widget.Toast
import java.io.File
import org.qtproject.qt.android.bindings.QtActivity

class GPlatesActivity : QtActivity() {

    companion object {
        init {
            // Bridge methods registered for JNI (see native/src/androidbridge.cpp).
            System.loadLibrary("gplates_qt")
        }
        private const val TAG = "GPlatesActivity"
        private const val REQUEST_OPEN = 4201
    }

    /** Files opened via VIEW intents while Qt was not ready yet. */
    private val pendingUris = mutableListOf<Uri>()

    // ------------------------------------------------------------------ lifecycle

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        intent?.let { handleViewIntent(it) }
    }

    override fun onNewIntent(intent: Intent) {
        super.onNewIntent(intent)
        handleViewIntent(intent)
    }

    private fun handleViewIntent(intent: Intent) {
        if (intent.action == Intent.ACTION_VIEW) {
            intent.data?.let { uri ->
                runCatching {
                    grantUriPermission(packageName, uri, Intent.FLAG_GRANT_READ_URI_PERMISSION)
                }
                pendingUris.add(uri)
                notifyNativeFilesOpened()
            }
        }
    }

    // ------------------------------------------------------------------ SAF picker

    /**
     * Invoked from C++ via JNI (AndroidFileDialog). Launches the system file picker for
     * any GPlates-supported extension.
     */
    fun openFilePicker() {
        val intent = Intent(Intent.ACTION_OPEN_DOCUMENT).apply {
            addCategory(Intent.CATEGORY_OPENABLE)
            type = "*/*"
            putExtra(Intent.EXTRA_MIME_TYPES, arrayOf(
                "application/xml", "text/xml", "application/json", "application/geo+json",
                "application/octet-stream", "text/plain",
                "application/gpml+xml", "application/gplates-rotation"
            ))
            putExtra(Intent.EXTRA_ALLOW_MULTIPLE, true)
        }
        startActivityForResult(Intent.createChooser(intent, "Open plate model files"), REQUEST_OPEN)
    }

    override fun onActivityResult(requestCode: Int, resultCode: Int, data: Intent?) {
        super.onActivityResult(requestCode, resultCode, data)
        if (requestCode != REQUEST_OPEN) return

        val uris = mutableListOf<Uri>()
        data?.let { d ->
            d.data?.let { uris.add(it) }
            d.clipData?.let { clip ->
                for (i in 0 until clip.itemCount) uris.add(clip.getItemAt(i).uri)
            }
        }
        if (uris.isEmpty()) {
            notifyNativePickerCancelled()
            return
        }
        Thread {
            // Copy SAF documents into the private cache so the C++ readers can open them
            // as plain files (PORTING.md §File access explains why this is the robust path).
            val paths = uris.mapNotNull { uri -> runCatching { copyToLocalCache(uri) }.getOrNull() }
            runOnUiThread { notifyNativeFilesPicked(paths) }
        }.start()
    }

    // ------------------------------------------------------------------ content → cache

    private fun queryDisplayName(uri: Uri): String = runCatching {
        contentResolver.query(uri, arrayOf(OpenableColumns.DISPLAY_NAME), null, null, null)?.use { c ->
            if (c.moveToFirst()) {
                val idx = c.getColumnIndex(OpenableColumns.DISPLAY_NAME)
                if (idx >= 0) return c.getString(idx)
            }
        }
        uri.lastPathSegment ?: "file.dat"
    }.getOrDefault("file.dat")

    private fun copyToLocalCache(uri: Uri): String? = runCatching {
        val name = queryDisplayName(uri)
        val targetDir = File(cacheDir, "saf").apply { mkdirs() }
        val target = File(targetDir, name)
        contentResolver.openInputStream(uri)?.use { input ->
            target.outputStream().use { output -> input.copyTo(output) }
        } ?: return null
        Log.i(TAG, "Cached $uri -> ${target.absolutePath} (${target.length()} bytes)")
        target.absolutePath
    }.onFailure { Log.w(TAG, "copy failed for $uri", it) }.getOrNull()

    // ------------------------------------------------------------------ JNI callbacks into C++

    private external fun nativeFilesPicked(paths: Array<String>)
    private external fun nativePickerCancelled()
    private external fun nativeViewIntentFiles(paths: Array<String>)

    private fun notifyNativeFilesPicked(paths: List<String>) {
        if (paths.isNotEmpty()) runCatching { nativeFilesPicked(paths.toTypedArray()) }
    }

    private fun notifyNativePickerCancelled() {
        runCatching { nativePickerCancelled() }
    }

    private fun notifyNativeFilesOpened() {
        if (pendingUris.isEmpty()) return
        val snapshot = ArrayList(pendingUris)
        pendingUris.clear()
        Thread {
            val paths = snapshot.mapNotNull { uri -> runCatching { copyToLocalCache(uri) }.getOrNull() }
            runOnUiThread { if (paths.isNotEmpty()) runCatching { nativeViewIntentFiles(paths.toTypedArray()) } }
        }.start()
    }

    // ------------------------------------------------------------------ services for Qt

    /** JNI: brief haptic feedback (used by the time scrubber like Krita's canvas). */
    fun performHaptic() {
        runCatching {
            @Suppress("DEPRECATION")
            window.decorView.performHapticFeedback(android.view.HapticFeedbackConstants.CLOCK_TICK)
        }
    }

    /** JNI: keep the screen on while animations play. */
    fun setKeepScreenOn(enabled: Boolean) {
        runOnUiThread {
            if (enabled) {
                window.addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON)
            } else {
                window.clearFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON)
            }
        }
    }

    /** JNI: transient status message. */
    fun toast(message: String) {
        runOnUiThread { Toast.makeText(this, message, Toast.LENGTH_SHORT).show() }
    }

    /** JNI: absolute path of the private cache dir (for SAF copies) and app data dir. */
    fun cacheDirPath(): String = cacheDir.absolutePath
    fun filesDirPath(): String = filesDir.absolutePath
}
