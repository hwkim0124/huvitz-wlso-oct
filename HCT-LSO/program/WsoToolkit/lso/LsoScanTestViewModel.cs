using System;
using System.Linq;
using System.Globalization;
using System.Collections.Generic;
using System.Runtime.InteropServices;
using System.Text;
using System.Threading.Tasks;
using System.Windows;
using System.Windows.Controls;
using System.Windows.Input;
using System.Windows.Threading;
using System.IO;
using WsoNativeLib;
using WsoNativeLib.Imaging;
using WsoNativeLib.Presets;
using WsoNativeLib.Utils;
using WsoToolkit.utils;
using static WsoNativeLib.LsoCamera;
using static WsoNativeLib.WsoDevice;
using static WsoNativeLib.WsoDomain;
using static WsoNativeLib.WsoLsoDefs;
using static WsoNativeLib.WsoLsoScan;
using WsoToolkit.controls;
using static WsoToolkit.controls.LsoScanImagePreview;
using static WsoToolkit.utils.NumberUtil;

namespace WsoToolkit
{
    public sealed class FrameRoiPosition
    {
        public int StartY { get; set; }

        public int EndY { get; set; }
    }

    public sealed class LsoScanTestModel
    {
        public const string DefaultConfigIniFileName = LsoConfigLocation.DeviceConfigFileName;

        // Resolved through LsoConfigLocation so the Agent reads the very file this screen
        // tunes. Unchanged for an existing install: the resolver answers with the app's own
        // folder until a shared location exists.
        public static string DefaultConfigIniPath => LsoConfigLocation.DeviceConfigPath();

        // One profile per native scanner slot (LSO_SCANNER_PATTERN_NUM_MAX), not just
        // COLOR/IR. Slots without an INI section load as zeros until they are read back
        // from the board or filled in.
        private readonly LsoScanProfileModel[] _scanProfiles =
            Enumerable.Range(0, LSO_SCANNER_PATTERN_NUM_MAX)
                      .Select(_ => new LsoScanProfileModel())
                      .ToArray();

        public LsoColorCameraModel ColorCamera { get; } = new LsoColorCameraModel();
        public LsoImageAdjustModel ImageAdjust { get; } = new LsoImageAdjustModel();

        // Per-mode presets (camera + scan + light), one XML file each, next to the app. The
        // INI keeps only what is not part of a mode preset - image adjust, the preview mono
        // mode, the capture trigger mode, the capture ROI table, the reserved scanner slots -
        // plus which preset each mode currently has selected.
        public LsoModePresetStore ModePresets { get; } =
            new LsoModePresetStore(LsoModePresetStore.DefaultDirectory, DefaultConfigIniPath);

        public int ScanProfileCount => _scanProfiles.Length;

        public LsoScanProfileModel GetScanProfile(int patternId)
        {
            if (patternId < 0 || patternId >= _scanProfiles.Length)
            {
                throw new ArgumentOutOfRangeException(nameof(patternId), patternId,
                    $"LSO scanner pattern id must be 0..{_scanProfiles.Length - 1}.");
            }

            // Slots 0 and 1 belong to the active Preview / Capture preset - the preset file is
            // the only owner, so there is nothing to keep in sync.
            if (patternId == LsoScanPreviewPreset.PatternId)
            {
                return ModePresets.Preview.Scan;
            }

            if (patternId == LsoScanCapturePreset.PatternId)
            {
                return ModePresets.Capture.Scan;
            }

            return _scanProfiles[patternId];
        }

        // Reserved slots only: 0 and 1 are preset-owned (see GetScanProfile).
        private static bool IsPresetOwnedSlot(int patternId)
        {
            return patternId == LsoScanPreviewPreset.PatternId || patternId == LsoScanCapturePreset.PatternId;
        }

        public bool LoadConfigFromIniFile(string? configIniPath = null)
        {
            try
            {
                var ini = new IniFileUtil(configIniPath ?? DefaultConfigIniPath);
                for (int i = 0; i < _scanProfiles.Length; i++)
                {
                    if (IsPresetOwnedSlot(i))
                    {
                        continue;
                    }

                    _scanProfiles[i].LoadFromIni(ini, i);
                }
                ColorCamera.LoadFromIni(ini);
                ImageAdjust.LoadFromIni(ini);
                return true;
            }
            catch (Exception)
            {
                return false;
            }
        }

        public bool SaveConfigToIniFile(string? configIniPath = null)
        {
            try
            {
                var ini = new IniFileUtil(configIniPath ?? DefaultConfigIniPath);
                for (int i = 0; i < _scanProfiles.Length; i++)
                {
                    if (IsPresetOwnedSlot(i))
                    {
                        continue;
                    }

                    _scanProfiles[i].SaveToIni(ini, i);
                }
                ColorCamera.SaveToIni(ini);
                ImageAdjust.SaveToIni(ini);
                return true;
            }
            catch (Exception)
            {
                return false;
            }
        }
    }


    public sealed class LsoImageAdjustModel
    {
        public const string IniSectionName = "ImageAdjust";

        public int Brightness { get; set; }
        public int Contrast { get; set; }
        public float Gamma { get; set; } = 1.0f;
        public int Sharpness { get; set; }
        public int Saturation { get; set; }
        public int ChannelView { get; set; }
        public bool IsRadialCorrection { get; set; }
        public float RadialCorIntensity { get; set; } = 1.0f;
        public double[]? RadialCorrectionCurve { get; set; }

        internal void LoadFromIni(IniFileUtil ini)
        {
            // Brightness moved from a depth-dependent ±127/±32767 window to a normalized
            // ±100 offset, so a value left over from the old scheme is clamped on use.
            Brightness = ini.ReadInt(IniSectionName, "Brightness", 0);
            Contrast = ini.ReadInt(IniSectionName, "Contrast", 0);
            Gamma = ini.ReadFloat(IniSectionName, "Gamma", 1.0f);
            Sharpness = ini.ReadInt(IniSectionName, "Sharpness", 0);
            Saturation = ini.ReadInt(IniSectionName, "Saturation", 0);
            ChannelView = ini.ReadInt(IniSectionName, "ChannelView", 0);
            IsRadialCorrection = ini.ReadInt(IniSectionName, "IsRadialCorrection", 0) != 0;
            RadialCorIntensity = ini.ReadFloat(IniSectionName, "RadialCorIntensity", 1.0f);

            string curveText = ini.ReadString(IniSectionName, "RadialCorrectionCurve", string.Empty);
            RadialCorrectionCurve = ParseCurve(curveText);
        }

        internal void SaveToIni(IniFileUtil ini)
        {
            ini.WriteInt(IniSectionName, "Brightness", Brightness);
            ini.WriteInt(IniSectionName, "Contrast", Contrast);
            ini.WriteFloat(IniSectionName, "Gamma", Gamma);
            ini.WriteInt(IniSectionName, "Sharpness", Sharpness);
            ini.WriteInt(IniSectionName, "Saturation", Saturation);
            ini.WriteInt(IniSectionName, "ChannelView", ChannelView);
            ini.WriteInt(IniSectionName, "IsRadialCorrection", IsRadialCorrection ? 1 : 0);
            ini.WriteFloat(IniSectionName, "RadialCorIntensity", RadialCorIntensity);
            ini.WriteString(IniSectionName, "RadialCorrectionCurve", FormatCurve(RadialCorrectionCurve));
        }

        public void ApplyFrom(ImageAdjustParam param)
        {
            Brightness = param.Brightness;
            Contrast = param.Contrast;
            Gamma = param.Gamma;
            Sharpness = param.Sharpness;
            Saturation = param.Saturation;
            ChannelView = (int)param.ChannelView;
            IsRadialCorrection = param.IsRadialCorrection;
            RadialCorIntensity = param.RadialCorIntensity;
            RadialCorrectionCurve = param.RadialCorrectionCurve?.ToArray();
        }

        // nPixelDepth is no longer used: the native adjust normalizes every value, so one
        // preset serves 8-bit and 16-bit alike. Kept so the call sites stay unchanged.
        public ImageAdjustParam ToParam(int nPixelDepth = 0)
        {
            var param = new ImageAdjustParam(Brightness)
            {
                Contrast = Contrast,
                Gamma = Gamma,
                Sharpness = Sharpness,
                Saturation = Saturation,
                ChannelView = Enum.IsDefined(typeof(LsoChannelView), ChannelView)
                    ? (LsoChannelView)ChannelView
                    : LsoChannelView.Rgb,
                IsRadialCorrection = IsRadialCorrection,
                RadialCorIntensity = RadialCorIntensity,
                RadialCorrectionCurve = RadialCorrectionCurve?.ToArray(),
            };
            return param;
        }

        public bool SavePresetToIniFile(string? configIniPath = null)
        {
            try
            {
                var ini = new IniFileUtil(configIniPath ?? LsoScanTestModel.DefaultConfigIniPath);
                SaveToIni(ini);
                return true;
            }
            catch (Exception)
            {
                return false;
            }
        }

        private static double[]? ParseCurve(string curveText)
        {
            if (string.IsNullOrWhiteSpace(curveText))
            {
                return null;
            }

            string[] parts = curveText.Split(new[] { ',' }, StringSplitOptions.RemoveEmptyEntries);
            var values = new List<double>(parts.Length);
            foreach (string part in parts)
            {
                if (double.TryParse(part.Trim(), NumberStyles.Float, CultureInfo.InvariantCulture, out double value))
                {
                    values.Add(value);
                }
            }

            return values.Count > 0 ? values.ToArray() : null;
        }

        private static string FormatCurve(double[]? curve)
        {
            if (curve == null || curve.Length == 0)
            {
                return string.Empty;
            }

            return string.Join(",", curve.Select(v => v.ToString("G17", CultureInfo.InvariantCulture)));
        }
    }
    public sealed class LsoColorCameraModel
    {
        public const string IniSectionName = "COLOR_CAMERA";

        public uint RoiXWidth { get; set; }

        public uint RoiYHeight { get; set; }

        public uint RoiXOffset { get; set; }

        public uint RoiYOffset { get; set; }

        public uint ExposureTime { get; set; }

        public uint AcquisitionMode { get; set; }

        public uint AcquisitionFrameCount { get; set; }

        public uint PixelFormat { get; set; }

        public uint BinningHorizontal { get; set; }

        public uint BinningVertical { get; set; }

        public float Gain { get; set; }

        public uint AdcDepthIndex { get; set; }

        public int CaptureFrameRoiCount { get; set; }

        // The camera side of the aiming preview (its own exposure, gain and FrameStart
        // trigger delay) is no longer kept here: it is the Preview preset in
        // LsoModePresetStore, so both modes are edited and stored the same way.
        // The keys this section still carries from an older build (PreviewExposureTime,
        // PreviewGain, PreviewTriggerDelay) are read once by that store's migration.

        public List<FrameRoiPosition> CaptureFrameRois { get; } = new List<FrameRoiPosition>();

