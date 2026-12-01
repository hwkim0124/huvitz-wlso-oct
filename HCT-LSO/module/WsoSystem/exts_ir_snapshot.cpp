#include "pch.h"
#include "exts_lso_camera.h"
#include "Cam3IrSnapshot.h"

namespace wso_system
{
	Cam3IrSnapshotResult __stdcall freezeLsoFundusIrSnapshot(uint64_t* id)
	{
		try { return ir::snapshots().freeze(id); }
		catch (...) { if (id) *id = 0; return Cam3IrSnapshotResult::InternalError; }
	}

	Cam3IrSnapshotResult __stdcall getLsoFundusIrSnapshot(uint64_t id, uint8_t* dst, uint32_t capacity,
		uint32_t* side, uint32_t* bytes)
	{
		try { return ir::snapshots().get(id, dst, capacity, side, bytes); }
		catch (...) {
			if (side) *side = 0;
			if (bytes) *bytes = 0;
			return Cam3IrSnapshotResult::InternalError;
		}
	}

	Cam3IrSnapshotResult __stdcall clearLsoFundusIrSnapshot(uint64_t expected)
	{
		try { return ir::snapshots().clear(expected); }
		catch (...) { return Cam3IrSnapshotResult::InternalError; }
	}

	Cam3IrSnapshotResult __stdcall invalidateLsoFundusIrSnapshotContext()
	{
		try { ir::snapshots().invalidate(); return Cam3IrSnapshotResult::Ok; }
		catch (...) { return Cam3IrSnapshotResult::InternalError; }
	}
}
