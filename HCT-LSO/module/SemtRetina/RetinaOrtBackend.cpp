#include "pch.h"
#include "RetinaOrtBackend.h"
#include "RetinaSegmentModel.h"

#include <array>
#include <chrono>
#include <cstring>
#include <mutex>
#include <stdexcept>

// Compiled in, and its import library linked, only where externs\onnxruntime is present.
#if __has_include(<onnxruntime_cxx_api.h>)
#include <onnxruntime_cxx_api.h>
#include <onnxruntime_session_options_config_keys.h>
#pragma comment(lib, "onnxruntime.lib")
#define SEMT_RETINA_HAS_ORT 1
#else
#define SEMT_RETINA_HAS_ORT 0
#endif

using namespace semt_retina;
using namespace cpp_util;


#if SEMT_RETINA_HAS_ORT
namespace
{
	// Contract of the exported models. The softmax is part of the graph.
	constexpr const char* INPUT_NAME = "input";
	constexpr const char* OUTPUT_NAME = "softmax";
	constexpr const wchar_t* MODEL_FILE_M = L"models\\retina_segm_engine_m.onnx";
	constexpr const wchar_t* MODEL_FILE_S = L"models\\retina_segm_engine_s.onnx";
	constexpr const char* CUDA_DEVICE_ID = "0";

	using Clock = std::chrono::steady_clock;

	double elapsedMs(Clock::time_point since)
	{
		return std::chrono::duration<double, std::milli>(Clock::now() - since).count();
	}

	void ORT_API_CALL onOrtLogMessage(void* /*param*/, OrtLoggingLevel severity, const char* category,
		const char* /*logid*/, const char* location, const char* message) noexcept
	{
		try {
			const char* cat = category ? category : "";
			const char* msg = message ? message : "";
			if (severity >= ORT_LOGGING_LEVEL_ERROR) {
				LogE() << "ORT[" << cat << "] " << msg << " @ " << (location ? location : "");
			}
			else if (severity == ORT_LOGGING_LEVEL_WARNING) {
				LogW() << "ORT[" << cat << "] " << msg;
			}
			else {
				LogD() << "ORT[" << cat << "] " << msg;
			}
		}
		catch (...) {
		}
	}

	// ONNX Runtime keeps one environment per process. Never destroyed, as in EyeAlign:
	// tearing the runtime down while the process exits can hang.
	Ort::Env& ortEnvironment(void)
	{
		static Ort::Env* environment = [] {
			auto* created = new Ort::Env(ORT_LOGGING_LEVEL_WARNING, "semtretina", &onOrtLogMessage, nullptr);
			created->DisableTelemetryEvents();
			return created;
		}();
		return *environment;
	}

	// Folder of a loaded module with its trailing separator; nullptr is the executable.
	std::wstring moduleFolder(HMODULE module)
	{
		wchar_t buffer[MAX_PATH] = {};
		const DWORD length = GetModuleFileNameW(module, buffer, MAX_PATH);
		std::wstring path(buffer, length);
		const size_t slash = path.find_last_of(L"\\/");
		path.resize(slash == std::wstring::npos ? 0 : slash + 1);
		return path;
	}

	// The model files sit in models\ next to the executable.
	std::wstring modelPath(const wchar_t* file)
	{
		return moduleFolder(nullptr) + file;
	}

	// cuDNN looks its sub-libraries up by bare name, a search that does not cover system_libs,
	// and aborts the process when one is not found. Loaded here by full path, those lookups
	// resolve to the copies next to onnxruntime.dll. Nothing to load when cuDNN is not shipped there.
	void preloadCudnn(void)
	{
		const HMODULE runtime = GetModuleHandleW(L"onnxruntime.dll");
		if (runtime == nullptr) {
			return;
		}
		const std::wstring folder = moduleFolder(runtime);

		std::vector<std::wstring> files;
		WIN32_FIND_DATAW found = {};
		const HANDLE search = FindFirstFileW((folder + L"cudnn*.dll").c_str(), &found);
		if (search != INVALID_HANDLE_VALUE) {
			do {
				files.push_back(folder + found.cFileName);
			} while (FindNextFileW(search, &found));
			FindClose(search);
		}
		// cudnn64_N.dll alone is not enough: without the core library the first cuDNN call ends the process.
		bool complete = files.empty();
		for (const auto& file : files) {
			if (LoadLibraryExW(file.c_str(), nullptr, LOAD_WITH_ALTERED_SEARCH_PATH) == nullptr) {
				throw std::runtime_error("cannot load " + wtoa(file));
			}
			complete = complete || file.find(L"cudnn_graph", folder.size()) != std::wstring::npos;
		}
		if (!complete) {
			throw std::runtime_error("cuDNN is incomplete in " + wtoa(folder));
		}
	}