        internal void LoadFromIni(IniFileUtil ini)
        {
            RoiXWidth = ini.ReadUInt(IniSectionName, "RoiXWidth");
            RoiYHeight = ini.ReadUInt(IniSectionName, "RoiYHeight");
            RoiXOffset = ini.ReadUInt(IniSectionName, "RoiXOffset");
            RoiYOffset = ini.ReadUInt(IniSectionName, "RoiYOffset");
            ExposureTime = ini.ReadUInt(IniSectionName, "ExposureTime");
            AcquisitionMode = ini.ReadUInt(IniSectionName, "AcqusitionMode");
            AcquisitionFrameCount = ini.ReadUInt(IniSectionName, "AcqusitionFrameCount");
            PixelFormat = ini.ReadUInt(IniSectionName, "PixelFormat");
            BinningHorizontal = ini.ReadUInt(IniSectionName, "BinningHorizontal", 1);
            BinningVertical = ini.ReadUInt(IniSectionName, "BinningVertical", 1);
            Gain = ini.ReadFloat(IniSectionName, "Gain");
            AdcDepthIndex = ini.ReadUInt(IniSectionName, "AdcDepth");

            CaptureFrameRoiCount = ini.ReadInt(IniSectionName, "CaptureFrameRoiCount");
            CaptureFrameRois.Clear();
            for (int i = 0; i < CaptureFrameRoiCount; ++i)
            {
                CaptureFrameRois.Add(new FrameRoiPosition
                {
                    StartY = ini.ReadInt(IniSectionName, $"CaptureFrameRoi{i}_StartY"),
                    EndY = ini.ReadInt(IniSectionName, $"CaptureFrameRoi{i}_EndY"),
                });
            }
        }

        internal void SaveToIni(IniFileUtil ini)
        {
            ini.WriteInt(IniSectionName, "RoiXWidth", (int)RoiXWidth);
            ini.WriteInt(IniSectionName, "RoiYHeight", (int)RoiYHeight);
            ini.WriteInt(IniSectionName, "RoiXOffset", (int)RoiXOffset);
            ini.WriteInt(IniSectionName, "RoiYOffset", (int)RoiYOffset);
            ini.WriteInt(IniSectionName, "ExposureTime", (int)ExposureTime);
            ini.WriteInt(IniSectionName, "AcqusitionMode", (int)AcquisitionMode);
            ini.WriteInt(IniSectionName, "AcqusitionFrameCount", (int)AcquisitionFrameCount);
            ini.WriteInt(IniSectionName, "PixelFormat", (int)PixelFormat);
            ini.WriteInt(IniSectionName, "BinningHorizontal", (int)BinningHorizontal);
            ini.WriteInt(IniSectionName, "BinningVertical", (int)BinningVertical);
            ini.WriteFloat(IniSectionName, "Gain", Gain);
            ini.WriteInt(IniSectionName, "AdcDepth", (int)AdcDepthIndex);

            CaptureFrameRoiCount = CaptureFrameRois.Count;
            ini.WriteInt(IniSectionName, "CaptureFrameRoiCount", CaptureFrameRoiCount);
            for (int i = 0; i < CaptureFrameRoiCount; ++i)
            {
                ini.WriteInt(IniSectionName, $"CaptureFrameRoi{i}_StartY", CaptureFrameRois[i].StartY);
                ini.WriteInt(IniSectionName, $"CaptureFrameRoi{i}_EndY", CaptureFrameRois[i].EndY);
            }
        }

        public FrameRoiPosition[] GetCaptureFrameRoisArray()
        {
            return CaptureFrameRois.ToArray();
        }

        public void SetCaptureFrameRois(IReadOnlyList<FrameRoiPosition> rois)
        {
            CaptureFrameRois.Clear();
            foreach (FrameRoiPosition roi in rois)
            {
                CaptureFrameRois.Add(new FrameRoiPosition
                {
                    StartY = roi.StartY,
                    EndY = roi.EndY,
                });
            }

            CaptureFrameRoiCount = CaptureFrameRois.Count;
        }

        public LsoColorCameraSettingParam ToSettingParam()
        {
            return new LsoColorCameraSettingParam
            {
                roiXWidth = RoiXWidth,
                roiYHeight = RoiYHeight,
                roiXOffset = RoiXOffset,
                roiYOffset = RoiYOffset,
                exposureTime = ExposureTime,
                acquisitionMode = AcquisitionMode,
                acquisitionFrameCount = AcquisitionFrameCount,
                pixelFormat = PixelFormat,
                binningHorizontal = BinningHorizontal,
                binningVertical = BinningVertical,
                gain = Gain,
                adcDepthIndex = AdcDepthIndex,
            };
        }

        public LsoColorCameraSettingParam ToSettingParam(LsoColorCameraSettingParam baseParam)
        {
            LsoColorCameraSettingParam param = baseParam;
            param.roiXWidth = RoiXWidth;
            param.roiYHeight = RoiYHeight;
            param.roiXOffset = RoiXOffset;
            param.roiYOffset = RoiYOffset;
            param.exposureTime = ExposureTime;
            param.acquisitionMode = AcquisitionMode;
            param.acquisitionFrameCount = AcquisitionFrameCount;
            param.pixelFormat = PixelFormat;
            param.binningHorizontal = BinningHorizontal;
            param.binningVertical = BinningVertical;
            param.gain = Gain;
            param.adcDepthIndex = AdcDepthIndex;
            return param;
        }

        public void ApplySettingParam(LsoColorCameraSettingParam param)
        {
            RoiXWidth = param.roiXWidth;
            RoiYHeight = param.roiYHeight;
            RoiXOffset = param.roiXOffset;
            RoiYOffset = param.roiYOffset;
            ExposureTime = param.exposureTime;
            AcquisitionMode = param.acquisitionMode;
            AcquisitionFrameCount = param.acquisitionFrameCount;
            PixelFormat = param.pixelFormat;
            BinningHorizontal = param.binningHorizontal;
            BinningVertical = param.binningVertical;
            Gain = param.gain;
            AdcDepthIndex = param.adcDepthIndex;
        }
    }

    public partial class LsoScanTestWindow
    {
        private readonly LsoScanTestModel _scanTestModel = new LsoScanTestModel();

        WsoCallback.ColorCameraImageCaptured _onColorCaptureImageCaptured;
        WsoCallback.ColorCaptureCompleted _onColorCaptureCompleted;
        WsoCallback.ColorCameraFrameCaptured _onColorLiveFrameCaptured;

        WsoCallback.CorneaCameraFrameCaptured _onCorneaLeftFrameCaptured;
        WsoCallback.CorneaCameraFrameCaptured _onCorneaRightFrameCaptured;
        WsoCallback.CorneaCameraFrameCaptured _onCorneaLowerFrameCaptured;

        // Live 프레임이 UI 렌더링보다 빠르게 도착할 때 Dispatcher 큐가 쌓여 메모리가 증가하는 것을 막는 드롭 플래그.
        private volatile bool _isColorLiveFramePending;

        // LSO Focus Motor
        private StepMotorStatus _lsoFocusMotorStatus = new();
        private StepMotorPositionChanged _onLsoFocusPositionChanged;
        private bool _isLsoFocusSliderDragging; // 콜백에서 슬라이더 값을 갱신할 때 발생하는 ValueChanged가 모터를 다시 이동시키는 것을 막는 플래그.
        private bool _isLsoFocusPositionChanged;

        // Return Mirror
        private StepMotorStatus _retMirrorMotorStatus = new();
        private StepMotorPositionChanged _onRetMirrorPositionChanged;
        private bool _isRetMirrorSliderDragging;
        private bool _isRetMirrorPositionChanged;

        // LSO Filter Motor
        private StepMotorStatus _lsoFilterMotorStatus = new();
        private StepMotorPositionChanged _onLsoFilterPositionChanged;

        private readonly int[] _corneaPending = new int[3];
        private readonly int[] _corneaFrameSequence = new int[3];


        private void initSetting_()
        {
            // Load INI
            _scanTestModel.LoadConfigFromIniFile();

            // Camera presets (one XML file per preset). Seeds what is missing and performs
            // the one-time [COLOR_CAMERA] migration; anything that had to fall back to the
            // built-in DevKit defaults is reported to the operator below.
            string? previewSeeded = LsoPreviewPresetSeed.Load(_scanTestModel.ModePresets, LsoScanTestModel.DefaultConfigIniPath);
            if (previewSeeded != null)
            {
                _startupCameraIssues.Add(previewSeeded);
            }
            // Every mode the Mode combo offers gets its preset and selection, so the Agent can
            // read any of them without the operator opening each mode once first.
            _scanTestModel.ModePresets.SeedAvailableModes();
            _scanTestModel.LoadConfigFromIniFile();

            // The custom pos[] tables live in the native LsoScanner for the process lifetime
            // only. Push them now so the first Preview/Capture one-call (which resubmits the
            // profile natively) already runs the file, not the linear fallback.
            foreach (ColorCameraPresetMode mode in new[] { ColorCameraPresetMode.Preview, ColorCameraPresetMode.Capture })
            {
                if (!installTrajectoryFile_(_scanTestModel.ModePresets.Active(mode).Scan,
                        LsoModePreset.ScanPatternId(mode), out string trajectoryIssue, out string trajectoryNote))
                {
                    _startupCameraIssues.Add($"{mode} galvo trajectory: {trajectoryIssue}");
                }
                else if (trajectoryNote.Length > 0)
                {
                    _startupCameraIssues.Add($"{mode} galvo trajectory: {trajectoryNote}");
                }
            }

            // Color Camera: put the active Capture preset on the camera once, at window
            // open. This is the only place a preset is written to the camera outside a
            // Preview/Capture start - editing a preset later must not reprogram a camera
            // that is in the middle of a session.
            // The whole contract, not just the 14 fields: leaving the A-1 nodes at whatever
            // the previous session left would make the first Capture run against a trigger
            // and GPIO state no preset states.
            // The verdict is kept: this write decides what the first Capture runs against,
            // so "a setter that returned is not evidence" has to hold here too. The per-field
            // detail joins the preset issues the operator is shown a few lines below.
            var paramColorCamera = _scanTestModel.ModePresets.Capture.Camera.ToSettingParam(currentCameraParam_());
            var extColorCamera = _scanTestModel.ModePresets.Capture.Camera.ToExtendedParam();
            if (!LsoCamera.SetFullCameraParameters(ref paramColorCamera, ref extColorCamera,
                    out LsoColorCameraApplyResult startupApply))
            {
                var startupReport = new PresetApplyReport();
                collectCameraApplyRows_(startupApply, startupReport);
                _startupCameraIssues.Add("The Capture preset was not fully installed on the camera at "
                    + "startup - the first Capture will not run the values shown here:");
                _startupCameraIssues.AddRange(startupApply.fields == null || startupReport.Failures.Count == 0
                    ? new List<string> { "  no per-field detail was reported (is the camera connected?)" }
                    : startupReport.Failures.ConvertAll(f => "  " + f));
            }

            // Image Adjust preset (delegated to the inner LsoScanImagePreview)
            myColorPreview.Image.SetDefaultAdjustPreset(_scanTestModel.ImageAdjust.ToParam());
            myColorPreview.Image.AdjustPresetChanged = OnImageAdjustPresetChanged_;

            // Scan Setting
            initScannerControls_();

            // Camera presets (per-mode selection)
            initCameraPresetControls_();
            reportCameraPresetIssues_();
        }

