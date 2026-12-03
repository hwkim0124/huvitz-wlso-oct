#pragma once

#include "wso_ctypes.h"

// LSO slit calibration, calibration block 6 (struct v2).
// Mirrors firmware lso_calblk6.h: keep fields, order and sizes identical.

namespace wso_board
{
#define MAX_SLIT_CAL_POINTS 64
#define MAX_SLIT_CAL_PROFILES 16 // one per (camera_type_id, light_source_id) or explicit slot
#define MAX_SLIT_TIMING_MODES 2  // 0: preview, 1: capture
#define MAX_SLIT_FIT_COEFFS 6    // up to 5th-order polynomial
#define SLIT_CAL_STRUCT_VER 2
#define SLIT_SLOT_UNASSIGNED 0xFF // slot resolved by (camera_type_id, light_source_id)
#define MAX_FUNDUS_SLOT_MODES 8   // fundus imaging modes 0..6 + 1 spare

// camera_type_id
#define SLIT_CAM_TYPE_UNKNOWN 0
#define SLIT_CAM_TYPE_BFS 1
#define SLIT_CAM_TYPE_ATLAS 2
#define SLIT_CAM_TYPE_AR0522 3
#define SLIT_CAM_TYPE_CUSTOM 4

// light_source_id
#define SLIT_LIGHT_SHARED 0 // fallback for every light source
#define SLIT_LIGHT_W 1      // white / red / color
#define SLIT_LIGHT_G 2      // green / GFAF
#define SLIT_LIGHT_B 3      // blue / BFAF
#define SLIT_LIGHT_IR 4     // retinal IR / ICGA

// model_type
#define SLIT_FIT_LINEAR 1
#define SLIT_FIT_POLY2 2
#define SLIT_FIT_POLY3 3
#define SLIT_FIT_POLY4 4
#define SLIT_FIT_POLY5 5
#define SLIT_FIT_CUBIC_SPLINE 10

// readout_flags
#define SLIT_RO_FLAG_SHUTTER_ROW0_START 0x01 // shutter starts at physical row 0, not at ROI start
#define SLIT_RO_FLAG_DIGITAL_BINNING 0x02    // digital/FPGA binning instead of sensor binning


#pragma pack(push, 8)

    typedef struct {
        double sensor_row; // full-resolution physical sensor row
        double galvo_dac;  // LSO galvano DAC code, -32768..32767
    } SlitCalPoint_st;

    typedef struct {
        double optical_center_row; // full-resolution physical row
        double mech_angle_max_deg; // mechanical angle limit, default 7.5
        S32 sensor_physical_rows;  // 3648 (BFS), 5680/5588 (Atlas), 480 (AR0522)
        U8 camera_type_id;         // SLIT_CAM_TYPE_*
        U8 reserved[3];
    } SlitScannerSettings_st;

    typedef struct {
        double coefficients[MAX_SLIT_FIT_COEFFS]; // c0..c5, unused for cubic spline
        double r2;
        double rmse;         // DAC counts
        double max_residual; // DAC counts
        U8 model_type;       // SLIT_FIT_*
        U8 coeff_count;      // valid coefficients, 0..6
        U8 is_valid;
        U8 reserved[5];
    } SlitCalFit_st;

    // Unit-specific hardware timing.
    typedef struct {
        S32 slit_offset_rows;       // slit center offset at row 0
        float galvano_delay_us;     // acceleration / phase-lag settling
        float galvano_decel_us;     // deceleration settling
        float camera_trig_delay_us; // trigger latency, GALVANO_FIRST only
    } SlitHwTimingCal_st;

    // Camera readout geometry and drive mode.
    typedef struct {
        U16 roi_offset_y; // ROI start in full-resolution rows, 0 = full frame
        U16 roi_height;   // rows read out, 0 = full / binning_y
        U8 binning_y;     // 1, 2 or 4 (0 treated as 1)
        U8 reverse_y;     // 1: vertically flipped sensor
        U8 drive_mode_id; // camera drive / bit-depth / FPS mode, 0 = default
        U8 readout_flags; // SLIT_RO_FLAG_*
    } SlitCamReadoutCfg_st;

