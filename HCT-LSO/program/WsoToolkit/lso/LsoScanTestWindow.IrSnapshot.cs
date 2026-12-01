using System.Windows;
using WsoNativeLib;

namespace WsoToolkit
{
    public partial class LsoScanTestWindow
    {
        private sealed record IrSnapshotAttempt(ulong Id, Cam3IrSnapshotResult FreezeResult)
        {
            // Hide a failed attempt on the worker; native cleanup stays on the dispatcher.
            private volatile bool _retired;

            public bool IsRetired => _retired;
            public void Retire() => _retired = true;
        }

        // Written by the dispatcher. The native completion callback takes a reference
        // before posting so an older completion cannot clear a newer attempt.
        private volatile IrSnapshotAttempt? _irSnapshotAttempt;

        private void myBtCapture_Click(object sender, RoutedEventArgs e)
        {
            stopLiveCapture_();
            System.Console.WriteLine("myBtCapture_Click");
            if (LsoCamera.IsCapturing())
                return; // capture one-call in progress

            clearIrSnapshot_(_irSnapshotAttempt);
            bool irActive = IsRetinaPreviewing_();
            var debugCapture = beginManualScanDebug_(irActive);
            IrSnapshotAttempt? attempt = null;
            bool started = false;
            try
            {
                // Freeze also records NoPreviewFrame for a new attempt with no live IR.
                var result = LsoCamera.FreezeFundusIrSnapshot(out ulong id);
                _irSnapshotAttempt = attempt = new IrSnapshotAttempt(id, result);
                if (irActive)
                    StopRetinaPreview_();

                ShowColorPreview_();
                if (IsColorCameraLive())
                    PauseColorCameraLive();

                readyToCapture_();
                started = startColorCameraOriginal_(debugCapture);
            }
            finally
            {
                if (!started)
                {
                    clearIrSnapshot_(attempt);
                    if (debugCapture != null)
                        failManualScanDebugStart_(debugCapture);
                }
            }
        }

        private void clearIrSnapshot_(IrSnapshotAttempt? attempt)
        {
            if (attempt is null || !ReferenceEquals(_irSnapshotAttempt, attempt))
                return;

            _irSnapshotAttempt = null;
            if (attempt.Id != 0)
                LsoCamera.ClearFundusIrSnapshot(attempt.Id);
        }

        private void invalidateIrSnapshot_()
        {
            _irSnapshotAttempt = null;
            LsoCamera.InvalidateFundusIrSnapshotContext();
        }

        private void myBtGetIrPreview_Click(object sender, RoutedEventArgs e)
        {
            var dialog = createIrPreviewDialog_(_irSnapshotAttempt);
            dialog.Owner = this;
            dialog.ShowDialog();
        }

        private static LsoScanTestIrPreviewWindow createIrPreviewDialog_(IrSnapshotAttempt? attempt)
        {
            if (attempt?.IsRetired == true)
                attempt = null;

            Cam3IrSnapshot? image = null;
            var result = attempt?.FreezeResult ?? Cam3IrSnapshotResult.NoSnapshot;
            if (attempt is { Id: > 0 })
                result = LsoCamera.GetFundusIrSnapshot(attempt.Id, out image);

            return new LsoScanTestIrPreviewWindow(result, image);
        }
    }
}
