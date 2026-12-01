using System;
using System.Collections.Generic;
using System.Globalization;
using System.IO;
using System.Reflection;
using System.Security.Cryptography;
using System.Text.Json;
using System.Text.Json.Serialization;
using System.Threading;
using System.Threading.Channels;
using System.Threading.Tasks;
using System.Windows.Media;
using static WsoNativeLib.WsoLsoDefs;

namespace WsoNativeLib.Imaging
{
    // Pixels must remain unchanged through FinishAsync; the writer does not take a second copy.
    public sealed record LsoDebugFrame(byte[] Pixels, int Width, int Height, int BytesPerPixel,
        int PixelFormat, int FlipMode, int FrameNumber, DateTime CapturedUtc);

    public sealed class LsoDebugCapture
    {
        private static readonly string[] PreviewRoles = { "anterior_lower", "anterior_left", "anterior_right", "ir_preview" };
        private const string FundusPrefix = "fundus_";
        private const int MaxPendingWrites = 16;
        private const long MaxPendingPixelBytes = 128L * 1024 * 1024;
        private const int MaxWrites = 1024; // Bound the manifest as well as the live queue.
        private const int MaxParameters = 128;
        private const int MaxIssueDetails = 32;
        private static readonly SemaphoreSlim CaptureSlots = new(2, 2);
        private static readonly JsonSerializerOptions BundleJson = new()
        {
            WriteIndented = true,
            PropertyNamingPolicy = JsonNamingPolicy.CamelCase,
            DefaultIgnoreCondition = JsonIgnoreCondition.WhenWritingNull,
        };
        private static readonly JsonSerializerOptions ParameterJson = new()
        {
            IncludeFields = true,
            NumberHandling = JsonNumberHandling.AllowNamedFloatingPointLiterals,
        };

        private readonly string _app;
        private readonly string _captureId;
        private readonly DateTime _startedUtc;
        private readonly Action<string> _log;
        private readonly object _gate = new();
        private readonly Channel<WriteJob> _queue = Channel.CreateBounded<WriteJob>(
            new BoundedChannelOptions(MaxPendingWrites)
            {
                SingleReader = true,
                SingleWriter = true, // all TryWrite/TryComplete calls are serialized by _gate
                FullMode = BoundedChannelFullMode.Wait, // TryWrite reports a full queue; no waiter is created
                AllowSynchronousContinuations = false,
            });
        private readonly Dictionary<string, object?> _parameters = new(StringComparer.Ordinal);
        private readonly HashSet<string> _acceptedFrames = new(StringComparer.Ordinal);
        private readonly List<BundleFile> _files = new();
        private readonly List<Asset> _assets = new();
        private readonly List<Issue> _issues = new();
        private readonly Task _writer;
        private long _issueCount;
        private long _pendingPixelBytes;
        private int _acceptedWrites;
        private int _writtenFundusFrames;
        private string? _captureStatus;
        private int _expectedFundusFrames;

        public string DirectoryPath { get; }

        private LsoDebugCapture(string directory, string app, string captureId, DateTime startedUtc, Action<string> log)
        {
            DirectoryPath = directory;
            _app = app;
            _captureId = captureId;
            _startedUtc = startedUtc;
            _log = log;
            _writer = Task.Run(WriteAsync);
        }

        public static LsoDebugCapture? Begin(LsoDebugSettings settings, string app, Action<string> log, string? outputRoot = null)
        {
            if (!settings.Enabled)
                return null;
            if (app is not ("Agent" or "Toolkit"))
            {
                Log(log, "LSO scan debug skipped: unsupported app name.");
                return null;
            }
            if (!CaptureSlots.Wait(0))
            {
                Log(log, "LSO scan debug skipped: too many debug captures still active.");
                return null;
            }
            try
            {
                string root = Path.GetFullPath(outputRoot ?? LsoDebugSettings.OutputRoot);
                long minimum = Math.Max(0, settings.MinimumFreeBytes);
                if (minimum > 0)
                {
                    long available = new DriveInfo(Path.GetPathRoot(root)!).AvailableFreeSpace;
                    if (available < minimum)
                    {
                        Log(log, $"LSO scan debug skipped: {root} has {available} bytes free; {minimum} required.");
                        CaptureSlots.Release();
                        return null;
                    }
                }
                DateTime started = DateTime.UtcNow;
                string id = Guid.NewGuid().ToString("N");
                string folder = $"{started.ToString("HHmmss.fffffff'Z'", CultureInfo.InvariantCulture)}_{app}_{id}";
                string directory = Path.Combine(root, started.ToString("yyyy-MM-dd", CultureInfo.InvariantCulture), folder);
                Directory.CreateDirectory(directory);
                var capture = new LsoDebugCapture(directory, app, id, started, log);
                Log(log, $"LSO scan debug started: {directory}");
                return capture;
            }
            catch (Exception e)
            {
                CaptureSlots.Release();
                Log(log, $"LSO scan debug skipped: {e.Message}");
                return null;
            }
        }

