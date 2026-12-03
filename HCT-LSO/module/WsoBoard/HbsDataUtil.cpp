#include "pch.h"
#include "WsoBoard2.h"
#include "HbsDataUtil.h"

using namespace wso_board;


unsigned int wso_board::HbsDataUtil::getCalibBlockDataSize(int blockIdx)
{
	unsigned int size = 0;

	if (blockIdx == CALIB_IDX_MOTOR_SETS) {
		size = sizeof(HbsCalibMotorSets);
	}
	else if (blockIdx == CALIB_IDX_OCT_PARAMS) {
		size = sizeof(HbsCalibOctParams);
	}
	else if (blockIdx == CALIB_IDX_LED_SOURCE) {
		size = sizeof(HbsCalibLedSource);
	}
	else if (blockIdx == CALIB_IDX_OCT_GALVANO) {
		size = sizeof(HbsCalibOctGalvano);
	}
	else if (blockIdx == CALIB_IDX_DEVICE_CFG) {
		size = sizeof(HbsCalibDeviceCfg);
	}
	else if (blockIdx == CALIB_IDX_STEP_MOTORS) {
		size = sizeof(HbsCalibStepMotors);
	}
	else if (blockIdx == CALIB_IDX_LSO_SLIT) {
		size = sizeof(HbsCalibLsoSlit);
	}
	else if (blockIdx == CALIB_IDX_FACTORY_SET2) {
		size = sizeof(HbsCalibFactorySet2);
	}

	return size;
}

void wso_board::HbsDataUtil::toDomain(const HbsCalibMotorSets& src, MotorCalibration& dst)
{
	dst.octFocusZeroDioptPos = src.MotorCalPos.oct_focus_motor_0D_pos;
	dst.lsoFocusZeroDioptPos = src.MotorCalPos.lso_focus_motor_0D_pos;

	dst.referRetinaOriginPos = src.MotorCalPos.REF_RetinaPos;
	dst.referCorneaOriginPos = src.MotorCalPos.REF_CorneaPos;
	dst.polarOriginPos = src.MotorCalPos.PolarizationPos;
	dst.returnMirror.inPos = src.MotorCalPos.ReturnMirrorPos.InPos;
	dst.returnMirror.outPos = src.MotorCalPos.ReturnMirrorPos.OutPos;
	dst.octAnteriorLens.inPos = src.MotorCalPos.OCT_AntLensPos.InPos;
	dst.octAnteriorLens.outPos = src.MotorCalPos.OCT_AntLensPos.OutPos;

	dst.lsoFilter.colorModePos = src.MotorCalPos.LsoFilter_CalPos.ColorModePos;
	dst.lsoFilter.blueFafPos = src.MotorCalPos.LsoFilter_CalPos.BlueFAF_Pos;
	dst.lsoFilter.greenFafPos = src.MotorCalPos.LsoFilter_CalPos.GreenFAF_Pos;
	dst.lsoFilter.icgaPos = src.MotorCalPos.LsoFilter_CalPos.ICGA_Pos;
}

void wso_board::HbsDataUtil::fromDomain(const MotorCalibration& src, HbsCalibMotorSets& dst)
{
	dst.MotorCalPos.oct_focus_motor_0D_pos = src.octFocusZeroDioptPos;
	dst.MotorCalPos.lso_focus_motor_0D_pos = src.lsoFocusZeroDioptPos;

	dst.MotorCalPos.REF_RetinaPos = src.referRetinaOriginPos;
	dst.MotorCalPos.REF_CorneaPos = src.referCorneaOriginPos;
	dst.MotorCalPos.PolarizationPos = src.polarOriginPos;
	dst.MotorCalPos.ReturnMirrorPos.InPos = src.returnMirror.inPos;
	dst.MotorCalPos.ReturnMirrorPos.OutPos = src.returnMirror.outPos;
	dst.MotorCalPos.OCT_AntLensPos.InPos = src.octAnteriorLens.inPos;
	dst.MotorCalPos.OCT_AntLensPos.OutPos = src.octAnteriorLens.outPos;

	dst.MotorCalPos.LsoFilter_CalPos.ColorModePos = src.lsoFilter.colorModePos;
	dst.MotorCalPos.LsoFilter_CalPos.BlueFAF_Pos = src.lsoFilter.blueFafPos;
	dst.MotorCalPos.LsoFilter_CalPos.GreenFAF_Pos = src.lsoFilter.greenFafPos;
	dst.MotorCalPos.LsoFilter_CalPos.ICGA_Pos = src.lsoFilter.icgaPos;
}

void wso_board::HbsDataUtil::toDomain(const HbsCalibOctParams& src, DispersionCalibration& retina, DispersionCalibration& cornea, SpectrometerCalibration& spectrometer)
{
	retina.a2 = src.RetinaDispersion.a2;
	retina.a3 = src.RetinaDispersion.a3;
	retina.a4 = src.RetinaDispersion.a4;

	cornea.a2 = src.CorneaDispersion.a2;
	cornea.a3 = src.CorneaDispersion.a3;
	cornea.a4 = src.CorneaDispersion.a4;

	spectrometer.a0 = src.SpectroCal.a0;
	spectrometer.a1 = src.SpectroCal.a1;
	spectrometer.a2 = src.SpectroCal.a2;
	spectrometer.a3 = src.SpectroCal.a3;
}

