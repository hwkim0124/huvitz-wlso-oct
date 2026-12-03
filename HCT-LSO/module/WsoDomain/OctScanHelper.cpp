#include "pch.h"
#include "OctScanHelper.h"
#include "OctScanDefines.h"
#include "OctScanStructs.h"


using namespace wso_domain;


std::mutex OctScanHelper::singleMutex_;


struct OctScanHelper::OctScanHelperImpl
{
	std::map<OctPatternCode, OctPatternDescript> patternDescriptMap;
	std::map<OctPatternCode, std::string> patternNameMap;
	std::vector<OctPatternCode> patternCodeList;

	OctScanHelperImpl() {
		initializeOctScanHelperImpl();
	}

	void initializeOctScanHelperImpl(void) {
		patternNameMap = {
			{OctPatternCode::MACULAR_POINT, PATTERN_MACULAR_POINT_NAME },
			{OctPatternCode::MACULAR_LINE, PATTERN_MACULAR_LINE_NAME },
			{OctPatternCode::MACULAR_CROSS, PATTERN_MACULAR_CROSS_NAME },
			{OctPatternCode::MACULAR_RASTER, PATTERN_MACULAR_RASTER_NAME },
			{OctPatternCode::MACULAR_RADIAL, PATTERN_MACULAR_RADIAL_NAME },
			{OctPatternCode::MACULAR_CUBE, PATTERN_MACULAR_CUBE_NAME },
			{OctPatternCode::MACULAR_ANGIO, PATTERN_MACULAR_ANGIO_NAME },
			{OctPatternCode::MACULAR_MULTI_LINE, PATTERN_MACULAR_MULTI_LINE_NAME },
			{OctPatternCode::MACULAR_CROSS_LINE, PATTERN_MACULAR_CROSS_LINE_NAME },

			{OctPatternCode::DISC_POINT, PATTERN_DISC_POINT_NAME },
			{OctPatternCode::DISC_LINE, PATTERN_DISC_LINE_NAME }, 
			{OctPatternCode::DISC_CROSS, PATTERN_DISC_CROSS_NAME }, 
			{OctPatternCode::DISC_RASTER, PATTERN_DISC_RASTER_NAME },
			{OctPatternCode::DISC_RADIAL, PATTERN_DISC_RADIAL_NAME },
			{OctPatternCode::DISC_CIRCLE, PATTERN_DISC_CIRCLE_NAME },
			{OctPatternCode::DISC_CUBE, PATTERN_DISC_CUBE_NAME },
			{OctPatternCode::DISC_ANGIO, PATTERN_DISC_ANGIO_NAME },
			{OctPatternCode::DISC_MULTI_LINE, PATTERN_DISC_MULTI_LINE_NAME },
			{OctPatternCode::DISC_CROSS_LINE, PATTERN_DISC_CROSS_LINE_NAME }, 
			
			{OctPatternCode::FUNDUS_POINT, PATTERN_FUNDUS_POINT_NAME },	
			{OctPatternCode::FUNDUS_LINE, PATTERN_FUNDUS_LINE_NAME },
			{OctPatternCode::FUNDUS_CROSS, PATTERN_FUNDUS_CROSS_NAME },
			{OctPatternCode::FUNDUS_RASTER, PATTERN_FUNDUS_RASTER_NAME },
			{OctPatternCode::FUNDUS_RADIAL, PATTERN_FUNDUS_RADIAL_NAME },
			{OctPatternCode::FUNDUS_CUBE, PATTERN_FUNDUS_CUBE_NAME },
			{OctPatternCode::FUNDUS_ANGIO, PATTERN_FUNDUS_ANGIO_NAME },
			{OctPatternCode::FUNDUS_MULTI_LINE, PATTERN_FUNDUS_MULTI_LINE_NAME },
			{OctPatternCode::FUNDUS_CROSS_LINE, PATTERN_FUNDUS_CROSS_LINE_NAME },
			{ OctPatternCode::FUNDUS_FULL_LINE, PATTERN_FUNDUS_FULL_LINE_NAME },
			{OctPatternCode::FUNDUS_FULL_CROSS, PATTERN_FUNDUS_FULL_CROSS_NAME },
			{OctPatternCode::FUNDUS_FULL_MULTI, PATTERN_FUNDUS_FULL_MULTI_NAME },

			{OctPatternCode::ANTERIOR_POINT, PATTERN_ANTERIOR_POINT_NAME },
			{OctPatternCode::ANTERIOR_LINE, PATTERN_ANTERIOR_LINE_NAME },
			{OctPatternCode::ANTERIOR_CROSS, PATTERN_ANTERIOR_CROSS_NAME },
			{OctPatternCode::ANTERIOR_RADIAL, PATTERN_ANTERIOR_RADIAL_NAME },
			{OctPatternCode::ANTERIOR_CUBE, PATTERN_ANTERIOR_CUBE_NAME },
			{OctPatternCode::ANTERIOR_ANGIO, PATTERN_ANTERIOR_ANGIO_NAME },
			{OctPatternCode::ANTERIOR_CROSS_LINE, PATTERN_ANTERIOR_CROSS_LINE_NAME },
			{ OctPatternCode::ANTERIOR_FULL_LINE, PATTERN_ANTERIOR_FULL_LINE_NAME },
			{OctPatternCode::ANTERIOR_FULL_CROSS, PATTERN_ANTERIOR_FULL_CROSS_NAME },
			{OctPatternCode::ANTERIOR_FULL_RADIAL, PATTERN_ANTERIOR_FULL_RADIAL_NAME },
			{OctPatternCode::ANTERIOR_CHAMBER, PATTERN_ANTERIOR_CHAMBER_NAME }
		};

		patternCodeList = {
			OctPatternCode::MACULAR_POINT,
			OctPatternCode::MACULAR_LINE,
			OctPatternCode::MACULAR_CROSS,
			OctPatternCode::MACULAR_RASTER,
			OctPatternCode::MACULAR_RADIAL,
			OctPatternCode::MACULAR_CUBE,
			OctPatternCode::MACULAR_ANGIO,
			OctPatternCode::MACULAR_MULTI_LINE,
			OctPatternCode::MACULAR_CROSS_LINE,

			OctPatternCode::DISC_POINT,
			OctPatternCode::DISC_LINE,
			OctPatternCode::DISC_CROSS,
			OctPatternCode::DISC_RASTER,
			OctPatternCode::DISC_RADIAL,
			OctPatternCode::DISC_CIRCLE,
			OctPatternCode::DISC_CUBE,
			OctPatternCode::DISC_ANGIO,
			OctPatternCode::DISC_MULTI_LINE,
			OctPatternCode::DISC_CROSS_LINE,

			OctPatternCode::FUNDUS_LINE,	
			OctPatternCode::FUNDUS_CROSS,
			OctPatternCode::FUNDUS_RASTER,
			OctPatternCode::FUNDUS_RADIAL,
			OctPatternCode::FUNDUS_CUBE,
			OctPatternCode::FUNDUS_ANGIO,
			OctPatternCode::FUNDUS_MULTI_LINE,
			OctPatternCode::FUNDUS_CROSS_LINE,
			OctPatternCode::FUNDUS_FULL_LINE,
			OctPatternCode::FUNDUS_FULL_CROSS,
			OctPatternCode::FUNDUS_FULL_MULTI,

			OctPatternCode::ANTERIOR_POINT,
			OctPatternCode::ANTERIOR_LINE,
			OctPatternCode::ANTERIOR_CROSS,
			OctPatternCode::ANTERIOR_RADIAL,
			OctPatternCode::ANTERIOR_CUBE,
			OctPatternCode::ANTERIOR_ANGIO,
			OctPatternCode::ANTERIOR_CROSS_LINE,
			OctPatternCode::ANTERIOR_FULL_LINE,
			OctPatternCode::ANTERIOR_FULL_CROSS,
			OctPatternCode::ANTERIOR_FULL_RADIAL, 
			OctPatternCode::ANTERIOR_CHAMBER
		};

		patternDescriptMap = {
			{ OctPatternCode::MACULAR_POINT,{ OctPatternCode::MACULAR_POINT, OctPatternType::POINT, EyeRegion::MACULAR, "Macular Point" } },
			{ OctPatternCode::MACULAR_LINE,{ OctPatternCode::MACULAR_LINE, OctPatternType::LINE, EyeRegion::MACULAR, "Macular Line" } },
			{ OctPatternCode::MACULAR_CROSS,{ OctPatternCode::MACULAR_CROSS, OctPatternType::CROSS, EyeRegion::MACULAR, "Macular Cross" } },
			{ OctPatternCode::MACULAR_RASTER,{ OctPatternCode::MACULAR_RASTER, OctPatternType::RASTER, EyeRegion::MACULAR, "Macular Raster" } },
			{ OctPatternCode::MACULAR_RADIAL,{ OctPatternCode::MACULAR_RADIAL, OctPatternType::RADIAL, EyeRegion::MACULAR, "Macular Radial" } },
			{ OctPatternCode::MACULAR_CUBE,{ OctPatternCode::MACULAR_CUBE, OctPatternType::CUBE, EyeRegion::MACULAR, "Macular Cube" } },
			{ OctPatternCode::MACULAR_ANGIO,{ OctPatternCode::MACULAR_ANGIO, OctPatternType::ANGIO, EyeRegion::MACULAR, "Macular Angio" } },
			{ OctPatternCode::MACULAR_CROSS_LINE,{ OctPatternCode::MACULAR_CROSS_LINE, OctPatternType::CROSS_LINE, EyeRegion::MACULAR, "Macular Cross-Line" } },
			{ OctPatternCode::MACULAR_MULTI_LINE,{ OctPatternCode::MACULAR_MULTI_LINE, OctPatternType::MULTI_LINE, EyeRegion::MACULAR, "Macular Multi-Line" } },

			// { OctPatternCode::DISC_POINT,{ OctPatternCode::DISC_POINT, OctPatternType::POINT, EyeRegion::OPTIC_DISC, "Optic Disc Point" } },
			// { OctPatternCode::DISC_LINE,{ OctPatternCode::DISC_LINE, OctPatternType::LINE, EyeRegion::OPTIC_DISC, "Optic Disc Line" } },
			// { OctPatternCode::DISC_CROSS,{ OctPatternCode::DISC_CROSS, OctPatternType::CROSS, EyeRegion::OPTIC_DISC, "Optic Disc Cross" } },
			// { OctPatternCode::DISC_RASTER,{ OctPatternCode::DISC_RASTER, OctPatternType::RASTER, EyeRegion::OPTIC_DISC, "Optic Disc Raster" } },
			{ OctPatternCode::DISC_RADIAL,{ OctPatternCode::DISC_RADIAL, OctPatternType::RADIAL, EyeRegion::OPTIC_DISC, "Optic Disc Radial" } },
			{ OctPatternCode::DISC_CIRCLE,{ OctPatternCode::DISC_CIRCLE, OctPatternType::CIRCLE, EyeRegion::OPTIC_DISC, "Optic Disc Circle" } },
			{ OctPatternCode::DISC_CUBE,{ OctPatternCode::DISC_CUBE, OctPatternType::CUBE, EyeRegion::OPTIC_DISC, "Optic Disc Cube" } },
			{ OctPatternCode::DISC_ANGIO,{ OctPatternCode::DISC_ANGIO, OctPatternType::ANGIO, EyeRegion::OPTIC_DISC, "Optic Disc Angio" } },
			{ OctPatternCode::DISC_CROSS_LINE,{ OctPatternCode::DISC_CROSS_LINE, OctPatternType::CROSS_LINE, EyeRegion::OPTIC_DISC, "Optic Disc Cross-Line" } },
			{ OctPatternCode::DISC_MULTI_LINE,{ OctPatternCode::DISC_MULTI_LINE, OctPatternType::MULTI_LINE, EyeRegion::OPTIC_DISC, "Optic Disc Multi-Line" } },

			//{ OctPatternCode::FUNDUS_POINT,{ OctPatternCode::FUNDUS_POINT, OctPatternType::POINT, EyeRegion::OPTIC_DISC, "Fundus Point" } },
			// { OctPatternCode::FUNDUS_LINE,{ OctPatternCode::FUNDUS_LINE, OctPatternType::LINE, EyeRegion::OPTIC_DISC, "Fundus Line" } },
			// { OctPatternCode::FUNDUS_CROSS,{ OctPatternCode::FUNDUS_CROSS, OctPatternType::CROSS, EyeRegion::OPTIC_DISC, "Fundus Cross" } },
			// { OctPatternCode::FUNDUS_RASTER,{ OctPatternCode::FUNDUS_RASTER, OctPatternType::RASTER, EyeRegion::OPTIC_DISC, "Fundus Raster" } },
			{ OctPatternCode::FUNDUS_RADIAL,{ OctPatternCode::FUNDUS_RADIAL, OctPatternType::RADIAL, EyeRegion::FUNDUS, "Fundus Radial" } },
			{ OctPatternCode::FUNDUS_CUBE,{ OctPatternCode::FUNDUS_CUBE, OctPatternType::CUBE, EyeRegion::FUNDUS, "Fundus Cube" } },
			{ OctPatternCode::FUNDUS_ANGIO,{ OctPatternCode::FUNDUS_ANGIO, OctPatternType::ANGIO, EyeRegion::FUNDUS, "Fundus Angio" } },
			{ OctPatternCode::FUNDUS_MULTI_LINE,{ OctPatternCode::FUNDUS_MULTI_LINE, OctPatternType::MULTI_LINE, EyeRegion::FUNDUS, "Fundus Multi-Line" } },
			{ OctPatternCode::FUNDUS_CROSS_LINE,{ OctPatternCode::FUNDUS_CROSS_LINE, OctPatternType::CROSS_LINE, EyeRegion::FUNDUS, "Fundus Cross-Line" } },
			{ OctPatternCode::FUNDUS_FULL_LINE,{ OctPatternCode::FUNDUS_FULL_LINE, OctPatternType::LINE, EyeRegion::FUNDUS, "Fundus Full Line" } },
			{ OctPatternCode::FUNDUS_FULL_CROSS,{ OctPatternCode::FUNDUS_FULL_CROSS, OctPatternType::CROSS_LINE, EyeRegion::FUNDUS, "Fundus Full Cross" } },	
			{ OctPatternCode::FUNDUS_FULL_MULTI,{ OctPatternCode::FUNDUS_FULL_MULTI, OctPatternType::MULTI_LINE, EyeRegion::FUNDUS, "Fundus Full Multi" } },

			{OctPatternCode::ANTERIOR_POINT, { OctPatternCode::ANTERIOR_POINT, OctPatternType::POINT, EyeRegion::CORNEA, "Anterior Point" }},
			{OctPatternCode::ANTERIOR_LINE, { OctPatternCode::ANTERIOR_LINE, OctPatternType::LINE, EyeRegion::CORNEA, "Anterior Line" }},
			{OctPatternCode::ANTERIOR_CROSS, { OctPatternCode::ANTERIOR_CROSS, OctPatternType::CROSS, EyeRegion::CORNEA, "Anterior Cross" }},
			{OctPatternCode::ANTERIOR_RADIAL, { OctPatternCode::ANTERIOR_RADIAL, OctPatternType::RADIAL, EyeRegion::CORNEA, "Anterior Radial" }},
			{OctPatternCode::ANTERIOR_CUBE, { OctPatternCode::ANTERIOR_CUBE, OctPatternType::CUBE, EyeRegion::CORNEA, "Anterior Cube" }}, 
			{OctPatternCode::ANTERIOR_ANGIO,{ OctPatternCode::ANTERIOR_ANGIO, OctPatternType::ANGIO, EyeRegion::CORNEA, "Anterior Angio" } }, 
			{OctPatternCode::ANTERIOR_CROSS_LINE,{ OctPatternCode::ANTERIOR_CROSS_LINE, OctPatternType::CROSS, EyeRegion::CORNEA, "Anterior Cross-Line" } },
			{OctPatternCode::ANTERIOR_FULL_LINE,{ OctPatternCode::ANTERIOR_FULL_LINE, OctPatternType::LINE, EyeRegion::CORNEA, "Anterior Full Line" } },
			{OctPatternCode::ANTERIOR_FULL_CROSS,{ OctPatternCode::ANTERIOR_FULL_CROSS, OctPatternType::CROSS_LINE, EyeRegion::CORNEA, "Anterior Full Cross" } },
			{OctPatternCode::ANTERIOR_FULL_RADIAL,{ OctPatternCode::ANTERIOR_FULL_RADIAL, OctPatternType::RADIAL, EyeRegion::CORNEA, "Anterior Full Radial" } },
			{OctPatternCode::ANTERIOR_CHAMBER,{ OctPatternCode::ANTERIOR_CHAMBER, OctPatternType::LINE, EyeRegion::CORNEA, "Anterior Chamber" } }
		};
	}
};


