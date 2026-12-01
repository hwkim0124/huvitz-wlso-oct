using System;
using System.Globalization;
using System.IO;
using System.Threading;
using System.Threading.Tasks;
using System.Windows;
using System.Windows.Threading;
using WsoNativeLib.Imaging;
using WsoNativeLib.Presets;
using static WsoNativeLib.WsoLsoDefs;

namespace WsoToolkit
{
    public partial class LsoScanTestWindow
    {
        private static readonly string[] DebugPreviewRoles =
            { "anterior_lower", "anterior_left", "anterior_right", "ir_preview" };
        private const int DebugIrSlot = 3;
        private readonly object _debugPreviewLock = new object();
        private readonly LsoDebugFrame?[] _debugPreviewFrames = new LsoDebugFrame?[DebugPreviewRoles.Length];
        private string? _debugConfigDirectory;
        private bool _syncingDebugCheckBox;
        private volatile bool _debugRetainPreviews;
        private volatile bool _debugAnteriorActive;
        private int _debugAnteriorGeneration;
        private int _debugIrGeneration;
        private int _debugStatusGeneration;
        private bool _debugClosing;
        private volatile DebugPreviewRequest? _debugPreviewRequest;
        private ManualDebugCapture? _manualDebugCapture;

        private sealed record DebugPresetAssets(string Preset, string XmlPath, string? TrajectoryPath,
            string? CalibrationPath, string TrajectoryMode);

        private sealed record DebugPreviewRequest(LsoFundusPreviewRequest Request, DebugPresetAssets Assets);

        private sealed class ManualDebugCapture
        {
            public LsoDebugCapture Bundle { get; }
            public int StatusGeneration { get; }
            public int ExpectedFrames { get; set; } = 1;
            public bool NativeStarted { get; set; }
            public int FrameOrdinal;
            public string? FrameError;
            public int FinishScheduled;

            public ManualDebugCapture(LsoDebugCapture bundle, int statusGeneration)
            {
                Bundle = bundle;
                StatusGeneration = statusGeneration;
            }
        }

        private void initScanDebug_()
        {
            try
            {
                // Match the directory chosen for this window's actual preset store, including fallback.
                _debugConfigDirectory = Path.GetDirectoryName(_scanTestModel.ModePresets.Directory)
                    ?? LsoConfigLocation.Resolve(null);
                myTxtLsoScanDebugPaths.Text = $"Debug settings: {Path.Combine(_debugConfigDirectory, "lso-scan-debug.json")}"
                    + $"\nDebug output: {LsoDebugSettings.OutputRoot}";
                refreshScanDebugSettings_();
            }
            catch (Exception ex)
            {
                _debugConfigDirectory = null;
                myCheckLsoScanDebug.IsEnabled = false;
                reportScanDebug_($"Debug setup failed: {ex.Message}", 0);
            }
        }

        private LsoDebugSettings refreshScanDebugSettings_()
        {
            var settings = _debugConfigDirectory == null
                ? new LsoDebugSettings()
                : LsoDebugSettings.Read(_debugConfigDirectory);
            lock (_debugPreviewLock)
            {
                if (_debugRetainPreviews != settings.Enabled)
                {
                    invalidateDebugPreviewsLocked_();
                    _debugRetainPreviews = settings.Enabled;
                }
            }

            _syncingDebugCheckBox = true;
            try { myCheckLsoScanDebug.IsChecked = settings.Enabled; }
            finally { _syncingDebugCheckBox = false; }
            return settings;
        }

        private void myCheckLsoScanDebug_Changed(object sender, RoutedEventArgs e)
        {
            if (_syncingDebugCheckBox || _debugConfigDirectory == null)
                return;
            try
            {
                LsoDebugSettings.SetEnabled(_debugConfigDirectory, myCheckLsoScanDebug.IsChecked == true);
                var settings = refreshScanDebugSettings_();
                reportScanDebug_(settings.Enabled ? "Debug saving enabled." : "Debug saving disabled.", 0);
            }
            catch (Exception ex)
            {
                refreshScanDebugSettings_();
                reportScanDebug_($"Could not update debug setting: {ex.Message}", 0);
            }
        }

        private void myLsoScanDebugEye_Changed(object sender, RoutedEventArgs e)
        {
            // Checked also fires during XAML initialization. There are no older frames then.
            lock (_debugPreviewLock)
                invalidateDebugPreviewsLocked_();
        }

