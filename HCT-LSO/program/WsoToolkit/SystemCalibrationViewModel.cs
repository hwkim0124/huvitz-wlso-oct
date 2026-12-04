using System;
using System.Collections.Generic;
using System.ComponentModel;
using System.Text;
using System.Windows.Controls;
using WsoNativeLib;

namespace WsoToolkit
{
    using static utils.NumberUtil;

    public partial class SystemCalibrationWindow
    {
        WsoBoard.SystemCalibration _sysCalib = WsoBoard.SystemCalibration.Create();

        private bool FetchSystemCalibration()
        {
            return Calibration.FetchSystemCalibration(out _sysCalib, reload: true);
        }

        private bool WriteSystemCalibration()
        {
            return Calibration.ApplySystemCalibration(ref _sysCalib, write: true);
        }

        private bool UpdateSystemCalibration()
        {
            return Calibration.FetchSystemCalibration(out _sysCalib, reload: false);
        }

        private bool ApplySystemCalibration()
        {
            return Calibration.ApplySystemCalibration(ref _sysCalib, write: false);
        }

        private void CaptureDataFromControls()
        {
            _sysCalib.dispersionRetina.a2 = ToDouble(editRetinaDispComp1.Text);
            _sysCalib.dispersionRetina.a3 = ToDouble(editRetinaDispComp2.Text);
            _sysCalib.dispersionRetina.a4 = ToDouble(editRetinaDispComp3.Text);
            _sysCalib.dispersionCornea.a2 = ToDouble(editCorneaDispComp1.Text);
            _sysCalib.dispersionCornea.a3 = ToDouble(editCorneaDispComp2.Text);
            _sysCalib.dispersionCornea.a4 = ToDouble(editCorneaDispComp3.Text);

            _sysCalib.spectrometer.a0 = ToDouble(editSpectroCalib1.Text);
            _sysCalib.spectrometer.a1 = ToDouble(editSpectroCalib2.Text);
            _sysCalib.spectrometer.a2 = ToDouble(editSpectroCalib3.Text);
            _sysCalib.spectrometer.a3 = ToDouble(editSpectroCalib4.Text);

            _sysCalib.octGalvano.offsetX = ToFloat(editGalvanoOffsetX.Text);
            _sysCalib.octGalvano.offsetY = ToFloat(editGalvanoOffsetY.Text);
            _sysCalib.octGalvano.rangeX = ToFloat(editGalvanoRangeX.Text);
            _sysCalib.octGalvano.rangeY = ToFloat(editGalvanoRangeY.Text);

            _sysCalib.sldParam.pdCurrMax = ToUshort(editPdCurrentMax.Text);
            _sysCalib.sldParam.pdCurrMin = ToUshort(editPdCurrentMin.Text);
            _sysCalib.sldParam.sldCurrMax = ToUshort(editSldCurrentMax.Text);
            _sysCalib.sldParam.sldCurrMin = ToUshort(editSldCurrentMin.Text);
            _sysCalib.sldParam.refEpdMax = ToUshort(editRefEpdMax.Text);
            _sysCalib.sldParam.refEpdMin = ToUshort(editRefEpdMin.Text);
            _sysCalib.sldParam.rmonHighCode = ToUshort(editHighCode.Text);
            _sysCalib.sldParam.rmonLowCode1 = ToUshort(editLowCode1.Text);
            _sysCalib.sldParam.rmonLowCode2 = ToUshort(editLowCode2.Text);
            _sysCalib.sldParam.rmonRsiCode = ToUshort(editRsiCode.Text);

            _sysCalib.motorParam.octFocusZeroDioptPos = ToInt(editOctFocus.Text);
            _sysCalib.motorParam.lsoFocusZeroDioptPos = ToInt(editLsoFocus.Text);

            _sysCalib.motorParam.referRetinaOriginPos = ToInt(editReferPosRetina.Text);
            _sysCalib.motorParam.referCorneaOriginPos = ToInt(editReferPosCornea.Text);
            _sysCalib.motorParam.polarOriginPos = ToInt(editPolarPos.Text);
            _sysCalib.motorParam.returnMirror.inPos = ToInt(editRetMirrorInPos.Text);
            _sysCalib.motorParam.returnMirror.outPos = ToInt(editRetMirrorOutPos.Text);
            _sysCalib.motorParam.octAnteriorLens.inPos = ToInt(editAntLensInPos.Text);
            _sysCalib.motorParam.octAnteriorLens.outPos = ToInt(editAntLensOutPos.Text);

            _sysCalib.motorParam.lsoFilter.colorModePos = ToInt(editLsoColorPos.Text);
            _sysCalib.motorParam.lsoFilter.blueFafPos = ToInt(editLsoBluePos.Text);
            _sysCalib.motorParam.lsoFilter.greenFafPos = ToInt(editLsoGreenPos.Text);
            _sysCalib.motorParam.lsoFilter.icgaPos = ToInt(editLsoIcgaPos.Text);

            _sysCalib.ledParam.anteriorIrIntensity1 = ToUshort(editLedAntIr1.Text);
            _sysCalib.ledParam.anteriorIrIntensity2 = ToUshort(editLedAntIr2.Text);
            _sysCalib.ledParam.retinaIrIntensity = ToUshort(editLedRetIr.Text);
            _sysCalib.ledParam.whiteIntensity = ToUshort(editLedWhite.Text);
            _sysCalib.ledParam.blueIntensity = ToUshort(editLedBlue.Text);
            _sysCalib.ledParam.greenIntensity = ToUshort(editLedGreen.Text);

            CaptureSlitFromControls();
            return;
        }

