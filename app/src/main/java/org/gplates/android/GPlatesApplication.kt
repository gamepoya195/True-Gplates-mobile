/*
 * GPlates for Android — application class.
 *
 * Part of the unofficial Android port of GPlates 2.5 (https://www.gplates.org).
 * Copyright (C) 2025 the GPlates Mobile port authors — GPL-2.0 (see LICENSE).
 */
package org.gplates.android

import android.app.Application

class GPlatesApplication : Application() {
    override fun onCreate() {
        super.onCreate()
        System.loadLibrary("gplates_qt")
    }
}
