#include "pch.h"
#include "exts_oct_analysis.h"
#include "OctAnalysis.h"
#include "OctArchive.h"
#include "AngioFAZ.h"



bool WSOSYSTEM_DLL_API _stdcall wso_system::isOctScanProtocolResultReady(void)
{
	if (auto* p = OctArchive::getInstance(); p) {
		if (p->isProtocolResultValid()) {
			return true;
		}
	}
	return false;
}

void WSOSYSTEM_DLL_API _stdcall wso_system::clearAllOctScanDataSources(void)
{
	if (auto* p = OctAnalysis::getInstance(); p) {
		p->clearAllDataSources();
	}
}

void WSOSYSTEM_DLL_API _stdcall wso_system::clearAllOctScanDataReports(void)
{
	if (auto* p = OctAnalysis::getInstance(); p) {
		p->clearAllScanReports();
	}
}

bool WSOSYSTEM_DLL_API _stdcall wso_system::isOctScanDataSourceValid(int sourceId)
{
	if (auto* p = OctAnalysis::getInstance(); p) {
		auto result = p->checkIfDataSourceValid(sourceId);
		return result;
	}
	return false;
}

bool WSOSYSTEM_DLL_API _stdcall wso_system::isOctScanDataReportValid(int reportId)
{
	if (auto* p = OctAnalysis::getInstance(); p) {
		auto result = p->checkIfScanReportValid(reportId);
		return result;
	}
	return false;
}

bool WSOSYSTEM_DLL_API _stdcall wso_system::processOctScanProtocolResult(bool segment, bool clear_olds, int* sourceId)
{
	if (auto* p = OctAnalysis::getInstance(); p) {
		return p->processScanningResult(segment, clear_olds, *sourceId);
	}
	return false;
}

bool WSOSYSTEM_DLL_API _stdcall wso_system::analyzeOctScanProtocolData(int sourceId, bool segment, int* reportId)
{
	if (auto* p = OctAnalysis::getInstance(); p) {
		return p->analyzeProtocolData(sourceId, segment, *reportId);
	}
	return false;
}

bool WSOSYSTEM_DLL_API _stdcall wso_system::segmentOctScanProtocolData(int sourceId)
{
	if (auto* p = OctAnalysis::getInstance(); p) {
		return p->segmentProtocolData(sourceId);
	}
	return false;
}

bool WSOSYSTEM_DLL_API _stdcall wso_system::importOctScanProtocolResult(LPCTSTR dir_path, bool clear_olds, int* sourceId)
{
	if (auto* p = OctAnalysis::getInstance(); p) {
		auto path = std::wstring(dir_path);
		auto flag = p->importProtocolResult(path, clear_olds, *sourceId);
		return flag;
	}
	return false;
}

bool WSOSYSTEM_DLL_API _stdcall wso_system::exportOctScanProtocolResult(LPCTSTR dir_path, LPTSTR out_path, int sourceId)
{
	if (auto* p = OctAnalysis::getInstance(); p) {
		auto dir_str = std::wstring(dir_path);
		auto out_str = std::wstring();
		auto flag = p->exportProtocolResult(dir_str, out_str, sourceId);
		if (flag) {
			wcsncpy_s((wchar_t*)out_path, 512, out_str.c_str(), out_str.length());
		}
		return flag;
	}
	return false;
}

bool WSOSYSTEM_DLL_API _stdcall wso_system::exportOctScanProtocolResultToDir(LPCTSTR dir_path, int sourceId)
{
	if (auto* p = OctAnalysis::getInstance(); p) {
		auto dir_str = std::wstring(dir_path);
		auto out_str = std::wstring();
		return p->exportProtocolResult(dir_str, out_str, sourceId, true);
	}
	return false;
}

bool WSOSYSTEM_DLL_API _stdcall wso_system::importOctScanProtocolResultFromJson(LPCSTR protocol_json, LPCTSTR image_dir, bool clear_olds, int* sourceId)
{
	if (auto* p = OctAnalysis::getInstance(); p) {
		auto json_str = std::string(protocol_json);
		auto dir_str = std::wstring(image_dir);
		return p->importProtocolResultJson(json_str, dir_str, clear_olds, *sourceId);
	}
	return false;
}

int WSOSYSTEM_DLL_API _stdcall wso_system::getOctScanProtocolSnapshot(int sourceId, char* buffer, int size)
{
	if (auto* p = OctAnalysis::getInstance(); p) {
		auto json_str = std::string();
		if (p->getProtocolSnapshotJson(sourceId, json_str)) {
			auto length = (int)json_str.length();
			if (buffer != nullptr && size > length) {
				memcpy(buffer, json_str.c_str(), length + 1);
			}
			return length;
		}
	}
	return -1;
}