        private void UpdateDataToControls()
        {
            editRetinaDispComp1.Text = _sysCalib.dispersionRetina.a2.ToString("F4");
            editRetinaDispComp2.Text = _sysCalib.dispersionRetina.a3.ToString("F4");
            editRetinaDispComp3.Text = _sysCalib.dispersionRetina.a4.ToString("F4");

            editCorneaDispComp1.Text = _sysCalib.dispersionCornea.a2.ToString("F4");
            editCorneaDispComp2.Text = _sysCalib.dispersionCornea.a3.ToString("F4");
            editCorneaDispComp3.Text = _sysCalib.dispersionCornea.a4.ToString("F4");

            editSpectroCalib1.Text = _sysCalib.spectrometer.a0.ToString("E6");
            editSpectroCalib2.Text = _sysCalib.spectrometer.a1.ToString("E6");
            editSpectroCalib3.Text = _sysCalib.spectrometer.a2.ToString("E6");
            editSpectroCalib4.Text = _sysCalib.spectrometer.a3.ToString("E6");

            editGalvanoOffsetX.Text = _sysCalib.octGalvano.offsetX.ToString("F2");
            editGalvanoOffsetY.Text = _sysCalib.octGalvano.offsetY.ToString("F2");
            editGalvanoRangeX.Text = _sysCalib.octGalvano.rangeX.ToString("F2");
            editGalvanoRangeY.Text = _sysCalib.octGalvano.rangeY.ToString("F2");

            editPdCurrentMax.Text = _sysCalib.sldParam.pdCurrMax.ToString();
            editPdCurrentMin.Text = _sysCalib.sldParam.pdCurrMin.ToString();
            editSldCurrentMax.Text = _sysCalib.sldParam.sldCurrMax.ToString();
            editSldCurrentMin.Text = _sysCalib.sldParam.sldCurrMin.ToString();
            editRefEpdMax.Text = _sysCalib.sldParam.refEpdMax.ToString();
            editRefEpdMin.Text = _sysCalib.sldParam.refEpdMin.ToString();
            editHighCode.Text = _sysCalib.sldParam.rmonHighCode.ToString();
            editLowCode1.Text = _sysCalib.sldParam.rmonLowCode1.ToString();
            editLowCode2.Text = _sysCalib.sldParam.rmonLowCode2.ToString();
            editRsiCode.Text = _sysCalib.sldParam.rmonRsiCode.ToString();

            editOctFocus.Text = _sysCalib.motorParam.octFocusZeroDioptPos.ToString();
            editLsoFocus.Text = _sysCalib.motorParam.lsoFocusZeroDioptPos.ToString();

            editReferPosRetina.Text = _sysCalib.motorParam.referRetinaOriginPos.ToString();
            editReferPosCornea.Text = _sysCalib.motorParam.referCorneaOriginPos.ToString();
            editPolarPos.Text = _sysCalib.motorParam.polarOriginPos.ToString();
            editRetMirrorInPos.Text = _sysCalib.motorParam.returnMirror.inPos.ToString();
            editRetMirrorOutPos.Text = _sysCalib.motorParam.returnMirror.outPos.ToString();
            editAntLensInPos.Text = _sysCalib.motorParam.octAnteriorLens.inPos.ToString();
            editAntLensOutPos.Text = _sysCalib.motorParam.octAnteriorLens.outPos.ToString();

            editLsoColorPos.Text = _sysCalib.motorParam.lsoFilter.colorModePos.ToString();
            editLsoBluePos.Text = _sysCalib.motorParam.lsoFilter.blueFafPos.ToString();
            editLsoGreenPos.Text = _sysCalib.motorParam.lsoFilter.greenFafPos.ToString();
            editLsoIcgaPos.Text = _sysCalib.motorParam.lsoFilter.icgaPos.ToString();

            editLedAntIr1.Text = _sysCalib.ledParam.anteriorIrIntensity1.ToString();
            editLedAntIr2.Text = _sysCalib.ledParam.anteriorIrIntensity2.ToString();
            editLedRetIr.Text = _sysCalib.ledParam.retinaIrIntensity.ToString();
            editLedWhite.Text = _sysCalib.ledParam.whiteIntensity.ToString();
            editLedBlue.Text = _sysCalib.ledParam.blueIntensity.ToString();
            editLedGreen.Text = _sysCalib.ledParam.greenIntensity.ToString();

            UpdateSlitToControls();
            return;
        }

