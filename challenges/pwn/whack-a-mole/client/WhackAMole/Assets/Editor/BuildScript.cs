using System;
using System.Collections.Generic;
using System.IO;
using UnityEditor;
using UnityEditor.Build;
using UnityEditor.Build.Reporting;
using UnityEditor.SceneManagement;
using UnityEngine;
using UnityEngine.Rendering;
using WhackClient;

/// <summary>
/// Headless (batch-mode) Android build entry point, so the APK can be produced
/// from the command line / CI without opening the editor GUI. It bakes the
/// IL2CPP + ARM64 settings the challenge depends on, then builds the scenes
/// listed in Build Settings.
///
/// This type intentionally has NO namespace so the editor's -executeMethod can
/// address it simply as "BuildScript.BuildAndroid".
///
/// Local use (with Unity installed):
///   Unity -batchmode -nographics -quit \
///     -projectPath whack-a-mole-client \
///     -buildTarget Android \
///     -executeMethod BuildScript.BuildAndroid \
///     -logFile - \
///     -buildOutput build/Android/whack-a-mole.apk
///
/// Containerized (no local install), e.g. game-ci:
///   docker run --rm -e UNITY_LICENSE="$(cat Unity_lic.ulf)" \
///     -v "$PWD/whack-a-mole-client":/project \
///     unityci/editor:6000.3.17f1-android-3 \
///     unity-editor -batchmode -nographics -quit \
///       -projectPath /project -buildTarget Android \
///       -executeMethod BuildScript.BuildAndroid -logFile -
///
/// Extra args this script understands (read off the command line):
///   -buildOutput &lt;path&gt;   APK output path (default build/Android/whack-a-mole.apk)
///   -development            make a Development Build (sets DEVELOPMENT_BUILD, which
///                           GameController uses to pick the dev server URL)
///   -serverUrl &lt;url&gt;      bake this server URL into the build, overriding the
///                           compile-time defaults (and -development). Done by
///                           setting GameController.serverUrl in a throwaway copy
///                           of the scene, so the committed scene is untouched.
/// </summary>
public static class BuildScript
{
    private const string DefaultOutput = "build/Android/whack-a-mole.apk";
    private const string FallbackScene = "Assets/Scenes/Game.unity";

    [MenuItem("Build/Android (IL2CPP, ARM64)")]
    public static void BuildAndroid()
    {
        string output = GetArg("-buildOutput") ?? DefaultOutput;
        bool development = HasFlag("-development");
        string serverUrl = GetArg("-serverUrl");

        string[] scenes = ResolveScenes();
        if (scenes.Length == 0)
        {
            Fail(
                "No scenes to build. Add your wired game scene to File > Build Settings " +
                "(Scenes In Build), or create " + FallbackScene + ". A headless build " +
                "only packages scenes that already exist — it cannot wire one for you.");
            return;
        }

        ConfigureAndroidPlayerSettings();

        var dir = Path.GetDirectoryName(output);
        if (!string.IsNullOrEmpty(dir))
        {
            Directory.CreateDirectory(dir);
        }

        // Optionally bake a server URL into a throwaway scene copy, leaving the
        // committed scene untouched. Highest precedence: a non-empty serverUrl
        // wins over the compile-time defaults in GameController.ResolveServerUrl.
        string tempScene = null;
        if (!string.IsNullOrEmpty(serverUrl))
        {
            scenes = InjectServerUrl(scenes, serverUrl, out tempScene);
        }

        BuildReport report;
        try
        {
            var options = new BuildPlayerOptions
            {
                scenes = scenes,
                locationPathName = output,
                target = BuildTarget.Android,
                targetGroup = BuildTargetGroup.Android,
                options = development ? BuildOptions.Development : BuildOptions.None,
            };

            Log($"Building Android ({(development ? "development" : "release")}) -> {output}");
            Log("Scenes: " + string.Join(", ", scenes));
            report = BuildPipeline.BuildPlayer(options);
        }
        finally
        {
            // Must clean up before Exit(): EditorApplication.Exit ends the
            // process immediately, so a finally after it would never run.
            if (tempScene != null)
            {
                AssetDatabase.DeleteAsset(tempScene);
            }
        }

        BuildSummary summary = report.summary;
        if (summary.result == BuildResult.Succeeded)
        {
            Log($"Build succeeded: {summary.totalSize / (1024 * 1024)} MB at {summary.outputPath}");
            Exit(0);
        }
        else
        {
            Fail($"Build {summary.result} with {summary.totalErrors} error(s).");
        }
    }