int WSOSYSTEM_DLL_API _stdcall wso_system::getOctPatternContentCount(int sourceId)
{
	if (auto* p = OctAnalysis::getInstance(); p) {
		if (auto* data = p->getProtocolSource(sourceId); data) {
			return data->getPatternContentCount();
		}
	}
	return 0;
}

int WSOSYSTEM_DLL_API _stdcall wso_system::getOctPreviewContentCount(int sourceId)
{
	if (auto* p = OctAnalysis::getInstance(); p) {
		if (auto* data = p->getProtocolSource(sourceId); data) {
			return data->getPreviewContentCount();
		}
	}
	return 0;
}

bool WSOSYSTEM_DLL_API _stdcall wso_system::getOctPatternContentImage(int sourceId, int imageIdx, OctScanImageDescript* image)
{
	if (auto* p = OctAnalysis::getInstance(); p) {
		if (auto* data = p->getProtocolSource(sourceId); data) {
			if (auto* desc = data->getPatternImageDescript(imageIdx); desc) {
				memcpy(image, desc, sizeof(OctScanImageDescript));
				return true;
			}
		}
	}
	return false;
}

bool WSOSYSTEM_DLL_API _stdcall wso_system::getOctPreviewContentImage(int sourceId, int imageIdx, OctScanImageDescript* image)
{
	if (auto* p = OctAnalysis::getInstance(); p) {
		if (auto* data = p->getProtocolSource(sourceId); data) {
			if (auto* desc = data->getPreviewImageDescript(imageIdx); desc) {
				memcpy(image, desc, sizeof(OctScanImageDescript));
				return true;
			}
		}
	}
	return false;
}

bool WSOSYSTEM_DLL_API _stdcall wso_system::getOctRetinaBsegmDescriptor(int sourceId, int imageIdx, OctRetinaBsegmDescriptor* desc)
{
	if (auto* p = OctAnalysis::getInstance(); p) {
		if (auto* data = p->getProtocolSource(sourceId); data) {
			int sectIdx = imageIdx;
			if (data->getRetinaBsegmDescriptor(sectIdx, 0, *desc)) {
				return true;
			}
		}
	}
	return false;
}

bool WSOSYSTEM_DLL_API _stdcall wso_system::getOctCorneaBsegmDescriptor(int sourceId, int imageIdx, OctCorneaBsegmDescriptor* desc)
{
	if (auto* p = OctAnalysis::getInstance(); p) {
		if (auto* data = p->getProtocolSource(sourceId); data) {
			int sectIdx = imageIdx;
			if (data->getCorneaBsegmDescriptor(sectIdx, 0, *desc)) {
				return true;
			}
		}
	}
	return false;
}

bool WSOSYSTEM_DLL_API _stdcall wso_system::getOctRetinaBsegmTraits(int sourceId, int imageIdx, OctRetinaBsegmTraits* traits)
{
	if (auto* p = OctAnalysis::getInstance(); p) {
		if (auto* data = p->getProtocolSource(sourceId); data) {
			int sectIdx = imageIdx;
			if (data->getRetinaBsegmTraits(sectIdx, 0, *traits)) {
				return true;
			}
		}
	}
	return false;
}


bool WSOSYSTEM_DLL_API _stdcall wso_system::getOctCorneaBsegmTraits(int sourceId, int imageIdx, OctCorneaBsegmTraits* traits)
{
	if (auto* p = OctAnalysis::getInstance(); p) {
		if (auto* data = p->getProtocolSource(sourceId); data) {
			int sectIdx = imageIdx;
			if (data->getCorneaBsegmTraits(sectIdx, 0, *traits)) {
				return true;
			}
		}
	}
	return false;
}


bool WSOSYSTEM_DLL_API _stdcall wso_system::getOctBsegmLayerPoints(int sourceId, int imageIdx, OcularLayerType type, OctBsegmLayerPoints* layer)
{
	if (auto* p = OctAnalysis::getInstance(); p) {
		if (auto* data = p->getProtocolSource(sourceId); data) {
			int sectIdx = imageIdx;
			if (data->getBsegmLayerPoints(sectIdx, 0, type, *layer)) {
				return true;
			}
		}
	}
	return false;
}


int WSOSYSTEM_DLL_API _stdcall wso_system::getOctBsegmStructSize(int which)
{
	switch (static_cast<OctBsegmStructId>(which)) {
	case OctBsegmStructId::RETINA_DESCRIPTOR:
		return static_cast<int>(sizeof(OctRetinaBsegmDescriptor));
	case OctBsegmStructId::CORNEA_DESCRIPTOR:
		return static_cast<int>(sizeof(OctCorneaBsegmDescriptor));
	case OctBsegmStructId::LAYER_POINTS:
		return static_cast<int>(sizeof(OctBsegmLayerPoints));
	case OctBsegmStructId::RETINA_TRAITS:
		return static_cast<int>(sizeof(OctRetinaBsegmTraits));
	case OctBsegmStructId::CORNEA_TRAITS:
		return static_cast<int>(sizeof(OctCorneaBsegmTraits));
	}
	return 0;
}