        public void AddFrame(string role, LsoDebugFrame frame)
        {
            lock (_gate)
            {
                if (_captureStatus != null)
                    return;
                if (Array.IndexOf(PreviewRoles, role) < 0 && !IsFundusRole(role))
                {
                    AddIssue("frame", "invalid-role");
                    return;
                }
                if (frame?.Pixels == null)
                {
                    AddIssue(role, "missing-pixels");
                    return;
                }
                if (_acceptedFrames.Contains(role))
                {
                    AddIssue(role, "duplicate-role");
                    return;
                }
                long bytes = frame.Pixels.LongLength;
                if (Enqueue(new WriteJob(role, bytes, () => WriteFrame(role, frame))))
                    _acceptedFrames.Add(role);
            }
        }

        // Values belong to the caller and must be immutable, managed snapshots.
        public void SetParameter(string name, object? value)
        {
            lock (_gate)
            {
                if (_captureStatus != null)
                    return;
                if (string.IsNullOrWhiteSpace(name) || name.Length > 128 || name is "assets" or "nativeUnavailable")
                    AddIssue("parameters", "invalid-or-reserved-name");
                else if (_parameters.Count >= MaxParameters && !_parameters.ContainsKey(name))
                    AddIssue("parameters", "parameter-limit");
                else
                    _parameters[name] = value;
            }
        }

        public void AddAsset(string role, string path, bool copy)
        {
            lock (_gate)
            {
                if (_captureStatus != null)
                    return;
                if (!IsAssetRole(role) || string.IsNullOrWhiteSpace(path) || path.Length > 32767)
                    AddIssue("asset", "invalid-role-or-path");
                else
                    Enqueue(new WriteJob(role, 0, () => WriteAsset(role, path, copy)));
            }
        }

        // Seal admission synchronously. The worker writes the manifest after draining every
        // accepted job, so Finish never competes with frames for an available queue slot.
        public Task FinishAsync(string captureStatus, int expectedFundusFrames = 1)
        {
            lock (_gate)
            {
                if (_captureStatus == null)
                {
                    if (captureStatus is not ("success" or "cancelled" or "failed"))
                    {
                        AddIssue("capture", "invalid-capture-status");
                        captureStatus = "failed";
                    }
                    _captureStatus = captureStatus;
                    _expectedFundusFrames = Math.Max(0, expectedFundusFrames);
                    if (expectedFundusFrames < 0)
                        AddIssue("capture", "invalid-expected-fundus-count");
                    _queue.Writer.TryComplete();
                }
            }
            return _writer;
        }

        private bool Enqueue(WriteJob job)
        {
            if (_acceptedWrites == MaxWrites)
                AddIssue(job.Role, "bundle-write-limit");
            else if (job.PixelBytes > MaxPendingPixelBytes - _pendingPixelBytes)
                AddIssue(job.Role, "pending-pixel-byte-limit");
            else if (!_queue.Writer.TryWrite(job))
                AddIssue(job.Role, "writer-queue-full");
            else
            {
                _acceptedWrites++;
                _pendingPixelBytes += job.PixelBytes;
                return true;
            }
            return false;
        }

        private async Task WriteAsync()
        {
            try
            {
                await foreach (var job in _queue.Reader.ReadAllAsync().ConfigureAwait(false))
                {
                    try { job.Write(); }
                    catch (Exception e) { AddIssue(job.Role, "write-failed", e); }
                    finally
                    {
                        lock (_gate)
                            _pendingPixelBytes -= job.PixelBytes;
                    }
                }

                string captureStatus;
                int expectedFundusFrames;
                lock (_gate)
                {
                    captureStatus = _captureStatus!;
                    expectedFundusFrames = _expectedFundusFrames;
                }
                WriteParameters();
                WriteManifest(captureStatus, expectedFundusFrames);
            }
            catch (Exception e)
            {
                Log(_log, $"LSO scan debug failed: {DirectoryPath}: {e.Message}");
            }
            finally
            {
                CaptureSlots.Release();
            }
        }