wso_domain::OctScanHelper::OctScanHelper() :
	d_ptr(std::make_unique<OctScanHelperImpl>())
{
}


wso_domain::OctScanHelper::~OctScanHelper()
{
}


OctScanHelper* wso_domain::OctScanHelper::getInstance(void)
{
	// Instance is constructed by public static method.
	// Static local variable initialization is thread-safe 
	// and will be initailized only once. 
	static OctScanHelper instance;
	return &instance;
}

int wso_domain::OctScanHelper::getScanPatternCount(bool not_point)
{
int count = 0;
	for (const auto& pattern : impl().patternDescriptMap) {
		if (not_point && pattern.second.patternType == OctPatternType::POINT) {
			continue;
		}
		count++;
	}
	return count;
}

int wso_domain::OctScanHelper::getScanPatternList(vector<OctPatternDescript>& list, bool not_point)
{
	list.clear();
	for (const auto& pattern : impl().patternDescriptMap) {
		if (not_point && pattern.second.patternType == OctPatternType::POINT) {
			continue;
		}
		list.push_back(pattern.second);
	}
	return (int)list.size();
}

int wso_domain::OctScanHelper::getScanPatternList(vector<OctPatternDescript>& list, EyeRegion region, bool not_point)
{
	list.clear();
	for (const auto& pattern : impl().patternDescriptMap) {
		if (pattern.second.eyeRegion == region) {
			if (not_point && pattern.second.patternType == OctPatternType::POINT) {
				continue;
			}
			list.push_back(pattern.second);
		}
	}
	return (int)list.size();
}