bool WSOSYSTEM_DLL_API _stdcall wso_system::getOctReportEnfaceImage(int reportId, OctLayerStratumParam param, OctEnfaceImageDescript* desc)
{
	if (auto* p = OctAnalysis::getInstance(); p) {
		if (p->produceEnfaceImage(reportId, param, *desc)) {
			return true;
		}
	}
	return false;
}

bool WSOSYSTEM_DLL_API _stdcall wso_system::getOctReportAngioImage(int reportId, OctLayerStratumParam param, OctAngioImageDescript* desc)
{
	if (auto* p = OctAnalysis::getInstance(); p) {
		if (p->produceAngioImage(reportId, param, *desc)) {
			return true;
		}
	}
	return false;
}

bool WSOSYSTEM_DLL_API _stdcall wso_system::getOctReportAngioDecorrImage(int reportId, int lineIdx, int* width, int* height, const float** data)
{
	if (!width || !height || !data) {
		return false;
	}
	if (auto* p = OctAnalysis::getInstance(); p) {
		return p->getAngioDecorrImage(reportId, lineIdx, *width, *height, *data);
	}
	return false;
}

bool WSOSYSTEM_DLL_API _stdcall wso_system::getOctReportAngioOptions(int reportId, int* usePAR, float* noiseRate)
{
	if (!usePAR || !noiseRate) {
		return false;
	}
	if (auto* p = OctAnalysis::getInstance(); p) {
		bool par = false;
		if (p->getAngioOptions(reportId, par, *noiseRate)) {
			*usePAR = par ? 1 : 0;
			return true;
		}
	}
	return false;
}

bool WSOSYSTEM_DLL_API _stdcall wso_system::setOctReportAngioOptions(int reportId, int usePAR, float noiseRate)
{
	if (auto* p = OctAnalysis::getInstance(); p) {
		return p->setAngioOptions(reportId, usePAR != 0, noiseRate);
	}
	return false;
}

namespace
{
	bool loadAngioImage(const unsigned char* bits, int width, int height, float rangeX, float rangeY, cpp_util::CvImage& image)
	{
		return bits && width > 0 && height > 0 && rangeX > 0.0f && rangeY > 0.0f && image.fromBitsData(bits, width, height);
	}
}

bool WSOSYSTEM_DLL_API _stdcall wso_system::computeOctAngioGridChart(const unsigned char* bits, int width, int height,
	float rangeX, float rangeY, float centerX, float centerY, float threshold, float* density)
{
	cpp_util::CvImage image;
	if (!density || !loadAngioImage(bits, width, height, rangeX, rangeY, image)) {
		return false;
	}
	oct_angio::AngioGridChart chart;
	chart.setupAngioChart(image, rangeX, rangeY, width, height);
	chart.setCenterPosition(centerX, centerY);
	chart.setSectionSize(1.0f);
	chart.setThreshold(threshold);
	if (!chart.updateAngioChart()) {
		return false;
	}
	for (int i = 0; i < 9; i++) {
		density[i] = chart.densitySection(i);
	}
	return true;
}

bool WSOSYSTEM_DLL_API _stdcall wso_system::computeOctAngioDonutChart(const unsigned char* bits, int width, int height,
	float rangeX, float rangeY, float centerX, float centerY, float innerDiam, float outerDiam, float threshold,
	float* sections, float* superior, float* inferior, float* total)
{
	cpp_util::CvImage image;
	if (!sections || !superior || !inferior || !total || !loadAngioImage(bits, width, height, rangeX, rangeY, image)) {
		return false;
	}
	oct_angio::AngioDonutChart chart;
	chart.setupAngioChart(image, rangeX, rangeY, width, height);
	chart.setCenterPosition(centerX, centerY);
	chart.setSectionDiameters(innerDiam, outerDiam);
	chart.setThreshold(threshold);
	if (!chart.updateAngioChart()) {
		return false;
	}
	for (int i = 0; i < 4; i++) {
		sections[i] = chart.densitySection(i);
	}
	*superior = chart.densitySuperior();
	*inferior = chart.densityInferior();
	*total = chart.densityTotal();
	return true;
}