        // LSO slit calibration (block 6). The controls show one profile slot and one timing mode;
        // the other slots stay in _sysCalib.
        //////////////////////////////////////////////////////////////////////////
        const byte SlitSlotAuto = 0xFF;             // SLIT_SLOT_UNASSIGNED
        const byte SlitFlagRow0Start = 0x01;        // SLIT_RO_FLAG_SHUTTER_ROW0_START
        const byte SlitFlagDigitalBinning = 0x02;   // SLIT_RO_FLAG_DIGITAL_BINNING

        static readonly string[] SlitCameraNames = { "Unknown", "BFS", "Atlas", "AR0522", "Custom" };
        static readonly string[] SlitLightNames = { "Shared", "W", "G", "B", "IR" };

        int _slitProfile = -1;      // profile slot shown, -1 until the first update
        int _slitTiming = 0;        // timing mode shown, 0: preview, 1: capture

        TextBox[] _slitCoeffEdits = Array.Empty<TextBox>();
        ComboBox[] _slitCaptureSlotCombos = Array.Empty<ComboBox>();
        List<SlitPointRow> _slitPointRows = new List<SlitPointRow>();

        private sealed class SlitPointRow : INotifyPropertyChanged
        {
            private string _sensorRow;
            private string _galvoDac;

            public SlitPointRow(int index, WsoLsoCalib.LsoSlitCalPoint point)
            {
                Index = index;
                _sensorRow = point.sensorRow.ToString();
                _galvoDac = point.galvoDac.ToString();
            }

            public int Index { get; }
            public string SensorRow { get => _sensorRow; set { _sensorRow = value; PropertyChanged?.Invoke(this, new PropertyChangedEventArgs(nameof(SensorRow))); } }
            public string GalvoDac { get => _galvoDac; set { _galvoDac = value; PropertyChanged?.Invoke(this, new PropertyChangedEventArgs(nameof(GalvoDac))); } }
            public event PropertyChangedEventHandler? PropertyChanged;
        }