	void appendCudaProvider(Ort::SessionOptions& options)
	{
		const OrtApi& api = Ort::GetApi();
		OrtCUDAProviderOptionsV2* created = nullptr;
		Ort::ThrowOnError(api.CreateCUDAProviderOptions(&created));
		const std::unique_ptr<OrtCUDAProviderOptionsV2, decltype(api.ReleaseCUDAProviderOptions)> cuda(created, api.ReleaseCUDAProviderOptions);

		const char* keys[] = { "device_id" };
		const char* values[] = { CUDA_DEVICE_ID };
		Ort::ThrowOnError(api.UpdateCUDAProviderOptions(cuda.get(), keys, values, 1));
		options.AppendExecutionProvider_CUDA_V2(*cuda);
	}

	struct ModelSession
	{
		std::unique_ptr<Ort::Session> session;
		int width = 0;
		int height = 0;
		std::vector<float> input;				// height * width, referenced by the input tensor of every run
	};

	void runModel(const Ort::MemoryInfo& memoryInfo, ModelSession& model, float* probs)
	{
		const int classes = RetinaSegmentModel::numberOfClasses();
		const std::array<int64_t, 4> inputShape{ 1, 1, model.height, model.width };
		const std::array<int64_t, 4> outputShape{ 1, classes, model.height, model.width };
		const size_t outputSize = static_cast<size_t>(classes) * model.height * model.width;

		// The output tensor wraps the caller's buffer: the result is copied off the GPU straight into it.
		Ort::Value input = Ort::Value::CreateTensor<float>(memoryInfo, model.input.data(), model.input.size(), inputShape.data(), inputShape.size());
		Ort::Value output = Ort::Value::CreateTensor<float>(memoryInfo, probs, outputSize, outputShape.data(), outputShape.size());
		const char* inputNames[] = { INPUT_NAME };
		const char* outputNames[] = { OUTPUT_NAME };
		model.session->Run(Ort::RunOptions{ nullptr }, inputNames, &input, 1, outputNames, &output, 1);
	}

	void loadModel(ModelSession& model, const wchar_t* file, int width, int height,
		const Ort::SessionOptions& options, const Ort::MemoryInfo& memoryInfo)
	{
		const std::wstring path = modelPath(file);
		auto session = std::make_unique<Ort::Session>(ortEnvironment(), path.c_str(), options);

		Ort::AllocatorWithDefaultOptions allocator;
		bool hasInput = false, hasOutput = false;
		for (size_t i = 0; i < session->GetInputCount(); ++i) {
			hasInput = hasInput || std::strcmp(session->GetInputNameAllocated(i, allocator).get(), INPUT_NAME) == 0;
		}
		for (size_t i = 0; i < session->GetOutputCount(); ++i) {
			hasOutput = hasOutput || std::strcmp(session->GetOutputNameAllocated(i, allocator).get(), OUTPUT_NAME) == 0;
		}
		if (!hasInput || !hasOutput) {
			throw std::runtime_error(wtoa(path) + " lacks the '" + INPUT_NAME + "' / '" + OUTPUT_NAME + "' tensors");
		}

		model.session = std::move(session);
		model.width = width;
		model.height = height;
		model.input.assign(static_cast<size_t>(width) * height, 0.0f);

		// First run: sets CUDA up for this input size and fails here if the output shape is not as expected.
		std::vector<float> probs(static_cast<size_t>(RetinaSegmentModel::numberOfClasses()) * width * height);
		runModel(memoryInfo, model, probs.data());
	}
}
#endif


