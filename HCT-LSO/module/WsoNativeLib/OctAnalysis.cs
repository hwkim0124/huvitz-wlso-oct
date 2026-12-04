using System;
using System.Collections.Generic;
using System.Linq;
using System.Text;
using System.Threading.Tasks;
using System.Runtime.InteropServices;
using System.ComponentModel;

namespace WsoNativeLib
{
    using static LibraryConfig;
    using static WsoDomain;
    using static WsoOctScan;
    using static WsoOctAngio;
    using static WsoOctSegm;

    public static class OctAnalysis
    {
        const string LibraryName = WsoSystemDllPath;
        static private int _sourceId = -1;
        static private int _reportId = -1;

        // P/Invoke declarations
        /////////////////////////////////////////////////////////////////////////////////////////////
        [DllImport(LibraryName)]
        [return: MarshalAs(UnmanagedType.I1)]
        private static extern bool isOctScanProtocolResultReady();

        [DllImport(LibraryName)]
        [return: MarshalAs(UnmanagedType.I1)]
        private static extern bool clearAllOctScanDataSources();

        [DllImport(LibraryName)]
        [return: MarshalAs(UnmanagedType.I1)]
        private static extern bool clearAllOctScanDataReports();

        [DllImport(LibraryName)]
        [return: MarshalAs(UnmanagedType.I1)]
        private static extern bool isOctScanDataSourceValid(int sourceId);

        [DllImport(LibraryName)]
        [return: MarshalAs(UnmanagedType.I1)]
        private static extern bool isOctScanDataReportValid(int reportId);

        [DllImport(LibraryName)]
        [return: MarshalAs(UnmanagedType.I1)]
        private static extern bool processOctScanProtocolResult([MarshalAs(UnmanagedType.I1)] bool segment, [MarshalAs(UnmanagedType.I1)] bool clearOlds, ref int sourceId);

        [DllImport(LibraryName)]
        [return: MarshalAs(UnmanagedType.I1)]
        private static extern bool analyzeOctScanProtocolData(int sourceId, [MarshalAs(UnmanagedType.I1)] bool segment, ref int reportId);

        [DllImport(LibraryName)]
        [return: MarshalAs(UnmanagedType.I1)]
        private static extern bool segmentOctScanProtocolData(int sourceId);

        [DllImport(LibraryName, CharSet = CharSet.Unicode)]
        [return: MarshalAs(UnmanagedType.I1)]
        private static extern bool importOctScanProtocolResult(string dir_path, [MarshalAs(UnmanagedType.I1)] bool clearOlds, ref int sourceId);

        [DllImport(LibraryName, CharSet = CharSet.Unicode)]
        [return: MarshalAs(UnmanagedType.I1)]
        private static extern bool exportOctScanProtocolResult(string dir_path, StringBuilder out_path, int sourceId);

        [DllImport(LibraryName, CharSet = CharSet.Unicode)]
        [return: MarshalAs(UnmanagedType.I1)]
        private static extern bool exportOctScanProtocolResultToDir(string dir_path, int sourceId);

        [DllImport(LibraryName, CharSet = CharSet.Unicode)]
        [return: MarshalAs(UnmanagedType.I1)]
        private static extern bool importOctScanProtocolResultFromJson([MarshalAs(UnmanagedType.LPUTF8Str)] string protocol_json, string image_dir, [MarshalAs(UnmanagedType.I1)] bool clearOlds, ref int sourceId);

        [DllImport(LibraryName)]
        private static extern int getOctScanProtocolSnapshot(int sourceId, byte[]? buffer, int size);

        [DllImport(LibraryName)]
        private static extern int getOctPatternContentCount(int sourceId);

        [DllImport(LibraryName)]
        private static extern int getOctPreviewContentCount(int sourceId);

        [DllImport(LibraryName)]
        [return: MarshalAs(UnmanagedType.I1)]
        private static extern bool getOctPatternContentImage(int sourceId, int imageIdx, ref OctScanImageDescript image);