        private void InitSlitControls()
        {
            _slitCoeffEdits = new[] { editSlitCoeff0, editSlitCoeff1, editSlitCoeff2, editSlitCoeff3, editSlitCoeff4, editSlitCoeff5 };
            _slitCaptureSlotCombos = new[]
            {
                comboSlitMapCapture0, comboSlitMapCapture1, comboSlitMapCapture2, comboSlitMapCapture3,
                comboSlitMapCapture4, comboSlitMapCapture5, comboSlitMapCapture6, comboSlitMapCapture7,
            };

            for (int i = 0; i < WsoLsoCalib.LSO_SLIT_CAL_PROFILES_MAX; ++i)
            {
                comboSlitProfile.Items.Add(new ComboBoxItem { Content = i.ToString() });
                AddSlitId(comboSlitActiveProfile, (byte)i, i.ToString());
            }
            comboSlitTimingMode.Items.Add("Preview");
            comboSlitTimingMode.Items.Add("Capture");
            comboSlitTimingMode.SelectedIndex = _slitTiming;

            for (int i = 0; i < SlitCameraNames.Length; ++i)
            {
                AddSlitId(comboSlitCameraType, (byte)i, SlitCameraNames[i]);
            }
            for (int i = 0; i < SlitLightNames.Length; ++i)
            {
                AddSlitId(comboSlitLightSource, (byte)i, SlitLightNames[i]);
            }
            foreach (ComboBox combo in new[] { comboSlitSelectedModel, comboSlitFitModel })
            {
                AddSlitId(combo, 0, "None");
                AddSlitId(combo, 1, "Linear");
                AddSlitId(combo, 2, "Poly 2");
                AddSlitId(combo, 3, "Poly 3");
                AddSlitId(combo, 4, "Poly 4");
                AddSlitId(combo, 5, "Poly 5");
                AddSlitId(combo, 10, "Cubic Spline");
            }
            AddSlitId(comboSlitSequence, 0, "Trig First");
            AddSlitId(comboSlitSequence, 1, "Galvo First");
            AddSlitId(comboSlitTrajectory, 0, "Linear");
            AddSlitId(comboSlitTrajectory, 1, "FOV Curve");
            AddSlitId(comboSlitTrigSource, 0, "Color Cam");
            AddSlitId(comboSlitTrigSource, 1, "IR Cam");
            AddSlitId(comboSlitAcqMode, 0, "Continuous");
            AddSlitId(comboSlitAcqMode, 1, "Fixed Frame");

            var slotCombos = new List<ComboBox>(_slitCaptureSlotCombos) { comboSlitMapPreview };
            foreach (ComboBox combo in slotCombos)
            {
                AddSlitId(combo, SlitSlotAuto, "Auto");
                for (int i = 0; i < WsoLsoCalib.LSO_SLIT_CAL_PROFILES_MAX; ++i)
                {
                    AddSlitId(combo, (byte)i, i.ToString());
                }
            }
        }

        private static void AddSlitId(ComboBox combo, byte id, string name)
        {
            combo.Items.Add(new ComboBoxItem { Content = name, Tag = id });
        }

        private static void SelectSlitId(ComboBox combo, byte id)
        {
            foreach (ComboBoxItem item in combo.Items)
            {
                if (item.Tag is byte value && value == id)
                {
                    combo.SelectedItem = item;
                    return;
                }
            }

            // Unlisted value: added as a number so Write does not change it.
            AddSlitId(combo, id, $"({id})");
            combo.SelectedIndex = combo.Items.Count - 1;
        }

        private static byte SlitIdOf(ComboBox combo, byte fallback)
        {
            return combo.SelectedItem is ComboBoxItem item && item.Tag is byte value ? value : fallback;
        }

        private static string SlitNameOf(string[] names, byte id)
        {
            return id < names.Length ? names[id] : id.ToString();
        }

