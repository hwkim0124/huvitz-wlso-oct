using System;
using System.Collections.Generic;
using System.Runtime.InteropServices;
using System.Windows.Controls;
using System.Windows.Input;
using System.Windows.Threading;
using WsoNativeLib;
using WsoNativeLib.Presets;
using WsoToolkit.controls;
using static WsoNativeLib.WsoDevice;
using static WsoNativeLib.WsoLsoDefs;
using static WsoNativeLib.WsoLsoScan;

namespace WsoToolkit.utils
{
    // LSO aiming preview with the Preview preset, the same one-call LsoScanTestWindow's Start Scan runs.
    internal sealed class OctLsoPreview
    {
        private readonly ColorCameraPreview _preview;
        private readonly Button _button;
        private readonly LsoScanTestModel _lsoModel = new LsoScanTestModel();
        private volatile bool _isLsoFramePending = false;

        public OctLsoPreview(ColorCameraPreview preview, Button button)
        {
            _preview = preview;
            _button = button;
        }

        public void Initialize()
        {
            var issues = new List<string>();
            string? seeded = LsoPreviewPresetSeed.Load(_lsoModel.ModePresets, LsoScanTestModel.DefaultConfigIniPath);
            if (seeded != null)
            {
                issues.Add(seeded);
            }
            issues.AddRange(_lsoModel.ModePresets.DrainIssues());
            _lsoModel.LoadConfigFromIniFile();

            _preview.Image.SetDefaultAdjustPreset(_lsoModel.ImageAdjust.ToParam());
            _preview.LiveCallback = OnLsoFrameCaptured;

            if (issues.Count > 0)
            {
                MsgBoxUtil.ShowWarning("LSO Preview preset:" + Environment.NewLine + Environment.NewLine
                    + string.Join(Environment.NewLine, issues));
            }
        }

        public void Close()
        {
            Stop();
            _preview.LiveCallback = null;
            _preview.CloseAdjustmentWindow();
        }

        public void Stop()
        {
            _preview.StopPreview();
            _button.Content = "Start Preview";
        }

        public void Toggle(bool isOctScanning = false)
        {
            if (_preview.IsPreviewing())
            {
                Stop();
                return;
            }
            if (isOctScanning)
            {
                MsgBoxUtil.ShowWarning("Stop the OCT scan before starting LSO preview.");
                return;
            }

            Start();
            _button.Content = _preview.IsPreviewing() ? "Stop Preview" : "Start Preview";
        }

        private void Start()
        {
            LsoModePreset preset = _lsoModel.ModePresets.Preview;
            if (!LsoModeTrajectory.TryLoad(preset.Scan, out short[]? table, out string issue, out _)
                || !LsoModeTrajectory.Install(LsoScanPreviewPreset.PatternId, table, out issue))
            {
                MsgBoxUtil.ShowWarning($"LSO preview was not started: {issue}");
                return;
            }

            Mouse.OverrideCursor = Cursors.Wait;
            try
            {
                if (!LsoModeMotorApply.Apply(preset.Motor, out string motorFailure))
                {
                    MsgBoxUtil.ShowWarning($"LSO preview was not started: {motorFailure}");
                    return;
                }
            }
            finally
            {
                Mouse.OverrideCursor = null;
            }

            LsoCamera.GetCameraParameters(out LsoColorCameraSettingParam cameraReadBack);
            _preview.PlayPreview(ColorPreviewMonoMode.SensorMono8,
                LsoFundusRequestFactory.BuildPreviewRequest(preset, ColorMonoPreviewMode.SensorMono8,
                    cameraReadBack, DeviceLights.GetLightIntensity(preset.Light.Led)));
        }

        private void OnLsoFrameCaptured(IntPtr data, int width, int height, int frameCount, int nFlipMode, int nPixelFormat, int nBytesPerPixel)
        {
            if (_isLsoFramePending)
            {
                return;
            }

            byte[] frameData = new byte[width * height * nBytesPerPixel];
            Marshal.Copy(data, frameData, 0, frameData.Length);
            _isLsoFramePending = true;

            _preview.Dispatcher.BeginInvoke(() =>
            {
                try
                {
                    if (_preview.IsPreviewing())
                    {
                        _preview.UpdateFramerate();
                        _preview.CallbackLsoScanFrameImage(frameData, width, height, 1, nFlipMode, nPixelFormat, nBytesPerPixel);
                    }
                }
                finally
                {
                    _isLsoFramePending = false;
                }
            }, DispatcherPriority.Background);
        }
    }
}