        private void WriteFrame(string role, LsoDebugFrame frame)
        {
            var encoding = (ColorPixelFormat)frame.PixelFormat switch
            {
                ColorPixelFormat.Mono8 => new FrameEncoding(PixelFormats.Gray8, 1, 8),
                ColorPixelFormat.Mono16 => new FrameEncoding(PixelFormats.Gray16, 2, 16),
                ColorPixelFormat.BayerRG8 => new FrameEncoding(PixelFormats.Gray8, 1, 8, "RGGB"),
                ColorPixelFormat.BayerRG16 => new FrameEncoding(PixelFormats.Gray16, 2, 16, "RGGB"),
                ColorPixelFormat.BayerRG12Packed => new FrameEncoding(PixelFormats.Gray16, 2, 12, "RGGB"),
                ColorPixelFormat.RGB8Packed => new FrameEncoding(PixelFormats.Rgb24, 3, 8),
                ColorPixelFormat.BGR8 => new FrameEncoding(PixelFormats.Bgr24, 3, 8),
                _ => throw new ArgumentException($"Unsupported native pixel format: {frame.PixelFormat}."),
            };
            if (frame.Width <= 0 || frame.Height <= 0 || frame.BytesPerPixel != encoding.BytesPerPixel)
                throw new ArgumentException("Invalid frame dimensions or bytes per pixel.");
            int stride = checked(frame.Width * frame.BytesPerPixel);
            if (frame.Pixels.Length != checked(stride * frame.Height))
                throw new ArgumentException("The frame buffer is not compact or does not match the dimensions.");

            string pixelSha256 = LsoCaptureRecord.Sha256Hex(frame.Pixels);
            // Anterior/IR preview frames as PNG, fundus frames as TIFF; both lossless.
            bool png = !IsFundusRole(role);
            BundleFile written = WriteFile(role, role + (png ? ".png" : ".tiff"), stream =>
                CameraHighDepthData.WriteImage(stream, frame.Width, frame.Height, frame.Pixels, encoding.Format, stride, png));
            _files.Add(written with
            {
                CapturedUtc = frame.CapturedUtc,
                FrameNumber = frame.FrameNumber,
                Width = frame.Width,
                Height = frame.Height,
                BytesPerPixel = frame.BytesPerPixel,
                PixelFormat = frame.PixelFormat,
                PixelFormatName = ((ColorPixelFormat)frame.PixelFormat).ToString(),
                Stride = stride,
                FlipMode = frame.FlipMode,
                EffectiveBits = encoding.EffectiveBits,
                SampleBits = encoding.Format.BitsPerPixel / (encoding.BytesPerPixel == 3 ? 3 : 1),
                SampleAlignment = encoding.EffectiveBits == 12 ? "right-aligned-little-endian"
                    : encoding.BytesPerPixel == 2 ? "little-endian" : null,
                NativeChannelOrder = frame.PixelFormat == (int)ColorPixelFormat.RGB8Packed ? "RGB"
                    : frame.PixelFormat == (int)ColorPixelFormat.BGR8 ? "BGR" : null,
                BayerPattern = encoding.BayerPattern,
                PixelSha256 = pixelSha256,
                PixelBytes = frame.Pixels.Length,
            });
            if (IsFundusRole(role))
                _writtenFundusFrames++;
        }

        private void WriteAsset(string role, string path, bool copy)
        {
            string sourcePath = Path.GetFullPath(path);
            using var source = File.Open(sourcePath, FileMode.Open, FileAccess.Read, FileShare.Read | FileShare.Delete);
            if (copy)
            {
                string subpath = $"presets/{role}{Path.GetExtension(sourcePath)}";
                Directory.CreateDirectory(Path.Combine(DirectoryPath, "presets"));
                BundleFile file = WriteFile(role, subpath, output => source.CopyTo(output));
                _files.Add(file);
                _assets.Add(new Asset(role, sourcePath, file.Path, file.SizeBytes, file.Sha256));
            }
            else
            {
                _assets.Add(new Asset(role, sourcePath, null, source.Length, Convert.ToHexString(SHA256.HashData(source))));
            }
        }

        private void WriteParameters()
        {
            var document = new Dictionary<string, object?>(StringComparer.Ordinal);
            foreach (var (name, value) in _parameters)
            {
                try { document.Add(name, JsonSerializer.SerializeToElement(value, ParameterJson)); }
                catch (Exception e) { AddIssue(name, "parameter-serialization-failed", e); }
            }
            _parameters.Clear();
            document.Add("assets", _assets);
            document.Add("nativeUnavailable", new
            {
                unavailable = "native-not-exported",
                boardScanProfile = "native-not-exported",
                boardTiming = "native-not-exported",
                cameraAtCapture = "native-not-exported",
            });
            try
            {
                _files.Add(WriteFile("parameters", "parameters.json", stream => JsonSerializer.Serialize(stream, document, BundleJson)));
            }
            catch (Exception e)
            {
                AddIssue("parameters", "write-failed", e);
            }
        }