        // Slot summary in the notation of the firmware interface guide (4.3).
        private static string SlitProfileLabel(int index, in WsoLsoCalib.LsoSlitCalProfile profile)
        {
            bool timingP = profile.timing[0].valid != 0;
            bool timingC = profile.timing[1].valid != 0;
            bool patternP = profile.timing[0].basePattern.sampleSize > 0;
            bool patternC = profile.timing[1].basePattern.sampleSize > 0;
            if (profile.profileValid == 0 && !timingP && !timingC && !patternP && !patternC)
            {
                return $"{index} - (empty)";
            }

            string key = $"{SlitNameOf(SlitCameraNames, profile.scanner.cameraTypeId)}/{SlitNameOf(SlitLightNames, profile.lightSourceId)}";
            string tag = string.IsNullOrEmpty(profile.slotTag) ? string.Empty : $" [{profile.slotTag}]";
            string points = profile.profileValid != 0 ? $"{profile.pointCount}pt" : "no-opt";
            return $"{index} - {key}{tag} ({points}, T[{(timingP ? 'P' : '-')}{(timingC ? 'C' : '-')}], BP[{(patternP ? 'P' : '-')}{(patternC ? 'C' : '-')}])";
        }

        private void RefreshSlitProfileLabel(int index)
        {
            ((ComboBoxItem)comboSlitProfile.Items[index]).Content = SlitProfileLabel(index, in _sysCalib.lsoSlit.profiles[index]);
        }

        // Edits of the slot being left are kept in _sysCalib.
        private void SelectSlitProfile(int index)
        {
            if (index < 0 || index == _slitProfile)
            {
                return;
            }
            if (_slitProfile >= 0)
            {
                CaptureSlitProfileFromControls();
                RefreshSlitProfileLabel(_slitProfile);
            }
            _slitProfile = index;
            UpdateSlitProfileToControls();
        }

        private void SelectSlitTimingMode(int index)
        {
            if (index < 0 || index == _slitTiming)
            {
                return;
            }
            if (_slitProfile >= 0)
            {
                CaptureSlitTimingFromControls();
                RefreshSlitProfileLabel(_slitProfile);
            }
            _slitTiming = index;
            if (_slitProfile >= 0)
            {
                UpdateSlitTimingToControls();
            }
        }

        private void CaptureSlitFromControls()
        {
            if (_slitProfile < 0)
            {
                return;
            }
            CaptureSlitProfileFromControls();
            RefreshSlitProfileLabel(_slitProfile);

            ref WsoLsoCalib.LsoSlitCalibration slit = ref _sysCalib.lsoSlit;
            slit.activeProfileIdx = SlitIdOf(comboSlitActiveProfile, slit.activeProfileIdx);
            slit.modeSlotMap.mapInitialized = (byte)(checkSlitMapInitialized.IsChecked == true ? 1 : 0);
            slit.modeSlotMap.previewSlot = SlitIdOf(comboSlitMapPreview, slit.modeSlotMap.previewSlot);
            for (int i = 0; i < _slitCaptureSlotCombos.Length; ++i)
            {
                slit.modeSlotMap.captureSlot[i] = SlitIdOf(_slitCaptureSlotCombos[i], slit.modeSlotMap.captureSlot[i]);
            }
        }