    /// <summary>
    /// Open the first build scene that contains a <see cref="GameController"/>,
    /// set its <c>serverUrl</c>, and save a throwaway copy. Returns the scene
    /// list with that entry swapped to the copy; the original scene file on disk
    /// is never modified. <paramref name="tempScenePath"/> is the copy to delete
    /// after the build (null if no GameController was found).
    /// </summary>
    private static string[] InjectServerUrl(string[] scenes, string url, out string tempScenePath)
    {
        tempScenePath = null;
        for (int i = 0; i < scenes.Length; i++)
        {
            var scene = EditorSceneManager.OpenScene(scenes[i], OpenSceneMode.Single);
            var gc = UnityEngine.Object.FindObjectOfType<GameController>(true);
            if (gc == null)
            {
                continue;
            }

            gc.serverUrl = url;
            EditorUtility.SetDirty(gc);

            string copy = Path.ChangeExtension(scenes[i], null) + ".__buildtmp__.unity";
            EditorSceneManager.SaveScene(scene, copy, saveAsCopy: true);

            var result = (string[])scenes.Clone();
            result[i] = copy;
            tempScenePath = copy;
            Log($"Baked serverUrl='{url}' into {copy} (committed scene untouched).");
            return result;
        }

        Debug.LogWarning("[BuildScript] -serverUrl given but no GameController found in any " +
                         "build scene; building with the scene's own value.");
        return scenes;
    }

    /// <summary>Apply the IL2CPP/ARM64/network settings the challenge requires.</summary>
    private static void ConfigureAndroidPlayerSettings()
    {
        var android = NamedBuildTarget.Android;

        // The whole point of the CTF: C# is compiled to native ARM64 (libil2cpp.so).
        PlayerSettings.SetScriptingBackend(android, ScriptingImplementation.IL2CPP);
        PlayerSettings.Android.targetArchitectures = ResolveArchitectures();

        // Production hardening: maximum managed stripping Unity allows (High) and
        // the Master IL2CPP configuration (most optimized, no debug helpers).
        // This strips unused/unreferenced metadata, so name-based Frida hooks no
        // longer resolve cleanly — players must work from Il2CppDumper/Cpp2IL
        // offsets instead.
        PlayerSettings.SetManagedStrippingLevel(android, ManagedStrippingLevel.High);
        // BuildTargetGroup overload (works on both Unity 6 and 2022.3; the
        // NamedBuildTarget overload isn't available on 2022.3).
        PlayerSettings.SetIl2CppCompilerConfiguration(BuildTargetGroup.Android, Il2CppCompilerConfiguration.Master);
        PlayerSettings.stripEngineCode = true;

        // Force OpenGLES3 (drop the Vulkan default). On Android emulators Vulkan
        // commonly shows a black screen until a surface resize (rotation) forces
        // the first frame — exactly the symptom seen here. GLES3 is universally
        // supported and ample for this 2D UI game.
        PlayerSettings.SetUseDefaultGraphicsAPIs(BuildTarget.Android, false);
        PlayerSettings.SetGraphicsAPIs(BuildTarget.Android, new[] { GraphicsDeviceType.OpenGLES3 });

        // The client talks to the CTF server.
        PlayerSettings.Android.forceInternetPermission = true;

        if (PlayerSettings.Android.minSdkVersion < AndroidSdkVersions.AndroidApiLevel24)
        {
            PlayerSettings.Android.minSdkVersion = AndroidSdkVersions.AndroidApiLevel24;
        }

        ConfigureAppIcon();
        ConfigureSigning();
    }

    // Launcher icon — reuses the in-game mole sprite (Assets/Resources/mole.png)
    // so the icon and the moles stay in sync. Baked in here during the headless
    // build (no editor GUI). Point this elsewhere, or delete the file, to change
    // it / fall back to Unity's default icon.
    private const string IconAssetPath = "Assets/Resources/mole.png";

    private static void ConfigureAppIcon()
    {
        var tex = AssetDatabase.LoadAssetAtPath<Texture2D>(IconAssetPath);
        if (tex == null)
        {
            Console.WriteLine($"[BuildScript] No {IconAssetPath}; keeping Unity's default icon.");
            return;
        }

        // Fill every density slot (and every layer, so adaptive icons get both
        // background+foreground) with the same texture, for each icon kind the
        // platform supports (Legacy / Round / Adaptive). NOTE: the icon APIs take
        // a BuildTargetGroup, not the NamedBuildTarget used elsewhere here.
        foreach (var kind in PlayerSettings.GetSupportedIconKindsForPlatform(BuildTargetGroup.Android))
        {
            var icons = PlayerSettings.GetPlatformIcons(BuildTargetGroup.Android, kind);
            foreach (var icon in icons)
            {
                for (int layer = 0; layer < icon.maxLayerCount; layer++)
                {
                    icon.SetTexture(tex, layer);
                }
            }
            PlayerSettings.SetPlatformIcons(BuildTargetGroup.Android, kind, icons);
        }
        Console.WriteLine($"[BuildScript] Set Android launcher icon from {IconAssetPath}.");
    }