        // The camera's own read-back. Only the fields a preset does not own (roi_max_*) are
        // taken from it; with no camera attached it is all zeros, which is exactly what the
        // pre-preset code already sent.
        private static LsoColorCameraSettingParam currentCameraParam_()
        {
            LsoCamera.GetCameraParameters(out LsoColorCameraSettingParam param);
            return param;
        }

        private void OnImageAdjustPresetChanged_(ImageAdjustParam param)
        {
            _scanTestModel.ImageAdjust.ApplyFrom(param);
            _scanTestModel.ImageAdjust.SavePresetToIniFile();
        }

        #region Captrue - Review
        // Capture - Review
        // The review needs the slot's frame layout, not just the images: the preview control
        // stitches the subframes of one acquisition back into a single image.
        private void readyToCapture_()
        {
            LsoScanProfileModel colorProfile = _scanTestModel.GetScanProfile(LsoScanCapturePreset.PatternId);

            myColorPreview.ClearReviewImages();
            myColorPreview.IsReviewMode = true;
            myColorPreview.AcqFrameCount = (int)colorProfile.AcqFrameSize;
            myColorPreview.SubFrameCount = colorProfile.SubFrameSize;
            myColorPreview.Image.SetFafContext(_scanTestModel.ModePresets.CaptureImageMode,
                _scanTestModel.ModePresets.Capture.FafOption);
        }

        public bool StartColorCameraOriginal() => startColorCameraOriginal_(null);

        private bool startColorCameraOriginal_(ManualDebugCapture? debugCapture)
        {
            // New moves are refused by StageJog while capturing; this stops one already in flight.
            StageJog.StopAll();
            _captureReflectedLight = null;
            _captureRecord = null;
            _reflectedLightSkipped = null;
            // A stale raw frame must not be paired with the next capture.
            LsoPostProcessingWindow.ClearRawCapture();

            // Prepared by the shared WsoNativeLib call the Agent uses too: the mode must be one
            // this instrument can image, the preset must be able to drive a capture, and a
            // preset that says "corrected" with no usable flat refuses the capture (loaded per
            // capture, so a flat re-shot between two captures is picked up). Per-frame
            // delivery, because Capture / Slide / ROI assemble the review image per frame in
            // the preview control and a Gray mode averages the frames afterwards.
            if (!LsoFundusModeCapture.TryPrepare(_scanTestModel.ModePresets.CaptureImageMode,
                    _scanTestModel.ModePresets.Capture, _scanTestModel.ModePresets.Preview,
                    ColorCaptureTriggerMode.HWTrigger, currentCameraParam_(), DeviceLights.GetLightIntensity,
                    perFrame: true, out LsoFundusModeCapture? prepared, out string failure)
                || prepared == null)
            {
                MessageBox.Show($"Capture was not started: {failure}");
                return false;
            }

            // The optical path next: the filter wheel is not part of the one-call's ABI, and
            // capturing through the wrong filter is worse than refusing to start.
            if (!applyModeBoardSetup_(ColorCameraPresetMode.Capture))
            {
                return false;
            }

            // Read for every capture: the saved frame records it, so its reflected-light map can be
            // looked up again when the frame is reprocessed - not only when the preset removes it now.
            int? focusPosition = DeviceMotors.FetchStepMotorStatus(MotorType.LsoFocus, out var status)
                ? status.currPos : null;
            LsoReflectedLightCorrection? correction = null;
            string reflectedNote = prepared.ReflectedLightNote;
            if (prepared.ReflectedLight != null)
            {
                if (focusPosition is not int focus)
                {
                    MessageBox.Show("Capture was not started: reflected light - the LSO focus position could not be read.");
                    return false;
                }
                if (!prepared.ReflectedLight.TryForFocus(focus, out correction, out string reflectedFailure))
                {
                    reflectedNote = $"{reflectedFailure}; reflected-light removal skipped.";
                }
            }
            if (reflectedNote.Length > 0)
            {
                System.Console.WriteLine($"[LSO-REFL] {reflectedNote}");
            }

            // The Capture slot runs the table this preset names (or linear), whatever an earlier
            // mode left installed in it.
            if (!prepared.InstallTrajectory(out string trajectoryFailure))
            {
                MessageBox.Show($"Capture was not started: galvo trajectory - {trajectoryFailure}");
                return false;
            }
            if (prepared.TrajectoryNote.Length > 0)
            {
                System.Console.WriteLine($"[LSO-TRAJ] {prepared.TrajectoryNote}");
            }

            _captureFlatField = prepared.FlatField;
            System.Console.WriteLine($"[LSO-MODE] {prepared.Mode} '{prepared.PresetName}' frames={prepared.TotalFrames} "
                + (_captureFlatField == null ? "flat=off" : $"flat='{_captureFlatField.Path}'")
                + (correction == null ? " refl=off" : string.Format(CultureInfo.InvariantCulture,
                    " refl=focus {0} map {1}..{2} w={3:0.00}", correction.Position,
                    correction.LowerPosition, correction.UpperPosition, correction.Weight)));
            lock (_processingLock)
            {
                _processingCapture = prepared.Processing.Gray ? prepared : null;
                _processingFrames = prepared.Processing.Gray ? new List<byte[]>() : null;
            }

            // One call, and nothing else: the fundus one-call owns preset apply, the scan
            // profile upload, illumination, camera arming, the board start, the bounded
            // acquisition and the teardown.
            // The review images are named after the preset they were shot with.
            myColorPreview.Image.CapturePresetName = prepared.PresetName;

            _captureRecord = new LsoCaptureRecord
            {
                CapturedAtUtc = DateTime.UtcNow,
                Preset = prepared.PresetName,
                ImageMode = prepared.Mode.ToString(),
                Illumination = _scanTestModel.ModePresets.Capture.ColorIllumination.ToString(),
                Conditions = LsoFundusModeCapture.ReflectedLightConditions(prepared.Request, 0),
                FocusPosition = focusPosition,
                ReflectedLight = new LsoCaptureReflectedLight
                {
                    Enabled = _scanTestModel.ModePresets.Capture.PostProcess.ReflectedLightEnabled,
                    SetCreated = prepared.ReflectedLight?.Created,
                    Position = correction?.Position,
                    Lower = correction?.LowerPosition,
                    Upper = correction?.UpperPosition,
                    Weight = correction?.Weight,
                    Skipped = reflectedNote,
                },
                FlatField = new LsoCaptureFlatField { File = prepared.FlatField?.Path ?? string.Empty },
            };
            _captureReflectedLight = correction;
            if (debugCapture != null)
            {
                submitManualScanDebug_(debugCapture, prepared, focusPosition, correction, reflectedNote);
                System.Threading.Volatile.Write(ref _manualDebugCapture, debugCapture);
            }
            var stage = LsoCamera.StartFundusCapture(ref prepared.Request,
                _onColorCaptureImageCaptured, _onColorCaptureCompleted);
            if (debugCapture != null)
                debugCapture.NativeStarted = stage == ColorCaptureStage.Ok;
            refreshLightControls_();
            if (stage != ColorCaptureStage.Ok)
            {
                _captureReflectedLight = null;
                _captureRecord = null;
                lock (_processingLock)
                {
                    _processingCapture = null;
                    _processingFrames = null;
                }
                MessageBox.Show($"Capture start failed: {stage} - {LsoCamera.GetLastCaptureError()}");
                return false;
            }
            return true;
        }

        // Preview request: the IR slot profile, forced continuous because an aiming view is
        // not a fixed-frame acquisition, and restore == preview light so stopping leaves the
        // illumination off (the previous behaviour).
        // The camera runs hardware-triggered off the board (DevKit preview path), with the
        // preview's own exposure/gain/trigger delay from the INI-backed model - not the
        // capture preset's values, which the camera would otherwise still be holding.
        private LsoFundusPreviewRequest buildFundusPreviewRequest_()
        {
            return LsoFundusRequestFactory.BuildPreviewRequest(
                _scanTestModel.ModePresets.Preview,
                ColorMonoPreviewMode.SensorMono8,
                currentCameraParam_(),
                DeviceLights.GetLightIntensity(_scanTestModel.ModePresets.Preview.Light.Led));
        }

        // Only the optical path (filter wheel, focus) precedes the one-call.
        // The native session owns the scan sequence and illumination, just as in the Agent.
        //
        // Blocking by nature - the native move waits on the board - so the cursor says so, the
        // same way moveGalvanoPositionY_ does on this screen.
        private bool applyModeBoardSetup_(ColorCameraPresetMode mode)
        {
            LsoModePreset preset = _scanTestModel.ModePresets.Active(mode);
            System.Console.WriteLine(
                $"[LSO-PRESET] mode={mode} preset='{preset.Name}' " +
                $"preview='{_scanTestModel.ModePresets.Preview.Name}' " +
                $"capture='{_scanTestModel.ModePresets.Capture.Name}' " +
                $"config='{LsoScanTestModel.DefaultConfigIniPath}' " +
                $"presets='{_scanTestModel.ModePresets.Directory}' trigger=HWTrigger " +
                $"sequence={preset.Scan.SequenceMode} preMove={preset.Scan.PreMoveOffset}/" +
                $"{preset.Scan.PreMoveDelayUs}us light={preset.Light.Led}/{preset.Light.Mode} " +
                $"restoreLight={_scanTestModel.ModePresets.Preview.Light.Led}/" +
                $"{_scanTestModel.ModePresets.Preview.Light.Mode}");
            Mouse.OverrideCursor = Cursors.Wait;
            try
            {
                if (!LsoModeMotorApply.Apply(preset.Motor, out string motorFailure))
                {
                    MessageBox.Show($"{mode} was not started: {motorFailure}");
                    return false;
                }

                return true;
            }
            finally
            {
                Mouse.OverrideCursor = null;
            }
        }

        // sweepGalvo: false is the slit-alignment case. The camera live path free-runs on its own
        // (native startLiveMode turns the trigger off), so skipping the grabbing start is what
        // keeps the galvo parked where the alignment put it instead of sweeping it.
        public void StartColorCameraLive(bool sweepGalvo = true)
        {
            _isColorLiveFramePending = false;

            // Normal color live always renders in color (clear any leftover aiming gray flag).
            myColorPreview.IsForceGrayLiveDisplay = false;

            myColorPreview.SetLiveMode();

            if (sweepGalvo)
            {
                LsoScanner.StartLsoScannerGrabbing(LsoScanCapturePreset.PatternId,
                    LsoImageModes.FundusMode(_scanTestModel.ModePresets.CaptureImageMode,
                        _scanTestModel.ModePresets.Capture.ColorIllumination));
            }
            LsoCamera.StartLiveMode(_onColorLiveFrameCaptured);
            myColorPreview.StartTimer();
        }

