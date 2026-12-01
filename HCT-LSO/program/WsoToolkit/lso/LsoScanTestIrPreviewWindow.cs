using System.Windows;
using System.Windows.Automation;
using System.Windows.Controls;
using System.Windows.Media;
using System.Windows.Media.Imaging;
using WsoNativeLib;

namespace WsoToolkit
{
    internal sealed class LsoScanTestIrPreviewWindow : Window
    {
        internal LsoScanTestIrPreviewWindow(Cam3IrSnapshotResult result, Cam3IrSnapshot? snapshot)
        {
            Title = "IR Preview";
            SizeToContent = SizeToContent.WidthAndHeight;
            MinWidth = 280;
            ResizeMode = ResizeMode.NoResize;
            WindowStartupLocation = WindowStartupLocation.CenterOwner;
            ShowInTaskbar = false;
            SetResourceReference(StyleProperty, "WindowStyle");

            var panel = new DockPanel { Margin = new Thickness(12) };
            var close = new Button
            {
                Content = "Close",
                IsDefault = true,
                IsCancel = true,
                HorizontalAlignment = HorizontalAlignment.Right,
                Margin = new Thickness(0, 12, 0, 0)
            };
            close.SetResourceReference(StyleProperty, "ButtonM1Style");
            DockPanel.SetDock(close, Dock.Bottom);
            panel.Children.Add(close);
            Content = panel;

            if (snapshot is null)
            {
                panel.Children.Add(new TextBlock { Text = $"{result} ({(int)result})", FontSize = 14 });
                return;
            }

            var dimensions = new TextBlock
            {
                Text = $"{snapshot.Width} × {snapshot.Height}",
                FontSize = 14,
                Margin = new Thickness(0, 0, 0, 8)
            };
            DockPanel.SetDock(dimensions, Dock.Top);
            panel.Children.Add(dimensions);

            var bitmap = BitmapSource.Create(snapshot.Width, snapshot.Height, 96, 96,
                PixelFormats.Bgra32, null, snapshot.Pixels, snapshot.Stride);
            bitmap.Freeze();
            var image = new Image
            {
                Source = bitmap,
                MaxWidth = 512,
                MaxHeight = 512,
                StretchDirection = StretchDirection.DownOnly
            };
            AutomationProperties.SetName(image, "Pre-capture CAM3 infrared snapshot");
            RenderOptions.SetBitmapScalingMode(image, BitmapScalingMode.NearestNeighbor);

            var tile = new GeometryDrawing(Brushes.Gainsboro, null, new RectangleGeometry(new Rect(0, 0, 16, 16)));
            var squares = Geometry.Parse("M0,0 H8 V8 H0 Z M8,8 H16 V16 H8 Z");
            var pattern = new DrawingGroup();
            pattern.Children.Add(tile);
            pattern.Children.Add(new GeometryDrawing(Brushes.WhiteSmoke, null, squares));
            var checkerboard = new DrawingBrush(pattern)
            {
                TileMode = TileMode.Tile,
                ViewportUnits = BrushMappingMode.Absolute,
                Viewport = new Rect(0, 0, 16, 16)
            };
            checkerboard.Freeze();
            panel.Children.Add(new Border
            {
                Background = checkerboard,
                HorizontalAlignment = HorizontalAlignment.Center,
                Child = image
            });
        }
    }
}
