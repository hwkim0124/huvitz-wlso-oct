using System;
using System.IO;
using System.Text.Json;

namespace WsoNativeLib.Imaging
{
    public sealed record LsoDebugSettings(bool Enabled = false, long MinimumFreeBytes = 2147483648L)
    {
        private const string FileName = "lso-scan-debug.json";

        public static string OutputRoot => Path.Combine(
            Path.GetDirectoryName(typeof(LsoDebugSettings).Assembly.Location) is { Length: > 0 } directory
                ? directory : throw new InvalidOperationException("WsoNativeLib.dll has no filesystem location."),
            "LsoScanDebug");

        public static LsoDebugSettings Read(string configDirectory)
        {
            try
            {
                using var stream = File.Open(Path.Combine(configDirectory, FileName),
                    FileMode.Open, FileAccess.Read, FileShare.Read | FileShare.Delete);
                using var document = JsonDocument.Parse(stream);
                var root = document.RootElement;
                var settings = new LsoDebugSettings();
                if (root.ValueKind != JsonValueKind.Object
                    || (root.TryGetProperty("version", out var version)
                        && (version.ValueKind != JsonValueKind.Number || !version.TryGetInt32(out int v) || v != 1)))
                    return settings;
                if (root.TryGetProperty("minimumFreeBytes", out var size))
                {
                    if (size.ValueKind != JsonValueKind.Number || !size.TryGetInt64(out long bytes) || bytes < 0)
                        return settings;
                    settings = settings with { MinimumFreeBytes = bytes };
                }
                return settings with
                {
                    Enabled = root.TryGetProperty("enabled", out var enabled) && enabled.ValueKind == JsonValueKind.True,
                };
            }
            catch (Exception e) when (e is IOException or UnauthorizedAccessException or JsonException
                or ArgumentException or NotSupportedException or System.Security.SecurityException)
            {
                return new LsoDebugSettings();
            }
        }

        public static void SetEnabled(string configDirectory, bool enabled)
        {
            string path = Path.GetFullPath(Path.Combine(configDirectory, FileName));
            string temporary = path + "." + Guid.NewGuid().ToString("N") + ".tmp";
            long minimumFreeBytes = Read(configDirectory).MinimumFreeBytes;
            Directory.CreateDirectory(Path.GetDirectoryName(path)!);
            try
            {
                using (var stream = File.Open(temporary, FileMode.CreateNew, FileAccess.Write, FileShare.None))
                {
                    JsonSerializer.Serialize(stream, new { version = 1, enabled, minimumFreeBytes });
                    stream.Flush(flushToDisk: true);
                }
                File.Move(temporary, path, overwrite: true);
            }
            finally
            {
                try { File.Delete(temporary); }
                catch (IOException) { }
                catch (UnauthorizedAccessException) { }
            }
        }
    }
}