        public void PauseColorCameraLive()
        {
            LsoScanner.PauseLsoScannerGrabbing(LsoScanCapturePreset.PatternId);
            LsoScanner.SetLsoScannerTriggerMode((int)LsoScannerTriggerMode.RollingShutter);

            LsoCamera.PauseLiveMode();
            myColorPreview.StopTimer();
        }

        public bool IsColorCameraLive()
        {
            return LsoCamera.IsLiveMode();
        }

        #endregion Captrue - Review

        #region Cornea Camera

        private bool isCorneaCameraPreviewing_()
        {
            if (CorneaCamera.IsPreviewing())
                return true;

            return false;
        }

        public void StartCorneaCameraPreview()
        {
            setDebugAnteriorPreviews_(true);
            corneaPreview1.CameraType = CameraType.IrCorneaLeft;
            corneaPreview2.CameraType = CameraType.IrCorneaRight;
            corneaPreview3.CameraType = CameraType.IrCorneaLower;

            corneaPreview1.Callback = _onCorneaLeftFrameCaptured;
            corneaPreview2.Callback = _onCorneaRightFrameCaptured;
            corneaPreview3.Callback = _onCorneaLowerFrameCaptured;

            corneaPreview1.IsOverlayFocusGuide = true;
            corneaPreview2.IsOverlayFocusGuide = true;
            corneaPreview3.IsOverlayFocusGuide = true;

            corneaPreview1.IsStageControlEnabled = true;
            corneaPreview2.IsStageControlEnabled = true;
            corneaPreview3.IsStageControlEnabled = true;

            if (!CorneaCamera.StartPreview(_onCorneaLeftFrameCaptured, _onCorneaRightFrameCaptured, _onCorneaLowerFrameCaptured))
                setDebugAnteriorPreviews_(false);
            updateCorneaButtonLabel_();
        }

        public void CloseCorneaCameraPreview()
        {
            setDebugAnteriorPreviews_(false);
            CorneaCamera.ClosePreview();
            updateCorneaButtonLabel_();
        }

        // The one button starts and stops the cornea preview, so its label states what the
        // next click does - read from the camera state, not assumed from the last request.
        private void updateCorneaButtonLabel_()
        {
            myBtCorneaStart.Content = isCorneaCameraPreviewing_() ? "Stop Cornea" : "Start Cornea";
        }

        #endregion Cornea Camera 

        #region Retina Camera

        // Whether the color-camera mono aiming live is active.
        private bool IsRetinaPreviewing_()
        {
            return myColorPreview.IsPreviewing();
        }

        // Start the mono aiming live. The native one-call (via ColorCameraPreview.PlayPreview)
        // owns the IR LED + IR scan pattern + camera setup; mode follows the UI option.
        private void StartRetinaPreview_()
        {
            if (!installTrajectoryFile_(_scanTestModel.ModePresets.Preview.Scan,
                    LsoScanPreviewPreset.PatternId, out string trajectoryFailure, out _))
            {
                MessageBox.Show($"Preview was not started: {trajectoryFailure}");
                return;
            }
            // No scanner call here: the preview one-call uploads the IR slot profile and
            // starts the board itself. Driving it from both sides sent the board an extra
            // off/on pair on every transition, uploaded the trajectory while the galvano was
            // already sweeping, and left the scanner running when the one-call refused to
            // start (IsRetinaPreviewing_ stays false, so no stop path ever reaches it).
            if (!applyModeBoardSetup_(ColorCameraPresetMode.Preview))
            {
                return;
            }

            var request = buildFundusPreviewRequest_();
            beginDebugIrPreview_(request);
            myColorPreview.LiveCallback = OnIrAimingFrameCaptured;
            myColorPreview.PlayPreview(ColorPreviewMonoMode.SensorMono8, request);
            if (!IsRetinaPreviewing_())
                setDebugIrPreview_(null);
            refreshLightControls_();
            updateScanButtonLabel_();
        }

        // Stop the aiming live. The native one-call (via StopPreview) pauses the IR scan pattern,
        // applies the restore illumination, and restores camera params.
        private void StopRetinaPreview_()
        {
            setDebugIrPreview_(null);
            myColorPreview.StopPreview();
            refreshLightControls_();
            updateScanButtonLabel_();
        }

        private void refreshLightControls_()
        {
            if (myLightControlPanel.IsLoaded)
            {
                myLightControlPanel.Refresh();
            }
        }

        // Start Scan doubles as Stop Scan. Every start/stop path routes through the two
        // methods above, so the label is set here once and a refused start cannot make it lie.
        private void updateScanButtonLabel_()
        {
            myBtStartScan.Content = IsRetinaPreviewing_() ? "Stop Scan" : "Start Scan";

            // Apply writes the board, so it follows the same busy state as the button.
            updateSyncControls_();
        }

        // Start Scan: show the color-camera aiming preview.
        private void ShowRetinaPreview_()
        {
            myColorPreview.Visibility = Visibility.Visible;
        }

        // Capture: show the acquired LSO color image.
        private void ShowColorPreview_()
        {
            myColorPreview.Visibility = Visibility.Visible;
        }

        #endregion Retina Camera

        #region Camera Preset

        private bool _isUpdatingCameraPresets;

        // Per-mode preset selection. The combos are editable on purpose: the text is also
        // the name "Save As" writes, so adding a preset needs no extra dialog.
        private void initCameraPresetControls_()
        {
            _isUpdatingCameraPresets = true;
            myCbCaptureImageMode.ItemsSource = LsoImageModes.Available;
            initColorIlluminationControl_();
            _isUpdatingCameraPresets = false;
            myColorPreview.Image.FafOptionChanged = OnFafOptionChanged_;
            refreshCameraPresetControls_();
        }

        // The review combo is the preset's Blue-FAF option, so a change is written to the
        // selected Capture preset and takes effect on the next capture (the review also
        // re-extracts the current frames from their high-depth buffer).
        private void OnFafOptionChanged_(FafProcessingOption option)
        {
            if (_scanTestModel.ModePresets.Capture.FafOption == option)
            {
                return;
            }

            _scanTestModel.ModePresets.Capture.FafOption = option;
            saveCameraPreset_(ColorCameraPresetMode.Capture);
        }

        // Lamp, filter, frames and processing of the selected mode, read from its Capture preset
        // and the mode's fixed rule, so what Capture will shoot is visible before it is pressed.
        private string modeSummary_()
        {
            LsoImageMode mode = _scanTestModel.ModePresets.CaptureImageMode;
            LsoModePreset capture = _scanTestModel.ModePresets.Capture;
            LsoModeProcessing processing = LsoImageModes.Processing(mode, capture.FafOption);

            string intensity = capture.Light.Intensity > 0
                ? capture.Light.Intensity.ToString(CultureInfo.InvariantCulture)
                : "board";
            string process = processing.Gray
                ? (mode == LsoImageMode.BlueFaf
                        ? (capture.FafOption == FafProcessingOption.GreenPlusRed ? "Gray 0.4R+0.6G" : "Gray G only")
                        : mode == LsoImageMode.GreenFaf
                            ? "Gray R only"
                            : $"Gray R{processing.WeightR}:G{processing.WeightG}:B{processing.WeightB}")
                    + (capture.Scan.AcqFrameSize > 1 ? " registered mean" : string.Empty)
                : "RGB";
            return $"{capture.Light.Led} ({intensity}) | {LsoModeMotorApply.FilterModeName(capture.Motor.LsoFilterMode)}"
                + $" | {capture.Scan.AcqFrameSize}x{capture.Scan.SubFrameSize} frames | {process}";
        }

        private void refreshCameraPresetControls_()
        {
            _isUpdatingCameraPresets = true;
            try
            {
                myCbCaptureImageMode.SelectedItem = _scanTestModel.ModePresets.CaptureImageMode;
                IReadOnlyList<string> names = _scanTestModel.ModePresets.EnumeratePresetNames();
                fillCameraPresetCombo_(myCbPreviewPreset, names, _scanTestModel.ModePresets.Preview.Name);
                fillCameraPresetCombo_(myCbCapturePreset, names, _scanTestModel.ModePresets.Capture.Name);
                myLbModeSummary.Content = modeSummary_();
                refreshColorIlluminationControl_();
                myColorPreview.Image.SetFafContext(_scanTestModel.ModePresets.CaptureImageMode,
                    _scanTestModel.ModePresets.Capture.FafOption);
            }
            finally
            {
                _isUpdatingCameraPresets = false;
            }

            // A different preset means a different slit height / line time readout.
            updateAlignControls_();
        }

        private static void fillCameraPresetCombo_(ComboBox combo, IReadOnlyList<string> names, string selected)
        {
            combo.Items.Clear();
            foreach (string name in names)
            {
                combo.Items.Add(name);
            }

            combo.SelectedItem = names.FirstOrDefault(
                name => string.Equals(name, selected, StringComparison.OrdinalIgnoreCase));
            combo.Text = selected;
        }

        private ComboBox cameraPresetCombo_(ColorCameraPresetMode mode)
        {
            return mode == ColorCameraPresetMode.Preview ? myCbPreviewPreset : myCbCapturePreset;
        }

        // Selecting a preset only changes which values the next Preview/Capture start sends.
        // It deliberately does not touch a running session's camera.
        private void commitCameraPresetSelection_(ColorCameraPresetMode mode)
        {
            if (_isUpdatingCameraPresets)
            {
                return;
            }

            if (cameraPresetCombo_(mode).SelectedItem is not string name)
            {
                return;
            }

            _scanTestModel.ModePresets.Select(mode, name);
            refreshCameraPresetControls_();
            reportCameraPresetIssues_();

            // The selected preset carries its own timing and sequence, so the inline Sync row
            // has to follow it - otherwise it keeps showing the previous preset's numbers.
            reflectScanTiming_();
            updateAlignControls_();
        }