    // Scan waveform and synchronization.
    typedef struct {
        float time_step_us;    // galvano DAC sample period, 10 or 20
        U16 pre_move_delay_us; // delay before trigger, GALVANO_FIRST only
        U8 sequence_mode;      // 0: TRIG_FIRST (closed-loop), 1: GALVANO_FIRST (open-loop)
        U8 trajectory_mode;    // 0: linear DAC sweep, 1: calibrated FOV curve
    } SlitScanSyncPolicy_st;

    typedef struct {
        S16 galvano_start_pos; // linear sweep start, DAC code
        S16 galvano_end_pos;   // linear sweep end, DAC code
        U16 sample_size;       // DAC trajectory samples, 0 = unset
        U16 subframe_size;
        U16 lead_in_samples;  // acceleration ramp
        U16 lead_out_samples; // deceleration hold
        U16 led_on_pos_index;
        U16 led_off_pos_index;
        S16 prescan_pos_rewind_offset;
        S16 pre_move_offset;
        U16 acq_frame_size; // frames in fixed-frame mode
        U8 trig_src;        // 0: color camera, 1: IR camera
        U8 acq_mode;        // 0: continuous, 1: fixed frame
    } SlitBasePattern_st;

    // Timing and pattern of one operating mode.
    typedef struct {
        U8 valid;               // 1: timing and pattern stored
        U8 mode_id;             // 0: preview, 1: capture
        U16 slit_height_rows;   // measured slit height in sensor rows, 0 = unset
        float exposure_time_us; // 0 = camera default
        SlitHwTimingCal_st hw_cal;
        SlitCamReadoutCfg_st readout;
        SlitScanSyncPolicy_st sync_policy;
        SlitBasePattern_st base_pattern;
    } SlitTimingOffset_st;

    // Radial magnification and center shift against focus diopter.
    typedef struct {
        float diopter_scale_k1;        // radial scale per diopter, 1/D
        float diopter_scale_k2;        // radial scale per diopter^2, 1/D^2
        float diopter_center_shift_k1; // optical center shift, rows/D
        float focus_steps_per_diopter; // LSO focus motor steps, from the CalBlk0 0D position
        U8 comp_enable;                // 0: use the 0D curve as is
        U8 reserved[7];
    } SlitDiopterComp_st;

    // Calibration of one (camera_type_id, light_source_id) pair.
    typedef struct {
        U32 profile_valid;
        U16 point_count;        // valid entries in points[]
        U8 selected_model_type; // SLIT_FIT_*
        U8 light_source_id;     // SLIT_LIGHT_*
        char cal_date[16];      // "YYYYMMDD_HHMMSS"
        SlitScannerSettings_st scanner;
        SlitCalFit_st fit;
        SlitTimingOffset_st timing[MAX_SLIT_TIMING_MODES]; // [0] preview, [1] capture
        SlitDiopterComp_st diopter_comp;
        SlitCalPoint_st points[MAX_SLIT_CAL_POINTS];
        char slot_tag[8]; // optional label, e.g. "BFAF"
    } SlitCalProfile_st;

    // Profile slot of each fundus mode, 0..15 or SLIT_SLOT_UNASSIGNED.
    typedef struct {
        U8 preview_slot;                        // uses timing[0]
        U8 capture_slot[MAX_FUNDUS_SLOT_MODES]; // by fundus imaging mode, uses timing[1]
        U8 map_initialized;                     // 0: treat every slot as unassigned
        U8 reserved[6];
    } SlitModeSlotMap_st;

    typedef struct {
        U32 crc;               // CRC32 over everything after this field
        U16 struct_version;    // SLIT_CAL_STRUCT_VER
        U8 active_profile_idx; // last active profile
        U8 profile_count;      // MAX_SLIT_CAL_PROFILES
        SlitCalProfile_st profiles[MAX_SLIT_CAL_PROFILES];
        SlitModeSlotMap_st mode_slot_map;
    } CalBlk6_st;

    static_assert(sizeof(SlitBasePattern_st) == 24, "SlitBasePattern_st size mismatch");
    static_assert(sizeof(SlitTimingOffset_st) == 64, "SlitTimingOffset_st size mismatch");
    static_assert(sizeof(SlitCalProfile_st) == 1312, "SlitCalProfile_st size mismatch");
    static_assert(sizeof(SlitModeSlotMap_st) == 16, "SlitModeSlotMap_st size mismatch");
    static_assert(sizeof(CalBlk6_st) == 21016, "CalBlk6_st size mismatch");

#pragma pack(pop)
}