        private void CaptureSlitProfileFromControls()
        {
            ref WsoLsoCalib.LsoSlitCalProfile profile = ref _sysCalib.lsoSlit.profiles[_slitProfile];

            profile.profileValid = checkSlitProfileValid.IsChecked == true ? 1u : 0u;
            profile.slotTag = editSlitSlotTag.Text;
            profile.calDate = editSlitCalDate.Text;
            profile.lightSourceId = SlitIdOf(comboSlitLightSource, profile.lightSourceId);
            profile.scanner.cameraTypeId = SlitIdOf(comboSlitCameraType, profile.scanner.cameraTypeId);
            profile.scanner.sensorPhysicalRows = ToInt(editSlitSensorRows.Text);
            profile.scanner.opticalCenterRow = ToDouble(editSlitCenterRow.Text);
            profile.scanner.mechAngleMaxDeg = ToDouble(editSlitMechAngle.Text);

            profile.diopterComp.compEnable = (byte)(checkSlitDiopterEnable.IsChecked == true ? 1 : 0);
            profile.diopterComp.focusStepsPerDiopter = ToFloat(editSlitStepsPerDiopter.Text);
            profile.diopterComp.scaleK1 = ToFloat(editSlitScaleK1.Text);
            profile.diopterComp.scaleK2 = ToFloat(editSlitScaleK2.Text);
            profile.diopterComp.centerShiftK1 = ToFloat(editSlitCenterShiftK1.Text);

            profile.selectedModelType = SlitIdOf(comboSlitSelectedModel, profile.selectedModelType);
            profile.fit.modelType = SlitIdOf(comboSlitFitModel, profile.fit.modelType);
            profile.fit.coeffCount = ToByte(editSlitCoeffCount.Text);
            profile.fit.isValid = (byte)(checkSlitFitValid.IsChecked == true ? 1 : 0);
            for (int i = 0; i < _slitCoeffEdits.Length; ++i)
            {
                profile.fit.coefficients[i] = ToDouble(_slitCoeffEdits[i].Text);
            }
            profile.fit.r2 = ToDouble(editSlitFitR2.Text);
            profile.fit.rmse = ToDouble(editSlitFitRmse.Text);
            profile.fit.maxResidual = ToDouble(editSlitFitMaxResidual.Text);

            gridSlitPoints.CommitEdit(DataGridEditingUnit.Cell, true);
            gridSlitPoints.CommitEdit(DataGridEditingUnit.Row, true);
            profile.pointCount = ToUshort(editSlitPointCount.Text);
            foreach (SlitPointRow row in _slitPointRows)
            {
                profile.points[row.Index].sensorRow = ToDouble(row.SensorRow);
                profile.points[row.Index].galvoDac = ToDouble(row.GalvoDac);
            }

            CaptureSlitTimingFromControls();
        }

        private void CaptureSlitTimingFromControls()
        {
            ref WsoLsoCalib.LsoSlitTiming timing = ref _sysCalib.lsoSlit.profiles[_slitProfile].timing[_slitTiming];

            timing.valid = (byte)(checkSlitTimingValid.IsChecked == true ? 1 : 0);
            timing.modeId = (byte)_slitTiming;
            timing.slitHeightRows = ToUshort(editSlitHeightRows.Text);
            timing.exposureTimeUs = ToFloat(editSlitExposure.Text);

            timing.hwCal.slitOffsetRows = ToInt(editSlitOffsetRows.Text);
            timing.hwCal.galvanoDelayUs = ToFloat(editSlitGalvoDelay.Text);
            timing.hwCal.galvanoDecelUs = ToFloat(editSlitGalvoDecel.Text);
            timing.hwCal.cameraTrigDelayUs = ToFloat(editSlitTrigDelay.Text);

            timing.readout.roiOffsetY = ToUshort(editSlitRoiOffsetY.Text);
            timing.readout.roiHeight = ToUshort(editSlitRoiHeight.Text);
            timing.readout.binningY = ToByte(editSlitBinningY.Text);
            timing.readout.driveModeId = ToByte(editSlitDriveMode.Text);
            timing.readout.reverseY = (byte)(checkSlitReverseY.IsChecked == true ? 1 : 0);
            // Flag bits without a control are kept.
            int flags = timing.readout.readoutFlags & ~(SlitFlagRow0Start | SlitFlagDigitalBinning);
            if (checkSlitRow0Start.IsChecked == true)
            {
                flags |= SlitFlagRow0Start;
            }
            if (checkSlitDigitalBinning.IsChecked == true)
            {
                flags |= SlitFlagDigitalBinning;
            }
            timing.readout.readoutFlags = (byte)flags;

            timing.syncPolicy.timeStepUs = ToFloat(editSlitTimeStep.Text);
            timing.syncPolicy.preMoveDelayUs = ToUshort(editSlitPreMoveDelay.Text);
            timing.syncPolicy.sequenceMode = SlitIdOf(comboSlitSequence, timing.syncPolicy.sequenceMode);
            timing.syncPolicy.trajectoryMode = SlitIdOf(comboSlitTrajectory, timing.syncPolicy.trajectoryMode);

            timing.basePattern.galvanoStartPos = ToShort(editSlitGalvoStart.Text);
            timing.basePattern.galvanoEndPos = ToShort(editSlitGalvoEnd.Text);
            timing.basePattern.sampleSize = ToUshort(editSlitSampleSize.Text);
            timing.basePattern.subframeSize = ToUshort(editSlitSubframeSize.Text);
            timing.basePattern.leadInSamples = ToUshort(editSlitLeadIn.Text);
            timing.basePattern.leadOutSamples = ToUshort(editSlitLeadOut.Text);
            timing.basePattern.ledOnPosIndex = ToUshort(editSlitLedOnIndex.Text);
            timing.basePattern.ledOffPosIndex = ToUshort(editSlitLedOffIndex.Text);
            timing.basePattern.prescanPosRewindOffset = ToShort(editSlitRewindOffset.Text);
            timing.basePattern.preMoveOffset = ToShort(editSlitPreMoveOffset.Text);
            timing.basePattern.acqFrameSize = ToUshort(editSlitAcqFrames.Text);
            timing.basePattern.trigSrc = SlitIdOf(comboSlitTrigSource, timing.basePattern.trigSrc);
            timing.basePattern.acqMode = SlitIdOf(comboSlitAcqMode, timing.basePattern.acqMode);
        }

