#pragma once

#include "WsoDevice2.h"
#include "InfraredCamera.h"


namespace wso_device
{
	class MainBoard;

	class WSODEVICE_DLL_API CorneaCamera : public InfraredCamera
	{
	public:
		CorneaCamera();
		CorneaCamera(MainBoard* board, IrCameraType type);
		virtual ~CorneaCamera();

	public:
		virtual bool initializeCorneaCamera(void);

		void applyConfigParameters(CorneaCameraConfigParam param);

		// Shift of a cornea camera's frame image inside the preview display, in frame pixels
		// (+x right, +y down). Display only: handleFrameData delivers the frames unshifted;
		// the preview layer reads the shift here and moves the image.
		void setFrameShift(IrCameraId camId, int shiftX, int shiftY);
		void getFrameShift(IrCameraId camId, int& shiftX, int& shiftY) const;

		bool setupParameters(void) override;

		bool handleFrameData(int index, unsigned char* frameData) override;
		bool loadCalibParamFromProfile(void) override;
		bool saveCalibParamToProfile(void) override;

	private:
		struct CorneaCameraImpl;
		std::unique_ptr<CorneaCameraImpl> d_ptr;
		CorneaCameraImpl& impl(void) const;
	};
}