        private void invalidateDebugPreviewsLocked_()
        {
            Interlocked.Increment(ref _debugAnteriorGeneration);
            Interlocked.Increment(ref _debugIrGeneration);
            Array.Clear(_debugPreviewFrames, 0, _debugPreviewFrames.Length);
        }

        private void setDebugAnteriorPreviews_(bool active)
        {
            if (active)
                refreshScanDebugSettings_();
            lock (_debugPreviewLock)
            {
                _debugAnteriorActive = false;
                Interlocked.Increment(ref _debugAnteriorGeneration);
                Array.Clear(_debugPreviewFrames, 0, DebugIrSlot);
                _debugAnteriorActive = active;
            }
        }

        private void beginDebugIrPreview_(LsoFundusPreviewRequest request)
        {
            try
            {
                refreshScanDebugSettings_();
                setDebugIrPreview_(new DebugPreviewRequest(request, debugPresetAssets_(_scanTestModel.ModePresets.Preview)));
            }
            catch (Exception ex)
            {
                reportScanDebug_($"Could not record the preview request: {ex.Message}", 0);
            }
        }

        private void setDebugIrPreview_(DebugPreviewRequest? request)
        {
            lock (_debugPreviewLock)
            {
                _debugPreviewRequest = null;
                Interlocked.Increment(ref _debugIrGeneration);
                _debugPreviewFrames[DebugIrSlot] = null;
                _debugPreviewRequest = request;
            }
        }

        // Only wake the UI for debug status, never for a file or camera operation.
        private void reportScanDebug_(string message, int generation)
        {
            try { Console.WriteLine($"[LSO-DEBUG] {message}"); }
            catch (IOException) { } // A redirected diagnostic console can close independently.
            if (Dispatcher.HasShutdownStarted || Dispatcher.HasShutdownFinished)
                return;

            void Update()
            {
                if (!_debugClosing && (generation == 0 || generation == _debugStatusGeneration))
                    myTxtLsoScanDebugStatus.Text = message;
            }

            if (Dispatcher.CheckAccess())
                Update();
            else
                Dispatcher.BeginInvoke(new Action(Update), DispatcherPriority.Background);
        }

        // Take a ticket before Marshal.Copy. An eye/setting change or preview stop that races
        // the copy can then discard it without blocking on or holding any unmanaged memory.
        private int debugPreviewTicket_(int slot)
        {
            if (!_debugRetainPreviews)
                return 0;
            if (slot == DebugIrSlot)
            {
                int generation = Volatile.Read(ref _debugIrGeneration);
                return _debugPreviewRequest == null ? 0 : generation;
            }
            int anteriorGeneration = Volatile.Read(ref _debugAnteriorGeneration);
            return _debugAnteriorActive ? anteriorGeneration : 0;
        }

        private void retainDebugPreview_(int slot, int ticket, byte[] pixels, int width, int height,
            int bytesPerPixel, int pixelFormat, int flipMode, int frameNumber)
        {
            if (ticket == 0)
                return;
            lock (_debugPreviewLock)
            {
                if (_debugRetainPreviews && ticket == debugPreviewTicket_(slot))
                    _debugPreviewFrames[slot] = new LsoDebugFrame(pixels, width, height, bytesPerPixel,
                        pixelFormat, flipMode, frameNumber, DateTime.UtcNow);
            }
        }

        private DebugPresetAssets debugPresetAssets_(LsoModePreset preset) => new DebugPresetAssets(
            preset.Name, _scanTestModel.ModePresets.PathOf(preset.Name),
            preset.Scan.HasTrajectoryFile ? preset.Scan.TrajectoryFile : null,
            preset.Scan.IsCalibratedTrajectory ? preset.Scan.CalibrationFile : null,
            preset.Scan.TrajectoryMode.ToString());

        private static void addDebugPresetAssets_(LsoDebugCapture bundle, string role, DebugPresetAssets assets)
        {
            bundle.AddAsset($"{role}_preset", assets.XmlPath, copy: true);
            if (!string.IsNullOrWhiteSpace(assets.TrajectoryPath))
                bundle.AddAsset($"{role}_trajectory", assets.TrajectoryPath, copy: true);
            if (!string.IsNullOrWhiteSpace(assets.CalibrationPath))
                bundle.AddAsset($"{role}_galvo_calibration", assets.CalibrationPath, copy: false);
        }