        [DllImport(LibraryName)]
        [return: MarshalAs(UnmanagedType.I1)]
        private static extern bool getOctPreviewContentImage(int sourceId, int imageIdx, ref OctScanImageDescript image);

        [DllImport(LibraryName)]
        [return: MarshalAs(UnmanagedType.I1)]
        private static extern bool getOctRetinaBsegmDescriptor(int sourceId, int imageIdx, ref OctRetinaBsegmDescriptor desc);

        [DllImport(LibraryName)]
        [return: MarshalAs(UnmanagedType.I1)]
        private static extern bool getOctCorneaBsegmDescriptor(int sourceId, int imageIdx, ref OctCorneaBsegmDescriptor desc);
        
        [DllImport(LibraryName)]
        [return: MarshalAs(UnmanagedType.I1)]
        private static extern bool getOctBsegmLayerPoints(int sourceId, int imageIdx, OcularLayerType type, ref OctBsegmLayerPoints layer);

        [DllImport(LibraryName)]
        [return: MarshalAs(UnmanagedType.I1)]
        private static extern bool getOctRetinaBsegmTraits(int sourceId, int imageIdx, ref OctRetinaBsegmTraits traits);

        [DllImport(LibraryName)]
        [return: MarshalAs(UnmanagedType.I1)]
        private static extern bool getOctCorneaBsegmTraits(int sourceId, int imageIdx, ref OctCorneaBsegmTraits traits);

        // which: 0 retina descriptor, 1 cornea descriptor, 2 layer points, 3 retina traits,
        // 4 cornea traits (OctBsegmStructId in WsoDomain/OctScanSegm.h).
        [DllImport(LibraryName)]
        private static extern int getOctBsegmStructSize(int which);


        [DllImport(LibraryName)]
        [return: MarshalAs(UnmanagedType.I1)]
        private static extern bool getOctReportEnfaceImage(int reportId, OctStratumParam param, ref OctEnfaceImageDescript desc);

        [DllImport(LibraryName)]
        [return: MarshalAs(UnmanagedType.I1)]
        private static extern bool getOctReportAngioImage(int reportId, OctStratumParam param, ref OctAngioImageDescript desc);

        [DllImport(LibraryName)]
        [return: MarshalAs(UnmanagedType.I1)]
        private static extern bool getOctReportThicknessMap(int reportId, OctStratumParam param, ref OctThicknessMapDescript desc);

        [DllImport(LibraryName)]
        [return: MarshalAs(UnmanagedType.I1)]
        private static extern bool getOctReportETDRSChart(int reportId, OctStratumParam param, ref OctETDRSChartDescript desc);

        [DllImport(LibraryName)]
        [return: MarshalAs(UnmanagedType.I1)]
        private static extern bool getOctReportGCCThickChart(int reportId, OctStratumParam param, ref OctGCCThickChartDescript desc);


        [DllImport(LibraryName)]
        [return: MarshalAs(UnmanagedType.I1)]
        private static extern bool getOctReportClockChart(int reportId, OctStratumParam param, ref OctClockChartDescript desc);

        [DllImport(LibraryName)]
        [return: MarshalAs(UnmanagedType.I1)]
        private static extern bool getOctReportAngioChart(int reportId, OctStratumParam param, ref OctAngioChartDescript desc);

        [DllImport(LibraryName)]
        [return: MarshalAs(UnmanagedType.I1)]
        private static extern bool getOctReportAngioDecorrImage(int reportId, int lineIdx, out int width, out int height, out IntPtr data);

        [DllImport(LibraryName)]
        [return: MarshalAs(UnmanagedType.I1)]
        private static extern bool getOctReportAngioOptions(int reportId, out int usePAR, out float noiseRate);