    /// <summary>
    /// Sign with an explicit keystore at an ABSOLUTE path. In the headless
    /// container the build runs under --user with no /etc/passwd entry, so the
    /// JVM's user.home resolves to "?" and Unity's *default* debug-keystore path
    /// becomes "?/.android/debug.keystore", which doesn't exist — packageRelease
    /// fails. Pointing at an absolute keystore sidesteps user.home entirely.
    ///
    /// Path + credentials come from env vars (set in client/.env, exported by
    /// build-apk.sh), defaulting to the debug keystore baked into the image.
    /// Skipped if the keystore file isn't present (e.g. a local editor build),
    /// so the editor falls back to its normal debug signing.
    /// </summary>
    private static void ConfigureSigning()
    {
        string keystore = EnvOr("KEYSTORE_PATH", "/tmp/.android/debug.keystore");
        if (!File.Exists(keystore))
        {
            // Reset, so a path written by an earlier container build can't break a
            // local editor build where that keystore doesn't exist.
            PlayerSettings.Android.useCustomKeystore = false;
            Log($"No keystore at '{keystore}'; using Unity's default signing.");
            return;
        }

        PlayerSettings.Android.useCustomKeystore = true;
        PlayerSettings.Android.keystoreName = keystore;
        PlayerSettings.Android.keystorePass = EnvOr("KEYSTORE_PASS", "android");
        PlayerSettings.Android.keyaliasName = EnvOr("KEYSTORE_ALIAS", "androiddebugkey");
        PlayerSettings.Android.keyaliasPass = EnvOr("KEYSTORE_ALIAS_PASS", "android");
        Log($"Signing with keystore: {keystore} (alias {PlayerSettings.Android.keyaliasName}).");
    }

    private static string EnvOr(string name, string fallback)
    {
        string v = Environment.GetEnvironmentVariable(name);
        return string.IsNullOrEmpty(v) ? fallback : v;
    }

    /// <summary>
    /// Target ABIs from the ANDROID_ARCHS env var (comma/space separated).
    /// ANDROID_ARCHS may list arm64 and/or x86_64 (comma/space separated).
    /// x86_64 only produces a real slice on Unity 2022.3 (for a native run on the
    /// standard x86_64 emulator); Unity 6 deprecated Android x86-64 and silently
    /// drops it at build time, so on Unity 6 you get arm64 only regardless.
    /// </summary>
    private static AndroidArchitecture ResolveArchitectures()
    {
        string raw = EnvOr("ANDROID_ARCHS", "arm64");
        var archs = AndroidArchitecture.None;
        foreach (var tok in raw.Split(new[] { ',', ' ', ';' }, StringSplitOptions.RemoveEmptyEntries))
        {
            switch (tok.Trim().ToLowerInvariant())
            {
                case "arm64":
                case "arm64-v8a":
                case "aarch64":
                    archs |= AndroidArchitecture.ARM64;
                    break;
                case "x86_64":
                case "x64":
                    // Produces a real x86_64 slice on Unity 2022.3 (runs natively on
                    // the standard x86_64 emulator). NOTE: Unity 6 silently drops
                    // x86-64 at build time, so on Unity 6 this still yields an
                    // arm64-only APK — build on 2022.3 to actually get x86_64.
                    archs |= AndroidArchitecture.X86_64;
                    break;
                default:
                    Debug.LogWarning($"[BuildScript] Ignoring unknown ANDROID_ARCHS entry '{tok}'.");
                    break;
            }
        }
        if (archs == AndroidArchitecture.None)
        {
            archs = AndroidArchitecture.ARM64;
        }
        Log($"Target ABIs: {archs}");
        return archs;
    }

    /// <summary>
    /// Enabled scenes from Build Settings, or the conventional fallback scene if
    /// none are configured but it exists on disk.
    /// </summary>
    private static string[] ResolveScenes()
    {
        var scenes = new List<string>();
        foreach (var s in EditorBuildSettings.scenes)
        {
            if (s.enabled && !string.IsNullOrEmpty(s.path))
            {
                scenes.Add(s.path);
            }
        }
        if (scenes.Count == 0 && File.Exists(FallbackScene))
        {
            scenes.Add(FallbackScene);
        }
        return scenes.ToArray();
    }

    // --- command-line helpers ------------------------------------------------

    private static string GetArg(string name)
    {
        string[] args = Environment.GetCommandLineArgs();
        for (int i = 0; i < args.Length - 1; i++)
        {
            if (args[i] == name)
            {
                return args[i + 1];
            }
        }
        return null;
    }

    private static bool HasFlag(string name)
    {
        foreach (var a in Environment.GetCommandLineArgs())
        {
            if (a == name)
            {
                return true;
            }
        }
        return false;
    }

    private static void Log(string msg) => Debug.Log("[BuildScript] " + msg);

    private static void Fail(string msg)
    {
        Debug.LogError("[BuildScript] " + msg);
        Exit(1);
    }

    /// <summary>
    /// In batch mode, set the process exit code so CI sees pass/fail. Outside
    /// batch mode (menu item), don't kill the editor.
    /// </summary>
    private static void Exit(int code)
    {
        if (Application.isBatchMode)
        {
            EditorApplication.Exit(code);
        }
    }
}