        // Rebinds the Capture role to another image mode: the Capture combo, the Capture
        // button, Settings and the Sync block all follow the mode's own preset. A mode never
        // used before gets its seed preset (the store's rule). Refused mid-capture because the
        // mode's trajectory is installed into the Capture slot the running one-call uses.
        private void commitCaptureImageMode_()
        {
            if (_isUpdatingCameraPresets
                || myCbCaptureImageMode.SelectedItem is not LsoImageMode imageMode
                || imageMode == _scanTestModel.ModePresets.CaptureImageMode)
            {
                return;
            }

            if (LsoCamera.IsCapturing()
                || (_scanTestModel.ModePresets.HasUnsavedChanges(ColorCameraPresetMode.Capture)
                    && !MsgBoxUtil.ShowQuestion($"'{_scanTestModel.ModePresets.Capture.Name}' has changes "
                        + $"that are not saved. Discard them and switch to {imageMode}?")))
            {
                refreshCameraPresetControls_();
                return;
            }

            _scanTestModel.ModePresets.SelectCaptureImageMode(imageMode);
            if (!installTrajectoryFile_(_scanTestModel.ModePresets.Capture.Scan,
                    LsoModePreset.ScanPatternId(ColorCameraPresetMode.Capture), out string trajectoryIssue, out _))
            {
                MsgBoxUtil.ShowWarning($"{imageMode} Capture galvo trajectory: {trajectoryIssue}");
            }

            refreshCameraPresetControls_();
            reportCameraPresetIssues_();
            reflectScanTiming_();
            updateAlignControls_();
        }

        private void openModeSettings_()
        {
            if (LsoCamera.IsCapturing())
            {
                return;
            }

            var window = new LsoModeSettingWindow(this, _scanTestModel) { Owner = this };
            window.ShowDialog();
            refreshCameraPresetControls_();
            reportCameraPresetIssues_();

            // The dialog edits the same preset objects the inline Sync row shows.
            reflectScanTiming_();
            updateAlignControls_();
        }

        private void saveCameraPreset_(ColorCameraPresetMode mode)
        {
            _scanTestModel.ModePresets.Save(mode);
            refreshCameraPresetControls_();
            reportCameraPresetIssues_();
        }

        // "Save As" uses whatever name is typed in that mode's combo, so adding a preset is
        // type-a-name + click. An existing name is overwritten only after a confirmation.
        private void saveCameraPresetAs_(ColorCameraPresetMode mode)
        {
            string name = (cameraPresetCombo_(mode).Text ?? string.Empty).Trim();
            if (!LsoModePresetStore.IsValidName(name))
            {
                MsgBoxUtil.ShowWarning("Type a preset name (a valid file name) in the combo box first.");
                refreshCameraPresetControls_();
                return;
            }

            if (_scanTestModel.ModePresets.Exists(name)
                && !MsgBoxUtil.ShowQuestion($"Preset '{name}' already exists. Overwrite it?"))
            {
                refreshCameraPresetControls_();
                return;
            }

            _scanTestModel.ModePresets.SaveAs(mode, name);
            refreshCameraPresetControls_();
            reportCameraPresetIssues_();
        }

        // Every fallback the store had to make is shown, once, instead of leaving the
        // operator with a preset that silently became something else.
        // Anything the startup camera write could not install. Collected there and shown
        // here, with the preset fallbacks, so the one message the operator gets at window
        // open covers both the file and the device.
        private readonly List<string> _startupCameraIssues = new List<string>();

        private void reportCameraPresetIssues_()
        {
            var lines = new List<string>(_scanTestModel.ModePresets.DrainIssues());
            if (_startupCameraIssues.Count > 0)
            {
                lines.AddRange(_startupCameraIssues);
                _startupCameraIssues.Clear();
            }

            if (lines.Count == 0)
            {
                return;
            }

            MsgBoxUtil.ShowWarning("Camera presets:" + Environment.NewLine + Environment.NewLine
                + string.Join(Environment.NewLine, lines));
        }

        #endregion Camera Preset

        #region Scan Setting

        // When the Capture slot starts under Normal (software) trigger, derive the camera's
        // AcquisitionMode / AcquisitionFrameCount from the scan profile (AcqFrame x SubFrame)
        // at Apply. Exposure is NOT part of this any more: the camera preset's exposure is
        // the authority and the scan profile only mirrors it (DevKit rule).
        internal bool DeriveAcquisitionFromScan { get; set; } = true;

        internal bool ApplyScannerControlParam(int patternId) => applyScannerControlParam_(patternId);

        // Writes one mode preset to the hardware: camera (the 14 structural fields AND the
        // A-1 extension), illumination and the scanner slot. Each layer is checked on its
        // own, and every failure is named - the caller saves the preset file only on a clean
        // Success, so a failed Apply leaves the previously saved file untouched.
        internal sealed class PresetApplyReport
        {
            public bool Rejected { get; set; }
            public bool CameraApplied { get; set; }
            public bool LightApplied { get; set; }
            public bool ScanApplied { get; set; }
            public bool MotorApplied { get; set; }
            // The aiming preview or the color live was left stopped on purpose - the reason
            // is in Warnings. Not a failure: the hardware took the settings, the session
            // just cannot run against them.
            public bool PreviewLeftStopped { get; set; }
            public bool LiveLeftStopped { get; set; }
            // The preset is valid to store and was written to the hardware, but Preview or
            // Capture will refuse to START with it. Tuning is allowed to produce such a
            // preset, so this does NOT fail the apply and does not block saving it.
            public bool StartBlocked { get; set; }

            // What the restart needs, carried here because the restart is no longer part of
            // the apply: the caller refreshes its UI while the camera is still stopped and
            // then asks for the session back. The panel's refresh re-queries the GenICam
            // node map, and doing that against a streaming, freshly armed camera fights the
            // live worker for the node map and the USB control channel - which is what hung
            // the UI thread.
            internal bool WasPreviewing { get; set; }
            internal bool WasLive { get; set; }
            internal LsoColorCameraExtendedParam CameraExt { get; set; }
            internal bool RestartDone { get; set; }

            public List<string> Failures { get; } = new List<string>();

            // Things the operator must see but which did not stop anything: a device that
            // quantised a value, a node it does not implement, a session left stopped.
            public List<string> Warnings { get; } = new List<string>();

            public bool Success => !Rejected && CameraApplied && LightApplied && ScanApplied
                && MotorApplied;

            // The camera and the scanner slot took the values - what the preset file and a
            // restarted session need. A lamp or a motor that refused is reported in Failures,
            // but does not keep a verified camera/galvo tuning off disk or the session stopped.
            public bool CanSave => !Rejected && CameraApplied && ScanApplied;

            public string Describe()
            {
                var lines = new List<string>(Failures);
                if (Warnings.Count > 0)
                {
                    if (lines.Count > 0)
                    {
                        lines.Add(string.Empty);
                    }
                    lines.Add("Notes:");
                    lines.AddRange(Warnings.ConvertAll(w => "  " + w));
                }
                return string.Join(Environment.NewLine, lines);
            }
        }

        // This screen tunes the sensor, so a running aiming preview or color live is stopped,
        // reprogrammed and restarted instead of being refused - the same stop/apply/restart
        // the DevKit camera config does. A capture one-call is never interrupted.
        //
        // One camera cannot hold two modes' settings at once, so applying the Capture preset
        // while the (Preview-driven) aiming view is running leaves the preview STOPPED rather
        // than restarting it on top of the settings just written: restarting would reinstall
        // the Preview preset and quietly undo the Apply the operator just asked for. Starting
        // Preview again explicitly reinstalls the Preview preset, which is where that belongs.
        internal PresetApplyReport ApplyPresetToBoard(ColorCameraPresetMode mode)
        {
            var report = new PresetApplyReport();

            if (LsoCamera.IsCapturing())
            {
                report.Rejected = true;
                report.Failures.Add("A capture is in progress - nothing was applied.");
                return report;
            }

            LsoModePreset preset = _scanTestModel.ModePresets.Active(mode);

            // The galvo exposure sync used to run AFTER the checked camera apply, writing
            // exposure / acquisition mode / frame count straight to the camera with no
            // read-back and mutating the preset behind the report. It is folded into the
            // preset here instead, so those values go out through the SAME checked apply and
            // the report describes the camera that is actually running.
            applyExposureSyncToPreset_(mode, report);

            // A stated camera configuration that the board wiring cannot drive is reported
            // BEFORE anything is written, with the conflicting field named. It does NOT
            // block the write or the save: tuning is allowed to produce a preset that the
            // instrument cannot currently start, and the operator is told exactly that.
            LsoColorCameraExtendedParam cameraExt = preset.Camera.ToExtendedParam();
            CameraStartContract contract = LsoCamera.ValidateStartContract(ref cameraExt,
                startsHardwareTriggered_(mode));
            if (contract != CameraStartContract.Ok)
            {
                report.StartBlocked = true;
                report.Warnings.Add($"{mode} cannot START with this camera configuration: "
                    + LsoCamera.DescribeStartContract(contract)
                    + ". The values were still written to the camera and the preset can be saved.");
            }

            bool wasPreviewing = IsRetinaPreviewing_();
            bool wasLive = IsColorCameraLive();

            if (wasPreviewing)
            {
                StopRetinaPreview_();
            }
            else if (wasLive)
            {
                PauseColorCameraLive();
            }

            // Camera: the whole contract in one checked apply. True only when the structural
            // read-back matched AND every stated A-1 field was written and read back equal
            // (or was quantised by the device, which is reported as a note, not a failure).
            LsoColorCameraSettingParam cameraParam = preset.Camera.ToSettingParam(currentCameraParam_());
            report.CameraApplied = LsoCamera.SetFullCameraParameters(ref cameraParam, ref cameraExt,
                out LsoColorCameraApplyResult applyResult);

            collectCameraApplyRows_(applyResult, report);
            adoptDeviceGain_(preset);
            if (!report.CameraApplied && report.Failures.Count == 0)
            {
                report.Failures.Add("Camera: the apply reported a failure with no field detail "
                    + "(is the camera connected?).");
            }

            // Illumination. Previously written without looking at the answer; a light that
            // refuses the write now fails the Apply instead of being reported as success.
            LightType light = preset.Light.Led;
            report.LightApplied = true;
            if (preset.Light.Intensity > 0
                && !DeviceLights.SetLightIntensity(light, preset.Light.Intensity))
            {
                report.LightApplied = false;
                report.Failures.Add($"Light: intensity {preset.Light.Intensity} was not accepted by {light}.");
            }
            if (!DeviceLights.SetLightMode(light, (LightMode)preset.Light.Mode))
            {
                report.LightApplied = false;
                report.Failures.Add($"Light: mode {(LightMode)preset.Light.Mode} was not accepted by {light}.");
            }
            refreshLightControls_();

            // syncCamera: false - the exposure sync already went out with the checked apply
            // above. Letting it write the camera again here is what used to invalidate the
            // report a line after it was produced.
            report.ScanApplied = applyScannerControlParam_(LsoModePreset.ScanPatternId(mode), syncCamera: false);
            if (report.ScanApplied && _lastTrajectoryNote.Length > 0)
            {
                report.Warnings.Add("Galvo: " + _lastTrajectoryNote);
            }
            if (!report.ScanApplied)
            {
                report.Failures.Add(_lastTrajectoryIssue.Length > 0
                    ? "Galvo: the scan profile was not written - " + _lastTrajectoryIssue
                    : "Galvo: the scan profile was not written. "
                        + "Pattern Size must be non-zero - press Load Board to read the current profile first.");
            }

            // Motors last: the optical path a mode images through is independent of the board
            // writes above, and the move blocks for seconds, so nothing else waits on it.
            // This screen is the sensor tuning tool and already blocks on device operations.
            report.MotorApplied = LsoModeMotorApply.Apply(preset.Motor, out string motorFailure);
            if (!report.MotorApplied)
            {
                report.Failures.Add("Motor: " + motorFailure);
            }

            // The session is deliberately left stopped here. RestartSessionAfterApply puts
            // it back once the caller has finished touching the camera from the UI thread.
            report.WasPreviewing = wasPreviewing;
            report.WasLive = wasLive;
            report.CameraExt = cameraExt;
            return report;
        }