        [DllImport(LibraryName)]
        [return: MarshalAs(UnmanagedType.I1)]
        private static extern bool setOctReportAngioOptions(int reportId, int usePAR, float noiseRate);

        [DllImport(LibraryName)]
        [return: MarshalAs(UnmanagedType.I1)]
        private static extern bool computeOctAngioGridChart(byte[] bits, int width, int height,
            float rangeX, float rangeY, float centerX, float centerY, float threshold, [Out] float[] density);

        [DllImport(LibraryName)]
        [return: MarshalAs(UnmanagedType.I1)]
        private static extern bool computeOctAngioDonutChart(byte[] bits, int width, int height,
            float rangeX, float rangeY, float centerX, float centerY, float innerDiam, float outerDiam, float threshold,
            [Out] float[] sections, out float superior, out float inferior, out float total);

        [DllImport(LibraryName)]
        [return: MarshalAs(UnmanagedType.I1)]
        private static extern bool computeOctAngioFAZ(byte[] bits, int width, int height,
            float rangeX, float rangeY, float fazThreshold, out float areaMm2, out float perimeterMm,
            [Out] float[] pointsMm, ref int numPoints);


        [DllImport(LibraryName)]
        [return: MarshalAs(UnmanagedType.I1)]
        private static extern bool getOctReportMacularSummary(int reportId, ref OctMacularSummaryDescriptor desc);

        [DllImport(LibraryName)]
        [return: MarshalAs(UnmanagedType.I1)]
        private static extern bool getOctReportOpticDiscSummary(int reportId, ref OctOpticDiscSummaryDescriptor desc);

        [DllImport(LibraryName)]
        [return: MarshalAs(UnmanagedType.I1)]
        private static extern bool getOctReportProtocolDescript(int reportId, ref OctProtocolDescript desc);

        [DllImport(LibraryName)]
        [return: MarshalAs(UnmanagedType.I1)]
        private static extern bool getOctReportProtocolInitParam(int reportId, ref OctProtocolInitParam param);

        [DllImport(LibraryName)]
        [return: MarshalAs(UnmanagedType.I1)]
        private static extern bool getOctResultProtocolInitParam(int sourceId, ref OctProtocolInitParam param);


        // Public methods
        /////////////////////////////////////////////////////////////////////////////////////////////
        public static bool IsProtocolResultReady()
        {
            return isOctScanProtocolResultReady();
        }
        public static bool ClearAllDataSources()
        {
            _sourceId = -1;
            return clearAllOctScanDataSources();
        }
        public static bool ClearAllDataReports()
        {
            _reportId = -1;
            return clearAllOctScanDataReports();
        }

        public static bool IsOctScanDataSourceValid(int sourceId)
        {
            return isOctScanDataSourceValid(sourceId);
        }
        public static bool IsOctScanDataReportValid(int reportId)
        {
            return isOctScanDataReportValid(reportId);
        }

        public static int GetCurrentSourceId()
        {
            return _sourceId;
        }
        public static int GetCurrentReportId()
        {
            return _reportId;
        }
                
        public static bool ProcessProtocolResult(bool segment, bool clearOlds, ref int sourceId)
        {
            bool result = processOctScanProtocolResult(segment, clearOlds, ref sourceId);
            _sourceId = result ? sourceId : -1;
            return result;
        }

        public static bool AnalyzeProtocolData(int sourceId, bool segment, ref int reportId)
        {
            bool result = analyzeOctScanProtocolData(sourceId, segment, ref reportId);
            _reportId = result ? _reportId : -1;
            return result;
        }

        public static bool SegmentProtocolData(int sourceId)
        {
            return segmentOctScanProtocolData(sourceId);
        }

        public static bool ImportProtocolResult(string dir_path, bool clearOlds, ref int sourceId)
        {
            bool result = importOctScanProtocolResult(dir_path, clearOlds, ref sourceId);
            _sourceId = result ? sourceId : -1;
            return result;
        }

