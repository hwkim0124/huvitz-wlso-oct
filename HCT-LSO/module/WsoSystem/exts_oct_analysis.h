#pragma once

#include "WsoSystem2.h"

namespace wso_system
{
	using namespace wso_domain;

	extern "C"
	{
		bool WSOSYSTEM_DLL_API _stdcall isOctScanProtocolResultReady(void);
		void WSOSYSTEM_DLL_API _stdcall clearAllOctScanDataSources(void);
		void WSOSYSTEM_DLL_API _stdcall clearAllOctScanDataReports(void);
		bool WSOSYSTEM_DLL_API _stdcall isOctScanDataSourceValid(int sourceId);
		bool WSOSYSTEM_DLL_API _stdcall isOctScanDataReportValid(int reportId);

		bool WSOSYSTEM_DLL_API _stdcall processOctScanProtocolResult(bool segment, bool clear_olds, int* sourceId);
		bool WSOSYSTEM_DLL_API _stdcall analyzeOctScanProtocolData(int sourceId, bool segment, int* reportId);
		bool WSOSYSTEM_DLL_API _stdcall segmentOctScanProtocolData(int sourceId);
		bool WSOSYSTEM_DLL_API _stdcall importOctScanProtocolResult(LPCTSTR dir_path, bool clear_olds, int* sourceId);
		bool WSOSYSTEM_DLL_API _stdcall exportOctScanProtocolResult(LPCTSTR dir_path, LPTSTR out_path, int sourceId);
		bool WSOSYSTEM_DLL_API _stdcall exportOctScanProtocolResultToDir(LPCTSTR dir_path, int sourceId);
		bool WSOSYSTEM_DLL_API _stdcall importOctScanProtocolResultFromJson(LPCSTR protocol_json, LPCTSTR image_dir, bool clear_olds, int* sourceId);
		int WSOSYSTEM_DLL_API _stdcall getOctScanProtocolSnapshot(int sourceId, char* buffer, int size);

		int WSOSYSTEM_DLL_API _stdcall getOctPatternContentCount(int sourceId);
		int WSOSYSTEM_DLL_API _stdcall getOctPreviewContentCount(int sourceId);
		bool WSOSYSTEM_DLL_API _stdcall getOctPatternContentImage(int sourceId, int imageIdx, OctScanImageDescript* image);
		bool WSOSYSTEM_DLL_API _stdcall getOctPreviewContentImage(int sourceId, int imageIdx, OctScanImageDescript* image);

		bool WSOSYSTEM_DLL_API _stdcall getOctRetinaBsegmDescriptor(int sourceId, int imageIdx, OctRetinaBsegmDescriptor* desc);
		bool WSOSYSTEM_DLL_API _stdcall getOctCorneaBsegmDescriptor(int sourceId, int imageIdx, OctCorneaBsegmDescriptor* desc);
		bool WSOSYSTEM_DLL_API _stdcall getOctRetinaBsegmTraits(int sourceId, int imageIdx, OctRetinaBsegmTraits* traits);
		bool WSOSYSTEM_DLL_API _stdcall getOctCorneaBsegmTraits(int sourceId, int imageIdx, OctCorneaBsegmTraits* traits);
		bool WSOSYSTEM_DLL_API _stdcall getOctBsegmLayerPoints(int sourceId, int imageIdx, OcularLayerType type, OctBsegmLayerPoints* layer);
		// Struct size self-check for the C# mirrors of the structs above; which is an
		// OctBsegmStructId. Returns 0 for an unknown id.
		int WSOSYSTEM_DLL_API _stdcall getOctBsegmStructSize(int which);

		bool WSOSYSTEM_DLL_API _stdcall getOctReportEnfaceImage(int reportId, OctLayerStratumParam param, OctEnfaceImageDescript* desc);
		bool WSOSYSTEM_DLL_API _stdcall getOctReportAngioImage(int reportId, OctLayerStratumParam param, OctAngioImageDescript* desc);
		bool WSOSYSTEM_DLL_API _stdcall getOctReportThicknessMap(int reportId, OctLayerStratumParam param, OctThicknessMapDescript* desc);
		bool WSOSYSTEM_DLL_API _stdcall getOctReportETDRSChart(int reportId, OctLayerStratumParam param, OctETDRSChartDescript* desc);
		bool WSOSYSTEM_DLL_API _stdcall getOctReportGCCThickChart(int reportId, OctLayerStratumParam param, OctGCCThickChartDescript* desc);
		bool WSOSYSTEM_DLL_API _stdcall getOctReportClockChart(int reportId, OctLayerStratumParam param, OctClockChartDescript* desc);
		bool WSOSYSTEM_DLL_API _stdcall getOctReportAngioChart(int reportId, OctLayerStratumParam param, OctAngioChartDescript* desc);
		// Angio B-scan decorrelation(flow) image of one line: float32 width x height, row-major,
		// owned by the native report (valid until the report is released).
		bool WSOSYSTEM_DLL_API _stdcall getOctReportAngioDecorrImage(int reportId, int lineIdx, int* width, int* height, const float** data);
		// Angio projection options: projection artifact removal (0/1) and noise reduction rate.
		bool WSOSYSTEM_DLL_API _stdcall getOctReportAngioOptions(int reportId, int* usePAR, float* noiseRate);
		bool WSOSYSTEM_DLL_API _stdcall setOctReportAngioOptions(int reportId, int usePAR, float noiseRate);
		// Angio Grid / Donut chart and FAZ (oct_angio::AngioGridChart / AngioDonutChart / AngioFAZ) on a caller-supplied
		// 8-bit angio image (row stride = width, e.g. from getOctReportAngioImage). Results never depend on the
		// angiogram's "last rendered" image. Values are what the native chart classes return.
		// Grid: density[9], 1 mm cells around the center, screen row-major.
		bool WSOSYSTEM_DLL_API _stdcall computeOctAngioGridChart(const unsigned char* bits, int width, int height,
			float rangeX, float rangeY, float centerX, float centerY, float threshold, float* density);
		// Donut: ring between the diameters split into sections[4] (screen top, right, bottom, left), superior/inferior
		// halves and total. No center value.
		bool WSOSYSTEM_DLL_API _stdcall computeOctAngioDonutChart(const unsigned char* bits, int width, int height,
			float rangeX, float rangeY, float centerX, float centerY, float innerDiam, float outerDiam, float threshold,
			float* sections, float* superior, float* inferior, float* total);
		// FAZ: area (mm^2), perimeter (mm) and outline points in mm (scan center 0, x right, y down) as x,y pairs.
		// numPoints: in = capacity of pointsMm (pairs), out = number of outline points. false = FAZ not found.
		bool WSOSYSTEM_DLL_API _stdcall computeOctAngioFAZ(const unsigned char* bits, int width, int height,
			float rangeX, float rangeY, float fazThreshold, float* areaMm2, float* perimeterMm, float* pointsMm, int* numPoints);
		bool WSOSYSTEM_DLL_API _stdcall getOctReportMacularSummary(int reportId, OctMacularSummaryDescript* desc);
		bool WSOSYSTEM_DLL_API _stdcall getOctReportOpticDiscSummary(int reportId, OctOpticDiscSummaryDescript* desc);
		bool WSOSYSTEM_DLL_API _stdcall getOctReportProtocolDescript(int reportId, OctProtocolDescript* desc);

		bool WSOSYSTEM_DLL_API _stdcall getOctResultProtocolInitParam(int sourceId, OctProtocolInitParam* param);
		bool WSOSYSTEM_DLL_API _stdcall getOctReportProtocolInitParam(int reportId, OctProtocolInitParam* param);
	}
}