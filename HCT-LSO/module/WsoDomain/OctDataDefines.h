#pragma once

#include "WsoDomain2.h"

#include <functional>
#include <string>

namespace wso_domain
{
	constexpr unsigned short NUMBER_OF_CORNEA_LAYERS = 2;
	// OcularLayerType ILM to BRM, walked as one consecutive range.
	constexpr unsigned short NUMBER_OF_RETINA_LAYERS = 9;

	constexpr int LAYER_POINT_INVALID = -1;

	constexpr double RETINA_REFLECTIVE_INDEX = 1.36;
	constexpr double CORNEA_REFLECTIVE_INDEX = 1.376;
	constexpr double CORNEA_KERATO_REFLECTIVE_INDEX = 1.3375;
	constexpr double CORNEA_AQUEOUS_HUMOUR_REFLECTIVE_INDEX = 1.336;
	constexpr double INAIR_REFLECTIVE_INDEX = 1.0;

	constexpr float RETINA_SCAN_PIXEL_RESOLUTION = 3.03f; // 2.95f;
	constexpr float CORNEA_SCAN_PIXEL_RESOLUTION = 3.00f; // 3.03f;
	constexpr float INAIR_SCAN_PIXEL_RESOLUTION = (float)(CORNEA_SCAN_PIXEL_RESOLUTION * CORNEA_REFLECTIVE_INDEX);

	constexpr float ONH_DISC_MASK_VALUE = -1.0f;
	constexpr float ONH_CUP_MASK_VALUE = -2.0f;

	constexpr float MACULAR_CENTER_CIRCLE_SIZE = (1.0f * 1.1f);
	constexpr float MACULAR_INNER_CIRCLE_SIZE = (3.0f * 1.1f); // 2.0f;
	constexpr float MACULAR_OUTER_CIRCLE_SIZE = (6.0f * 1.1f); // 3.0f;
	constexpr int RETINA_THICKNESS_CHART_SECTORS = 4;

	constexpr float ONH_DISC_RNFL_CIRCLE_SIZE = (3.45f);
	constexpr float ONH_DISC_RNFL_345_SIZE = (3.45f * 1.1f);
	constexpr float ONH_DISC_RNFL_345_SIZE2 = 3.45f;
	constexpr int ONH_DISC_RNFL_CLOCKS = 12;
	constexpr int ONH_DISC_RNFL_QUADS = 4;

	constexpr float CORNEA_CENTER_CIRCLE_SIZE = 2.0f;
	constexpr float CORNEA_INNER_CIRCLE_SIZE = 5.0f;
	constexpr float CORNEA_OUTER_CIRCLE_SIZE = 6.0f;
	constexpr int CORNEA_THICKNESS_CHART_SECTORS = 8;

	constexpr float CHART_PERCENTILE_1 = (0.01f - 0.001f);
	constexpr float CHART_PERCENTILE_5 = (0.05f - 0.001f);
	constexpr float CHART_PERCENTILE_95 = (0.95f - 0.001f);
	constexpr float CHART_PERCENTILE_99 = (0.99f - 0.001f);
	constexpr float CHART_PERCENTILE_100 = (1.00f - 0.001f);

	constexpr int TOPO_CALIBRATION_DATA_SIZE = 1024;
	constexpr int TOPO_BSCAN_COUNT = 16;


	enum class RetinaLayerType : int
	{
		NONE = 0,
		ILM = 101,
		NFL = 102,
		IOS = 103,
		RPE = 104,
		CHOROID = 105,
		INNER,
		OUTER
	};


	enum class OcularLayerType : int
	{
		UNKNOWN = 0,
		ILM = 101,
		NFL = 102,
		GCL = 103,
		IPL = 104,
		OPL = 105,
		IOS = 106,
		RPE = 107,
		OPR = 108,
		BRM = 109,
		BMO = 110,		//baseline for disc BMO Imgae
		EPI = 201,
		BOW = 202,
		END = 203,
		INNER = 1,
		OUTER = 2
	};

	static_assert(static_cast<int>(OcularLayerType::BRM) - static_cast<int>(OcularLayerType::ILM) + 1 == NUMBER_OF_RETINA_LAYERS,
		"NUMBER_OF_RETINA_LAYERS must cover OcularLayerType ILM to BRM");


	inline std::string WSODOMAIN_DLL_API LayerTypeToString(OcularLayerType type)
	{
		if (type == OcularLayerType::ILM) {
			return "ILM";
		}
		if (type == OcularLayerType::NFL) {
			return "NFL";
		}
		if (type == OcularLayerType::GCL) {
			return "GCL";
		}
		if (type == OcularLayerType::IPL) {
			return "IPL";
		}
		if (type == OcularLayerType::OPL) {
			return "OPL";
		}
		if (type == OcularLayerType::IOS) {
			return "IOS";
		}
		if (type == OcularLayerType::RPE) {
			return "RPE";
		}
		if (type == OcularLayerType::OPR) {
			return "OPR";
		}
		if (type == OcularLayerType::BRM) {
			return "BRM";
		}
		if (type == OcularLayerType::BRM) {
			return "BRM";
		}
		if (type == OcularLayerType::EPI) {
			return "EPI";
		}
		if (type == OcularLayerType::BOW) {
			return "BOW";
		}
		if (type == OcularLayerType::END) {
			return "END";
		}
		return "Unknown";
	};
}