int wso_domain::OctScanHelper::getScanPatternListForExam(vector<OctPatternDescript>& list)
{
	vector<OctPatternCode> codes;
	codes.push_back(OctPatternCode::MACULAR_CROSS_LINE);
	codes.push_back(OctPatternCode::MACULAR_MULTI_LINE);
	codes.push_back(OctPatternCode::MACULAR_RADIAL);
	codes.push_back(OctPatternCode::MACULAR_CUBE);
	codes.push_back(OctPatternCode::MACULAR_ANGIO);

	codes.push_back(OctPatternCode::DISC_CROSS_LINE);
	codes.push_back(OctPatternCode::DISC_MULTI_LINE);
	codes.push_back(OctPatternCode::DISC_RADIAL);
	codes.push_back(OctPatternCode::DISC_CUBE);	
	codes.push_back(OctPatternCode::DISC_ANGIO);

	codes.push_back(OctPatternCode::FUNDUS_CROSS_LINE);
	codes.push_back(OctPatternCode::FUNDUS_MULTI_LINE);
	codes.push_back(OctPatternCode::FUNDUS_RADIAL);
	codes.push_back(OctPatternCode::FUNDUS_CUBE);	
	codes.push_back(OctPatternCode::FUNDUS_ANGIO);
	codes.push_back(OctPatternCode::FUNDUS_FULL_LINE);
	codes.push_back(OctPatternCode::FUNDUS_FULL_MULTI);

	codes.push_back(OctPatternCode::ANTERIOR_CROSS_LINE);
	codes.push_back(OctPatternCode::ANTERIOR_RADIAL);
	codes.push_back(OctPatternCode::ANTERIOR_CHAMBER);
	codes.push_back(OctPatternCode::ANTERIOR_FULL_LINE);
	codes.push_back(OctPatternCode::ANTERIOR_FULL_RADIAL);


	// The list keeps the order above. A code that has no descript is left out.
	list.clear();
	for (const auto code : codes) {
		auto iter = impl().patternDescriptMap.find(code);
		if (iter != impl().patternDescriptMap.end()) {
			list.push_back(iter->second);
		}
	}
	return (int)list.size();
}

