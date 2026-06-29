plugins {
    id("com.android.application")
    id("org.jetbrains.kotlin.android")
}

// Server base URL baked into the APK at build time. Supplied via the SERVER_URL
// environment variable (see client/.env); falls back to the Android emulator's
// host alias for local development when unset.
val serverUrl: String = System.getenv("SERVER_URL")?.takeIf { it.isNotBlank() }
    ?: "http://10.0.2.2:3000"

android {
    namespace = "com.ctf.trex"
    compileSdk = 34
    ndkVersion = "26.1.10909125"

    defaultConfig {
        applicationId = "com.ctf.trex"
        minSdk = 24
        targetSdk = 34
        versionCode = 1
        versionName = "1.0"
        ndk {
            // Emulator (x86_64) + common devices. Trim for smaller APKs.
            abiFilters += listOf("arm64-v8a", "x86_64")
        }
        // Exposed to Kotlin as BuildConfig.SERVER_URL.
        buildConfigField("String", "SERVER_URL", "\"$serverUrl\"")
    }

    buildFeatures {
        buildConfig = true
    }

    // Keep the native library unstripped in the APK. The challenge is solved by
    // hooking the live core with Frida, so symbols are intentionally preserved
    // rather than stripped (AGP strips .so debug symbols by default).
    packaging {
        jniLibs {
            keepDebugSymbols += "**/*.so"
        }
    }

    externalNativeBuild {
        cmake {
            path = file("src/main/cpp/CMakeLists.txt")
            version = "3.22.1"
        }
    }

    buildTypes {
        release {
            // Release strips symbols -> first light layer of native obfuscation.
            isMinifyEnabled = false
            ndk { debugSymbolLevel = "none" }
        }
        debug {
            isJniDebuggable = true
        }
    }

    compileOptions {
        sourceCompatibility = JavaVersion.VERSION_17
        targetCompatibility = JavaVersion.VERSION_17
    }
    kotlinOptions {
        jvmTarget = "17"
    }
}

dependencies {
    implementation("androidx.core:core-ktx:1.13.1")
}