        private void UpdateSlitToControls()
        {
            ref WsoLsoCalib.LsoSlitCalibration slit = ref _sysCalib.lsoSlit;

            if (_slitProfile < 0)
            {
                // First update: start on the active slot.
                _slitProfile = Math.Min((int)slit.activeProfileIdx, WsoLsoCalib.LSO_SLIT_CAL_PROFILES_MAX - 1);
            }
            for (int i = 0; i < WsoLsoCalib.LSO_SLIT_CAL_PROFILES_MAX; ++i)
            {
                RefreshSlitProfileLabel(i);
            }
            comboSlitProfile.SelectedIndex = _slitProfile;
            UpdateSlitProfileToControls();

            SelectSlitId(comboSlitActiveProfile, slit.activeProfileIdx);
            checkSlitMapInitialized.IsChecked = slit.modeSlotMap.mapInitialized != 0;
            SelectSlitId(comboSlitMapPreview, slit.modeSlotMap.previewSlot);
            for (int i = 0; i < _slitCaptureSlotCombos.Length; ++i)
            {
                SelectSlitId(_slitCaptureSlotCombos[i], slit.modeSlotMap.captureSlot[i]);
            }
        }

        private void UpdateSlitProfileToControls()
        {
            ref WsoLsoCalib.LsoSlitCalProfile profile = ref _sysCalib.lsoSlit.profiles[_slitProfile];

            checkSlitProfileValid.IsChecked = profile.profileValid != 0;
            editSlitSlotTag.Text = profile.slotTag;
            editSlitCalDate.Text = profile.calDate;
            SelectSlitId(comboSlitLightSource, profile.lightSourceId);
            SelectSlitId(comboSlitCameraType, profile.scanner.cameraTypeId);
            editSlitSensorRows.Text = profile.scanner.sensorPhysicalRows.ToString();
            editSlitCenterRow.Text = profile.scanner.opticalCenterRow.ToString();
            editSlitMechAngle.Text = profile.scanner.mechAngleMaxDeg.ToString();

            checkSlitDiopterEnable.IsChecked = profile.diopterComp.compEnable != 0;
            editSlitStepsPerDiopter.Text = profile.diopterComp.focusStepsPerDiopter.ToString();
            editSlitScaleK1.Text = profile.diopterComp.scaleK1.ToString();
            editSlitScaleK2.Text = profile.diopterComp.scaleK2.ToString();
            editSlitCenterShiftK1.Text = profile.diopterComp.centerShiftK1.ToString();

            SelectSlitId(comboSlitSelectedModel, profile.selectedModelType);
            SelectSlitId(comboSlitFitModel, profile.fit.modelType);
            editSlitCoeffCount.Text = profile.fit.coeffCount.ToString();
            checkSlitFitValid.IsChecked = profile.fit.isValid != 0;
            for (int i = 0; i < _slitCoeffEdits.Length; ++i)
            {
                _slitCoeffEdits[i].Text = profile.fit.coefficients[i].ToString();
            }
            editSlitFitR2.Text = profile.fit.r2.ToString();
            editSlitFitRmse.Text = profile.fit.rmse.ToString();
            editSlitFitMaxResidual.Text = profile.fit.maxResidual.ToString();

            editSlitPointCount.Text = profile.pointCount.ToString();
            _slitPointRows = new List<SlitPointRow>(profile.points.Length);
            for (int i = 0; i < profile.points.Length; ++i)
            {
                _slitPointRows.Add(new SlitPointRow(i, profile.points[i]));
            }
            gridSlitPoints.ItemsSource = _slitPointRows;

            UpdateSlitTimingToControls();
        }