int wso_domain::OctScanHelper::getScanPatternListForExam(vector<OctPatternDescript>& list, EyeRegion region)
{
	vector<OctPatternDescript> patterns;
	getScanPatternListForExam(patterns);

	list.clear();
	for (const auto& pattern : patterns) {
		if (pattern.eyeRegion == region) {
			list.push_back(pattern);
		}
	}
	return (int)list.size();
}

bool wso_domain::OctScanHelper::getPatternCodeList(vector<OctPatternCode>& list, bool not_point)
{
	list.clear();
	for (const auto& pattern : impl().patternDescriptMap) {
		if (not_point && pattern.second.patternType == OctPatternType::POINT) {
			continue;
		}
		list.push_back(pattern.second.patternCode);
	}
	return (int)list.size();
}

bool wso_domain::OctScanHelper::getPatternCodeList(vector<OctPatternCode>& list, EyeRegion region, bool not_point)
{
	list.clear();
	for (const auto& pattern : impl().patternDescriptMap) {
		if (pattern.second.eyeRegion == region) {
			if (not_point && pattern.second.patternType == OctPatternType::POINT) {
				continue;
			}
			list.push_back(pattern.second.patternCode);
		}
	}
	return (int)list.size();
}

bool wso_domain::OctScanHelper::getPatternCodeListForExam(vector<OctPatternCode>& list)
{
	vector<OctPatternDescript> patterns;
	getScanPatternListForExam(patterns);

	list.clear();
	for (const auto& pattern : patterns) {
		list.push_back(pattern.patternCode);
	}
	return !list.empty();
}

bool wso_domain::OctScanHelper::getPatternCodeListForExam(vector<OctPatternCode>& list, EyeRegion region)
{
	vector<OctPatternDescript> patterns;
	getScanPatternListForExam(patterns, region);

	list.clear();
	for (const auto& pattern : patterns) {
		list.push_back(pattern.patternCode);
	}
	return !list.empty();
}

std::string wso_domain::OctScanHelper::getPatternName(OctPatternCode code) 
{
	switch (code) {
	case OctPatternCode::CALIBRATION_POINT:
		return PATTERN_CALIBRATION_POINT_NAME;
	case OctPatternCode::MACULAR_POINT:
		return PATTERN_MACULAR_POINT_NAME;
	case OctPatternCode::MACULAR_LINE:
		return PATTERN_MACULAR_LINE_NAME;
	case OctPatternCode::MACULAR_CROSS:
		return PATTERN_MACULAR_CROSS_NAME;
	case OctPatternCode::MACULAR_RASTER:
		return PATTERN_MACULAR_RASTER_NAME;
	case OctPatternCode::MACULAR_RADIAL:
		return PATTERN_MACULAR_RADIAL_NAME;
	case OctPatternCode::MACULAR_CUBE:
		return PATTERN_MACULAR_CUBE_NAME;
	case OctPatternCode::MACULAR_ANGIO:
		return PATTERN_MACULAR_ANGIO_NAME;
	case OctPatternCode::MACULAR_MULTI_LINE:
		return PATTERN_MACULAR_MULTI_LINE_NAME;
	case OctPatternCode::MACULAR_CROSS_LINE:
		return PATTERN_MACULAR_CROSS_LINE_NAME;

	case OctPatternCode::DISC_POINT:
		return PATTERN_DISC_POINT_NAME;
	case OctPatternCode::DISC_LINE:
		return PATTERN_DISC_LINE_NAME;
	case OctPatternCode::DISC_CROSS:
		return PATTERN_DISC_CROSS_NAME;
	case OctPatternCode::DISC_RASTER:
		return PATTERN_DISC_RASTER_NAME;
	case OctPatternCode::DISC_RADIAL:
		return PATTERN_DISC_RADIAL_NAME;
	case OctPatternCode::DISC_CIRCLE:
		return PATTERN_DISC_CIRCLE_NAME;
	case OctPatternCode::DISC_CUBE:
		return PATTERN_DISC_CUBE_NAME;
	case OctPatternCode::DISC_ANGIO:
		return PATTERN_DISC_ANGIO_NAME;
	case OctPatternCode::DISC_MULTI_LINE:
		return PATTERN_DISC_MULTI_LINE_NAME;
	case OctPatternCode::DISC_CROSS_LINE:
		return PATTERN_DISC_CROSS_LINE_NAME;

	case OctPatternCode::FUNDUS_POINT:
		return PATTERN_FUNDUS_POINT_NAME;
	case OctPatternCode::FUNDUS_LINE:
		return PATTERN_FUNDUS_LINE_NAME;
	case OctPatternCode::FUNDUS_CROSS:
		return PATTERN_FUNDUS_CROSS_NAME;
	case OctPatternCode::FUNDUS_RASTER:
		return PATTERN_FUNDUS_RASTER_NAME;
	case OctPatternCode::FUNDUS_RADIAL:
		return PATTERN_FUNDUS_RADIAL_NAME;	
	case OctPatternCode::FUNDUS_CUBE:
		return PATTERN_FUNDUS_CUBE_NAME;
	case OctPatternCode::FUNDUS_ANGIO:
		return PATTERN_FUNDUS_ANGIO_NAME;
	case OctPatternCode::FUNDUS_MULTI_LINE:
		return PATTERN_FUNDUS_MULTI_LINE_NAME;	
	case OctPatternCode::FUNDUS_CROSS_LINE:
		return PATTERN_FUNDUS_CROSS_LINE_NAME;	
	case OctPatternCode::FUNDUS_FULL_LINE:
		return PATTERN_FUNDUS_FULL_LINE_NAME;
	case OctPatternCode::FUNDUS_FULL_CROSS:
		return PATTERN_FUNDUS_FULL_CROSS_NAME;
	case OctPatternCode::FUNDUS_FULL_MULTI:
		return PATTERN_FUNDUS_FULL_MULTI_NAME;

	case OctPatternCode::ANTERIOR_POINT:
		return PATTERN_ANTERIOR_POINT_NAME;
	case OctPatternCode::ANTERIOR_LINE:
		return PATTERN_ANTERIOR_LINE_NAME;
	case OctPatternCode::ANTERIOR_CROSS:
		return PATTERN_ANTERIOR_CROSS_NAME;
	case OctPatternCode::ANTERIOR_RADIAL:
		return PATTERN_ANTERIOR_RADIAL_NAME;
	case OctPatternCode::ANTERIOR_CUBE:
		return PATTERN_ANTERIOR_CUBE_NAME;
	case OctPatternCode::ANTERIOR_ANGIO:
		return PATTERN_ANTERIOR_ANGIO_NAME;
	case OctPatternCode::ANTERIOR_CROSS_LINE:
		return PATTERN_ANTERIOR_CROSS_LINE_NAME;
	case OctPatternCode::ANTERIOR_FULL_LINE:
		return PATTERN_ANTERIOR_FULL_LINE_NAME;
	case OctPatternCode::ANTERIOR_FULL_CROSS:
		return PATTERN_ANTERIOR_FULL_CROSS_NAME;
	case OctPatternCode::ANTERIOR_FULL_RADIAL:
		return PATTERN_ANTERIOR_FULL_RADIAL_NAME;
	case OctPatternCode::ANTERIOR_CHAMBER:
		return PATTERN_ANTERIOR_CHAMBER_NAME;
	}
	return std::string();
}