        public static bool ExportProtocolResult(int sourceId, string root_path, out string export_path)
        {
            var builder = new StringBuilder(512);
            if (exportOctScanProtocolResult(root_path, builder, sourceId))
            {
                export_path = builder.ToString();
                return true;
            }
            export_path = "";
            return false;
        }

        /// <summary>
        /// 하위 폴더를 만들지 않고 지정한 폴더에 protocol.json과 B-Scan, Preview, EnFace 이미지를 그대로 내보냅니다.
        /// </summary>
        public static bool ExportProtocolResultToDir(int sourceId, string dir_path)
        {
            return exportOctScanProtocolResultToDir(dir_path, sourceId);
        }

        /// <summary>
        /// DB 등에 보관한 protocol.json 문자열과 이미지 폴더로 분석 source를 만듭니다.
        /// </summary>
        public static bool ImportProtocolResultFromJson(string protocol_json, string image_dir, bool clearOlds, ref int sourceId)
        {
            bool result = importOctScanProtocolResultFromJson(protocol_json, image_dir, clearOlds, ref sourceId);
            _sourceId = result ? sourceId : -1;
            return result;
        }

        /// <summary>
        /// source의 스캔 프로토콜을 protocol.json과 같은 형식의 문자열로 돌려줍니다. 실패하면 null입니다.
        /// </summary>
        public static string? GetProtocolSnapshot(int sourceId)
        {
            int length = getOctScanProtocolSnapshot(sourceId, null, 0);
            if (length < 0)
            {
                return null;
            }
            var buffer = new byte[length + 1];
            if (getOctScanProtocolSnapshot(sourceId, buffer, buffer.Length) != length)
            {
                return null;
            }
            return Encoding.UTF8.GetString(buffer, 0, length);
        }

        public static int GetPatternContentCount(int sourceId)
        {
            return getOctPatternContentCount(sourceId);
        }

        public static int GetPreviewContentCount(int sourceId)
        {
            return getOctPreviewContentCount(sourceId);
        }

        public static bool GetPatternImage(int sourceId, int image_idx, ref OctScanImageDescript image)
        {
            return getOctPatternContentImage(sourceId, image_idx, ref image);
        }
        public static bool GetPreviewImage(int sourceId, int image_idx, ref OctScanImageDescript image)
        {
            return getOctPreviewContentImage(sourceId, image_idx, ref image);
        }

        private static bool _structSizesVerified = false;

        /// <summary>
        /// Asserts that the C# mirrors of the native B-scan segmentation structs have the native
        /// sizes. Called once before one of them first crosses the boundary; throws on a mismatch
        /// so a layout drift is caught instead of corrupting memory.
        /// </summary>
        public static void VerifyStructSizes()
        {
            if (_structSizesVerified)
            {
                return;
            }

            (string name, int which, int managedSize)[] mirrors =
            {
                (nameof(OctRetinaBsegmDescriptor), 0, Marshal.SizeOf<OctRetinaBsegmDescriptor>()),
                (nameof(OctCorneaBsegmDescriptor), 1, Marshal.SizeOf<OctCorneaBsegmDescriptor>()),
                (nameof(OctBsegmLayerPoints), 2, Marshal.SizeOf<OctBsegmLayerPoints>()),
                (nameof(OctRetinaBsegmTraits), 3, Marshal.SizeOf<OctRetinaBsegmTraits>()),
                (nameof(OctCorneaBsegmTraits), 4, Marshal.SizeOf<OctCorneaBsegmTraits>()),
            };
            foreach (var (name, which, managedSize) in mirrors)
            {
                int nativeSize = getOctBsegmStructSize(which);
                if (nativeSize != managedSize)
                {
                    throw new InvalidOperationException($"{name} size mismatch: native {nativeSize}, managed {managedSize}");
                }
            }
            _structSizesVerified = true;
        }