        // Second half of Apply: start the interrupted session again. Idempotent, so a caller
        // that asks twice cannot open two sessions, and a caller that forgets leaves the
        // instrument stopped rather than streaming against an unrefreshed screen.
        internal void RestartSessionAfterApply(ColorCameraPresetMode mode, PresetApplyReport report)
        {
            if (report.RestartDone)
            {
                return;
            }
            report.RestartDone = true;

            LsoColorCameraExtendedParam cameraExt = report.CameraExt;
            restartAfterApply_(mode, report, report.WasPreviewing, report.WasLive, ref cameraExt);
        }

        // Puts back the session the apply interrupted - but only when there is something
        // safe to put it back into. A restart is itself a device operation, so its outcome
        // is part of the verdict instead of being assumed.
        private void restartAfterApply_(ColorCameraPresetMode mode, PresetApplyReport report,
            bool wasPreviewing, bool wasLive, ref LsoColorCameraExtendedParam cameraExt)
        {
            if (!wasPreviewing && !wasLive)
            {
                return;
            }

            // A half-written camera must not be handed straight back to a running session:
            // the operator would be looking at frames from a configuration nobody verified.
            if (!report.CanSave)
            {
                report.PreviewLeftStopped = wasPreviewing;
                report.LiveLeftStopped = wasLive;
                report.Warnings.Add("The imaging session was left stopped because the apply did not "
                    + "complete. Fix the reported fields and start it again.");
                return;
            }

            if (wasPreviewing)
            {
                // One camera cannot hold two modes' settings at once. Restarting the aiming
                // preview after a Capture apply would reinstall the Preview preset and
                // quietly undo what was just written.
                if (mode != ColorCameraPresetMode.Preview)
                {
                    report.PreviewLeftStopped = true;
                    report.Warnings.Add("The aiming preview was left stopped: one camera cannot hold the "
                        + "Preview and Capture settings at the same time. Press Preview again to run it "
                        + "with the Preview preset.");
                    return;
                }

                StartRetinaPreview_();
                if (!IsRetinaPreviewing_())
                {
                    report.PreviewLeftStopped = true;
                    report.Warnings.Add("The aiming preview did not restart after the apply: "
                        + LsoCamera.GetLastCaptureError());
                }
                return;
            }

            // Color live is free-running, so starting it writes TriggerMode Off. Against a
            // preset that states the trigger On that is a silent overwrite of the value this
            // apply just verified - so the session is left stopped and said so instead.
            if (LsoCamera.ValidateStartContract(ref cameraExt, false) != CameraStartContract.Ok)
            {
                report.LiveLeftStopped = true;
                report.Warnings.Add("Color live was left stopped: it runs free-running, and starting it "
                    + "would overwrite the trigger configuration this preset states. Use Preview or a "
                    + "hardware-triggered Capture instead.");
                return;
            }

            StartColorCameraLive();
            if (!IsColorCameraLive())
            {
                report.LiveLeftStopped = true;
                report.Warnings.Add("Color live did not restart after the apply.");
            }
        }

        // Folds the galvo exposure sync into the preset BEFORE the checked camera apply, so
        // the values it derives are verified with everything else instead of being written
        // afterwards through an unchecked path.
        // Precedence: the CAMERA preset owns exposure and the scan profile mirrors it, for
        // both modes (the DevKit rule - its scan form only displays the camera config's
        // exposure). Under Normal trigger on the Capture slot the scan profile additionally
        // owns acquisition mode/count when DeriveAcquisitionFromScan is on; HW Trigger keeps
        // the preset's values and says nothing, because nothing was replaced.
        private void applyExposureSyncToPreset_(ColorCameraPresetMode mode, PresetApplyReport report)
        {
            LsoModePreset preset = _scanTestModel.ModePresets.Active(mode);
            mirrorCameraExposureIntoScan_(preset);

            int patternId = LsoModePreset.ScanPatternId(mode);
            if (!DeriveAcquisitionFromScan
                || patternId != LsoScanCapturePreset.PatternId
                || startsHardwareTriggered_(mode))
            {
                return;
            }

            uint frameCount = calcAcquisitionFrameCount_(patternId);
            if (frameCount == 0)
            {
                return;
            }

            ColorCameraPreset camera = preset.Camera;
            uint previousMode = camera.AcquisitionMode;
            uint previousCount = camera.AcquisitionFrameCount;
            camera.AcquisitionFrameCount = frameCount;
            camera.AcquisitionMode = frameCount == 1 ? 1u : 2u;
            _scanTestModel.ColorCamera.ApplySettingParam(camera.ToSettingParam());

            if (previousMode != camera.AcquisitionMode || previousCount != camera.AcquisitionFrameCount)
            {
                report.Warnings.Add($"Normal trigger: the scan profile set the camera acquisition mode/count "
                    + $"to {camera.AcquisitionMode}/{frameCount} (AcqFrame x SubFrame); the preset had "
                    + $"{previousMode}/{previousCount}.");
            }
        }

        // Scan.ExposureTimeUs is a mirror of Camera.ExposureTime. Copy it at every point
        // the scan profile is about to leave for the board, so the two cannot drift.
        private static void mirrorCameraExposureIntoScan_(LsoModePreset preset)
        {
            if (preset.Camera.ExposureTime > 0)
            {
                preset.Scan.ExposureTimeUs = (int)preset.Camera.ExposureTime;
            }
        }

        // Whether starting this mode drives the camera from the board trigger. Both modes do:
        // Preview always has, and Capture is hardware-triggered now that the selector is gone.
        private static bool startsHardwareTriggered_(ColorCameraPresetMode mode)
        {
            return true;
        }

        // One line per field that did not end up holding exactly the requested value, with
        // the requested and the actual side by side - "it failed" is not an answer an
        // operator can act on.
        //
        // Adjusted rows are notes, not failures: the write succeeded and the device holds
        // the nearest value it can, which is a configuration it can run. Everything else -
        // a node this camera does not implement, one it refused, one that read back
        // different - is a failure, because the operator explicitly asked for that value.
        // An explicitly requested unsupported value is never reported as success.
        private static void collectCameraApplyRows_(LsoColorCameraApplyResult result, PresetApplyReport report)
        {
            if (result.fields == null)
            {
                return;
            }

            int count = Math.Min(result.fieldCount, result.fields.Length);
            for (int i = 0; i < count; ++i)
            {
                LsoColorCameraFieldResult field = result.fields[i];
                var status = (ColorCameraFieldStatus)field.status;
                if (status == ColorCameraFieldStatus.Applied || status == ColorCameraFieldStatus.NotRequested)
                {
                    continue;
                }

                string line = $"{field.node}: {status} (requested '{field.requested}', actual '{field.actual}')";
                if (status == ColorCameraFieldStatus.Adjusted)
                {
                    report.Warnings.Add("Camera " + line
                        + " - the device does not have the requested value and used the nearest one it has.");
                }
                else
                {
                    report.Failures.Add("Camera " + line);
                }
            }
        }

        // The camera quantises Gain to its own grid - a typed 27.04 dB is held as 27.045664 -
        // and GenICam does not publish that grid, because the Gain node reports no increment.
        // So the preset adopts what the device actually holds after the apply: what gets saved
        // is then always a gain this camera can reproduce, and the next apply compares the
        // device against a value that exists instead of against a typed approximation.
        // No camera, or a node this model does not have, leaves the preset untouched.
        private static void adoptDeviceGain_(LsoModePreset preset)
        {
            if (LsoCamera.GetNodeValue("Gain", out double actual) && actual >= 0.0)
            {
                preset.Camera.Gain = (float)actual;
            }
        }

        internal int PreviewBoardExposureUs() => previewBoardExposureUs_();

        internal static string ScannerPatternName(int patternId) => scannerPatternName_(patternId);

        private void initScannerControls_()
        {
            for (int i = 0; i < _scanTestModel.ScanProfileCount; i++)
            {
                applyScannerControlParam_(i);
            }
        }

        internal static string scannerPatternName_(int patternId)
        {
            return patternId switch
            {
                LsoScanPreviewPreset.PatternId => $"{patternId}: Preview",
                LsoScanCapturePreset.PatternId => $"{patternId}: Capture",
                _ => $"{patternId}: (reserved)",
            };
        }

        // Board exposure for the preview profile follows the camera (see
        // LsoScanPreviewPreset.ApplyTo). While the aiming preview is running the camera IS
        // holding the preview exposure, so its read-back is the exact value the board is
        // being driven with; otherwise the camera still holds the capture preset, and the
        // value the preview will install is the configured preview exposure - reading the
        // camera there would show the capture exposure instead.
        // Either way this is only what the panel displays: startLsoFundusPreview overwrites
        // the uploaded profile with the camera's real read-back after applying the preset.
        private int previewBoardExposureUs_()
        {
            if (IsRetinaPreviewing_())
            {
                LsoCamera.GetCameraParameters(out LsoColorCameraSettingParam cameraParam);
                if (cameraParam.exposureTime > 0)
                {
                    return (int)cameraParam.exposureTime;
                }
            }

            return (int)_scanTestModel.ModePresets.Preview.Camera.ExposureTime;
        }