        // Called only by the manual Capture command and before it stops aiming.
        private ManualDebugCapture? beginManualScanDebug_(bool irActive)
        {
            int statusGeneration = ++_debugStatusGeneration;
            ManualDebugCapture? capture = null;
            try
            {
                var settings = refreshScanDebugSettings_();
                if (!settings.Enabled)
                    return null;

                LsoDebugFrame?[] frames;
                DebugPreviewRequest? preview;
                bool corneaActive;
                lock (_debugPreviewLock)
                {
                    frames = (LsoDebugFrame?[])_debugPreviewFrames.Clone();
                    preview = irActive ? _debugPreviewRequest : null;
                    corneaActive = _debugAnteriorActive;
                    invalidateDebugPreviewsLocked_();
                }

                var bundle = LsoDebugCapture.Begin(settings, "Toolkit", s => reportScanDebug_(s, statusGeneration));
                if (bundle == null)
                    return null;

                capture = new ManualDebugCapture(bundle, statusGeneration);
                // Offer the required frames before queuing any asset copy or fingerprint work.
                for (int i = 0; i < DebugPreviewRoles.Length; i++)
                {
                    bool active = i == DebugIrSlot ? irActive : corneaActive;
                    if (active && frames[i] is LsoDebugFrame frame)
                        bundle.AddFrame(DebugPreviewRoles[i], frame);
                    else
                        bundle.SetParameter($"{DebugPreviewRoles[i]}Missing", active
                            ? "no-frame-in-current-preview-generation" : "preview-not-running");
                }
                var presets = _scanTestModel.ModePresets;
                var captureAssets = debugPresetAssets_(presets.Capture);
                var selectedPreview = debugPresetAssets_(presets.Preview);
                var previewAssets = preview?.Assets ?? selectedPreview;
                bundle.SetParameter("presetSelection", new
                {
                    DeviceConfig = LsoScanTestModel.DefaultConfigIniPath,
                    SelectedPreview = selectedPreview.Preset,
                    LastSubmittedPreview = preview?.Assets.Preset,
                    Capture = captureAssets.Preset,
                    CaptureMode = presets.CaptureImageMode.ToString(),
                    CaptureIllumination = presets.Capture.ColorIllumination.ToString(),
                    PreviewTrajectoryMode = previewAssets.TrajectoryMode,
                    CaptureTrajectoryMode = captureAssets.TrajectoryMode,
                    FixationEyeSelection = myRbSideOD.IsChecked == true ? "OD" : "OS"
                });
                addDebugPresetAssets_(bundle, "preview", previewAssets);
                if (!string.Equals(previewAssets.XmlPath, selectedPreview.XmlPath, StringComparison.OrdinalIgnoreCase))
                    addDebugPresetAssets_(bundle, "selected_preview", selectedPreview);
                addDebugPresetAssets_(bundle, "capture", captureAssets);
                bundle.SetParameter("previewRequest", preview == null
                    ? new { unavailable = "no-active-submitted-ir-preview" }
                    : (object)preview.Request);
                bundle.SetParameter("nativeApplied", new
                {
                    BoardProfileAndTiming = new { unavailable = "native-not-exported" },
                    CameraDuringCapture = new { unavailable = "native-not-exported" }
                });
                bundle.SetParameter("readAfterCapture", new { unavailable = "manual-capture-path-does-not-join-before-review" });

            }
            catch (Exception ex)
            {
                reportScanDebug_($"Debug bundle setup failed: {ex.Message}", statusGeneration);
            }
            return capture;
        }

        private void submitManualScanDebug_(ManualDebugCapture capture, LsoFundusModeCapture prepared,
            int? focusPosition, LsoReflectedLightCorrection? correction, string reflectedNote)
        {
            try
            {
                capture.ExpectedFrames = checked((int)prepared.TotalFrames);
                var bundle = capture.Bundle;
                var preset = _scanTestModel.ModePresets.Capture;
                bundle.SetParameter("captureRequest", prepared.Request);
                bundle.SetParameter("managedProcessing", new
                {
                    prepared.TrajectoryNote,
                    Motor = new
                    {
                        FilterModeApplied = prepared.Motor.LsoFilterMode >= 0 ? prepared.Motor.LsoFilterMode : (int?)null,
                        FocusPositionApplied = prepared.Motor.LsoFocusPosition >= 0 ? prepared.Motor.LsoFocusPosition : (int?)null,
                        FocusPositionReadBeforeCapture = focusPosition
                    },
                    ReflectedLight = new
                    {
                        Enabled = preset.PostProcess.ReflectedLightEnabled,
                        SetCreated = prepared.ReflectedLight?.Created,
                        Position = correction?.Position,
                        LowerPosition = correction?.LowerPosition,
                        UpperPosition = correction?.UpperPosition,
                        Weight = correction?.Weight,
                        Note = reflectedNote
                    },
                    FlatField = prepared.FlatField?.Path,
                    FafOption = preset.FafOption.ToString(),
                    PostProcessing = prepared.Processing
                });
                if (prepared.FlatField is { } flat)
                    bundle.AddAsset("flat_field", flat.Path, copy: false);
                if (prepared.ReflectedLight is { } set)
                {
                    bundle.AddAsset("reflected_light_manifest",
                        Path.Combine(set.Directory, LsoReflectedLightSet.ManifestFileName), copy: false);
                    if (correction != null)
                        foreach (var point in set.Points)
                            if (point.Position == correction.LowerPosition || point.Position == correction.UpperPosition)
                                bundle.AddAsset($"reflected_light_map_{point.Position}", Path.Combine(set.Directory, point.File), copy: false);
                }
            }
            catch (Exception ex)
            {
                reportScanDebug_($"Debug request metadata failed: {ex.Message}", capture.StatusGeneration);
            }
        }

