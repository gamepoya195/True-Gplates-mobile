plugins {
    alias(libs.plugins.android.application)
    alias(libs.plugins.kotlin.android)
}

android {
    namespace = "org.gplates.android"
    compileSdk = 36 // Android 16 ("Baklava") — required for One UI 9 devices shipping Android 16/17

    defaultConfig {
        applicationId = "org.gplates.android"
        minSdk = 26      // Android 8.0 — matches Qt 6 minimum
        targetSdk = 36   // Android 16
        versionCode = 1
        versionName = "2.5.0-android.1"

        ndk {
            abiFilters += listOf("arm64-v8a")
        }

        externalNativeBuild {
            cmake {
                // Qt's android toolchain file is set from gplates.qtDir in gradle.properties.
                arguments += listOf(
                    "-DQT_DIR=${project.findProperty("gplates.qtDir") ?: System.getenv("QT_DIR") ?: ""}",
                    "-DGPLATES_DEPS_DIR=${project.findProperty("gplates.depsDir") ?: System.getenv("GPLATES_DEPS_DIR") ?: ""}",
                    "-DGPLATES_SOURCE_DIR=${project.findProperty("gplates.gplatesSrc") ?: System.getenv("GPLATES_SOURCE_DIR") ?: ""}",
                    "-DCMAKE_BUILD_TYPE=Release",
                    "-DANDROID_STL=c++_shared"
                )
                cppFlags += "-std=c++17 -fexceptions -frtti"
            }
        }
    }

    externalNativeBuild {
        cmake {
            path = file("../native/CMakeLists.txt")
            version = libs.versions.cmake.get()
        }
    }

    buildTypes {
        release {
            isMinifyEnabled = false
            proguardFiles(getDefaultProguardFile("proguard-android-optimize.txt"), "proguard-rules.pro")
        }
        debug {
            isJniDebuggable = true
            isDebuggable = true
        }
    }

    compileOptions {
        sourceCompatibility = JavaVersion.VERSION_17
        targetCompatibility = JavaVersion.VERSION_17
    }
    kotlinOptions { jvmTarget = "17" }

    // Qt deploys its own .so files and assets; keep Android packaging rules simple.
    packaging {
        jniLibs {
            useLegacyPackaging = false
        }
        resources.excludes += setOf("META-INF/*.kotlin_module")
    }

    // Qt for Android apps launch QtActivity; our subclass adds SAF + JNI bridges.
    sourceSets {
        getByName("main") {
            manifest.srcFile("src/main/AndroidManifest.xml")
            java.srcDirs("src/main/java")
        }
    }
}

dependencies {
    implementation(libs.androidx.core.ktx)
    implementation(libs.androidx.appcompat)
    implementation(libs.androidx.activity)
    implementation(libs.androidx.lifecycle.runtime)
    testImplementation(libs.junit)
}
