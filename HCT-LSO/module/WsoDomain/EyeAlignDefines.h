#pragma once

#include <cstdint>

// Shared types of the EyeAlign module (auto alignment of the optical head to the eye).
// Every struct here crosses the P/Invoke boundary: keep all members int32 / float so the
// layout is blittable and matches the C# mirror in WsoNativeLib/EyeAlignDefines.cs
// (LayoutKind.Sequential, no pack pragma, same field order).

namespace wso_domain
{
	enum class EyeAlignMode : int
	{
		MANUAL = 0,		// detector only, operator moves the head; FOCUS_ALIGNED when centred on both cameras
		AUTO = 1,		// ready Z -> eye-side X -> eye Y -> swing tilt -> search -> centre -> follow, eye side given at start
		FULL = 2,		// same as AUTO, always starts with the right eye (OD)
		READY = 3,		// ready Z -> eye-side X -> eye Y -> swing tilt, then the run completes (ALIGN_COMPLETED); eye side given at start
		READY_MIDDLE = 4	// ready Z -> swing origin -> X origin, then the run completes (ALIGN_COMPLETED); eye side not used
	};

	enum class EyeAlignPhase : int
	{
		IDLE = 0,
		TO_READY_Z,			// 1   Z -> readyPosZ
		TO_EYE_X,			// 2   X -> eyePosX_OD | eyePosX_OS, then Y -> eyePosY
		SWING_TO_TILT,		// 3   swing -> swingTiltPos_OD | swingTiltPos_OS
		SEARCHING,			// 4   Z forward (searchStepZ per frame) until the side camera locks -> 5; at searchLimitPosZ it stops, waits 5 s, then cancels
		CENTERING_Y,		// re-entered from FOCUSED: Y centres the side-camera pupil vertically -> 7; rests without a side lock
		APPROACHING,		// 5   Z forward (approachStepZ per frame) while Y centres the side pupil; Z stops without a side lock, at minSafePosZ or with the lower pupil above the line; Y centred and lower pupil above the line -> 7
		CENTERING_X,		// 6   X centres the lower-camera pupil horizontally -> 8 (Z centred too) | 7; rests without a lower lock
		CENTERING_Z,		// 7   Z centres the lower-camera pupil vertically -> 6; rests without a lower lock or at minSafePosZ
		FOCUSED,			// 8   lower pupil centred, no motion (MANUAL: centred by the operator)
		MONITORING,			// MANUAL only: detecting, not yet centred on both images, no motion
		HELD,				// holdEyeAlignment(): motors stopped, detection and events continue, no motion
		CANCELED,
		FAILED,
		TO_MIDDLE,			// READY_MIDDLE only, after step 1: swing -> origin, then X -> origin
		COMPLETED			// READY / READY_MIDDLE: the head stands at its ready position, run ended
	};

	// Reason carried by ALIGN_CANCELLED / ALIGN_FAILED and returned by start refusals.
	enum class EyeAlignResult : int
	{
		NONE = 0,
		// cancel reasons (the head backs off to readyPosZ when backOffOnEnd is set)
		USER_CANCEL,
		SIDE_EYE_NOT_FOUND,				// step 4: no side lock at the search limit, or searchTimeoutMs elapsed before one
		PUPIL_LOST,
		LOWER_EYE_NOT_FOUND,		// step 5: searchTimeoutMs elapsed before the lower pupil came above the line with Y centred
		ALIGN_TIMEOUT,				// alignTimeoutMs elapsed before the first FOCUS_ALIGNED
		// start refusals
		NOT_INITIALIZED,
		PREVIEW_NOT_RUNNING,
		BUSY,
		MOTOR_NOT_READY,
		// failures
		MOTOR_MOVE_FAILED,
		LIMIT_REACHED,				// a position phase (ready Z, eye X, eye Y, swing) stopped at an end switch short of its target
		EYE_TOO_CLOSE,				// not raised any more (Z holds at minSafePosZ instead); kept for the C# mirror
		TIMEOUT,
		INTERNAL_ERROR
	};

