#include "pch.h"
#include "WsoBoard2.h"
#include "HbsLsoSlitUtil.h"
#include "HbsDataProfile.h"

#include <algorithm>
#include <cstring>

using namespace wso_board;


namespace {
	static_assert(LSO_SLIT_CAL_POINTS_MAX == MAX_SLIT_CAL_POINTS
		&& LSO_SLIT_CAL_PROFILES_MAX == MAX_SLIT_CAL_PROFILES
		&& LSO_SLIT_TIMING_MODES == MAX_SLIT_TIMING_MODES
		&& LSO_SLIT_FIT_COEFFS_MAX == MAX_SLIT_FIT_COEFFS
		&& LSO_SLIT_CAPTURE_MODES_MAX == MAX_FUNDUS_SLOT_MODES,
		"LsoSlitCalibration array sizes must match CalBlk6_st");
	static_assert(sizeof(LsoSlitCalProfile::calDate) == sizeof(SlitCalProfile_st::cal_date)
		&& sizeof(LsoSlitCalProfile::slotTag) == sizeof(SlitCalProfile_st::slot_tag),
		"LsoSlitCalProfile text sizes must match SlitCalProfile_st");

	void timingToDomain(const SlitTimingOffset_st& src, LsoSlitTiming& dst)
	{
		dst.valid = src.valid;
		dst.modeId = src.mode_id;
		dst.slitHeightRows = src.slit_height_rows;
		dst.exposureTimeUs = src.exposure_time_us;

		dst.hwCal.slitOffsetRows = src.hw_cal.slit_offset_rows;
		dst.hwCal.galvanoDelayUs = src.hw_cal.galvano_delay_us;
		dst.hwCal.galvanoDecelUs = src.hw_cal.galvano_decel_us;
		dst.hwCal.cameraTrigDelayUs = src.hw_cal.camera_trig_delay_us;

		dst.readout.roiOffsetY = src.readout.roi_offset_y;
		dst.readout.roiHeight = src.readout.roi_height;
		dst.readout.binningY = src.readout.binning_y;
		dst.readout.reverseY = src.readout.reverse_y;
		dst.readout.driveModeId = src.readout.drive_mode_id;
		dst.readout.readoutFlags = src.readout.readout_flags;

		dst.syncPolicy.timeStepUs = src.sync_policy.time_step_us;
		dst.syncPolicy.preMoveDelayUs = src.sync_policy.pre_move_delay_us;
		dst.syncPolicy.sequenceMode = src.sync_policy.sequence_mode;
		dst.syncPolicy.trajectoryMode = src.sync_policy.trajectory_mode;

		dst.basePattern.galvanoStartPos = src.base_pattern.galvano_start_pos;
		dst.basePattern.galvanoEndPos = src.base_pattern.galvano_end_pos;
		dst.basePattern.sampleSize = src.base_pattern.sample_size;
		dst.basePattern.subframeSize = src.base_pattern.subframe_size;
		dst.basePattern.leadInSamples = src.base_pattern.lead_in_samples;
		dst.basePattern.leadOutSamples = src.base_pattern.lead_out_samples;
		dst.basePattern.ledOnPosIndex = src.base_pattern.led_on_pos_index;
		dst.basePattern.ledOffPosIndex = src.base_pattern.led_off_pos_index;
		dst.basePattern.prescanPosRewindOffset = src.base_pattern.prescan_pos_rewind_offset;
		dst.basePattern.preMoveOffset = src.base_pattern.pre_move_offset;
		dst.basePattern.acqFrameSize = src.base_pattern.acq_frame_size;
		dst.basePattern.trigSrc = src.base_pattern.trig_src;
		dst.basePattern.acqMode = src.base_pattern.acq_mode;
	}