        private void UpdateSlitTimingToControls()
        {
            ref WsoLsoCalib.LsoSlitTiming timing = ref _sysCalib.lsoSlit.profiles[_slitProfile].timing[_slitTiming];

            checkSlitTimingValid.IsChecked = timing.valid != 0;
            editSlitHeightRows.Text = timing.slitHeightRows.ToString();
            editSlitExposure.Text = timing.exposureTimeUs.ToString();

            editSlitOffsetRows.Text = timing.hwCal.slitOffsetRows.ToString();
            editSlitGalvoDelay.Text = timing.hwCal.galvanoDelayUs.ToString();
            editSlitGalvoDecel.Text = timing.hwCal.galvanoDecelUs.ToString();
            editSlitTrigDelay.Text = timing.hwCal.cameraTrigDelayUs.ToString();

            editSlitRoiOffsetY.Text = timing.readout.roiOffsetY.ToString();
            editSlitRoiHeight.Text = timing.readout.roiHeight.ToString();
            editSlitBinningY.Text = timing.readout.binningY.ToString();
            editSlitDriveMode.Text = timing.readout.driveModeId.ToString();
            checkSlitReverseY.IsChecked = timing.readout.reverseY != 0;
            checkSlitRow0Start.IsChecked = (timing.readout.readoutFlags & SlitFlagRow0Start) != 0;
            checkSlitDigitalBinning.IsChecked = (timing.readout.readoutFlags & SlitFlagDigitalBinning) != 0;

            editSlitTimeStep.Text = timing.syncPolicy.timeStepUs.ToString();
            editSlitPreMoveDelay.Text = timing.syncPolicy.preMoveDelayUs.ToString();
            SelectSlitId(comboSlitSequence, timing.syncPolicy.sequenceMode);
            SelectSlitId(comboSlitTrajectory, timing.syncPolicy.trajectoryMode);

            editSlitGalvoStart.Text = timing.basePattern.galvanoStartPos.ToString();
            editSlitGalvoEnd.Text = timing.basePattern.galvanoEndPos.ToString();
            editSlitSampleSize.Text = timing.basePattern.sampleSize.ToString();
            editSlitSubframeSize.Text = timing.basePattern.subframeSize.ToString();
            editSlitLeadIn.Text = timing.basePattern.leadInSamples.ToString();
            editSlitLeadOut.Text = timing.basePattern.leadOutSamples.ToString();
            editSlitLedOnIndex.Text = timing.basePattern.ledOnPosIndex.ToString();
            editSlitLedOffIndex.Text = timing.basePattern.ledOffPosIndex.ToString();
            editSlitRewindOffset.Text = timing.basePattern.prescanPosRewindOffset.ToString();
            editSlitPreMoveOffset.Text = timing.basePattern.preMoveOffset.ToString();
            editSlitAcqFrames.Text = timing.basePattern.acqFrameSize.ToString();
            SelectSlitId(comboSlitTrigSource, timing.basePattern.trigSrc);
            SelectSlitId(comboSlitAcqMode, timing.basePattern.acqMode);
        }
    }
}