EyeRegion wso_domain::OctScanHelper::getPatternRegion(OctPatternCode code)
{
	int data = (int)code / 1000;
	return (EyeRegion)data;
}

OctPatternType wso_domain::OctScanHelper::getPatternType(OctPatternCode code)
{
	int data = (int)code % 100;
	return (OctPatternType)data;
}

OctPatternType wso_domain::OctScanHelper::getPatternType(OctPatternCode code, OctScanDirection direction)
{
	auto type = getPatternType(code);
	
	if (direction == OctScanDirection::Y_TO_X) {
		switch (type) {
		case OctPatternType::LINE:
			return OctPatternType::VERT_LINE;
		case OctPatternType::RASTER:
			return OctPatternType::VERT_RASTER;
		case OctPatternType::CUBE:
			return OctPatternType::VERT_CUBE;
		case OctPatternType::ANGIO:
			return OctPatternType::VERT_ANGIO;
		/*
		case OctPatternType::MULTI_LINE:
			return OctPatternType::VERT_MULTI_LINE;
		*/
		}
	}
	else {
		switch (type) {
		case OctPatternType::VERT_LINE:
			return OctPatternType::LINE;
		case OctPatternType::VERT_RASTER:
			return OctPatternType::RASTER;
		case OctPatternType::VERT_CUBE:
			return OctPatternType::CUBE;
		case OctPatternType::VERT_ANGIO:
			return OctPatternType::ANGIO;
		/*
		case OctPatternType::VERT_MULTI_LINE:
			return OctPatternType::MULTI_LINE;
		*/
		}
	}
	return type;
}

OctPatternType wso_domain::OctScanHelper::getPreviewType(OctPatternCode code, OctScanDirection direction)
{
	auto type = getPatternType(code);
	if (isFullRangePattern(code)) {
		if (direction == OctScanDirection::Y_TO_X) {
			return OctPatternType::VERT_LINE;
		}
		else {
			return OctPatternType::LINE;
		}
	}
	else {
		if (direction == OctScanDirection::Y_TO_X) {
			if (type == OctPatternType::LINE || type == OctPatternType::VERT_LINE) {
				return OctPatternType::VERT_LINE;
			}
			else {
				return OctPatternType::VERT_MULTI_LINE;
			}
		}
		else {
			if (type == OctPatternType::LINE || type == OctPatternType::VERT_LINE) {
				return OctPatternType::LINE;
			}
			else {
				return OctPatternType::MULTI_LINE;
			}
		}
	}
}

OctPatternType wso_domain::OctScanHelper::getPreviewType(OctPatternCode code, OctPatternType type, OctScanDirection direction)
{
	if (direction == OctScanDirection::Y_TO_X) {
		switch (type) {
			case OctPatternType::LINE:
				return OctPatternType::VERT_LINE;
			case OctPatternType::MULTI_LINE:
				return OctPatternType::VERT_MULTI_LINE;
			default:
				break;
		}
	}
	else {
		switch (type) {
			case OctPatternType::VERT_LINE:
				return OctPatternType::LINE;
			case OctPatternType::VERT_MULTI_LINE:
				return OctPatternType::MULTI_LINE;
			default:
				break;
		}
	}
	return type;
}

bool wso_domain::OctScanHelper::isFullRangePattern(OctPatternCode code)
{
	switch (code) {
	case OctPatternCode::FUNDUS_FULL_LINE:
	case OctPatternCode::FUNDUS_FULL_CROSS:
	case OctPatternCode::FUNDUS_FULL_MULTI:
	case OctPatternCode::ANTERIOR_FULL_LINE:
	case OctPatternCode::ANTERIOR_FULL_CROSS:
	case OctPatternCode::ANTERIOR_FULL_RADIAL:
		return true;
	}
	return false;
}

int wso_domain::OctScanHelper::getPatternAscanList(vector<int>& list, OctPatternCode code)
{
	list.clear();
	switch (code) {
		case OctPatternCode::MACULAR_POINT:
		case OctPatternCode::DISC_POINT:
		case OctPatternCode::FUNDUS_POINT:
		case OctPatternCode::ANTERIOR_POINT:
		case OctPatternCode::CALIBRATION_POINT:
			list = { 2048, 1024, 512, 256 };
			break;
		case OctPatternCode::MACULAR_LINE:
		case OctPatternCode::DISC_LINE:
		case OctPatternCode::DISC_CIRCLE:
		case OctPatternCode::FUNDUS_LINE:
		case OctPatternCode::ANTERIOR_LINE:
			list = { 2048, 1536, 1024, 512 };
			break;
		case OctPatternCode::MACULAR_CROSS:
		case OctPatternCode::MACULAR_RASTER:
		case OctPatternCode::MACULAR_RADIAL:
		case OctPatternCode::DISC_CROSS:
		case OctPatternCode::DISC_RASTER:
		case OctPatternCode::DISC_RADIAL:
		case OctPatternCode::FUNDUS_CROSS:
		case OctPatternCode::FUNDUS_RASTER:
		case OctPatternCode::FUNDUS_RADIAL:
		case OctPatternCode::ANTERIOR_CROSS:
		case OctPatternCode::ANTERIOR_RADIAL:
			list = { 2048, 1536, 1024, 512 };
			break;
		case OctPatternCode::MACULAR_MULTI_LINE:
		case OctPatternCode::MACULAR_CROSS_LINE:
		case OctPatternCode::DISC_MULTI_LINE:
		case OctPatternCode::DISC_CROSS_LINE:
		case OctPatternCode::FUNDUS_MULTI_LINE:
		case OctPatternCode::FUNDUS_CROSS_LINE:
		case OctPatternCode::ANTERIOR_CROSS_LINE:
			list = { 2048, 1536, 1024, 512 };
			break;
		case OctPatternCode::MACULAR_CUBE:
		case OctPatternCode::DISC_CUBE:
		case OctPatternCode::FUNDUS_CUBE:
		case OctPatternCode::ANTERIOR_CUBE:
			list = { 1024, 768, 512 };
			break;
		case OctPatternCode::MACULAR_ANGIO:
		case OctPatternCode::DISC_ANGIO:
		case OctPatternCode::FUNDUS_ANGIO:
		case OctPatternCode::ANTERIOR_ANGIO:
			list = { 768, 512, 384 };
			break;
		case OctPatternCode::FUNDUS_FULL_LINE:
		case OctPatternCode::FUNDUS_FULL_CROSS:
		case OctPatternCode::FUNDUS_FULL_MULTI:
		case OctPatternCode::ANTERIOR_FULL_LINE:
		case OctPatternCode::ANTERIOR_FULL_CROSS:
		case OctPatternCode::ANTERIOR_FULL_RADIAL:
			list = { 8192, 6144, 4096 };
			break;	
		case OctPatternCode::ANTERIOR_CHAMBER:
			list = { 2048, 1536, 1024, 512 };
			break;
	}
	return (int)list.size();
}

