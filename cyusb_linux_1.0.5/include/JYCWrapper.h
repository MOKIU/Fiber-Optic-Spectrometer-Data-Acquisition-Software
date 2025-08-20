#pragma once
#ifndef DECLSPECDLL_EXPORT
#define DECLSPECDLL_APP __declspec(dllexport)
#else
#define DECLSPECDLL_APP __declspec(dllimport)
#endif
#ifdef __cplusplus
extern "C"{
#endif

	struct SPECTRUM {
		double*   spectrum;
		int   length;
		// bool autoDelete;
//		SPECTRUM(int autoDelete=false)
//		{
//			spectrum = NULL;
//			length = 0;
//			// this->autoDelete = autoDelete;
//		}
		// ~SPECTRUM()
		// {
		// 	if (this->autoDelete)
		// 	{
		// 		delete spectrum;
		// 	}
		// }
	} ;
	struct WAVELENGTH {
		double*   wavelength;
		int   length;
		WAVELENGTH()
		{
            wavelength = 0;
			length = 0;
		}
	} ;

//	class DECLSPECDLL_APP JYCWrapper {

//		//JYCWrapper::CCyUSBDevice			*USBDevice;
		
//	private:
//		/*CCyControlEndPoint		*CtrlEndPt;
//		CCyBulkEndPoint			*BulkInEpt;
//		ParameterAccess			*parameterAccess;*/

//		SPECTRUM		_SPECTRUM;
//		WAVELENGTH		_WAVELENGTH;
		
//	public:
//		int ConnectionCount;
//		int FindDevice();
//		bool OpenDevice(int device_index);
//		SPECTRUM GetSpectrum(int device_index);
//		int GetIntergrationTime(int device_index);
//		bool SetIntegrationTime(int device_index,int time_ms);
//		bool SetAverageCount(int device_index,int averageCount);
//		int GetAverageCount(int device_index);
//		bool SetSmoothCount(int device_index,int smoothCount);
//		int GetSmoothCount(int device_index);
//		bool SetSoftTrig(int device_index);
//		void CloseDevice(int device_index);
//		bool Reset(int device_index);
//		SPECTRUM GetSpectrumSkip(int device_index,int skipCounts);
//		bool SetLampState(int device_index,bool lampState);
//		bool GetLampState(int device_index);
//		bool SetTrigMode(int device_index,int trigMode);
//		int GetTrigMode(int device_index);
//		bool SetTrigDelay(int device_index,int delayTime_us);
//		int GetTrigDelay(int device_index);
//		bool SetSYNC(int device_index,bool syncState);
//		bool GetSYNC(int device_index);
//		WAVELENGTH GetWavelengths(int device_index);
//		void setElectricalDarkCal(int device_index,bool electricalDarkCalState);
//		char* getProductName(int device_index);
//		char* getSerialNumber(int dev_index);
//		double*  getWaveCalCoefficients(int device_index);
//		char* getSpectrometerType(int device_index);
//	};
	

#ifdef __cplusplus
};
#endif // __cplusplus