	void timingFromDomain(const LsoSlitTiming& src, SlitTimingOffset_st& dst)
	{
		dst.valid = src.valid;
		dst.mode_id = src.modeId;
		dst.slit_height_rows = src.slitHeightRows;
		dst.exposure_time_us = src.exposureTimeUs;

		dst.hw_cal.slit_offset_rows = src.hwCal.slitOffsetRows;
		dst.hw_cal.galvano_delay_us = src.hwCal.galvanoDelayUs;
		dst.hw_cal.galvano_decel_us = src.hwCal.galvanoDecelUs;
		dst.hw_cal.camera_trig_delay_us = src.hwCal.cameraTrigDelayUs;

		dst.readout.roi_offset_y = src.readout.roiOffsetY;
		dst.readout.roi_height = src.readout.roiHeight;
		dst.readout.binning_y = src.readout.binningY;
		dst.readout.reverse_y = src.readout.reverseY;
		dst.readout.drive_mode_id = src.readout.driveModeId;
		dst.readout.readout_flags = src.readout.readoutFlags;

		dst.sync_policy.time_step_us = src.syncPolicy.timeStepUs;
		dst.sync_policy.pre_move_delay_us = src.syncPolicy.preMoveDelayUs;
		dst.sync_policy.sequence_mode = src.syncPolicy.sequenceMode;
		dst.sync_policy.trajectory_mode = src.syncPolicy.trajectoryMode;

		dst.base_pattern.galvano_start_pos = src.basePattern.galvanoStartPos;
		dst.base_pattern.galvano_end_pos = src.basePattern.galvanoEndPos;
		dst.base_pattern.sample_size = src.basePattern.sampleSize;
		dst.base_pattern.subframe_size = src.basePattern.subframeSize;
		dst.base_pattern.lead_in_samples = src.basePattern.leadInSamples;
		dst.base_pattern.lead_out_samples = src.basePattern.leadOutSamples;
		dst.base_pattern.led_on_pos_index = src.basePattern.ledOnPosIndex;
		dst.base_pattern.led_off_pos_index = src.basePattern.ledOffPosIndex;
		dst.base_pattern.prescan_pos_rewind_offset = src.basePattern.prescanPosRewindOffset;
		dst.base_pattern.pre_move_offset = src.basePattern.preMoveOffset;
		dst.base_pattern.acq_frame_size = src.basePattern.acqFrameSize;
		dst.base_pattern.trig_src = src.basePattern.trigSrc;
		dst.base_pattern.acq_mode = src.basePattern.acqMode;
	}

	void profileToDomain(const SlitCalProfile_st& src, LsoSlitCalProfile& dst)
	{
		dst.profileValid = src.profile_valid;
		dst.pointCount = src.point_count;
		dst.selectedModelType = src.selected_model_type;
		dst.lightSourceId = src.light_source_id;
		std::memcpy(dst.calDate, src.cal_date, sizeof(dst.calDate));
		std::memcpy(dst.slotTag, src.slot_tag, sizeof(dst.slotTag));

		dst.scanner.opticalCenterRow = src.scanner.optical_center_row;
		dst.scanner.mechAngleMaxDeg = src.scanner.mech_angle_max_deg;
		dst.scanner.sensorPhysicalRows = src.scanner.sensor_physical_rows;
		dst.scanner.cameraTypeId = src.scanner.camera_type_id;

		for (int i = 0; i < MAX_SLIT_FIT_COEFFS; i++) {
			dst.fit.coefficients[i] = src.fit.coefficients[i];
		}
		dst.fit.r2 = src.fit.r2;
		dst.fit.rmse = src.fit.rmse;
		dst.fit.maxResidual = src.fit.max_residual;
		dst.fit.modelType = src.fit.model_type;
		dst.fit.coeffCount = src.fit.coeff_count;
		dst.fit.isValid = src.fit.is_valid;

		for (int m = 0; m < MAX_SLIT_TIMING_MODES; m++) {
			timingToDomain(src.timing[m], dst.timing[m]);
		}

		dst.diopterComp.scaleK1 = src.diopter_comp.diopter_scale_k1;
		dst.diopterComp.scaleK2 = src.diopter_comp.diopter_scale_k2;
		dst.diopterComp.centerShiftK1 = src.diopter_comp.diopter_center_shift_k1;
		dst.diopterComp.focusStepsPerDiopter = src.diopter_comp.focus_steps_per_diopter;
		dst.diopterComp.compEnable = src.diopter_comp.comp_enable;

		for (int i = 0; i < MAX_SLIT_CAL_POINTS; i++) {
			dst.points[i].sensorRow = src.points[i].sensor_row;
			dst.points[i].galvoDac = src.points[i].galvo_dac;
		}
	}