int wso_domain::OctScanHelper::getPatternBscanList(vector<int>& list, OctPatternCode code, int ascans)
{
	list.clear();
	switch (code) {
		case OctPatternCode::MACULAR_POINT:
		case OctPatternCode::DISC_POINT:
		case OctPatternCode::FUNDUS_POINT:
		case OctPatternCode::ANTERIOR_POINT:
		case OctPatternCode::CALIBRATION_POINT:
		case OctPatternCode::FUNDUS_FULL_LINE:
		case OctPatternCode::ANTERIOR_FULL_LINE:
			list = { 1 };
			break;
		case OctPatternCode::MACULAR_LINE:
		case OctPatternCode::FUNDUS_LINE:
		case OctPatternCode::DISC_LINE:
		case OctPatternCode::DISC_CIRCLE:
		case OctPatternCode::ANTERIOR_LINE:
			list = { 1 };
			break;
		case OctPatternCode::MACULAR_CROSS:
		case OctPatternCode::DISC_CROSS:
		case OctPatternCode::FUNDUS_CROSS:
		case OctPatternCode::ANTERIOR_CROSS:
			list = { 10 };
			break;
		case OctPatternCode::MACULAR_CROSS_LINE:
		case OctPatternCode::DISC_CROSS_LINE:
		case OctPatternCode::FUNDUS_CROSS_LINE:
		case OctPatternCode::FUNDUS_FULL_CROSS:
		case OctPatternCode::ANTERIOR_CROSS_LINE:
		case OctPatternCode::ANTERIOR_FULL_CROSS:
			list = { 2 };
			break;
		case OctPatternCode::MACULAR_MULTI_LINE:
		case OctPatternCode::DISC_MULTI_LINE:
		case OctPatternCode::FUNDUS_MULTI_LINE:
		case OctPatternCode::FUNDUS_FULL_MULTI:
			list = { 10 };
			break;
		case OctPatternCode::MACULAR_RADIAL:
		case OctPatternCode::DISC_RADIAL:
		case OctPatternCode::FUNDUS_RADIAL:
		case OctPatternCode::ANTERIOR_RADIAL:
		case OctPatternCode::ANTERIOR_FULL_RADIAL:
			list = { 24, 18, 12 };
			break;
		case OctPatternCode::MACULAR_RASTER:
		case OctPatternCode::DISC_RASTER:
		case OctPatternCode::FUNDUS_RASTER:
			list = { 25 };
			break;
		case OctPatternCode::MACULAR_CUBE:
		case OctPatternCode::DISC_CUBE:
		case OctPatternCode::FUNDUS_CUBE:
		case OctPatternCode::ANTERIOR_CUBE:
			if (ascans <= 512) {
				list = { 256, 192, 128, 96 };
			}
			else {
				list = { 256, 192, 128, 96 };
			}
			break;
		case OctPatternCode::MACULAR_ANGIO:
		case OctPatternCode::DISC_ANGIO:
		case OctPatternCode::FUNDUS_ANGIO:
		case OctPatternCode::ANTERIOR_ANGIO:
			if (ascans <= 384) {
				list = { 384, 256, 192 };
			}
			else if (ascans <= 512) {
				list = { 512, 384, 256 };
			}
			else {
				list = { 384, 256, 192 };
			}
			break;
		case OctPatternCode::ANTERIOR_CHAMBER:
			list = { 1 };
			break;
	}
	return (int)list.size();
}

int wso_domain::OctScanHelper::getPatternOverlapList(vector<int>& list, OctPatternCode code, int ascans, int bscans)
{
	list.clear();
	switch (code) {
		case OctPatternCode::MACULAR_POINT:
		case OctPatternCode::MACULAR_LINE:
		case OctPatternCode::DISC_POINT:
		case OctPatternCode::DISC_LINE:
		case OctPatternCode::DISC_CIRCLE:
		case OctPatternCode::FUNDUS_POINT:
		case OctPatternCode::FUNDUS_LINE:
		case OctPatternCode::ANTERIOR_POINT:
		case OctPatternCode::ANTERIOR_LINE:
		case OctPatternCode::CALIBRATION_POINT:
			if (ascans <= 1024) {
				list = { 1, 5, 10, 20, 30, 45, 60 };
			}
			else {
				list = { 1, 5, 10, 20, 30 };
			}
			break;
		case OctPatternCode::MACULAR_CROSS_LINE:
		case OctPatternCode::DISC_CROSS_LINE:
		case OctPatternCode::FUNDUS_CROSS_LINE:
		case OctPatternCode::ANTERIOR_CROSS_LINE:
			if (ascans <= 1024) {
				list = { 1, 5, 10, 20, 30, 45, 60 };
			}
			else {
				list = { 1, 5, 10, 20, 30 };
			}
			break;
		case OctPatternCode::MACULAR_MULTI_LINE:
		case OctPatternCode::DISC_MULTI_LINE:
		case OctPatternCode::FUNDUS_MULTI_LINE:
			if (ascans <= 1024) {
				list = { 1, 5, 10, 20, 30 };
			}
			else {
				list = { 1, 5, 10, 15 };
			}
			break;
		case OctPatternCode::MACULAR_CROSS:
		case OctPatternCode::MACULAR_RADIAL:
		case OctPatternCode::DISC_CROSS:
		case OctPatternCode::DISC_RADIAL:
		case OctPatternCode::FUNDUS_CROSS:
		case OctPatternCode::FUNDUS_RADIAL:
		case OctPatternCode::ANTERIOR_CROSS:
		case OctPatternCode::ANTERIOR_RADIAL:
			if (ascans <= 1024) {
				list = { 1, 5, 10, 20, 30 };
			}
			else {
				list = { 1, 5, 10, 15 };
			}
			break;
		case OctPatternCode::MACULAR_RASTER:
		case OctPatternCode::DISC_RASTER:
		case OctPatternCode::FUNDUS_RASTER:
			if (ascans <= 1024) {
				list = { 1, 5, 10, 15 };
			}
			else {
				list = { 1, 5, 10, 15 };
			}
			break;
		case OctPatternCode::FUNDUS_FULL_LINE:
		case OctPatternCode::FUNDUS_FULL_CROSS:
		case OctPatternCode::FUNDUS_FULL_MULTI:
		case OctPatternCode::ANTERIOR_FULL_LINE:
		case OctPatternCode::ANTERIOR_FULL_CROSS:
		case OctPatternCode::ANTERIOR_FULL_RADIAL:
			list = { 1 };
			break;
		case OctPatternCode::MACULAR_CUBE:
		case OctPatternCode::DISC_CUBE:
		case OctPatternCode::FUNDUS_CUBE:
		case OctPatternCode::ANTERIOR_CUBE:
			list = { 1 };
			break;
		case OctPatternCode::MACULAR_ANGIO:
		case OctPatternCode::DISC_ANGIO:
		case OctPatternCode::FUNDUS_ANGIO:
		case OctPatternCode::ANTERIOR_ANGIO:
			list = { 2, 3, 4, 5 };
			break;
		case OctPatternCode::ANTERIOR_CHAMBER:
			if (ascans <= 1024) {
				list = { 1, 5, 10, 20, 30, 45, 60 };
			}
			else {
				list = { 1, 5, 10, 20, 30 };
			}
			break;
	}
	return (int)list.size();
}