        private static string debugFundusRole_(int ordinal) => "fundus_" + ordinal.ToString("D4", CultureInfo.InvariantCulture);

        private static int offerDebugFundusFrame_(ManualDebugCapture capture, byte[] raw, int width, int height,
            int bytesPerPixel, int pixelFormat, int flipMode, int frameNumber, bool needsCopy)
        {
            int ordinal = Interlocked.Increment(ref capture.FrameOrdinal);
            try
            {
                // Share the existing untouched review copy when there is one. Otherwise the
                // debug writer owns its own buffer, independent of downstream processing.
                byte[] owned = needsCopy ? (byte[])raw.Clone() : raw;
                capture.Bundle.AddFrame(debugFundusRole_(ordinal), new LsoDebugFrame(owned, width, height,
                    bytesPerPixel, pixelFormat, flipMode, frameNumber + 1, DateTime.UtcNow));
            }
            catch (Exception ex)
            {
                Interlocked.CompareExchange(ref capture.FrameError, ex.Message, null);
            }
            return ordinal;
        }

        private static void recordDebugFrameProcessing_(ManualDebugCapture capture, int ordinal, bool reflectedApplied,
            string reflectedSkipped, bool flatApplied)
        {
            try
            {
                capture.Bundle.SetParameter($"{debugFundusRole_(ordinal)}_processing", new
                {
                    ReflectedApplied = reflectedApplied,
                    ReflectedSkipped = reflectedSkipped,
                    FlatFieldApplied = flatApplied
                });
            }
            catch (Exception ex)
            {
                Interlocked.CompareExchange(ref capture.FrameError, ex.Message, null);
            }
        }

        private void failManualScanDebugStart_(ManualDebugCapture capture)
        {
            if (capture.NativeStarted)
                return;
            Interlocked.CompareExchange(ref _manualDebugCapture, null, capture);
            finishManualScanDebug_(capture, "failed", "manual-capture-did-not-start");
        }

        private void completeManualScanDebug_(ColorCaptureStage stage, int? framesAcquired)
        {
            var capture = Interlocked.Exchange(ref _manualDebugCapture, null);
            if (capture != null)
                finishManualScanDebug_(capture, stage switch
                {
                    ColorCaptureStage.Ok => "success",
                    ColorCaptureStage.Cancelled => "cancelled",
                    _ => "failed"
                }, stage.ToString(), framesAcquired);
        }

        private void finishManualScanDebug_(ManualDebugCapture capture, string status, string reason, int? nativeFrames = null)
        {
            if (Interlocked.Exchange(ref capture.FinishScheduled, 1) != 0)
                return;
            // Out of the native callback, and independent of review/display processing.
            _ = Task.Run(async () =>
            {
                try
                {
                    capture.Bundle.SetParameter("captureOutcome", new
                    {
                        Status = status, Reason = reason, NativeFrames = nativeFrames, capture.FrameError
                    });
                }
                catch (Exception ex)
                {
                    reportScanDebug_($"Could not add debug outcome: {ex.Message}", capture.StatusGeneration);
                }
                try
                {
                    await capture.Bundle.FinishAsync(status, capture.ExpectedFrames).ConfigureAwait(false);
                }
                catch (Exception ex)
                {
                    reportScanDebug_($"Could not finish debug bundle: {ex.Message}", capture.StatusGeneration);
                }
            });
        }
    }
}