	enum class EyeAlignEvent : int
	{
		NONE = 0,
		// lifecycle (arg = EyeSide)
		FULL_ALIGN_STARTED,
		AUTO_ALIGN_STARTED,
		MANUAL_ALIGN_STARTED,
		// terminal (arg = EyeAlignResult); exactly one of these two or ALIGN_COMPLETED
		// (end of this enum) is fired per run, always last
		ALIGN_CANCELLED,
		ALIGN_FAILED,
		// sequence progress
		READY_POSITION_REACHED,		// step 1 done
		EYE_SIDE_POSITION_REACHED,	// step 2 done: X at the eye side and Y at eyePosY (arg = EyeSide)
		SWING_AT_TILT,				// step 3 done (arg = EyeSide); READY completes here
		SEARCH_STARTED,				// step 4: Z advancing toward searchLimitPosZ
		SIDE_EYE_FOUND,					// side pupil seen detectConsecutive frames (arg = IrCameraId)
		SIDE_EYE_NOT_FOUND,				// step 4: search limit reached with no side lock, or searchTimeoutMs elapsed (arg = IrCameraId)
		Y_CENTERED,					// step 5 done (-> step 7)
		APPROACH_STARTED,			// step 5: Z advancing toward the lower-camera pupil
		LOWER_EYE_FOUND,			// lower pupil seen detectConsecutive frames (arg = IrCameraId)
		LOWER_EYE_NOT_FOUND,		// step 5: searchTimeoutMs elapsed before the hand-off to step 7 (arg = IrCameraId)
		X_CENTERED,					// step 6 done (-> FOCUSED when Z is centred too, else -> step 7)
		Z_CENTERED,					// step 7 done (-> step 6)
		FOCUS_ALIGNED,				// step 8: entered FOCUSED (raised on every entry)
		FOCUS_LOST,					// left FOCUSED (raised on every exit)
		EYE_LOST,					// pupil missing lostFramesToStop frames -> all motors stopped (arg = IrCameraId)
		ALIGN_HELD,					// holdEyeAlignment() accepted
		ALIGN_RESUMED,				// resumeEyeAlignment(): following continues
		EYE_TOO_CLOSE,				// Z at minSafePosZ: raised once per excursion, Z holds there, run continues
		// stage limits (arg = MotorType): raised once per excursion, the run continues
		// (except a position phase whose target lies beyond the switch: LIMIT_REACHED)
		END_OF_LEFT,
		END_OF_RIGHT,
		END_OF_TOP,
		END_OF_BOTTOM,
		END_OF_FORWARD,
		END_OF_BACKWARD,
		END_OF_SWING_LEFT,
		END_OF_SWING_RIGHT,
		// errors
		MOTOR_MOVE_FAILED,			// (arg = MotorType)
		PHASE_TIMEOUT,				// a position phase overran its timeout (arg = EyeAlignPhase)
		ALIGN_TIMEOUT,				// alignTimeoutMs elapsed before the first FOCUS_ALIGNED (arg = EyeAlignPhase)
		// READY / READY_MIDDLE (appended so the values above keep their numbers)
		READY_MOVE_STARTED,			// lifecycle of both ready modes (arg = EyeSide, UNKNOWN for READY_MIDDLE)
		MIDDLE_POSITION_REACHED,	// READY_MIDDLE: swing and X at their origins
		ALIGN_COMPLETED				// terminal: the ready position was reached (arg = EyeAlignResult::NONE)
	};

	// The pupil target geometry (target point, image-error -> motor sign mapping) is not
	// configurable: see the PUPIL_TARGET_* / PUPIL_SIGN_* constants in EyeAlign/EyeAlign2.h.
	struct EyeAlignConfigParam
	{
		// positions (motor steps); Z counts up toward the eye
		int32_t readyPosZ = -12000;			// step 1: safe distance from the eye; Z never retreats past it during a run
		int32_t swingTiltPos_OD = -1500;		// step 3 tilt for the right eye
		int32_t swingTiltPos_OS = +1500;		// step 3 tilt for the left eye
		int32_t eyePosX_OD = +15000;			// step 2 X position for the right eye
		int32_t eyePosX_OS = -15000;			// step 2 X position for the left eye
		int32_t eyePosY = -21000;			// step 2 Y position, taken right after X has arrived at the eye side (before the swing tilt)
		int32_t searchLimitPosZ = 0;	// step 4 advances Z up to here; no side lock within 5 s there cancels (SIDE_EYE_NOT_FOUND)
		int32_t minSafePosZ = 5000;			// Z never goes forward past this (moves are clipped); EYE_TOO_CLOSE once per excursion
		int32_t posToleranceSteps = 100;		// a position move or a jog toward a target counts as arrived within this band
		int32_t searchStepZ = 3000;			// step 4 advances Z by this many steps per frame
		int32_t approachStepZ = 2000;		// step 5a advances Z by this many steps per frame
		int32_t centerStepY = 2000;			// step 5b moves Y by this many steps per frame while the side pupil is in the outer quarters of the image height
		int32_t centerStepZ = 2000;			// step 7 moves Z by this many steps per frame while the lower pupil is in the outer quarters of the image height
		int32_t centerStepX = 2000;			// step 6 moves X by this many steps per frame while the lower pupil is in the outer quarters of the image width

