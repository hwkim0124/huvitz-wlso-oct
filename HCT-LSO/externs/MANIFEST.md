# Third-party libraries and binary assets — `HCT-LSO/externs/`

Every third-party C/C++ library and every binary asset the native modules depend on is listed
here with its version, origin, licence and the SHA-256 of what was imported. Update this file
whenever `externs/` changes (see `docs/claude/policies.md`). The folder itself is gitignored; this
manifest is the tracked record of what belongs in it.

Hashes: `certutil -hashfile <file> SHA256` or `sha256sum <file>`.

## Inference runtime

| Item | Version | Source | Licence | Location | SHA-256 |
|---|---|---|---|---|---|
| ONNX Runtime (CPU) | 1.22.1 | NuGet `Microsoft.ML.OnnxRuntime` 1.22.1, https://www.nuget.org/packages/Microsoft.ML.OnnxRuntime/1.22.1 | MIT | Restored by NuGet into `HCT-LSO/packages/Microsoft.ML.OnnxRuntime.1.22.1/` (referenced by `module/EyeAlign/packages.config`), not vendored here | `.nupkg`: `7b091e012dcfef2f9cc965f2252041101b1840c748ffbc1c18ba047bd6508b1c`; `runtimes/win-x64/native/onnxruntime.dll`: `7788f3f38e9a339003f7d7e1bf47f928287cf409bb5273273149e1282fbf503f` |