int wso_domain::OctScanHelper::getPatternRangeList(vector<float>& xlist, vector<float>& ylist, OctPatternCode code)
{
	xlist.clear();
	ylist.clear();

	switch (code) {
		case OctPatternCode::MACULAR_LINE:
		case OctPatternCode::DISC_LINE:
		case OctPatternCode::FUNDUS_LINE:
			xlist = { 3.0f, 4.5f, 6.0f, 9.0f, 12.0f, 13.0f, 14.0f, 15.0f, 16.0f, 17.0f, 18.0f, 19.0f, 20.0f, 21.0f, 22.0f, 23.0f };
			ylist = { 3.0f, 4.5f, 6.0f, 9.0f, 12.0f, 13.0f, 14.0f, 15.0f, 16.0f, 17.0f, 18.0f, 19.0f, 20.0f, 21.0f, 22.0f, 23.0f };
			break;
		case OctPatternCode::ANTERIOR_LINE:
			xlist = { 3.0f, 4.5f, 6.0f, 8.0f, 9.0f, 12.0f, 13.0f, 14.0f, 15.0f, 16.0f, 17.0f, 18.0f, 19.0f, 20.0f, 21.0f, 22.0f, 23.0f };
			ylist = { 3.0f, 4.5f, 6.0f, 8.0f, 9.0f, 12.0f, 13.0f, 14.0f, 15.0f, 16.0f, 17.0f, 18.0f, 19.0f, 20.0f, 21.0f, 22.0f, 23.0f };
			break;
		case OctPatternCode::DISC_CIRCLE:
			xlist = { 3.25f };
			ylist = { 3.25f };
			break;
		case OctPatternCode::MACULAR_CROSS:
		case OctPatternCode::DISC_CROSS:
		case OctPatternCode::FUNDUS_CROSS:
		case OctPatternCode::ANTERIOR_CROSS:
			xlist = { 3.0f, 4.5f, 6.0f, 9.0f, 12.0f, 15.0f, 18.0f, 21.0f, 23.0f };
			ylist = { 3.0f, 4.5f, 6.0f, 9.0f, 12.0f, 15.0f, 18.0f, 21.0f, 23.0f };
			break;
		case OctPatternCode::MACULAR_RADIAL:
		case OctPatternCode::DISC_RADIAL:
			xlist = { 6.0f, 9.0f, 12.0f, 15.0f };
			ylist = { 6.0f, 9.0f, 12.0f, 15.0f };
			break;
		case OctPatternCode::FUNDUS_RADIAL:
			xlist = { 12.0f, 15.0f, 18.0f, 21.0f, 23.0f };
			ylist = { 12.0f, 15.0f, 18.0f, 21.0f, 23.0f };
			break;
		case OctPatternCode::ANTERIOR_RADIAL:
			xlist = { 6.0f, 9.0f, 12.0f, 15.0f, 18.0f, 21.0f, 23.0f };
			ylist = { 6.0f, 9.0f, 12.0f, 15.0f, 18.0f, 21.0f, 23.0f };
			break;
		case OctPatternCode::MACULAR_RASTER:
		case OctPatternCode::DISC_RASTER:
			xlist = { 6.0f, 9.0f, 12.0f, 15.0f, 18.0f, 21.0f, 23.0f };
			ylist = { 6.0f, 9.0f, 12.0f, 15.0f, 18.0f, 21.0f, 23.0f };
			break;
		case OctPatternCode::FUNDUS_RASTER:
			xlist = { 6.0f, 9.0f, 12.0f, 15.0f, 18.0f, 21.0f, 23.0f };
			ylist = { 6.0f, 9.0f, 12.0f, 15.0f, 18.0f, 21.0f, 23.0f };
			break;
		case OctPatternCode::MACULAR_CUBE:
		case OctPatternCode::DISC_CUBE:
			xlist = { 3.0f, 4.5f, 6.0f, 9.0f, 12.0f };
			ylist = { 3.0f, 4.5f, 6.0f, 9.0f, 12.0f };
			break;
		case OctPatternCode::FUNDUS_CUBE:
		case OctPatternCode::ANTERIOR_CUBE:
			xlist = { 12.0f, 15.0f, 18.0f, 21.0f };
			ylist = { 12.0f, 15.0f, 18.0f, 21.0f };
			break;
		case OctPatternCode::MACULAR_ANGIO:
		case OctPatternCode::DISC_ANGIO:
			xlist = { 3.0f, 4.5f, 6.0f, 9.0f, 12.0f };
			ylist = { 3.0f, 4.5f, 6.0f, 9.0f, 12.0f };
			break;
		case OctPatternCode::FUNDUS_ANGIO:
		case OctPatternCode::ANTERIOR_ANGIO:
			xlist = { 12.0f, 15.0f, 18.0f, 21.0f };
			ylist = { 12.0f, 15.0f, 18.0f, 21.0f };
			break;
		case OctPatternCode::MACULAR_CROSS_LINE:
		case OctPatternCode::MACULAR_MULTI_LINE:
		case OctPatternCode::DISC_CROSS_LINE:
		case OctPatternCode::DISC_MULTI_LINE:
			xlist = { 3.0f, 6.0f, 9.0f, 12.0f, 15.0f };
			ylist = { 3.0f, 6.0f, 9.0f, 12.0f, 15.0f };
			break;
		case OctPatternCode::FUNDUS_CROSS_LINE:
		case OctPatternCode::FUNDUS_MULTI_LINE:
		case OctPatternCode::ANTERIOR_CROSS_LINE:
			xlist = { 12.0f, 15.0f, 18.0f, 21.0f, 23.0f };
			ylist = { 12.0f, 15.0f, 18.0f, 21.0f, 23.0f };
			break;
		case OctPatternCode::FUNDUS_FULL_LINE:
		case OctPatternCode::FUNDUS_FULL_CROSS:
		case OctPatternCode::FUNDUS_FULL_MULTI:
			xlist = { 12.0f, 15.0f, 18.0f, 21.0f, 23.0f };
			ylist = { 12.0f, 15.0f, 18.0f, 21.0f, 23.0f };
			break;
		case OctPatternCode::ANTERIOR_FULL_LINE:
		case OctPatternCode::ANTERIOR_FULL_CROSS:
		case OctPatternCode::ANTERIOR_FULL_RADIAL:
			xlist = { 6.0f, 9.0f, 12.0f, 15.0f, 18.0f, 21.0f, 23.0f };
			ylist = { 6.0f, 9.0f, 12.0f, 15.0f, 18.0f, 21.0f, 23.0f };
			break;
		case OctPatternCode::ANTERIOR_CHAMBER:
			xlist = { 6.0f, 9.0f, 12.0f, 15.0f };
			ylist = { 6.0f, 9.0f, 12.0f, 15.0f };
			break;
	}
	return (int)xlist.size();
}