        private void WriteManifest(string captureStatus, int expectedFundusFrames)
        {
            var written = new HashSet<string>(StringComparer.Ordinal);
            foreach (var file in _files)
                if (file.FrameNumber.HasValue || file.Path == "parameters.json")
                    written.Add(file.Role);
            var missingRoles = new List<string>();
            foreach (string role in PreviewRoles)
                if (!written.Contains(role))
                    missingRoles.Add(role);
            for (int i = 1; i <= Math.Min(expectedFundusFrames, MaxWrites); i++)
            {
                string role = FundusPrefix + i.ToString("D4", CultureInfo.InvariantCulture);
                if (!written.Contains(role))
                    missingRoles.Add(role);
            }
            if (!written.Contains("parameters"))
                missingRoles.Add("parameters");

            string status = captureStatus == "success"
                ? missingRoles.Count == 0 && _writtenFundusFrames >= expectedFundusFrames && _issueCount == 0
                    ? "complete" : "partial"
                : captureStatus;
            var manifest = new
            {
                version = 1,
                captureId = _captureId,
                app = _app,
                appVersion = Assembly.GetEntryAssembly()?.GetName().Version?.ToString(),
                startedUtc = _startedUtc,
                finishedUtc = DateTime.UtcNow,
                captureStatus,
                status,
                expectedFundusFrames,
                writtenFundusFrames = _writtenFundusFrames,
                missingRoles,
                issueCount = _issueCount,
                issues = _issues,
                files = _files,
            };
            WriteFile("manifest", "manifest.json", stream => JsonSerializer.Serialize(stream, manifest, BundleJson), hash: false);
            Log(_log, $"LSO scan debug {status}: {DirectoryPath} ({missingRoles.Count} missing roles, {_issueCount} write issues)");
        }

        private BundleFile WriteFile(string role, string relativePath, Action<Stream> write, bool hash = true)
        {
            string path = Path.Combine(DirectoryPath, relativePath);
            string temporary = path + "." + Guid.NewGuid().ToString("N") + ".tmp";
            try
            {
                long size;
                string? sha256 = null;
                using (var stream = File.Open(temporary, FileMode.CreateNew, FileAccess.ReadWrite, FileShare.None))
                {
                    write(stream);
                    size = stream.Length;
                    if (hash)
                    {
                        stream.Position = 0;
                        sha256 = Convert.ToHexString(SHA256.HashData(stream));
                    }
                }
                File.Move(temporary, path);
                return new BundleFile(role, relativePath, size, sha256);
            }
            finally
            {
                try { File.Delete(temporary); }
                catch (IOException) { }
                catch (UnauthorizedAccessException) { }
            }
        }

        private void AddIssue(string role, string reason, Exception? error = null)
        {
            string? detail = error?.Message;
            lock (_gate)
            {
                _issueCount++;
                if (_issues.Count < MaxIssueDetails)
                    _issues.Add(new Issue(role, reason, detail is { Length: > 512 } ? detail[..512] : detail));
            }
        }

        private static bool IsFundusRole(string? role) =>
            role is { Length: >= 11 and <= 17 } && role.StartsWith(FundusPrefix, StringComparison.Ordinal)
            && int.TryParse(role.AsSpan(FundusPrefix.Length), NumberStyles.None, CultureInfo.InvariantCulture, out int index)
            && index > 0 && role.AsSpan(FundusPrefix.Length).SequenceEqual(index.ToString("D4", CultureInfo.InvariantCulture));

        private static bool IsAssetRole(string? role)
        {
            if (role is not { Length: > 0 and <= 80 })
                return false;
            foreach (char c in role)
                if (!char.IsAsciiLetterOrDigit(c) && c is not ('_' or '-'))
                    return false;
            return true;
        }

        private static void Log(Action<string> log, string message)
        {
            try { log(message); }
            catch (Exception) { } // Diagnostics cannot fail acquisition, even when the logger has closed.
        }

        private sealed record WriteJob(string Role, long PixelBytes, Action Write);
        private sealed record FrameEncoding(PixelFormat Format, int BytesPerPixel, int EffectiveBits, string? BayerPattern = null);
        private sealed record Asset(string Role, string SourcePath, string? Path, long SizeBytes, string? Sha256);
        private sealed record Issue(string Role, string Reason, string? Detail);
        private sealed record BundleFile(string Role, string Path, long SizeBytes, string? Sha256)
        {
            public DateTime? CapturedUtc { get; init; }
            public int? FrameNumber { get; init; }
            public int? Width { get; init; }
            public int? Height { get; init; }
            public int? BytesPerPixel { get; init; }
            public int? PixelFormat { get; init; }
            public string? PixelFormatName { get; init; }
            public int? Stride { get; init; }
            public int? FlipMode { get; init; }
            public int? EffectiveBits { get; init; }
            public int? SampleBits { get; init; }
            public string? SampleAlignment { get; init; }
            public string? NativeChannelOrder { get; init; }
            public string? BayerPattern { get; init; }
            public string? PixelSha256 { get; init; }
            public int? PixelBytes { get; init; }
        }
    }
}