        // syncCamera: whether this call may also push the derived acquisition mode/count at
        // the camera. ApplyPresetToBoard passes false because it has already folded them
        // into its single checked apply; the other callers (window open, the Scan Setting
        // screen) keep the original behaviour. Exposure is never pushed from here: the camera
        // preset owns it and the scan profile is refreshed from it before the upload.
        private bool applyScannerControlParam_(int nPatternId, bool syncCamera = true)
        {
            LsoScanProfileModel profile = _scanTestModel.GetScanProfile(nPatternId);
            _lastTrajectoryIssue = string.Empty;
            _lastTrajectoryNote = string.Empty;

            // A zero pattern size is not a scan - the native side rejects it in
            // generateGalvanoPositions() but still stores the (zeroed) trajectory. Refuse
            // here instead, so selecting an empty reserved slot cannot wipe it on the board.
            if (profile.GalvoPatternSize == 0)
            {
                return false;
            }

            ColorCameraPresetMode? mode = nPatternId switch
            {
                LsoScanPreviewPreset.PatternId => ColorCameraPresetMode.Preview,
                LsoScanCapturePreset.PatternId => ColorCameraPresetMode.Capture,
                _ => null,
            };
            if (mode.HasValue)
            {
                mirrorCameraExposureIntoScan_(_scanTestModel.ModePresets.Active(mode.Value));
            }

            if (syncCamera
                && nPatternId == LsoScanCapturePreset.PatternId
                && DeriveAcquisitionFromScan
                && !startsHardwareTriggered_(ColorCameraPresetMode.Capture))
            {
                LsoCamera.GetCameraParameters(out LsoColorCameraSettingParam tempCameraParam);
                tempCameraParam.acquisitionFrameCount = calcAcquisitionFrameCount_(nPatternId);
                tempCameraParam.acquisitionMode = tempCameraParam.acquisitionFrameCount == 1 ? 1u : 2u;

                LsoCamera.SetCameraParameters(ref tempCameraParam);
                _scanTestModel.ColorCamera.ApplySettingParam(tempCameraParam);

                // Keep the Capture preset in step: the capture one-call sends the preset,
                // so leaving it behind here would undo the derivation on the next Capture.
                // The file is written by Apply (myBtApply_Click), like the INI.
                _scanTestModel.ModePresets.Capture.Camera.ApplySettingParam(tempCameraParam);
            }

            if (!installTrajectoryFile_(profile, nPatternId, out _lastTrajectoryIssue, out _lastTrajectoryNote))
            {
                return false;
            }

            LsoScannerControlParam param = profile.ToControlParam();
            return LsoScanner.SubmitLsoScannerControlParam(nPatternId, param);
        }

        // Why the last applyScannerControlParam_ refused, when the CSV was the reason - and,
        // when it did not refuse, what it had to do to the table (resampling).
        private string _lastTrajectoryIssue = string.Empty;
        private string _lastTrajectoryNote = string.Empty;

        // Loads the preset's CSV (if any) into the native per-slot override, or clears the
        // override when the preset has none - the same shared call the Agent makes before its
        // one-calls, so both processes sweep the same table for the same preset.
        private static bool installTrajectoryFile_(LsoScanProfileModel profile, int nPatternId,
            out string issue, out string note)
        {
            if (!LsoModeTrajectory.TryLoad(profile, out short[]? table, out issue, out note))
            {
                return false;
            }
            return LsoModeTrajectory.Install(nPatternId, table, out issue);
        }

        private uint calcAcquisitionFrameCount_(int nPatternId)
        {
            LsoScanProfileModel profile = _scanTestModel.GetScanProfile(nPatternId);

            uint nAcqFrameCount = profile.AcqFrameSize;
            uint nSubFrameCount = profile.SubFrameSize;

            if (nAcqFrameCount > 0 && nSubFrameCount > 0)
            {
                return nAcqFrameCount * nSubFrameCount;
            }

            return 0;
        }

        #endregion Scan Setting

        #region Galvano Move

        private void moveGalvanoPositionY_(int pos)
        {
            setGalvanoYPosition_(pos);
            Mouse.OverrideCursor = Cursors.Wait;
            try
            {
                if (!LsoScanner.MoveLsoScannerYposition(pos))
                {
                    MessageBox.Show("Move galvano position Y failed!");
                }
            }
            finally
            {
                Mouse.OverrideCursor = null;
            }
        }

        #endregion Galvano Move

        #region Internal Fixation

        // The LCD grid centre, for both eyes: where the window starts and where Fundus / Macular
        // go. Only Disc still follows the per-eye preset of the system configuration.
        private const int FixationCenterRow = 160;
        private const int FixationCenterCol = 120;

        private void initFixation_()
        {
            mySliderFixationRow.Minimum = FIXATION_ROW_MIN;
            mySliderFixationRow.Maximum = FIXATION_ROW_MAX;
            mySliderFixationCol.Minimum = FIXATION_COL_MIN;
            mySliderFixationCol.Maximum = FIXATION_COL_MAX;

            setCenterInternalFixation_();
        }

        private void setCenterInternalFixation_()
        {
            sendFixation_(FixationCenterRow, FixationCenterCol, "center");
            getCurrentInternalFixation_();
        }

        private void getCurrentInternalFixation_()
        {
            if (Fixation.GetCurrentInternalFixation(out int row, out int col))
            {
                syncFixationUi_(row, col);
            }
        }

        private void setCurrentInternalFixation_()
        {
            int row = (int)mySliderFixationRow.Value;
            int col = (int)mySliderFixationCol.Value;
            sendFixation_(row, col, "slider");
            getCurrentInternalFixation_();
        }

        private void setPresetInternalFixation_(FixationTarget target)
        {
            EyeSide side = myRbSideOD.IsChecked == true ? EyeSide.OD : EyeSide.OS;
            sendFixationPreset_(side, target);
        }

        #endregion Internal Fixation

        #region LSO Focus Motor

        private void initLsoFocusMotor_()
        {
            DeviceMotors.FetchStepMotorStatus(MotorType.LsoFocus, out _lsoFocusMotorStatus);

            mySliderLsoFocus.Minimum = _lsoFocusMotorStatus.rangeMin;
            mySliderLsoFocus.Maximum = _lsoFocusMotorStatus.rangeMax;
            mySliderLsoFocus.TickFrequency = 100;

            myLbLsoFocusMin.Content = _lsoFocusMotorStatus.rangeMin.ToString();
            myLbLsoFocusMax.Content = _lsoFocusMotorStatus.rangeMax.ToString();

            DeviceMotors.ConnectStepMotorPositionChanged(MotorType.LsoFocus, _onLsoFocusPositionChanged);

            DeviceMotors.MoveStepMotorPositionAsync(
                MotorType.LsoFocus, mapLsoFocusValueToPosition_(0.0));
        }

        private void releaseLsoFocusMotor_()
        {
            DeviceMotors.ReleaseStepMotorPositionChanged(MotorType.LsoFocus);
        }

        private void OnLsoFocusPositionChanged(int pos, float value)
        {
            Dispatcher.BeginInvoke(() =>
            {
                myTbLsoFocusPos.Text = pos.ToString();
                myTbLsoFocusValue.Text = value.ToString("N1");

                if (pos != mySliderLsoFocus.Value)
                {
                    mySliderLsoFocus.Value = pos;
                    _isLsoFocusPositionChanged = true;
                }
            }, DispatcherPriority.Normal);
        }

        #endregion LSO Focus Motor

        #region Return Mirror

        private void initRetMirrorMotor_()
        {
            DeviceMotors.FetchStepMotorStatus(MotorType.RetMirror, out _retMirrorMotorStatus);

            // Min/Max/Value 설정이 ValueChanged를 올려도 모터는 그대로 둔다. (Filter와 같음)
            _isRetMirrorSliderDragging = true;
            mySliderRetMirror.Minimum = _retMirrorMotorStatus.rangeMin;
            mySliderRetMirror.Maximum = _retMirrorMotorStatus.rangeMax;
            mySliderRetMirror.TickFrequency = 10;
            myTbRetMirrorPos.Text = _retMirrorMotorStatus.currPos.ToString();
            mySliderRetMirror.Value = _retMirrorMotorStatus.currPos;
            _isRetMirrorSliderDragging = false;

            DeviceMotors.ConnectStepMotorPositionChanged(MotorType.RetMirror, _onRetMirrorPositionChanged);
        }

        private void releaseRetMirrorMotor_()
        {
            DeviceMotors.ReleaseStepMotorPositionChanged(MotorType.RetMirror);
        }

        private void OnRetMirrorPositionChanged(int pos, float value)
        {
            Dispatcher.BeginInvoke(() =>
            {
                myTbRetMirrorPos.Text = pos.ToString();

                if (pos != mySliderRetMirror.Value)
                {
                    mySliderRetMirror.Value = pos;
                    _isRetMirrorPositionChanged = true;
                }
            }, DispatcherPriority.Normal);
        }

        #endregion Return Mirror

        #region LSO Filter Motor

        private void initLsoFilterMotor_()
        {
            DeviceMotors.FetchStepMotorStatus(MotorType.LsoFilter, out _lsoFilterMotorStatus);

            myTbLsoFilterPos.Text = _lsoFilterMotorStatus.currPos.ToString();

            DeviceMotors.ConnectStepMotorPositionChanged(MotorType.LsoFilter, _onLsoFilterPositionChanged);

            // 창을 열 때 필터 휠을 움직이지 않는다. (현재 위치 표시만)
        }

        private void releaseLsoFilterMotor_()
        {
            DeviceMotors.ReleaseStepMotorPositionChanged(MotorType.LsoFilter);
        }

        private void OnLsoFilterPositionChanged(int pos, float value)
        {
            Dispatcher.BeginInvoke(() =>
            {
                myTbLsoFilterPos.Text = pos.ToString();
            }, DispatcherPriority.Normal);
        }

        #endregion LSO Filter Motor

        #region Callbacks

        // Color Live 
        private void OnColorCameraFrameCaptured(IntPtr data, int width, int height, int frameCount, int nFlipMode, int nPixelFormat, int nBytesPerPixel)
            => handleColorCameraFrame_(data, width, height, frameCount, nFlipMode, nPixelFormat, nBytesPerPixel, false);

        private void OnIrAimingFrameCaptured(IntPtr data, int width, int height, int frameCount, int nFlipMode, int nPixelFormat, int nBytesPerPixel)
            => handleColorCameraFrame_(data, width, height, frameCount, nFlipMode, nPixelFormat, nBytesPerPixel, true);

        private void handleColorCameraFrame_(IntPtr data, int width, int height, int frameCount,
            int nFlipMode, int nPixelFormat, int nBytesPerPixel, bool aiming)
        {
            int ticket = aiming ? debugPreviewTicket_(DebugIrSlot) : 0;
            // 이전 프레임이 아직 UI에서 처리 중이면 이번 프레임은 버려서 Dispatcher 큐 적체를 방지한다.
            if (_isColorLiveFramePending)
            {
                return;
            }

            int totalBytes = width * height * nBytesPerPixel;

            byte[] frameData = new byte[totalBytes];
            Marshal.Copy(data, frameData, 0, totalBytes);
            retainDebugPreview_(DebugIrSlot, ticket, frameData, width, height, nBytesPerPixel,
                nPixelFormat, nFlipMode, frameCount);
            rememberAlignFrame_(frameData, width, height, nBytesPerPixel, nPixelFormat);

            int channel = 1;

            _isColorLiveFramePending = true;

            // Update GUI preview control asynchronously.
            Dispatcher.BeginInvoke(() =>
            {
                try
                {
                    myColorPreview.UpdateFramerate();
                    myColorPreview.CallbackLsoScanFrameImage(frameData, width, height, channel, nFlipMode, nPixelFormat, nBytesPerPixel);
                }
                finally
                {
                    _isColorLiveFramePending = false;
                }
            }, DispatcherPriority.Background);
            return;
        }