	void profileFromDomain(const LsoSlitCalProfile& src, SlitCalProfile_st& dst)
	{
		dst.profile_valid = src.profileValid;
		dst.point_count = std::min<U16>(src.pointCount, MAX_SLIT_CAL_POINTS);
		dst.selected_model_type = src.selectedModelType;
		dst.light_source_id = src.lightSourceId;
		std::memcpy(dst.cal_date, src.calDate, sizeof(dst.cal_date));
		std::memcpy(dst.slot_tag, src.slotTag, sizeof(dst.slot_tag));
		dst.cal_date[sizeof(dst.cal_date) - 1] = '\0';
		dst.slot_tag[sizeof(dst.slot_tag) - 1] = '\0';

		dst.scanner.optical_center_row = src.scanner.opticalCenterRow;
		dst.scanner.mech_angle_max_deg = src.scanner.mechAngleMaxDeg;
		dst.scanner.sensor_physical_rows = src.scanner.sensorPhysicalRows;
		dst.scanner.camera_type_id = src.scanner.cameraTypeId;

		for (int i = 0; i < MAX_SLIT_FIT_COEFFS; i++) {
			dst.fit.coefficients[i] = src.fit.coefficients[i];
		}
		dst.fit.r2 = src.fit.r2;
		dst.fit.rmse = src.fit.rmse;
		dst.fit.max_residual = src.fit.maxResidual;
		dst.fit.model_type = src.fit.modelType;
		dst.fit.coeff_count = std::min<U8>(src.fit.coeffCount, MAX_SLIT_FIT_COEFFS);
		dst.fit.is_valid = src.fit.isValid;

		for (int m = 0; m < MAX_SLIT_TIMING_MODES; m++) {
			timingFromDomain(src.timing[m], dst.timing[m]);
		}

		dst.diopter_comp.diopter_scale_k1 = src.diopterComp.scaleK1;
		dst.diopter_comp.diopter_scale_k2 = src.diopterComp.scaleK2;
		dst.diopter_comp.diopter_center_shift_k1 = src.diopterComp.centerShiftK1;
		dst.diopter_comp.focus_steps_per_diopter = src.diopterComp.focusStepsPerDiopter;
		dst.diopter_comp.comp_enable = src.diopterComp.compEnable;

		for (int i = 0; i < MAX_SLIT_CAL_POINTS; i++) {
			dst.points[i].sensor_row = src.points[i].sensorRow;
			dst.points[i].galvo_dac = src.points[i].galvoDac;
		}
	}
}


bool wso_board::HbsLsoSlitUtil::isBlockSupported(const HbsDataProfile* profile)
{
	if (auto* desc = profile ? profile->getHbsCalibsDescriptor() : nullptr; desc) {
		const auto& info = desc->blocks[CALIB_IDX_LSO_SLIT];
		return info.RomBlkSize == sizeof(HbsCalibLsoSlit) && info.HBS_BlkBaseAddr != 0;
	}
	return false;
}

bool wso_board::HbsLsoSlitUtil::isBlockValid(const HbsCalibLsoSlit& block)
{
	return block.struct_version == SLIT_CAL_STRUCT_VER && block.profile_count == MAX_SLIT_CAL_PROFILES;
}

void wso_board::HbsLsoSlitUtil::resetBlock(HbsCalibLsoSlit& block)
{
	std::memset(&block, 0, sizeof(block));
	block.struct_version = SLIT_CAL_STRUCT_VER;
	block.profile_count = MAX_SLIT_CAL_PROFILES;
	for (auto& profile : block.profiles) {
		for (int m = 0; m < MAX_SLIT_TIMING_MODES; m++) {
			profile.timing[m].mode_id = static_cast<U8>(m);
		}
	}
	block.mode_slot_map.preview_slot = SLIT_SLOT_UNASSIGNED;
	for (auto& slot : block.mode_slot_map.capture_slot) {
		slot = SLIT_SLOT_UNASSIGNED;
	}
}

void wso_board::HbsLsoSlitUtil::toDomain(const HbsCalibLsoSlit& src, LsoSlitCalibration& dst)
{
	dst.activeProfileIdx = src.active_profile_idx;
	for (int i = 0; i < MAX_SLIT_CAL_PROFILES; i++) {
		profileToDomain(src.profiles[i], dst.profiles[i]);
	}
	dst.modeSlotMap.previewSlot = src.mode_slot_map.preview_slot;
	for (int i = 0; i < MAX_FUNDUS_SLOT_MODES; i++) {
		dst.modeSlotMap.captureSlot[i] = src.mode_slot_map.capture_slot[i];
	}
	dst.modeSlotMap.mapInitialized = src.mode_slot_map.map_initialized;
}

void wso_board::HbsLsoSlitUtil::fromDomain(const LsoSlitCalibration& src, HbsCalibLsoSlit& dst)
{
	if (!isBlockValid(dst)) {
		resetBlock(dst);
	}
	dst.struct_version = SLIT_CAL_STRUCT_VER;
	dst.profile_count = MAX_SLIT_CAL_PROFILES;
	dst.active_profile_idx = std::min<U8>(src.activeProfileIdx, MAX_SLIT_CAL_PROFILES - 1);
	for (int i = 0; i < MAX_SLIT_CAL_PROFILES; i++) {
		profileFromDomain(src.profiles[i], dst.profiles[i]);
	}
	dst.mode_slot_map.preview_slot = src.modeSlotMap.previewSlot;
	for (int i = 0; i < MAX_FUNDUS_SLOT_MODES; i++) {
		dst.mode_slot_map.capture_slot[i] = src.modeSlotMap.captureSlot[i];
	}
	dst.mode_slot_map.map_initialized = src.modeSlotMap.mapInitialized;
}
