echo Copying HlsoToolkit external files from %1 to output folder %2

xcopy %1\CamCmosOctUsb3.dll %2\system_libs\ /y /d
xcopy %1\GenTlCamCmosOctUsb3.cti %2\system_libs\ /y /d
xcopy %1\FTD3XX.dll %2\system_libs\ /y /d
xcopy %1\Spinnaker_v140.dll %2\system_libs\ /y /d
xcopy %1\GCBase_MD_VC140_v3_0.dll %2\system_libs\ /y /d
xcopy %1\GenApi_MD_VC140_v3_0.dll %2\system_libs\ /y /d
xcopy %1\libiomp5md.dll %2\system_libs\ /y /d

rem Pupil-centre model of the EyeAlign detector (%3 = <solution>\models -> <out>\models)
xcopy %3\pupil_track_engine.onnx %2\models\ /y /d
xcopy %3\pupil_track_engine.json %2\models\ /y /d

rem Retina layer models: ONNX to models\, OpenVINO IR next to the executable (retina_layer_model.dll looks there)
if exist %3\retina_segm_engine_*.onnx xcopy %3\retina_segm_engine_*.onnx %2\models\ /y /d
if exist %3\retina_segm_engine_*.xml xcopy %3\retina_segm_engine_*.xml %2\ /y /d
if exist %3\retina_segm_engine_*.bin xcopy %3\retina_segm_engine_*.bin %2\ /y /d