		// pixel control: one tolerance per centring step
		float toleranceYPx = 24.0f;			// step 5: side-camera pupil vertically on target
		float toleranceXPx = 6.0f;			// steps 6 and 8: lower-camera pupil horizontally on target
		float toleranceZPx = 8.0f;			// steps 7 and 8: lower-camera pupil vertically on target
		float startDeadbandPx = 10.0f;		// MANUAL: |error| above this counts as drifted from the target (keep >= the tolerances)
		float stepsPerPxX = 50.0f;			// X/Y/Z move by position: offset steps = error px * ratio, at most
		float stepsPerPxY = 150.0f;			// maxJumpPx * 0.8 px worth of steps per frame so the tracker keeps its lock
		float stepsPerPxZ = 30.0f;

		// frame counting (the control loop runs once per camera frame)
		int32_t detectConsecutive = 3;		// consecutive detections to declare EYE_FOUND / LOWER_EYE_FOUND
		int32_t lostFramesToStop = 5;		// frames without pupil -> stop all motors (EYE_LOST)
		int32_t lostFramesToCancel = 300;	// frames without pupil -> ALIGN_CANCELLED(PUPIL_LOST), ~10 s at 30 fps
		int32_t settleFrames = 2;			// MANUAL: frames centred on both cameras -> FOCUSED
		float maxJumpPx = 240.0f;			// tracker rejects a centre jump larger than this
		float smoothingAlpha = 0.5f;		// EMA weight of the newest detection

		// timeouts (ms)
		int32_t searchTimeoutMs = 20000;	// steps 4 + 5 together, counted from the search start (held time excluded): cancels with SIDE_EYE_NOT_FOUND in step 4, LOWER_EYE_NOT_FOUND in step 5
		int32_t alignTimeoutMs = 60000;		// whole sequence up to the first FOCUS_ALIGNED -> ALIGN_CANCELLED(ALIGN_TIMEOUT); held time excluded; 0 = no limit

		int32_t backOffOnEnd = 1;			// at every run end (user cancel, automatic cancel, failure) move Z back to readyPosZ (swing left as is)
	};
	// Mirrored by WsoNativeLib/EyeAlignDefines.cs; the C# side checks Marshal.SizeOf at
	// run time (getEyeAlignConfigStructSize). Update both when the layout changes.
	static_assert(sizeof(EyeAlignConfigParam) == 30 * 4,"EyeAlignConfigParam layout changed; update the C# mirror");

	struct PupilDetectResult
	{
		int32_t camId = 0;			// IrCameraId
		int32_t found = 0;			// 0 / 1
		float cx = 0.0f;			// pupil centre (image pixels)
		float cy = 0.0f;
		float radius = 0.0f;		// pupil radius (image pixels)
		float score = 0.0f;			// detector confidence 0..1
		int32_t frameSeq = 0;		// frame sequence number the result belongs to
	};

	struct EyeAlignStatus
	{
		int32_t mode = 0;			// EyeAlignMode
		int32_t phase = 0;			// EyeAlignPhase
		int32_t result = 0;			// EyeAlignResult
		int32_t eyeSide = 0;		// EyeSide
		int32_t sideCamId = 0;		// IrCameraId of the side camera in use
		int32_t posX = 0;
		int32_t posY = 0;
		int32_t posZ = 0;
		int32_t posSwing = 0;
		PupilDetectResult side;
		PupilDetectResult lower;
		float errX = 0.0f;			// signed pixel errors after sign mapping: X and Z from the lower camera,
		float errY = 0.0f;			// Y from the side camera
		float errZ = 0.0f;
		int32_t lostFrames = 0;		// consecutive frames without a detection on the camera the lost-pupil rule watches
		int32_t elapsedMs = 0;		// since the run started
	};
}