        public static bool GetRetinaBsegmDescriptor(int sourceId, int image_idx, out OctRetinaBsegmDescriptor desc)
        {
            VerifyStructSizes();
            desc = new OctRetinaBsegmDescriptor();
            desc.InitializeObject();
            if (getOctRetinaBsegmDescriptor(sourceId, image_idx, ref desc))
            {
                return true;
            }
            return false;
        }

        public static bool GetCorneaBsegmDescriptor(int sourceId, int image_idx, out OctCorneaBsegmDescriptor desc)
        {
            VerifyStructSizes();
            desc = new OctCorneaBsegmDescriptor();
            desc.InitializeObject();
            if (getOctCorneaBsegmDescriptor(sourceId, image_idx, ref desc))
            {
                return true;
            }
            return false;
        }

        public static bool GetBsegmLayerPoints(int sourceId, int image_idx, OcularLayerType type, out OctBsegmLayerPoints layer)
        {
            VerifyStructSizes();
            layer = new OctBsegmLayerPoints();
            layer.InitializeObject();
            if (getOctBsegmLayerPoints(sourceId, image_idx, type, ref layer))
            {
                return true;
            }
            return false;
        }

        public static bool GetRetinaBsegmTraits(int sourceId, int image_idx, out OctRetinaBsegmTraits traits)
        {
            VerifyStructSizes();
            traits = new OctRetinaBsegmTraits();
            traits.InitializeObject();
            if (getOctRetinaBsegmTraits(sourceId, image_idx, ref traits))
            {
                return true;
            }
            return false;
        }

        public static bool GetCorneaBsegmTraits(int sourceId, int image_idx, out OctCorneaBsegmTraits traits)
        {
            VerifyStructSizes();
            traits = new OctCorneaBsegmTraits();
            traits.InitializeObject();
            if (getOctCorneaBsegmTraits(sourceId, image_idx, ref traits))
            {
                return true;
            }
            return false;
        }
        
        public static bool GetEnfaceImage(int reportId, OctStratumParam param, ref OctEnfaceImageDescript desc)
        {
            return getOctReportEnfaceImage(reportId, param, ref desc);
        }

        public static bool GetAngioImage(int reportId, OctStratumParam param, ref OctAngioImageDescript desc)
        {
            return getOctReportAngioImage(reportId, param, ref desc);
        }

        /// <summary>Angio B-scan 한 장의 decorrelation(flow) 영상. float32 width×height, native 소유(리포트 해제 전까지 유효).</summary>
        public static bool GetAngioDecorrImage(int reportId, int lineIdx, out int width, out int height, out IntPtr data)
        {
            return getOctReportAngioDecorrImage(reportId, lineIdx, out width, out height, out data);
        }

        /// <summary>Angio 투영 옵션: PAR(projection artifact removal)과 노이즈 제거율.</summary>
        public static bool GetAngioOptions(int reportId, out bool usePAR, out float noiseRate)
        {
            var ok = getOctReportAngioOptions(reportId, out var par, out noiseRate);
            usePAR = par != 0;
            return ok;
        }

        public static bool SetAngioOptions(int reportId, bool usePAR, float noiseRate)
        {
            return setOctReportAngioOptions(reportId, usePAR ? 1 : 0, noiseRate);
        }

        /// <summary>
        /// Angio Grid 차트(native AngioGridChart). bits = 8bit angio 영상(행 간격 = width). 결과 density[9]는 native 값
        /// 그대로, 차트 중심 기준 1 mm 칸, 화면 행 우선.
        /// </summary>
        public static bool ComputeAngioGridChart(byte[] bits, int width, int height, float rangeX, float rangeY,
            float centerX, float centerY, float threshold, out float[] density)
        {
            density = new float[9];
            return computeOctAngioGridChart(bits, width, height, rangeX, rangeY, centerX, centerY, threshold, density);
        }