        // Flat of the capture in progress (null = not corrected). Set before the one-call starts,
        // read on the native capture thread.
        private volatile LsoFlatField? _captureFlatField;
        private volatile LsoReflectedLightCorrection? _captureReflectedLight;
        private volatile LsoCaptureRecord? _captureRecord;
        private volatile string? _reflectedLightSkipped;

        // The running Gray-mode capture's frames: copied on the native thread, averaged on a
        // worker once the capture completes (the registration FFTs belong on neither thread).
        private readonly object _processingLock = new object();
        private LsoFundusModeCapture? _processingCapture;
        private List<byte[]>? _processingFrames;
        private int _processingWidth;
        private int _processingHeight;
        private int _processingBytesPerPixel;
        private int _processingMaxValue = 65535;

        // The accumulator returns sensor units: 12-bit frames stay 0..4095, while 16-bit and
        // the x257-scaled 8-bit path reach 65535.
        private static int MaxDepthForFormat(int nPixelFormat)
        {
            return nPixelFormat == (int)ColorPixelFormat.BayerRG12Packed ? 4095 : 65535;
        }

        // Color Capture
        private void OnColorCameraCaptureFrameCaptured(IntPtr data, int width, int height, int frameCount, int totalFrameCount, int nFlipMode, int nPixelFormat, int nBytesPerPixel)
        {
            int totalBytes = width * height * nBytesPerPixel;
            byte[] frameData = new byte[totalBytes];
            Marshal.Copy(data, frameData, 0, totalBytes);

            var sink = _reflectedLightCalSink;
            if (sink != null)
            {
                sink.Offer(frameData, width, height, nBytesPerPixel, nFlipMode);
                return;
            }

            // On the raw Bayer copy, so the review, the stitch and every save see the same
            // corrected frame. The copy from before the corrections is kept whenever one really ran:
            // the review saves it as _uncorrected16.tiff, and the post-processing review switches
            // the reflected-light removal on it instead of subtracting twice.
            var refl = _captureReflectedLight;
            LsoFlatField? flat = _captureFlatField;
            byte[]? uncorrected = refl != null || flat != null ? (byte[])frameData.Clone() : null;
            var debugCapture = System.Threading.Volatile.Read(ref _manualDebugCapture);
            int debugOrdinal = debugCapture == null ? 0 : offerDebugFundusFrame_(debugCapture, uncorrected ?? frameData,
                width, height, nBytesPerPixel, nPixelFormat, nFlipMode, frameCount, needsCopy: uncorrected == null);
            int bitDepth = nPixelFormat == (int)ColorPixelFormat.BayerRG12Packed ? 12 : 16;
            bool reflApplied = false;
            string reflSkipped = string.Empty;
            if (refl != null)
            {
                string? reason = null;
                if (nFlipMode != refl.Conditions.FlipMode)
                {
                    reason = $"flip {nFlipMode} != map {refl.Conditions.FlipMode}";
                }
                else if (!refl.Apply(frameData, width, height, nBytesPerPixel))
                {
                    reason = $"{width}x{height}x{nBytesPerPixel} does not match the map {refl.Conditions.Width}x{refl.Conditions.Height}x2";
                }
                if (reason != null)
                {
                    System.Console.WriteLine($"[LSO-REFL] frame {frameCount} left uncorrected: {reason}");
                    _reflectedLightSkipped ??= reason;
                    reflSkipped = reason;
                }
                else
                {
                    reflApplied = true;
                    if (totalFrameCount == 1)
                    {
                        LsoPostProcessingWindow.RememberRawCapture(uncorrected!, width, height, bitDepth, refl);
                        System.Console.WriteLine($"[LSO-REFL] uncorrected frame kept for post processing (focus {refl.Position}, map weight {refl.Weight:0.00})");
                    }
                }
            }
            else if (totalFrameCount == 1)
            {
                LsoPostProcessingWindow.ClearRawCapture();
            }
            bool flatApplied = false;
            if (flat != null)
            {
                flatApplied = flat.Apply(frameData, width, height, nBytesPerPixel);
                if (!flatApplied)
                {
                    System.Console.WriteLine($"[LSO-FLAT] frame {frameCount} left uncorrected: {width}x{height}x{nBytesPerPixel} "
                        + $"does not match the flat {flat.Width}x{flat.Height}");
                }
            }
            if (!reflApplied && !flatApplied)
            {
                uncorrected = null;
            }
            if (debugCapture != null)
                recordDebugFrameProcessing_(debugCapture, debugOrdinal, reflApplied, reflSkipped, flatApplied);
            LsoCaptureRecord? frameRecord = _captureRecord?.ForFrame(frameCount + 1, totalFrameCount, nFlipMode, bitDepth,
                reflApplied, reflSkipped, flatApplied);

            lock (_processingLock)
            {
                if (_processingFrames != null)
                {
                    _processingFrames.Add(frameData);
                    _processingWidth = width;
                    _processingHeight = height;
                    _processingBytesPerPixel = nBytesPerPixel;
                    _processingMaxValue = MaxDepthForFormat(nPixelFormat);
                }
            }

            Dispatcher.BeginInvoke(() =>
            {
                myColorPreview.UpdateFramerate();
                LsoImageAnalysisWindow.RememberLatest(frameData, width, height, nPixelFormat, nBytesPerPixel);
                myColorPreview.Image.AttachCaptureContext(frameRecord, uncorrected);
                myColorPreview.CallbackLsoScanCaptureFrameImage(frameData, width, height, frameCount,
                    totalFrameCount, 1, nFlipMode, nPixelFormat, nBytesPerPixel);
            }, DispatcherPriority.Background);
        }

        // Capture one-call completion notice (native worker thread) - marshal before UI state.
        private void OnColorCaptureCompleted(int result, int framesAcquired)
        {
            var sink = _reflectedLightCalSink;
            if (sink != null)
            {
                sink.Stage.TrySetResult(result);
                return;
            }

            var stage = (ColorCaptureStage)result;
            var irAttempt = stage == ColorCaptureStage.Ok ? null : _irSnapshotAttempt;
            irAttempt?.Retire();
            completeManualScanDebug_(stage, framesAcquired);
            Dispatcher.BeginInvoke(new Action(async () =>
            {
                int liveGeneration = _liveCaptureGeneration;
                clearIrSnapshot_(irAttempt);
                System.Console.WriteLine($"Color capture completed: {stage}, frames={framesAcquired}");
                if (stage != ColorCaptureStage.Ok && stage != ColorCaptureStage.Cancelled)
                {
                    MessageBox.Show($"Capture failed: {stage} ({framesAcquired} frames) - {LsoCamera.GetLastCaptureError()}");
                }
                refreshLightControls_();
                _captureReflectedLight = null;
                _captureRecord = null;
                if (_reflectedLightSkipped is string reason)
                {
                    MessageBox.Show($"Reflected light was not removed from this capture: {reason}");
                    _reflectedLightSkipped = null;
                }
                await processCapturedFrames_(stage);
                postProcessAfterCapture_(stage, framesAcquired);
                if (liveGeneration == _liveCaptureGeneration)
                    continueLiveCapture_(stage);
            }), DispatcherPriority.Background);
        }

        // Gray modes only: the shared accumulator turns the collected frames into the image the
        // Agent will store, and the review shows it as the Processed view.
        private Task processCapturedFrames_(ColorCaptureStage stage)
        {
            LsoFundusModeCapture? capture;
            List<byte[]>? frames;
            int width;
            int height;
            int bytesPerPixel;
            int maxValue;
            lock (_processingLock)
            {
                capture = _processingCapture;
                frames = _processingFrames;
                width = _processingWidth;
                height = _processingHeight;
                bytesPerPixel = _processingBytesPerPixel;
                maxValue = _processingMaxValue;
                _processingCapture = null;
                _processingFrames = null;
            }

            if (capture == null || frames == null || frames.Count == 0 || stage != ColorCaptureStage.Ok)
            {
                return Task.CompletedTask;
            }

            return Task.Run(() =>
            {
                try
                {
                    using LsoModeImageAccumulator? accumulator = capture.CreateAccumulator();
                    if (accumulator == null)
                    {
                        return;
                    }

                    foreach (byte[] frame in frames)
                    {
                        accumulator.Add(frame, width, height, bytesPerPixel);
                        System.Console.WriteLine($"[LSO-MODE] {capture.Mode} frame {accumulator.Count}/{frames.Count} "
                            + $"shift=({accumulator.LastShift.X:0.00}, {accumulator.LastShift.Y:0.00})");
                    }

                    ushort[] gray = accumulator.Result(out int grayWidth, out int grayHeight);
                    string label = $"{capture.Mode} mean of {accumulator.Count}";
                    int displayMax = maxValue;
                    Dispatcher.BeginInvoke(() => myColorPreview.Image.SetProcessedImage(gray, grayWidth, grayHeight, label, displayMax));
                    System.Console.WriteLine($"[LSO-MODE] {capture.Mode} display scale 0..{displayMax}");
                }
                catch (Exception e)
                {
                    System.Console.WriteLine($"[LSO-MODE] {capture.Mode} processing failed: {e}");
                    Dispatcher.BeginInvoke(() => MessageBox.Show($"{capture.Mode} processing failed: {e.Message}"));
                }
            });
        }

        // Cornea Cameras

        private void OnCorneaCameraLeftFrameCaptured(nint data, int width, int height)
            => handleCorneaFrame_(1, corneaPreview1, data, width, height);

        private void OnCorneaCameraRightFrameCaptured(nint data, int width, int height)
            => handleCorneaFrame_(2, corneaPreview2, data, width, height);

        private void OnCorneaCameraLowerFrameCaptured(nint data, int width, int height)
            => handleCorneaFrame_(0, corneaPreview3, data, width, height);

        private void handleCorneaFrame_(int slot, WsoToolkit.controls.CorneaCameraPreview preview,
            nint data, int width, int height)
        {
            int ticket = debugPreviewTicket_(slot);
            if (data == 0 || width <= 0 || height <= 0 || (long)width * height > int.MaxValue) return;
            preview.MarkFrameCaptured();
            if (System.Threading.Interlocked.Exchange(ref _corneaPending[slot], 1) != 0) return;
            try
            {
                var pixels = new byte[width * height];
                Marshal.Copy(data, pixels, 0, pixels.Length);
                retainDebugPreview_(slot, ticket, pixels, width, height, 1, (int)ColorPixelFormat.Mono8, 0,
                    ticket == 0 ? 0 : System.Threading.Interlocked.Increment(ref _corneaFrameSequence[slot]));
                Dispatcher.BeginInvoke(() =>
                {
                    try { preview.CallbackCorneaCameraFrame(pixels, width, height); }
                    finally { System.Threading.Volatile.Write(ref _corneaPending[slot], 0); }
                }, DispatcherPriority.Background);
            }
            catch (Exception ex)
            {
                System.Threading.Volatile.Write(ref _corneaPending[slot], 0);
                System.Console.WriteLine($"[LSO-CORNEA] Could not deliver the frame: {ex.Message}");
            }
        }

        #endregion Callbacks
    }
}