void wso_board::HbsDataUtil::fromDomain(const DispersionCalibration& retina, const DispersionCalibration& cornea, const SpectrometerCalibration& spectrometer, HbsCalibOctParams& dst)
{
	dst.RetinaDispersion.a2 = retina.a2;
	dst.RetinaDispersion.a3 = retina.a3;
	dst.RetinaDispersion.a4 = retina.a4;

	dst.CorneaDispersion.a2 = cornea.a2;
	dst.CorneaDispersion.a3 = cornea.a3;
	dst.CorneaDispersion.a4 = cornea.a4;

	dst.SpectroCal.a0 = spectrometer.a0;
	dst.SpectroCal.a1 = spectrometer.a1;
	dst.SpectroCal.a2 = spectrometer.a2;
	dst.SpectroCal.a3 = spectrometer.a3;
}

void wso_board::HbsDataUtil::toDomain(const HbsCalibOctGalvano& src, OctGalvanometerCalibration& dst)
{
	dst.offsetX = src.OctGalvano_Xcal.Galvano_offset;
	dst.offsetY = src.OctGalvano_Ycal.Galvano_offset;
	dst.rangeX = src.OctGalvano_Xcal.Galvano_Range;
	dst.rangeY = src.OctGalvano_Ycal.Galvano_Range;
}

void wso_board::HbsDataUtil::fromDomain(const OctGalvanometerCalibration& src, HbsCalibOctGalvano& dst)
{
	dst.OctGalvano_Xcal.Galvano_offset = src.offsetX;
	dst.OctGalvano_Ycal.Galvano_offset = src.offsetY;
	dst.OctGalvano_Xcal.Galvano_Range = src.rangeX;
	dst.OctGalvano_Ycal.Galvano_Range = src.rangeY;
}

void wso_board::HbsDataUtil::toDomain(const HbsCalibLedSource& src, SldCalibration& sld, LedCalibration& led)
{
	sld.pdCurrMax = src.SLD_Param.IM_MAX;
	sld.pdCurrMin = src.SLD_Param.IM_MIN;
	sld.sldCurrMax = src.SLD_Param.IS_MAX;
	sld.sldCurrMin = src.SLD_Param.IS_MIN;
	sld.refEpdMax = src.SLD_Param.DN_REF_EPD_MAX;
	sld.refEpdMin = src.SLD_Param.DN_REF_EPD_MIN;

	sld.rmonHighCode = src.SLD_Param.RmonHighCode;
	sld.rmonLowCode1 = src.SLD_Param.RmonLowCode1;
	sld.rmonLowCode2 = src.SLD_Param.RmonLowCode2;
	sld.rmonRsiCode = src.SLD_Param.RsiCode;

	led.anteriorIrIntensity1 = src.LED_Info.AntIR1_intensity;
	led.anteriorIrIntensity2 = src.LED_Info.AntIR2_intensity;
	led.retinaIrIntensity = src.LED_Info.RetIR_intensity;
	led.whiteIntensity = src.LED_Info.WLED_intensity;
	led.blueIntensity = src.LED_Info.Bled_intensity;
	led.greenIntensity = src.LED_Info.Gled_intensity;
}

void wso_board::HbsDataUtil::fromDomain(const SldCalibration& sld, const LedCalibration& led, HbsCalibLedSource& dst)
{
	dst.SLD_Param.IM_MAX = sld.pdCurrMax;
	dst.SLD_Param.IM_MIN = sld.pdCurrMin;
	dst.SLD_Param.IS_MAX = sld.sldCurrMax;
	dst.SLD_Param.IS_MIN = sld.sldCurrMin;
	dst.SLD_Param.DN_REF_EPD_MAX = sld.refEpdMax;
	dst.SLD_Param.DN_REF_EPD_MIN = sld.refEpdMin;

	dst.SLD_Param.RmonHighCode = sld.rmonHighCode;
	dst.SLD_Param.RmonLowCode1 = sld.rmonLowCode1;
	dst.SLD_Param.RmonLowCode2 = sld.rmonLowCode2;
	dst.SLD_Param.RsiCode = sld.rmonRsiCode;

	dst.LED_Info.AntIR1_intensity = led.anteriorIrIntensity1;
	dst.LED_Info.AntIR2_intensity = led.anteriorIrIntensity2;
	dst.LED_Info.RetIR_intensity = led.retinaIrIntensity;
	dst.LED_Info.WLED_intensity = led.whiteIntensity;
	dst.LED_Info.Bled_intensity = led.blueIntensity;
	dst.LED_Info.Gled_intensity = led.greenIntensity;
}