        /// <summary>
        /// Angio Donut 차트(native AngioDonutChart). 두 지름 사이 링을 화면 [위, 오른쪽, 아래, 왼쪽] 4칸, 위/아래 반원,
        /// 전체(위·아래 평균)로 — native 값 그대로. 중심값은 없다.
        /// </summary>
        public static bool ComputeAngioDonutChart(byte[] bits, int width, int height, float rangeX, float rangeY,
            float centerX, float centerY, float innerDiam, float outerDiam, float threshold,
            out float[] sections, out float superior, out float inferior, out float total)
        {
            sections = new float[4];
            return computeOctAngioDonutChart(bits, width, height, rangeX, rangeY, centerX, centerY, innerDiam, outerDiam,
                threshold, sections, out superior, out inferior, out total);
        }

        /// <summary>
        /// FAZ(native AngioFAZ). fazThreshold = native 임계값(정규화 거리 비율, 0.05–0.15, 기본 0.1).
        /// 윤곽은 mm(스캔 중심 0, x 오른쪽 +, y 아래 +) [x, y] 쌍. false = FAZ를 찾지 못함.
        /// </summary>
        public static bool ComputeAngioFaz(byte[] bits, int width, int height, float rangeX, float rangeY,
            float fazThreshold, out float areaMm2, out float perimeterMm, out float[][] outlineMm)
        {
            const int capacity = 16384;
            var buffer = new float[capacity * 2];
            var count = capacity;
            outlineMm = Array.Empty<float[]>();
            if (!computeOctAngioFAZ(bits, width, height, rangeX, rangeY, fazThreshold, out areaMm2, out perimeterMm, buffer, ref count))
                return false;
            var n = Math.Min(count, capacity);
            outlineMm = new float[n][];
            for (var i = 0; i < n; i++)
                outlineMm[i] = new[] { buffer[i * 2], buffer[i * 2 + 1] };
            return true;
        }

        public static bool GetThicknessMap(int reportId, OctStratumParam param, ref OctThicknessMapDescript desc)
        {
            return getOctReportThicknessMap(reportId, param, ref desc);
        }

        public static bool GetETDRSChart(int reportId, OctStratumParam param, ref OctETDRSChartDescript desc)
        {
            return getOctReportETDRSChart(reportId, param, ref desc);
        }

        public static bool GetGCCThickChart(int reportId, OctStratumParam param, ref OctGCCThickChartDescript desc)
        {
            return getOctReportGCCThickChart(reportId, param, ref desc);
        }

        public static bool GetClockChart(int reportId, OctStratumParam param, ref OctClockChartDescript desc)
        {
            return getOctReportClockChart(reportId, param, ref desc);
        }

        public static bool GetAngioChart(int reportId, OctStratumParam param, ref OctAngioChartDescript desc)
        {
            return getOctReportAngioChart(reportId, param, ref desc);
        }

        public static bool GetMacularSummary(int reportId, ref OctMacularSummaryDescriptor desc)
        {
            return getOctReportMacularSummary(reportId, ref desc);
        }

        public static bool GetOpticDiscSummary(int reportId, ref OctOpticDiscSummaryDescriptor desc)
        {
            return getOctReportOpticDiscSummary(reportId, ref desc);
        }

        public static bool GetProtocolDescript(int reportId, ref OctProtocolDescript desc)
        {
            return getOctReportProtocolDescript(reportId, ref desc);
        }

        public static bool GetProtocolInitParam(int reportId, ref OctProtocolInitParam param)
        {
            OctScanning.VerifyStructSizes();
            return getOctReportProtocolInitParam(reportId, ref param);
        }

        /// <summary>
        /// Protocol parameters of a data source, available before it has been analyzed into a report.
        /// </summary>
        public static bool GetResultProtocolInitParam(int sourceId, ref OctProtocolInitParam param)
        {
            OctScanning.VerifyStructSizes();
            return getOctResultProtocolInitParam(sourceId, ref param);
        }
    }
}