Used by `module/EyeAlign` (pupil-centre detection). CPU execution provider only; no CUDA, TensorRT or
DirectML provider is shipped. `onnxruntime.dll` is copied next to `eyealign.dll` into `system_libs\`.

## Models — `externs/models/`

| File | Description | Source | Licence | SHA-256 |
|---|---|---|---|---|
| `pupil_track_engine.onnx` | `UNextPupil` pupil-centre network (ONNX, IR 8, opset 17, ~1.5 M parameters). Input `input` float32 `[1,1,192,256]`; outputs `center` `[1,2]` (normalised x, y), `presence` `[1]`, `heatmap` `[1,1,48,64]` (unused). | `huvitz-wlso-image` repository, export of 2026-09-23 (`root/engines/pupil-track-unext/260923/`, identical to `root/deploy/csharp/PupilTracker/engine/`) | Huvitz internal / proprietary | `9f9544c9299cbf366efd6c56f29e644c26b5d9e2ae982b6aea08b46304f038d5` |
| `pupil_track_engine.json` | Metadata sidecar of the model (preprocessing, the exporter's presence threshold 0.5, source frame size). Informational; the native detector hard-codes the same preprocessing but defaults to a presence threshold of 0.9 (`PupilModelConfig`). | same as above | Huvitz internal / proprietary | `6319b82fd95b7ab6c675200a12d762a519bedd0b1dce7d67cf1dda401f326567` |

The build copies `externs/models/*` to `<output>\models\` (`program/*/prebuild.bat`) and on to the
deploy folder (`program/*/postbuild.bat`). The runtime path is configurable in `WsoConfig.xml`
(`AlignmentSetting/Detector@modelPath`, default `models/pupil_track_engine.onnx`).

## Retina layer model runtime — `externs/hoctnet/`

Prebuilt neural-network runtime for retinal layer segmentation, used by `module/SemtRetina`
(`RetinaSegmentModel`). Copied on 2026-12-10 from the `huvitz-hoct-toolkit` repository,
`HCT-9000/externs/hoctnet/` (`include/`, `lib/`, `bin/`; its `olds/` archive folder was not imported).

| Item | Version | Source | Licence | Location |
|---|---|---|---|---|
| `retina_layer_model.dll` / `.lib`, `retina_layer_model_api.h`, `rlm_common.h` | build of 2026-04-08 (no version resource) | Huvitz, `huvitz-hoct-toolkit` `HCT-9000/externs/hoctnet` | Huvitz internal / proprietary | `include/`, `lib/<Config>/`, `bin/<Config>/` |
| `retina_segm_engine_m.xml` / `.bin` | files dated 2026-03-06, OpenVINO IR, input 512x768, 8 classes | same as above | Huvitz internal / proprietary | `bin/<Config>/` (identical in Debug and Release) |
| `retina_segm_engine_s.xml` / `.bin` | files dated 2026-04-08, OpenVINO IR, input 384x384, 8 classes (angio patterns) | same as above | Huvitz internal / proprietary | `bin/<Config>/` (identical in Debug and Release) |
| OpenVINO runtime (`openvino*.dll`) | 2026.0.0 build 20965 (`releases/2026/0`, c6d6a13a886) | Intel OpenVINO toolkit, https://github.com/openvinotoolkit/openvino, as shipped in the folder above | Apache-2.0 | `bin/<Config>/` |
| oneTBB (`tbb12.dll`, `tbb12_debug.dll`) | 2022.3.0 | oneAPI Threading Building Blocks, shipped with the OpenVINO runtime | Apache-2.0 | `bin/<Config>/` |

`module/SemtRetina/SemtRetina.vcxproj` links `lib/<Config>/retina_layer_model.lib` and its post-build
step copies `bin/<Config>/*.dll` to `<output>\system_libs\` and `retina_segm_engine_*.*` to `<output>\`.
The model files must sit next to the executable: `retina_layer_model.dll` builds their path from
`GetModuleFileNameA(NULL)`. `program/*/postbuild.bat` copies them on to the deploy folder. If they are
missing, `RlmInitializeNetwork` fails and segmentation stays on the classical path.

SHA-256 (relative to `externs/hoctnet/`):

```
0dde55e53e8dd30132c71bd3d0f61e38cd5a91c08d4c81977e317378abacb511  bin/Debug/openvino_auto_batch_plugind.dll
23d0e06c8a69382f3cabf0e5708ff29f20c5e50c127f4dec7e38559758e8d826  bin/Debug/openvino_auto_plugind.dll
ba5d2bd2cef5d4169035b21113bf8737e86003bb81c61072e400603e042d7b20  bin/Debug/openvino_intel_cpu_plugind.dll
1ea67e06c5e4944c75d93d0ec1bc64d29b3291200128394826326d6fe2d88f42  bin/Debug/openvino_intel_gpu_plugind.dll
184d0ce9be600c9c145fe585dfeb0fe0435240838ab4e2ed9d5eb39b0da3f7d3  bin/Debug/openvino_ir_frontendd.dll
f043543c675b4daa550ab75799ae7db4c568f80fd0e278edb3ef7d985e9811c1  bin/Debug/openvino_onnx_frontendd.dll
353dd409a62aa57a5b1207cdf39e315d4b9f9014c6875cf940993e2020054c99  bin/Debug/openvinod.dll
a94b1d28306c66af6e3f2752225d00b03bfd3a50d031c3abf11a6b3439d39de9  bin/Debug/retina_layer_model.dll
e8533c96528441034ea27c35209a94d4325c3ed1dadbcc5cb7cd6b38872c3688  bin/Debug/retina_segm_engine_m.bin
dabaf6ebaf46aec63516400abc04fb841df53832ac0247ed6edee296653779a1  bin/Debug/retina_segm_engine_m.xml
dbf44132b6d21a7f569e28e1ee7e795b2f8643a8e932fd5115dcbd5e98371a66  bin/Debug/retina_segm_engine_s.bin
dabaf6ebaf46aec63516400abc04fb841df53832ac0247ed6edee296653779a1  bin/Debug/retina_segm_engine_s.xml
d30e924a11f2c2b83b35eb861237b2987af538c01f30f093479d0d5f22a9f2e3  bin/Debug/tbb12_debug.dll
148c8864154de0e30616e15650af9e7fdda8aa627af1fc3b9f0abf11d2d75f46  bin/Release/openvino.dll
ecc751b04506e1e0d28b6dbfe7237b1c2429aedd4fada3fbc6ca016395169b0d  bin/Release/openvino_auto_batch_plugin.dll
27d96540470c0720a42061f605b3bb507a035d78b3ebcf823447414d705cb7ab  bin/Release/openvino_auto_plugin.dll
b8f47e87a023d46d2c88ef15c1e2e8e914f1e26f7e0df4a9d201d2b17e4066bf  bin/Release/openvino_intel_cpu_plugin.dll
9ba6cab96099c7fd5dbf8218e4a4f95a1a732bfc8e9c6c06f589ad4a323a367d  bin/Release/openvino_ir_frontend.dll
dd9638bd6d61b812039ec015eb37bf5610ba8482eaf4638ac2e09c3e49e6578c  bin/Release/openvino_pytorch_frontend.dll
db0386c8962dbdad1122aa9c09e8d7fc53577faa7c829394cfcd26a0359565cf  bin/Release/retina_layer_model.dll
e8533c96528441034ea27c35209a94d4325c3ed1dadbcc5cb7cd6b38872c3688  bin/Release/retina_segm_engine_m.bin
dabaf6ebaf46aec63516400abc04fb841df53832ac0247ed6edee296653779a1  bin/Release/retina_segm_engine_m.xml
dbf44132b6d21a7f569e28e1ee7e795b2f8643a8e932fd5115dcbd5e98371a66  bin/Release/retina_segm_engine_s.bin
dabaf6ebaf46aec63516400abc04fb841df53832ac0247ed6edee296653779a1  bin/Release/retina_segm_engine_s.xml
b24e99b40add5ce3132793c10f7325b8e9fdfb4db03465f5103cfb43146a5a9f  bin/Release/tbb12.dll
b0119516fb577e1145c188e57632108d29b5a6140a99a3a90c213da826b37d3b  include/retina_layer_model_api.h
3726e6bdc82d36e41f6d1c762a8ee06c170cee52dde416c25507b65e5ebe605f  include/rlm_common.h
b3d028203bcfad48e84b99973094342b2102a32df547f1e377d91d9057da5f6c  lib/Debug/retina_layer_model.lib
ca3631d911ae21e3b46ec27814d7fbbb99814b0ad21ebc60767d8023ca16a954  lib/Release/retina_layer_model.lib
```

## Pre-existing libraries (to be completed)

The following folders predate this manifest. Their entries (version, source URL, licence, SHA-256)
still have to be filled in by the owners of the respective modules:

| Folder | Used by | Notes |
|---|---|---|
| `CameraCmosOctUsb3/` | OctGrab | USB3 CMOS camera SDK |
| `FTDI/` | WsoDevice | FTDI D3XX USB bridge |
| `Spinnaker/` | WsoDevice | FLIR Spinnaker camera SDK |
| `dlib-19.24/` | CppUtil | dlib 19.24 |
| `dlls/` | pre-build copy | Redistributable runtime DLLs listed in `program/*/prebuild.bat` |
| `include/cereal`, `include/json` | various | header-only (cereal, nlohmann/json) |
| `sqlite3/` | OctResult | SQLite 3 |