bool WSOSYSTEM_DLL_API _stdcall wso_system::computeOctAngioFAZ(const unsigned char* bits, int width, int height,
	float rangeX, float rangeY, float fazThreshold, float* areaMm2, float* perimeterMm, float* pointsMm, int* numPoints)
{
	cpp_util::CvImage image;
	if (!areaMm2 || !perimeterMm || !numPoints || !loadAngioImage(bits, width, height, rangeX, rangeY, image)) {
		return false;
	}
	const int capacity = *numPoints;
	*numPoints = 0;

	oct_angio::AngioFAZ faz;
	faz.setupAngioFAZ(image, fazThreshold);
	if (!faz.preprocessingImage() || !faz.calculateFAZ()) {
		return false;
	}

	// Pixel -> mm with the per-axis scale. The perimeter uses the geometric mean, exact only for square pixels.
	const float pxPerMmX = width / rangeX;
	const float pxPerMmY = height / rangeY;
	*areaMm2 = (float)(faz.getFazArea() / (pxPerMmX * pxPerMmY));
	*perimeterMm = (float)(faz.getFazPerimeter() / std::sqrt(pxPerMmX * pxPerMmY));
	const auto points = faz.getFazPoint();
	const int count = (int)points.size();
	if (pointsMm) {
		for (int i = 0; i < count && i < capacity; i++) {
			pointsMm[i * 2] = (points[i].first + 0.5f) / pxPerMmX - rangeX * 0.5f;
			pointsMm[i * 2 + 1] = (points[i].second + 0.5f) / pxPerMmY - rangeY * 0.5f;
		}
	}
	*numPoints = count;
	return true;
}

bool WSOSYSTEM_DLL_API _stdcall wso_system::getOctReportThicknessMap(int reportId, OctLayerStratumParam param, OctThicknessMapDescript* desc)
{
	if (auto* p = OctAnalysis::getInstance(); p) {
		if (p->getThicknessMap(reportId, param, *desc)) {
			return true;
		}
	}
	return false;
}

bool WSOSYSTEM_DLL_API _stdcall wso_system::getOctReportETDRSChart(int reportId, OctLayerStratumParam param, OctETDRSChartDescript* desc)
{
	if (auto* p = OctAnalysis::getInstance(); p) {
		if (p->getETDRSChart(reportId, param, *desc)) {
			return true;
		}
	}
	return false;
}

bool WSOSYSTEM_DLL_API _stdcall wso_system::getOctReportGCCThickChart(int reportId, OctLayerStratumParam param, OctGCCThickChartDescript* desc)
{
	if (auto* p = OctAnalysis::getInstance(); p) {
		if (p->getGCCThickChart(reportId, param, *desc)) {
			return true;
		}
	}
	return false;
}

bool WSOSYSTEM_DLL_API _stdcall wso_system::getOctReportClockChart(int reportId, OctLayerStratumParam param, OctClockChartDescript* desc)
{
	if (auto* p = OctAnalysis::getInstance(); p) {
		if (p->getClockChart(reportId, param, *desc)) {
			return true;
		}
	}
	return false;
}

bool WSOSYSTEM_DLL_API _stdcall wso_system::getOctReportAngioChart(int reportId, OctLayerStratumParam param, OctAngioChartDescript* desc)
{
	if (auto* p = OctAnalysis::getInstance(); p) {
		if (p->getAngioChart(reportId, param, *desc)) {
			return true;
		}
	}
	return false;
}

bool WSOSYSTEM_DLL_API _stdcall wso_system::getOctReportMacularSummary(int reportId, OctMacularSummaryDescript* desc)
{
	if (auto* p = OctAnalysis::getInstance(); p) {
		if (p->getMacularSummary(reportId, *desc)) {
			return true;
		}
	}
	return false;
}

bool WSOSYSTEM_DLL_API _stdcall wso_system::getOctReportOpticDiscSummary(int reportId, OctOpticDiscSummaryDescript* desc)
{
	if (auto* p = OctAnalysis::getInstance(); p) {
		if (p->getOpticDiscSummary(reportId, *desc)) {
			return true;
		}
	}
	return false;
}

bool WSOSYSTEM_DLL_API _stdcall wso_system::getOctReportProtocolDescript(int reportId, OctProtocolDescript* desc)
{
	if (auto* p = OctAnalysis::getInstance(); p) {
		if (p->getReportProtocolDescript(reportId, *desc)) {
			return true;
		}
	}
	return false;
}

bool WSOSYSTEM_DLL_API _stdcall wso_system::getOctResultProtocolInitParam(int sourceId, OctProtocolInitParam* param)
{
	if (auto* p = OctAnalysis::getInstance(); p) {
		if (auto* data = p->getProtocolSource(sourceId); data) {
			data->getScanProtocol().fetchToInitParam(*param);
			return true;
		}
	}
	return false;
}

bool WSOSYSTEM_DLL_API _stdcall wso_system::getOctReportProtocolInitParam(int reportId, OctProtocolInitParam* param)
{
	if (auto* p = OctAnalysis::getInstance(); p) {
		if (auto* report = p->getProtocolReport(reportId); report) {
			if (auto* proto = report->getProtocolSource(); proto) {
				proto->getScanProtocol().fetchToInitParam(*param);
				return true;
			}
		}
	}
	return false;
}
