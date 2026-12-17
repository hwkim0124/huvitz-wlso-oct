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

Used by `module/EyeAlign` (pupil-centre detection), which compiles and links against this package and
requests no execution provider, so it runs on the CPU. The package's `onnxruntime.dll` is copied next
to `eyealign.dll` into `system_libs\`; where `externs/onnxruntime/` is present, the GPU build below
(same version, identical headers, newer file date) replaces it there and serves both modules.

## ONNX Runtime GPU build, CUDA and cuDNN — `externs/onnxruntime/`, `externs/cuda/`, `externs/cudnn/`

Added on 2026-12-16 for `module/SemtRetina` (`RetinaOrtBackend`: the retina layer network on the CUDA
execution provider; the OpenVINO runtime in `externs/hoctnet/` stays as the fallback).

| Item | Version | Source | Licence | Location |
|---|---|---|---|---|
| ONNX Runtime, GPU build for CUDA 12 | 1.22.1 (commit `89746dc19a0a1ae59ebf4b16df9acab8f99f3925`) | NuGet `Microsoft.ML.OnnxRuntime.Gpu.Windows` 1.22.1, https://www.nuget.org/packages/Microsoft.ML.OnnxRuntime.Gpu.Windows/1.22.1; `.nupkg` SHA-256 `c7d543788fc6310dd7e2a4ae56eca802d9e6ba13c99862df88238154122ccadf`; binaries signed by Microsoft Corporation | MIT (`onnxruntime/LICENSE`, `onnxruntime/ThirdPartyNotices.txt`) | `onnxruntime/include/` (the package's `buildTransitive/native/include/`, byte-identical to the CPU package's headers), `onnxruntime/lib/` and `onnxruntime/bin/` (the package's `runtimes/win-x64/native/`; `onnxruntime_providers_tensorrt.dll` not imported) |
| NVIDIA cuBLAS, cuFFT and CUDA runtime | CUDA Toolkit 12.8.1 (cuBLAS 12.8.4.1, cuFFT 11.3.3.83, CUDA runtime 12.8.90; `cuda/version.json`) | NVIDIA CUDA Toolkit, https://developer.nvidia.com/cuda-toolkit; copied from the installation on the development PC (`C:\Program Files\NVIDIA GPU Computing Toolkit\CUDA\v12.8\bin`), installer archive not retained | NVIDIA CUDA Toolkit EULA (`cuda/EULA.txt`); Attachment A lists these four files as distributable | `cuda/bin/` |
| NVIDIA cuDNN | 9.26.0.51, build for CUDA 12 | NVIDIA cuDNN, https://developer.nvidia.com/cudnn; copied from the installation on the development PC (`C:\Program Files\NVIDIA\CUDNN\v9.26\bin\12.9\x64`), installer archive not retained; binaries signed by NVIDIA Corporation | NVIDIA software development kit licence with cuDNN supplement (`cudnn/LICENSE`); the supplement lists the runtime `.dll` files as distributable | `cudnn/bin/` |

`module/SemtRetina/SemtRetina.vcxproj` compiles against `onnxruntime/include/`, links
`onnxruntime/lib/onnxruntime.lib` (requested from `RetinaOrtBackend.cpp` when the headers are found) and
its post-build step copies `onnxruntime/bin/*.dll`, `cuda/bin/*.dll` and `cudnn/bin/*.dll` to
`<output>\system_libs\` (about 2.4 GB). `program/*/postbuild.bat` copies them on to the deploy folder
with the other `system_libs\*.dll`. Where these folders are missing, SemtRetina builds without the backend.

The cuDNN files ship as a set. `cudnn64_9.dll` loads the others by name at run time, so they are not
listed as its dependencies, and with only `cudnn64_9.dll` present cuDNN ends the process on its first
call. `RetinaOrtBackend` therefore loads every `cudnn*.dll` from the folder of `onnxruntime.dll` before
it starts the CUDA provider, and stays on OpenVINO when the set is incomplete.

SHA-256 (relative to `externs/`):

```
e2c71babfd18a8e69542dd7e9ca018f9caa438094001a58e6bc4d8c999bf0d07  cuda/EULA.txt
9513540e4ec4c51ee9e7304138c2cc255c29a8c181f9e80c38efa25738becd99  cuda/bin/cublas64_12.dll
b199d1ff892a81b7fd3d57ba1781549609b41500b36008fef326038393ad46c7  cuda/bin/cublasLt64_12.dll
c2c9a9c22a9bcba90e261825968836787b331038047a26770cffb7a583c28344  cuda/bin/cudart64_12.dll
f4fea9227b14843894ad5436725f9638b172171142c95291fc6ae7a493248221  cuda/bin/cufft64_11.dll
0b26cf502ca730fc1b16cd0e9604ba30e7bbeb03263050e0bb8fb445c1b50c43  cuda/version.json
295a1b7118d3417f5d6a943e5f87b59e2a0631fb277129c3b15dee6248adc7cf  cudnn/LICENSE
4090a7bf7dd470e75c5544bf9b6d47dacec3fadd72c794d2ee7c861f27a62ae9  cudnn/bin/cudnn64_9.dll
d2f0bef8df327f704705a208345c03d8b102105959a50b4df58a6db84b365074  cudnn/bin/cudnn_adv64_9.dll
9390f2b7e3734d56a7cef03e932a4e25b63e3d732892c7ee883ff03d378519b0  cudnn/bin/cudnn_cnn64_9.dll
2d609bedad06e4e4d0c5bc027df0d49b1fe77622ed7cc95ac8cd6e465ca3a678  cudnn/bin/cudnn_engines_precompiled64_9.dll
3d511956312c31d2f7a0b13fcf11bb1615762869e38b012e22b09672b6f29460  cudnn/bin/cudnn_engines_runtime_compiled64_9.dll
c11dcec9bdadb07a06fd39a3e93e8fef9b5e5a4e603b86bc4c1bd3a7894b79b8  cudnn/bin/cudnn_engines_tensor_ir64_9.dll
1aa7091c797608f6abaa60a52c1259fd1c7973347d67b57ffbd941efe840070a  cudnn/bin/cudnn_ext64_9.dll
328602d960f9dd7a2a7aa6ec301e1459dc5d05e9ee31ea13ecbd0d54c73fd2b1  cudnn/bin/cudnn_graph64_9.dll
434b2095f4cd09c87319a0ea00ea2f789519be5073de5efd8e5983eaeee4455b  cudnn/bin/cudnn_heuristic64_9.dll
f8fea705eb2e766754475de0cfbc2a86127a31a4a53830d805fea46bd1f833ab  cudnn/bin/cudnn_ops64_9.dll
c250d6278f0b47a6439fb7592b08b58a55eb9f535aa49a1db63211c3f982b674  onnxruntime/LICENSE
e00f828e0a33de591a355ae6606d2625f5758da7d2c844db7821c9dd3e3647b6  onnxruntime/ThirdPartyNotices.txt
b4ebc8d63486383885cb0459c5d558cbb42adc1b167c1efa8745b38a56044cbb  onnxruntime/bin/onnxruntime.dll
2baf389c51fb3996bee2eb94126a7b0f36a6871053501fe8b38222504560c0f8  onnxruntime/bin/onnxruntime_providers_cuda.dll
c715f60d1a2149b26d3e177427b6e4735e60a4cbac8e1726003d718bc354c028  onnxruntime/bin/onnxruntime_providers_shared.dll
e2f658eeace78d79a8df82f233dcdeea135db498a77766156054bfc0d1d06c21  onnxruntime/include/cpu_provider_factory.h
ed5c8a336708866d21e0c3f5374229e6753088046fcbf69f81394fcbfd730609  onnxruntime/include/onnxruntime_c_api.h
7606924bbc40810a72fca54d8aff75c9564908301241eb835bc1814a3aee4ad8  onnxruntime/include/onnxruntime_cxx_api.h
7b5bd16dad3acc97920298eb35645275d9099c7a7e0ab4ffdec7ad253d9ce592  onnxruntime/include/onnxruntime_cxx_inline.h
f6885fe69ca80eb9c46f2f0b951138bbef81646407705fdf2d6c23aa50ce632e  onnxruntime/include/onnxruntime_float16.h
4748811e61bf5f11a58f2c11fd0b05b409651bd81fee58c039a32ec8933c477c  onnxruntime/include/onnxruntime_lite_custom_op.h
38cfec5817e67990f242bbf7177db730a4d60f5ed256b4832f02ac38c3fd6d06  onnxruntime/include/onnxruntime_run_options_config_keys.h
15f39e425a5c7c5901298026d0358a446a73026a2a25a9eb697569dadc6e4a7a  onnxruntime/include/onnxruntime_session_options_config_keys.h
74f8accd5b30fbfe8abb24ca279e634657b446bf5b9be520badaaebcea63cade  onnxruntime/include/provider_options.h
20f2e2cdaf9a6d7873ff256116c984255fb7c6f6eaa1b060ce4679d5c9dc6bd9  onnxruntime/lib/onnxruntime.lib
```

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
| OpenVINO runtime (`openvino*.dll`) | 2026.0.0 build 20965 (`releases/2026/0`, c6d6a13a886) | Intel OpenVINO toolkit, https://github.com/openvinotoolkit/openvino, as shipped in the folder above | Apache-2.0 | `bin/<Config>/` |
| oneTBB (`tbb12.dll`, `tbb12_debug.dll`) | 2022.3.0 | oneAPI Threading Building Blocks, shipped with the OpenVINO runtime | Apache-2.0 | `bin/<Config>/` |

`module/SemtRetina/SemtRetina.vcxproj` links `lib/<Config>/retina_layer_model.lib` and its post-build
step copies `bin/<Config>/*.dll` to `<output>\system_libs\`. The model files are kept in `models/`
(next section). They must sit next to the executable: `retina_layer_model.dll` builds their path from
`GetModuleFileNameA(NULL)`. If they are missing, `RlmInitializeNetwork` fails and segmentation stays
on the classical path.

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
d30e924a11f2c2b83b35eb861237b2987af538c01f30f093479d0d5f22a9f2e3  bin/Debug/tbb12_debug.dll
148c8864154de0e30616e15650af9e7fdda8aa627af1fc3b9f0abf11d2d75f46  bin/Release/openvino.dll
ecc751b04506e1e0d28b6dbfe7237b1c2429aedd4fada3fbc6ca016395169b0d  bin/Release/openvino_auto_batch_plugin.dll
27d96540470c0720a42061f605b3bb507a035d78b3ebcf823447414d705cb7ab  bin/Release/openvino_auto_plugin.dll
b8f47e87a023d46d2c88ef15c1e2e8e914f1e26f7e0df4a9d201d2b17e4066bf  bin/Release/openvino_intel_cpu_plugin.dll
9ba6cab96099c7fd5dbf8218e4a4f95a1a732bfc8e9c6c06f589ad4a323a367d  bin/Release/openvino_ir_frontend.dll
dd9638bd6d61b812039ec015eb37bf5610ba8482eaf4638ac2e09c3e49e6578c  bin/Release/openvino_pytorch_frontend.dll
db0386c8962dbdad1122aa9c09e8d7fc53577faa7c829394cfcd26a0359565cf  bin/Release/retina_layer_model.dll
b24e99b40add5ce3132793c10f7325b8e9fdfb4db03465f5103cfb43146a5a9f  bin/Release/tbb12.dll
b0119516fb577e1145c188e57632108d29b5a6140a99a3a90c213da826b37d3b  include/retina_layer_model_api.h
3726e6bdc82d36e41f6d1c762a8ee06c170cee52dde416c25507b65e5ebe605f  include/rlm_common.h
b3d028203bcfad48e84b99973094342b2102a32df547f1e377d91d9057da5f6c  lib/Debug/retina_layer_model.lib
ca3631d911ae21e3b46ec27814d7fbbb99814b0ad21ebc60767d8023ca16a954  lib/Release/retina_layer_model.lib
```

## Retina layer models — `models/` (solution folder, not under `externs/`)

Installed on 2026-12-17 in place of the HOCT engines that came with `externs/hoctnet` (files dated
2026-03-06 and 2026-04-08, still in `huvitz-hoct-toolkit` `HCT-9000/externs/hoctnet/bin/`).

| File | Description | Source | Licence |
|---|---|---|---|
| `retina_segm_engine_m.onnx` / `.xml` / `.bin` | `UNextRetina` layer network trained at 512x768 (cube scans), 8 classes. Input `input` float32 `[N,1,H,W]`, output `softmax` `[N,8,H,W]`. ONNX for `RetinaOrtBackend`, OpenVINO IR (FP16) for `retina_layer_model.dll`. | `huvitz-wlso-image` repository, export of 2026-12-17 (`root/engines/retina-segm-unext/261217_w512_h768/`) | Huvitz internal / proprietary |
| `retina_segm_engine_s.onnx` / `.xml` / `.bin` | Same network trained at 384x384 (angio patterns), same formats. | `huvitz-wlso-image` repository, export of 2026-12-16 (`root/engines/retina-segm-unext/261216_w384_h384/`) | Huvitz internal / proprietary |

`program/*/prebuild.bat` copies the `.onnx` files to `<output>\models\` and the `.xml` / `.bin` files
to `<output>\`; `program/*/postbuild.bat` copies both on to the deploy folder.

SHA-256 (relative to `models/`):

```
16a145cfe4b6ec84a4f407ceaa5018bc3fd966e6b9512fbfbf40bf624aaea09d  retina_segm_engine_m.bin
ce8837ed39e6db3e1aa3303c9b7457452dee8c802c4b60f55df1518f72c76da4  retina_segm_engine_m.onnx
965a605c2211e6b0ea965618b4de1fab95bac09b7ee976daf1fa12119b0f6148  retina_segm_engine_m.xml
eda10f89ffebc9dbaa674118932199ee92a4ad556a03adffdd04f4cb1cd3f43e  retina_segm_engine_s.bin
cffb89ade407cccba7cd5f0897edef636f0a942106ca32b31a4bde4114d4ced1  retina_segm_engine_s.onnx
965a605c2211e6b0ea965618b4de1fab95bac09b7ee976daf1fa12119b0f6148  retina_segm_engine_s.xml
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