struct RetinaOrtBackend::RetinaOrtBackendImpl
{
	std::mutex mutex;
	bool loadAttempted = false;
	bool loaded = false;
	bool runFailureLogged = false;

#if SEMT_RETINA_HAS_ORT
	Ort::MemoryInfo memoryInfo{ nullptr };
	ModelSession modelM;
	ModelSession modelS;
	std::array<float, 256> pixelValue{};		// 8 bit pixel -> network input, scaled as retina_layer_model.dll does
#endif
};


RetinaOrtBackend::RetinaOrtBackend() :
	d_ptr(std::make_unique<RetinaOrtBackendImpl>())
{}


RetinaOrtBackend::~RetinaOrtBackend() = default;


// The sessions hold CUDA resources and are left to the OS at exit: releasing them from a
// static destructor, when the runtime's threads are already gone, can hang the process.
RetinaOrtBackend& semt_retina::RetinaOrtBackend::instance(void)
{
	static RetinaOrtBackend* backend = new RetinaOrtBackend();
	return *backend;
}


bool semt_retina::RetinaOrtBackend::load(void)
{
	auto& state = impl();
	std::lock_guard<std::mutex> lock(state.mutex);
	if (state.loadAttempted) {
		return state.loaded;
	}
	state.loadAttempted = true;

#if SEMT_RETINA_HAS_ORT
	const auto start = Clock::now();
	try {
		// First: a provider that fails to start reports through the environment's logger.
		ortEnvironment();

		Ort::SessionOptions options;
		options.SetGraphOptimizationLevel(GraphOptimizationLevel::ORT_ENABLE_ALL);
		options.SetExecutionMode(ExecutionMode::ORT_SEQUENTIAL);
		// The network runs on the GPU. One CPU thread that does not spin-wait leaves the cores
		// to the segmentation workers.
		options.SetInterOpNumThreads(1);
		options.SetIntraOpNumThreads(1);
		options.AddConfigEntry(kOrtSessionOptionsConfigAllowIntraOpSpinning, "0");
		// Errors only: every CUDA session warns that shape operators stay on the CPU, which is intended.
		options.SetLogSeverityLevel(static_cast<int>(ORT_LOGGING_LEVEL_ERROR));
		preloadCudnn();
		appendCudaProvider(options);

		state.memoryInfo = Ort::MemoryInfo::CreateCpu(OrtArenaAllocator, OrtMemTypeDefault);
		for (int i = 0; i < 256; ++i) {
			state.pixelValue[i] = static_cast<float>(i) / 255.0f * 2.0f - 1.0f;
		}

		loadModel(state.modelM, MODEL_FILE_M, RetinaSegmentModel::inputWidthM(), RetinaSegmentModel::inputHeightM(), options, state.memoryInfo);
		loadModel(state.modelS, MODEL_FILE_S, RetinaSegmentModel::inputWidthS(), RetinaSegmentModel::inputHeightS(), options, state.memoryInfo);

		state.loaded = true;
		LogI() << "Retina layer model loaded on ONNX Runtime CUDA, " << elapsedMs(start) << " ms";
		return true;
	}
	catch (const std::exception& e) {
		LogI() << "Retina layer model on ONNX Runtime CUDA is not available: " << e.what();
	}
	state.modelM = ModelSession{};
	state.modelS = ModelSession{};
#endif
	return false;
}


bool semt_retina::RetinaOrtBackend::infer(const unsigned char* bscan, int width, int height, float* probs)
{
#if SEMT_RETINA_HAS_ORT
	auto& state = impl();
	std::lock_guard<std::mutex> lock(state.mutex);
	if (!state.loaded) {
		return false;
	}

	auto& model = (width <= state.modelS.width ? state.modelS : state.modelM);
	if (width != model.width || height != model.height) {
		return false;
	}

	try {
		for (size_t i = 0; i < model.input.size(); ++i) {
			model.input[i] = state.pixelValue[bscan[i]];
		}
		runModel(state.memoryInfo, model, probs);
		return true;
	}
	catch (const std::exception& e) {
		if (!state.runFailureLogged) {
			state.runFailureLogged = true;
			LogE() << "Retina layer model inference on ONNX Runtime CUDA failed: " << e.what();
		}
	}
#else
	(void)bscan; (void)width; (void)height; (void)probs;
#endif
	return false;
}


RetinaOrtBackend::RetinaOrtBackendImpl& semt_retina::RetinaOrtBackend::impl(void) const
{
	return *d_ptr;
}