void wso_domain::OctScanHelper::getPatternRangeMinMax(float& x_min, float& x_max, float& y_min, float& y_max, OctPatternCode code)
{
	x_min = 0.0f;
	x_max = 0.0f;
	y_min = 0.0f;
	y_max = 0.0f;

	switch (code) {
	case OctPatternCode::MACULAR_LINE:
	case OctPatternCode::MACULAR_CROSS:
	case OctPatternCode::DISC_LINE:
	case OctPatternCode::DISC_CROSS:
	case OctPatternCode::FUNDUS_LINE:
	case OctPatternCode::FUNDUS_CROSS:
	case OctPatternCode::ANTERIOR_LINE:
	case OctPatternCode::ANTERIOR_CROSS:
		x_min = 3.0f;
		x_max = 23.0f;
		y_min = 3.0f;
		y_max = 23.0f;
		break;
	case OctPatternCode::DISC_CIRCLE:
		x_min = 3.25f;
		x_max = 3.25f;
		y_min = 3.25f;
		y_max = 3.25f;
		break;
	case OctPatternCode::MACULAR_RADIAL:
	case OctPatternCode::DISC_RADIAL:
		x_min = 6.0f;
		x_max = 15.0f;
		y_min = 6.0f;
		y_max = 15.0f;
		break;
	case OctPatternCode::FUNDUS_RADIAL:
		x_min = 12.0f;
		x_max = 23.0f;
		y_min = 12.0f;
		y_max = 23.0f;
		break;
	case OctPatternCode::ANTERIOR_RADIAL:
		x_min = 6.0f;
		x_max = 23.0f;
		y_min = 6.0f;
		y_max = 23.0f;
		break;
	case OctPatternCode::MACULAR_RASTER:
	case OctPatternCode::DISC_RASTER:
	case OctPatternCode::FUNDUS_RASTER:
		x_min = 6.0f;
		x_max = 23.0f;
		y_min = 6.0f;
		y_max = 23.0f;
		break;
	case OctPatternCode::MACULAR_CUBE:
	case OctPatternCode::DISC_CUBE:
		x_min = 3.0f;
		x_max = 12.0f;
		y_min = 3.0f;
		y_max = 12.0f;
		break;
	case OctPatternCode::FUNDUS_CUBE:
	case OctPatternCode::ANTERIOR_CUBE:
		x_min = 12.0f;
		x_max = 21.0f;
		y_min = 12.0f;
		y_max = 21.0f;
		break;
	case OctPatternCode::MACULAR_ANGIO:
	case OctPatternCode::DISC_ANGIO:
		x_min = 3.0f;
		x_max = 12.0f;
		y_min = 3.0f;
		y_max = 12.0f;
		break;
	case OctPatternCode::FUNDUS_ANGIO:
	case OctPatternCode::ANTERIOR_ANGIO:
		x_min = 12.0f;
		x_max = 21.0f;
		y_min = 12.0f;
		y_max = 21.0f;
		break;
	case OctPatternCode::MACULAR_CROSS_LINE:
	case OctPatternCode::MACULAR_MULTI_LINE:
	case OctPatternCode::DISC_CROSS_LINE:
	case OctPatternCode::DISC_MULTI_LINE:
		x_min = 3.0f;
		x_max = 15.0f;
		y_min = 3.0f;
		y_max = 15.0f;
		break;
	case OctPatternCode::FUNDUS_CROSS_LINE:
	case OctPatternCode::FUNDUS_MULTI_LINE:
	case OctPatternCode::ANTERIOR_CROSS_LINE:
		x_min = 12.0f;
		x_max = 23.0f;
		y_min = 12.0f;
		y_max = 23.0f;
		break;
	case OctPatternCode::FUNDUS_FULL_LINE:
	case OctPatternCode::FUNDUS_FULL_CROSS:
	case OctPatternCode::FUNDUS_FULL_MULTI:
		x_min = 12.0f;
		x_max = 23.0f;
		y_min = 12.0f;
		y_max = 23.0f;
		break;
	case OctPatternCode::ANTERIOR_FULL_LINE:
	case OctPatternCode::ANTERIOR_FULL_CROSS:
	case OctPatternCode::ANTERIOR_FULL_RADIAL:
		x_min = 6.0f;
		x_max = 23.0f;
		y_min = 6.0f;
		y_max = 23.0f;
		break;
	case OctPatternCode::ANTERIOR_CHAMBER:
		x_min = 6.0f;
		x_max = 15.0f;
		y_min = 6.0f;
		y_max = 15.0f;
		break;
	}
	return;
}

void wso_domain::OctScanHelper::getPatternAngleMinMax(float& angle_min, float& angle_max, OctPatternCode code)
{
	switch (code) {
	case OctPatternCode::MACULAR_LINE:
	case OctPatternCode::DISC_LINE:
	case OctPatternCode::FUNDUS_LINE:
	case OctPatternCode::ANTERIOR_LINE:
		angle_min = -90.0f;
		angle_max = +90.0f;
		break;
	case OctPatternCode::MACULAR_CUBE:
	case OctPatternCode::DISC_CUBE:
	case OctPatternCode::FUNDUS_CUBE:
	case OctPatternCode::ANTERIOR_CUBE:
	case OctPatternCode::MACULAR_ANGIO:
	case OctPatternCode::DISC_ANGIO:
	case OctPatternCode::FUNDUS_ANGIO:
	case OctPatternCode::ANTERIOR_ANGIO:
		angle_min = 0.0f;
		angle_max = +90.0f;
		break;
	case OctPatternCode::MACULAR_RADIAL:
	case OctPatternCode::DISC_RADIAL:
	case OctPatternCode::FUNDUS_RADIAL:
	case OctPatternCode::ANTERIOR_RADIAL:
	case OctPatternCode::DISC_CIRCLE:
		angle_min = 0.0f;
		angle_max = 0.0f;
		break;
	default:
		angle_min = -45.0f;
		angle_max = +45.0f;
		break;
	}
	return;
}


OctScanHelper::OctScanHelperImpl& wso_domain::OctScanHelper::impl(void) const
{
	return *d_ptr;
}
