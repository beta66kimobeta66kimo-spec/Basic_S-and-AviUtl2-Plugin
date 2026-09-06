#include "UIStrings.h"

#include <array>

namespace
{
using Key = UIStringKey;
constexpr size_t kCount = static_cast<size_t>(Key::Count);
UILanguage g_language = UILanguage::English;
const auto kEnglish = std::to_array<std::wstring_view>({
    L"Navigation",L"Data",L"Chart",L"Style",L"Animation",L"Settings",L"Inspector",L"Status:",L"Basic_S connected",L"Select a Basic_S object",
    L"Refresh",L"Add Row",L"Apply",L"Cancel",L"Remove",L"Color",L"Choose...",L"Chart Type:",L"Bar",L"Line",L"Scatter",L"Polar",L"Width:",L"Height:",L"Palette:",L"Use Palette",L"Reset Color Rule",
    L"Color Mode:",L"Unified Color:",L"Gradient Start:",L"Gradient End:",L"Opacity Mode:",L"Uses per-data colors from Data page",L"Uses per-data opacity from Data page",
    L"Background Border Thickness",L"Background Border Opacity",L"Grid Rows",L"Grid Columns",L"Bar Spacing",L"Line Style",L"Marker Shape",L"Marker Size",
    L"Polar Mode",L"Slice Border",L"Border Width",L"Start Angle",L"Direction",L"Inner Radius",
    L"Custom",L"Unified",L"Default",L"Warm",L"Cool",L"Monochrome",L"Gradient by Index",L"Gradient by Value",
    L"By Index",L"By Value",L"Center Emphasis",L"Edge Emphasis",L"Start Opacity",L"End Opacity",L"Low Value Opacity",L"High Value Opacity",L"Center Opacity",L"Edge Opacity",
    L"Enabled",L"Progress",L"Easing",L"Reveal Mode",L"Grow Mode",L"None",L"Radial Grow",L"Directional Sweep",L"Fade",L"Center Expand",L"Linear",L"Ease In",L"Ease Out",L"Ease In Out",L"Simultaneous",L"Sequential",L"Value",L"Grow Width",
    L"Background Color:",L"Separator Color:",L"Button Fill Color:",L"Button Border Color:",L"Button Text Color:",L"Button Corner Radius (0-20):",L"Input Fill Color:",L"Input Border Color:",L"Input Text Color:",L"Input Corner Radius (0-20):",L"Reset Default",L"UI Language:",
    L"Ready",L"Applied",L"Cancelled",L"No Basic_S object selected",L"Multiple Basic_S objects selected",L"Invalid Type",L"Invalid animation setting",L"Invalid opacity",L"Data rows are not synchronized",
    L"Maximum 100 data rows",L"At least one data row is required",L"English",L"Traditional Chinese",
    L"Curve Editor",L"Reset Curve",L"Control Point 1 X",L"Control Point 1 Y",L"Control Point 2 X",L"Control Point 2 Y",
    L"Start Value",L"End Value",L"Add Point",L"Remove Point",L"Play",L"Stop",L"Loop",L"Preview Duration",L"Tangent",L"Free",L"Aligned",
    L"Time",L"Incoming Tangent",L"Outgoing Tangent",L"Angle",L"Length",L"Tangent Mode",L"Preview Position",
    L"Preview Play",L"Preview Stop",L"Formal animation is driven by AviUtl2's Progress track (0\u2013100%).",L"Preview Position and Preview Play affect only this editor preview.",
    L"Formal Animation",L"Progress Track: Static",L"Progress Track: Animated",L"Progress Track: Unavailable",
    L"Set Progress from 0\u2192100 in AviUtl2 to create the formal animation.",L"Formal animation is driven by the current Progress track.",L"Select a Basic_S object to inspect its Progress track.",
    L"Box Plot",L"Box Orientation",L"Vertical",L"Horizontal",L"Whisker Mode",L"Min / Max",L"1.5 x IQR",L"Box Width",L"Box Fill Color",L"Box Fill Opacity",L"Box Border Color",L"Box Border Width",L"Median Color",L"Median Width",L"Whisker Color",L"Whisker Width",L"Whisker Cap Size",
    L"Mean Line",L"Mean Line Color",L"Mean Line Width",L"Mean Line Opacity",L"Mean Line Style",L"Above / Below Mean Coloring",L"Above Mean Color",L"Below Mean Color",
    L"Regression Line",L"Regression Color",L"Regression Width",L"Regression Opacity",L"Regression Style",
    L"Outlier Detection",L"Off",L"IQR",L"Z-Score",L"IQR Threshold",L"Z Threshold",L"Outlier Color",L"Outlier Size",L"Solid",L"Dashed",L"Dotted",
    L"Mean Difference Area Fill",L"Area Opacity",L"Apply Changes",
    L"Residual Lines",L"Residual Line Color",L"Residual Line Width",L"Residual Line Opacity",L"Residual Line Style",
    L"Standard Deviation Band",L"Range",L"Multiplier",L"Band Color",L"Band Opacity",L"Boundary Lines",
    L"Boundary Line Color",L"Boundary Line Width",L"Boundary Line Style",L"\u00b11\u03c3",L"\u00b12\u03c3",L"\u00b13\u03c3",
    L"X Data Mode",L"Ordinal",L"Explicit X",
    L"Import Data...",L"Data Import",L"Header",L"First row is header",L"No header",L"X Column",L"Y Column",L"None (Ordinal)",
    L"File",L"CSV Files (*.csv)",L"TSV Files (*.tsv)",L"Text Files (*.txt)",L"All Supported Files",L"All Files",L"CSV",L"TSV",
    L"Parsed rows",L"Columns",L"Import Preview",L"Rows to import",L"Ready for Gate D",L"Import",
    L"Unsupported text encoding. Please save the file as UTF-8.",L"Maximum 100 rows.",L"Invalid import data.",L"Unable to read the file.",L"The file is too large.",
    L"No data rows.",L"Invalid number",L"Numeric field is empty.",L"Selected column is missing.",L"Unterminated quoted field.",L"Column",L"Row",L"column",
    L"Imported {0} rows.",L"Import failed.",L"Y value is outside the supported float range.",
    L"X Axis Title",L"Y Axis Title",L"Show X Axis Title",L"Show Y Axis Title",
    L"Axis Styling",L"Show X Axis",L"Show Y Axis",L"Axis Color",L"Axis Width",L"Axis Opacity",
    L"Show X Ticks",L"Show Y Ticks",L"Tick Length",L"Show X Labels",L"Show Y Labels",
    L"Label Size",L"Label Color Mode",L"Label Color",L"Title Size",L"Title Color Mode",L"Title Color",L"Follow Axis Color",
    L"Value Mode",L"Raw Value",L"Difference",L"Change Rate (%)",L"Difference From Mean",
    L"Use the original data values.",
    L"Current value minus the previous value. The first observation is omitted.",
    L"Percentage change from the previous value. The first observation and changes after a zero previous value may be omitted.",
    L"Difference between each value and the dataset mean.",
    L"Bar Baseline Mode",L"Zero",L"Mean",L"Previous Value",L"Custom",L"Custom Baseline",
    L"Bar Color Mode",L"Series",L"Baseline Sign",L"Change Direction",L"Positive Color",L"Negative Color",
    L"Curve Fitting",L"Enable Curve Fitting",L"Curve Model",L"Polynomial",L"Polynomial Degree",
    L"Moving Average",L"Moving Average Window",L"Curve Color",L"Curve Width",L"Curve Opacity",
    L"Show Equation",L"Show R²",L"Show Adjusted R²",L"Model Info Position",
    L"Model Info Size",L"Top Left",L"Top Right",L"Bottom Left",L"Bottom Right",
    L"Fit Mode",L"Automatic",L"Manual",L"Fitting Basis",L"Intercept",L"Slope",
    L"Use Fitted Parameters",L"a0 (constant)",L"a1 (x)",L"a2 (x\u00B2)",
    L"a3 (x\u00B3)",L"a4 (x\u2074)",L"a5 (x\u2075)",
    L"Basis: Fits the currently displayed X/Y data using least-squares linear regression.",
    L"Basis: Fits the currently displayed X/Y data using a degree {degree} polynomial.",
    L"Smoothing: Uses a trailing window of {window} displayed observations; this is not a regression fit.",
    L"Basis: Uses the supplied intercept and slope on the currently displayed X/Y data without estimating parameters.",
    L"Basis: Uses the supplied degree {degree} polynomial coefficients on the currently displayed X/Y data without estimating parameters.",
    L"Function Plotting",L"Enable Function Plotting",L"Function Expression",L"X Minimum",L"X Maximum",
    L"Function Color",L"Function Width",L"Function Opacity",L"Show Asymptotes",
    L"Asymptote Color",L"Asymptote Width",L"Asymptote Opacity",L"Invalid Expression",
    L"No Drawable Values",L"Vertical Asymptote",L"Horizontal Asymptote",
    L"Function Editor",L"Expression Mode",L"Piecewise Mode",L"Math Pad",L"Special Constants (\u03c0: circle constant, e: natural constant)",
    L"Piecewise Function",L"Domain",L"Lower Bound",L"Upper Bound",L"Inclusive",
    L"Add Branch",L"Remove Branch",L"Move Up",L"Move Down",L"Output Range",L"Minimum",L"Maximum",
    L"Apply to Editing State",L"Close",L"Coefficient",L"Exponent",
    L"Invalid Piecewise Function",L"Invalid Domain",L"Overlapping Domain",L"Invalid Output Range",
    L"Draws the entered expression directly; no data fitting is performed.",
    L"Draws each branch only within its structured domain.",L"Branch",L"Position",
    L"Function Viewport",L"Auto Combined",L"Data Only",L"Function Only",
    L"Viewport Y Minimum",L"Viewport Y Maximum",L"Smart Group",
    L"Parentheses",L"Brackets",L"Braces",
    L"Background Image",L"Enable Background Image",L"Image Path",L"Browse...",L"Placement",
    L"Fit",L"Fill",L"Stretch",L"Original",L"Image Opacity",L"Image Scale (%)",
    L"Fits the whole image inside the chart while preserving its aspect ratio.",
    L"Fills the chart while preserving aspect ratio; centered edges may be cropped.",
    L"Stretches the image to the chart bounds.",
    L"Centers the image at its original pixel size.",L"Image unavailable; the saved path is preserved.",
    L"Heatmap",L"Rows",L"Columns",L"Expected cells / current data",
    L"Low Color",L"High Color",L"Cell Spacing",L"Value Labels",
    L"Value Label Color",L"Value Label Size",L"Category Labels",L"Legend",
    L"Row Labels (one per line)",L"Column Labels (one per line)",L"Label Timing",
    L"With Cells",L"After Cells",
    L"Default Value",L"Reveal Pattern",L"Reveal Timing",L"Cell",L"Row",L"Column",
    L"Together",L"Sequential",L"Imported values",L"Matrix",L"Capacity",L"Padding",
    L"Matrix capacity exceeds 100 cells",
    L"Standard Deviation Mode",L"Sample Standard Deviation",L"Population Standard Deviation",
    L"Normal Distribution",L"Distribution Extent (sigma)",L"Curve Color",L"Curve Width",
    L"Baseline",L"Baseline Color",L"Baseline Width",L"Mean Line",L"Mean Line Color",L"Mean Line Width",
    L"Sigma Boundaries",L"Sigma Boundary Color",L"Sigma Boundary Width",L"Interval Fill",L"Interval Base Color",L"Interval Opacity",
    L"Sigma Labels",L"Theoretical Percentages",L"Percentage Display",L"Cumulative",L"Region",
    L"Normal model based on dataset mean and standard deviation.",L"Distribution unavailable: standard deviation is zero.",
    L"Regression Formula",L"R Squared",L"Regression Residual Band",
    L"Residual Threshold Multiplier",L"Residual Band Color",L"Residual Band Opacity",
    L"Outlier Highlight",L"Threshold = multiplier \u00D7 residual standard error.",
    L"Highlights points beyond the selected residual threshold.",
    L"Distribution Fit Mode",L"Normal Model",L"Kernel Density Estimate",
    L"Normal + KDE Overlay",L"Bandwidth Mode",L"Bandwidth",L"Manual Bandwidth",
    L"KDE Curve Color",L"KDE Curve Width",L"KDE Quantile Regions",
    L"Central 50%",L"Central 95%",L"Quantile Region",L"Quantile Boundaries",
    L"Quantile Labels",L"KDE Region Color",L"KDE Region Opacity",
    L"Model based on dataset mean and standard deviation.",
    L"Data-driven density estimate.",
    L"Visual comparison only; not a formal normality test.",
    L"KDE unavailable: insufficient data or invalid bandwidth.",
    L"Grow",
    L"Workflow",L"Node Library",L"Add",L"Rename",L"Properties / Navigate",
    L"Disconnect",L"Disconnect All",L"Delete",L"Node",L"Name",L"Type",
    L"Editor Target",L"Resource",L"Navigate",L"Fit All",L"No node selected",
    L"Editor not implemented yet",
    L"Matrix Editor",L"Input A",L"Matrix B",L"Result",L"Matrix Multiplication",
    L"Rows",L"Columns",L"Previous Step",L"Next Step",L"Connected",L"Local",
    L"Create / Resize Matrix",L"Valid",L"Unable to multiply",L"Input A is required.",
    L"Matrix B is required.",L"A columns ({0}) must equal B rows ({1}).",
    L"Invalid matrix shape.",L"A matrix contains a non-finite value.",
    L"The result contains a non-finite value.",L"Step",
    L"Matrix Source",L"Matrix Operation",L"Run / Evaluate",L"Matrix Output",
    L"Read-only",L"Manual",L"Imported Matrix",L"Connected Data",L"Values",
    L"Build Matrix",L"Import Matrix...",L"Shape is valid",L"Shape does not match source values",
    L"Suggested shapes",L"Current data",L"requires",
    L"Data count",L"Optimize Dimensions",L"Swap Rows / Columns",L"values",
    L"source contains",L"Valid matrix shape",
    L"Source",L"Connected data missing",L"Disconnect connected data to import.",
    L"Use Manual Matrix",L"Use Connected Data",
    L"Output",L"A production Output node already exists.",
    L"Composite",L"Composite Editor",L"Edit Visual",L"Bring Forward",L"Send Backward",
    L"Show Visual",L"Hide Visual",L"Remove from Composite",
    L"Keyboard Shortcuts",L"Left Click: Select Node\nCtrl + Left Click: Multi-select\nLeft Drag Empty Canvas: Marquee Selection\nDrag Selected Node: Move Selection\nMiddle Drag / Space + Left Drag: Pan Canvas\nW / A / S / D: Pan Canvas\nCtrl + A: Select All\nCtrl + C: Copy Nodes\nCtrl + V: Paste Nodes\nCtrl + D: Duplicate Nodes\nDelete: Delete Nodes",
    L"Axis titles exceed the Composite Formal limit.",
    L"Function definition exceeds the Composite Formal limit.",
    L"Heatmap labels exceed the Composite Formal limit.",
    L"Background image path exceeds the Composite Formal limit.",
    L"Composite Formal output supports up to 100 values per visual.",
    L"Apply as Formal Output",L"Clear Formal Output",L"Applied",
    L"Changes Pending",L"Formal Output Cleared",
    L"Failed to apply Formal output.",L"Output Source",L"Apply Status",
    L"Layers",L"Visible",L"Hidden",L"Background Opacity",
    L"Bring to Front",L"Move Up",L"Move Down",L"Send to Back",
    L"Fit Canvas",L"100%",L"Zoom In",L"Zoom Out",L"Center",
    L"Properties",L"Position X",L"Position Y",L"Width",L"Height",
    L"Appearance",L"Transform",L"Position",L"Size",L"Fit View",L"Center View",
    L"Fit to Canvas",L"Fill Canvas",L"Reset Transform",L"Align to Canvas",
    L"Align Left",L"Align Center",L"Align Right",L"Align Top",
    L"Align Middle",L"Align Bottom",L"Lock Aspect Ratio",L"Center Element",
    L"Section",L"Create Section",L"Section Title",L"Add to Section",
    L"Remove from Section",L"Fit Section to Contents",
    L"Export Workflow...",L"Nothing to export.",L"Workflow export failed.",
    L"Workflow exported successfully.",L"Export image is too large.",
    L"Format",L"PNG",L"SVG",L"Background",L"Editor Background",L"Transparent",
    L"Grid",L"Show Grid",L"Scale",L"Vector",L"Range",L"Full Workflow",L"Export",
    L"Section Appearance",L"Background Color",L"Background Opacity",
    L"Border Color",L"Border Opacity",L"Border Width",L"Title Color",
    L"Connection Style",L"Curve",L"Orthogonal",
    L"Data",L"Visualization",L"Statistical Analysis",L"Visual Editing",
    L"Composition & Output",L"Function",L"Function Definition",
    L"Function Input Panel",L"Display Range",L"Transition",L"Open Workflow"
});
const auto kTraditionalChinese = std::to_array<std::wstring_view>({
    L"導覽",L"資料",L"圖表",L"樣式",L"動畫",L"設定",L"檢視器",L"狀態：",L"已連線至 Basic_S",L"請選取 Basic_S 物件",
    L"重新整理",L"新增資料列",L"套用",L"取消",L"移除",L"顏色",L"選擇...",L"圖表類型：",L"長條圖",L"折線圖",L"散佈圖",L"極座標圖",L"寬度：",L"高度：",L"調色盤：",L"使用調色盤",L"重設顏色規則",
    L"顏色模式：",L"統一顏色：",L"漸層起始：",L"漸層結束：",L"不透明度模式：",L"使用資料頁的個別資料顏色",L"使用資料頁的個別資料不透明度",
    L"背景邊框粗細",L"背景邊框不透明度",L"格線列數",L"格線欄數",L"長條間距",L"線條樣式",L"標記形狀",L"標記大小",
    L"極座標模式",L"扇形邊框",L"邊框寬度",L"起始角度",L"方向",L"內半徑",
    L"自訂",L"統一",L"預設",L"暖色",L"冷色",L"單色",L"依索引漸層",L"依數值漸層",
    L"依索引",L"依數值",L"中心強調",L"邊緣強調",L"起始不透明度",L"結束不透明度",L"低值不透明度",L"高值不透明度",L"中心不透明度",L"邊緣不透明度",
    L"啟用",L"進度",L"緩動",L"顯示模式",L"成長模式",L"無",L"放射成長",L"方向掃描",L"淡入淡出",L"中心展開",L"線性",L"緩入",L"緩出",L"緩入緩出",L"同時",L"依序",L"數值",L"依寬度成長",
    L"背景顏色：",L"分隔線顏色：",L"按鈕填色：",L"按鈕邊框顏色：",L"按鈕文字顏色：",L"按鈕圓角半徑 (0-20)：",L"輸入框填色：",L"輸入框邊框顏色：",L"輸入框文字顏色：",L"輸入框圓角半徑 (0-20)：",L"重設預設值",L"介面語言：",
    L"就緒",L"已套用",L"已取消",L"未選取 Basic_S 物件",L"已選取多個 Basic_S 物件",L"無效的類型",L"無效的動畫設定",L"無效的不透明度",L"資料列未同步",
    L"最多可有 100 筆資料列",L"至少需要一筆資料列",L"English",L"繁體中文"
    , L"\u66f2\u7dda\u7de8\u8f2f\u5668",L"\u91cd\u8a2d\u66f2\u7dda",L"\u63a7\u5236\u9ede 1 X",L"\u63a7\u5236\u9ede 1 Y",L"\u63a7\u5236\u9ede 2 X",L"\u63a7\u5236\u9ede 2 Y",
    L"\u8d77\u59cb\u503c",L"\u7d42\u6b62\u503c",L"\u65b0\u589e\u7bc0\u9ede",L"\u79fb\u9664\u7bc0\u9ede",L"\u64ad\u653e",L"\u505c\u6b62",L"\u5faa\u74b0",L"\u9810\u89bd\u6642\u9593",L"\u5207\u7dda",L"\u81ea\u7531",L"\u5c0d\u9f4a",
    L"\u6642\u9593",L"\u9032\u5165\u5207\u7dda",L"\u96e2\u958b\u5207\u7dda",L"\u89d2\u5ea6",L"\u9577\u5ea6",L"\u5207\u7dda\u6a21\u5f0f",L"\u9810\u89bd\u4f4d\u7f6e",
    L"\u9810\u89bd\u64ad\u653e",L"\u505c\u6b62\u9810\u89bd",L"\u6b63\u5f0f\u8f38\u51fa\u52d5\u756b\u7531 AviUtl2 \u7684 Progress \u8ecc\u9053\u63a7\u5236\uff080\u2013100%\uff09\u3002",L"\u9810\u89bd\u4f4d\u7f6e\u8207\u9810\u89bd\u64ad\u653e\u53ea\u5f71\u97ff\u6b64\u7de8\u8f2f\u5668\u9810\u89bd\u3002",
    L"\u6b63\u5f0f\u52d5\u756b",L"Progress \u8ecc\u9053\uff1a\u672a\u8a2d\u5b9a\u52d5\u756b",L"Progress \u8ecc\u9053\uff1a\u5df2\u555f\u7528\u52d5\u756b",L"Progress \u8ecc\u9053\uff1a\u7121\u6cd5\u8b80\u53d6",
    L"\u6b63\u5f0f\u52d5\u756b\u9700\u8981\u5728 AviUtl2 \u4e2d\u5c07 Progress \u8a2d\u70ba 0\u2192100\u3002",L"\u6b63\u5f0f\u52d5\u756b\u7531\u76ee\u524d\u7684 Progress \u8ecc\u9053\u63a7\u5236\u3002",L"\u8acb\u9078\u53d6 Basic_S \u7269\u4ef6\u4ee5\u6aa2\u8996 Progress \u8ecc\u9053\u3002",
    L"\u76d2\u9b1a\u5716",L"\u76d2\u9b1a\u5716\u65b9\u5411",L"\u5782\u76f4",L"\u6c34\u5e73",L"\u9b1a\u7dda\u6a21\u5f0f",L"\u6700\u5c0f\u503c / \u6700\u5927\u503c",L"1.5 \u00d7 \u56db\u5206\u4f4d\u8ddd",L"\u76d2\u5bec",L"\u76d2\u9ad4\u586b\u8272",L"\u76d2\u9ad4\u900f\u660e\u5ea6",L"\u76d2\u6846\u984f\u8272",L"\u76d2\u6846\u5bec\u5ea6",L"\u4e2d\u4f4d\u6578\u984f\u8272",L"\u4e2d\u4f4d\u6578\u7dda\u5bec",L"\u9b1a\u7dda\u984f\u8272",L"\u9b1a\u7dda\u5bec\u5ea6",L"\u9b1a\u7dda\u7aef\u5e3d\u5927\u5c0f",
    L"\u5e73\u5747\u7dda",L"\u5e73\u5747\u7dda\u984f\u8272",L"\u5e73\u5747\u7dda\u5bec\u5ea6",L"\u5e73\u5747\u7dda\u900f\u660e\u5ea6",L"\u5e73\u5747\u7dda\u6a23\u5f0f",L"\u5e73\u5747\u503c\u4e0a\u4e0b\u914d\u8272",L"\u9ad8\u65bc\u5e73\u5747\u984f\u8272",L"\u4f4e\u65bc\u5e73\u5747\u984f\u8272",
    L"\u8ff4\u6b78\u7dda",L"\u8ff4\u6b78\u7dda\u984f\u8272",L"\u8ff4\u6b78\u7dda\u5bec\u5ea6",L"\u8ff4\u6b78\u7dda\u900f\u660e\u5ea6",L"\u8ff4\u6b78\u7dda\u6a23\u5f0f",
    L"\u96e2\u7fa4\u503c\u5075\u6e2c",L"\u95dc\u9589",L"IQR",L"Z \u5206\u6578",L"IQR \u9580\u6abb\u503c",L"Z \u9580\u6abb\u503c",L"\u96e2\u7fa4\u503c\u984f\u8272",L"\u96e2\u7fa4\u503c\u5927\u5c0f",L"\u5be6\u7dda",L"\u865b\u7dda",L"\u9ede\u7dda",
    L"\u5e73\u5747\u5dee\u7570\u5340\u57df\u586b\u8272",L"\u5340\u57df\u900f\u660e\u5ea6",L"\u5957\u7528\u8b8a\u66f4",
    L"\u6b98\u5dee\u7dda",L"\u6b98\u5dee\u7dda\u984f\u8272",L"\u6b98\u5dee\u7dda\u5bec\u5ea6",L"\u6b98\u5dee\u7dda\u900f\u660e\u5ea6",L"\u6b98\u5dee\u7dda\u6a23\u5f0f",
    L"\u6a19\u6e96\u5dee\u5e36",L"\u7bc4\u570d",L"\u500d\u6578",L"\u5340\u57df\u984f\u8272",L"\u5340\u57df\u900f\u660e\u5ea6",L"\u908a\u754c\u7dda",
    L"\u908a\u754c\u7dda\u984f\u8272",L"\u908a\u754c\u7dda\u5bec\u5ea6",L"\u908a\u754c\u7dda\u6a23\u5f0f",L"\u00b11\u03c3",L"\u00b12\u03c3",L"\u00b13\u03c3",
    L"X \u8cc7\u6599\u6a21\u5f0f",L"\u9806\u5e8f\u7d22\u5f15",L"\u81ea\u8a02 X \u503c",
    L"\u532f\u5165\u8cc7\u6599...",L"\u8cc7\u6599\u532f\u5165",L"\u6a19\u984c\u5217",L"\u7b2c\u4e00\u5217\u70ba\u6a19\u984c",L"\u7121\u6a19\u984c\u5217",L"X \u6b04\u4f4d",L"Y \u6b04\u4f4d",L"\u7121\uff08\u9806\u5e8f\u7d22\u5f15\uff09",
    L"\u6a94\u6848",L"CSV \u6a94\u6848 (*.csv)",L"TSV \u6a94\u6848 (*.tsv)",L"\u6587\u5b57\u6a94 (*.txt)",L"\u6240\u6709\u652f\u63f4\u6a94\u6848",L"\u6240\u6709\u6a94\u6848",L"CSV",L"TSV",
    L"\u5df2\u89e3\u6790\u5217\u6578",L"\u6b04\u4f4d\u6578",L"\u532f\u5165\u9810\u89bd",L"\u5c07\u532f\u5165\u7684\u5217\u6578",L"Gate D \u5c31\u7dd2",L"\u532f\u5165",
    L"\u4e0d\u652f\u63f4\u6b64\u6587\u5b57\u7de8\u78bc\uff0c\u8acb\u5c07\u6a94\u6848\u53e6\u5b58\u70ba UTF-8\u3002",L"\u6700\u591a 100 \u5217\u3002",L"\u7121\u6548\u7684\u532f\u5165\u8cc7\u6599\u3002",L"\u7121\u6cd5\u8b80\u53d6\u6a94\u6848\u3002",L"\u6a94\u6848\u904e\u5927\u3002",
    L"\u6c92\u6709\u8cc7\u6599\u5217\u3002",L"\u7121\u6548\u7684\u6578\u503c",L"\u6578\u503c\u6b04\u4f4d\u70ba\u7a7a\u3002",L"\u9078\u53d6\u7684\u6b04\u4f4d\u4e0d\u5b58\u5728\u3002",L"\u5f15\u865f\u6b04\u4f4d\u672a\u7d50\u675f\u3002",L"\u6b04\u4f4d",L"\u5217",L"\u6b04\u4f4d",
    L"\u5df2\u532f\u5165 {0} \u5217\u3002",L"\u532f\u5165\u5931\u6557\u3002",L"Y \u503c\u8d85\u51fa\u652f\u63f4\u7684 float \u7bc4\u570d\u3002",
    L"X \u8ef8\u6a19\u984c",L"Y \u8ef8\u6a19\u984c",L"\u986f\u793a X \u8ef8\u6a19\u984c",L"\u986f\u793a Y \u8ef8\u6a19\u984c",
    L"\u5ea7\u6a19\u8ef8\u6a23\u5f0f",L"\u986f\u793a X \u8ef8",L"\u986f\u793a Y \u8ef8",L"\u5ea7\u6a19\u8ef8\u984f\u8272",L"\u5ea7\u6a19\u8ef8\u5bec\u5ea6",L"\u5ea7\u6a19\u8ef8\u900f\u660e\u5ea6",
    L"\u986f\u793a X \u8ef8\u523b\u5ea6",L"\u986f\u793a Y \u8ef8\u523b\u5ea6",L"\u523b\u5ea6\u9577\u5ea6",L"\u986f\u793a X \u8ef8\u6578\u503c",L"\u986f\u793a Y \u8ef8\u6578\u503c",
    L"\u5ea7\u6a19\u6578\u503c\u5927\u5c0f",L"\u5ea7\u6a19\u6578\u503c\u984f\u8272\u6a21\u5f0f",L"\u5ea7\u6a19\u6578\u503c\u984f\u8272",L"\u5ea7\u6a19\u6a19\u984c\u5927\u5c0f",L"\u5ea7\u6a19\u6a19\u984c\u984f\u8272\u6a21\u5f0f",L"\u5ea7\u6a19\u6a19\u984c\u984f\u8272",L"\u8ddf\u96a8\u5ea7\u6a19\u8ef8\u984f\u8272",
    L"\u6578\u503c\u6a21\u5f0f",L"\u539f\u59cb\u503c",L"\u5dee\u503c",L"\u8b8a\u5316\u7387 (%)",L"\u8207\u5e73\u5747\u503c\u4e4b\u5dee",
    L"\u4f7f\u7528\u539f\u59cb\u8cc7\u6599\u6578\u503c\u3002",
    L"\u76ee\u524d\u503c\u6e1b\u53bb\u524d\u4e00\u500b\u503c\u3002\u7b2c\u4e00\u7b46\u89c0\u6e2c\u503c\u6703\u88ab\u7565\u904e\u3002",
    L"\u76f8\u5c0d\u65bc\u524d\u4e00\u500b\u503c\u7684\u767e\u5206\u6bd4\u8b8a\u5316\u3002\u7b2c\u4e00\u7b46\u89c0\u6e2c\u503c\uff0c\u4ee5\u53ca\u524d\u4e00\u500b\u503c\u70ba 0 \u7684\u8b8a\u5316\u53ef\u80fd\u6703\u88ab\u7565\u904e\u3002",
    L"\u6bcf\u500b\u503c\u8207\u8cc7\u6599\u96c6\u5e73\u5747\u503c\u4e4b\u5dee\u3002",
    L"\u9577\u689d\u57fa\u6e96\u6a21\u5f0f",L"\u96f6",L"\u5e73\u5747\u503c",L"\u524d\u4e00\u500b\u503c",L"\u81ea\u8a02",L"\u81ea\u8a02\u57fa\u6e96",
    L"\u9577\u689d\u914d\u8272\u6a21\u5f0f",L"\u6578\u5217",L"\u76f8\u5c0d\u57fa\u6e96\u6b63\u8ca0",L"\u589e\u6e1b\u65b9\u5411",L"\u6b63\u5411\u984f\u8272",L"\u8ca0\u5411\u984f\u8272",
    L"\u66f2\u7dda\u64ec\u5408",L"\u555f\u7528\u66f2\u7dda\u64ec\u5408",L"\u66f2\u7dda\u6a21\u578b",L"\u591a\u9805\u5f0f",L"\u591a\u9805\u5f0f\u6b21\u6578",
    L"\u79fb\u52d5\u5e73\u5747",L"\u79fb\u52d5\u5e73\u5747\u8996\u7a97",L"\u66f2\u7dda\u984f\u8272",L"\u66f2\u7dda\u5bec\u5ea6",L"\u66f2\u7dda\u900f\u660e\u5ea6",
    L"\u986f\u793a\u65b9\u7a0b\u5f0f",L"\u986f\u793a R²",L"\u986f\u793a\u8abf\u6574\u5f8c R²",L"\u6a21\u578b\u8cc7\u8a0a\u4f4d\u7f6e",
    L"\u6a21\u578b\u8cc7\u8a0a\u5927\u5c0f",L"\u5de6\u4e0a",L"\u53f3\u4e0a",L"\u5de6\u4e0b",L"\u53f3\u4e0b",
    L"\u64ec\u5408\u6a21\u5f0f",L"\u81ea\u52d5",L"\u624b\u52d5",L"\u64ec\u5408\u57fa\u790e",L"\u622a\u8ddd",L"\u659c\u7387",
    L"\u4f7f\u7528\u64ec\u5408\u53c3\u6578",L"a0\uff08\u5e38\u6578\uff09",L"a1\uff08x\uff09",L"a2\uff08x\u00B2\uff09",
    L"a3\uff08x\u00B3\uff09",L"a4\uff08x\u2074\uff09",L"a5\uff08x\u2075\uff09",
    L"\u57fa\u790e\uff1a\u4ee5\u6700\u5c0f\u5e73\u65b9\u7dda\u6027\u56de\u6b78\u64ec\u5408\u76ee\u524d\u986f\u793a\u7684 X/Y \u8cc7\u6599\u3002",
    L"\u57fa\u790e\uff1a\u4ee5 {degree} \u6b21\u591a\u9805\u5f0f\u64ec\u5408\u76ee\u524d\u986f\u793a\u7684 X/Y \u8cc7\u6599\u3002",
    L"\u5e73\u6ed1\uff1a\u4f7f\u7528\u76ee\u524d\u986f\u793a\u8cc7\u6599\u7684 {window} \u9ede\u5f8c\u5411\u8996\u7a97\uff1b\u9019\u4e0d\u662f\u56de\u6b78\u64ec\u5408\u3002",
    L"\u57fa\u790e\uff1a\u76f4\u63a5\u5c07\u624b\u52d5\u622a\u8ddd\u8207\u659c\u7387\u5957\u7528\u65bc\u76ee\u524d\u986f\u793a\u7684 X/Y \u8cc7\u6599\uff0c\u4e0d\u4f30\u8a08\u53c3\u6578\u3002",
    L"\u57fa\u790e\uff1a\u76f4\u63a5\u5c07\u624b\u52d5 {degree} \u6b21\u591a\u9805\u5f0f\u4fc2\u6578\u5957\u7528\u65bc\u76ee\u524d\u986f\u793a\u7684 X/Y \u8cc7\u6599\uff0c\u4e0d\u4f30\u8a08\u53c3\u6578\u3002",
    L"\u7e6a\u88fd\u51fd\u6578",L"\u555f\u7528\u7e6a\u88fd\u51fd\u6578",L"\u51fd\u6578\u5f0f",L"X \u6700\u5c0f\u503c",L"X \u6700\u5927\u503c",
    L"\u51fd\u6578\u984f\u8272",L"\u51fd\u6578\u5bec\u5ea6",L"\u51fd\u6578\u4e0d\u900f\u660e\u5ea6",L"\u986f\u793a\u6f38\u8fd1\u7dda",
    L"\u6f38\u8fd1\u7dda\u984f\u8272",L"\u6f38\u8fd1\u7dda\u5bec\u5ea6",L"\u6f38\u8fd1\u7dda\u4e0d\u900f\u660e\u5ea6",L"\u51fd\u6578\u5f0f\u7121\u6548",
    L"\u6c92\u6709\u53ef\u7e6a\u88fd\u503c",L"\u5782\u76f4\u6f38\u8fd1\u7dda",L"\u6c34\u5e73\u6f38\u8fd1\u7dda",
    L"\u51fd\u6578\u7de8\u8f2f\u5668",L"\u51fd\u6578\u5f0f\u6a21\u5f0f",L"\u5206\u6bb5\u6a21\u5f0f",L"\u6578\u5b78\u8f38\u5165\u9762\u677f",L"\u7279\u6b8a\u5e38\u6578 (\u03c0\uff1a\u5713\u5468\u7387\uff0ce\uff1a\u81ea\u7136\u5e38\u6578)",
    L"\u5206\u6bb5\u51fd\u6578",L"\u5b9a\u7fa9\u57df",L"\u4e0b\u754c",L"\u4e0a\u754c",L"\u5305\u542b\u908a\u754c",
    L"\u65b0\u589e\u5206\u6bb5",L"\u79fb\u9664\u5206\u6bb5",L"\u4e0a\u79fb",L"\u4e0b\u79fb",L"\u8f38\u51fa\u503c\u57df",L"\u6700\u5c0f\u503c",L"\u6700\u5927\u503c",
    L"\u5957\u7528\u81f3\u7de8\u8f2f\u72c0\u614b",L"\u95dc\u9589",L"\u4fc2\u6578",L"\u6b21\u65b9",
    L"\u7121\u6548\u7684\u5206\u6bb5\u51fd\u6578",L"\u7121\u6548\u7684\u5b9a\u7fa9\u57df",L"\u5b9a\u7fa9\u57df\u91cd\u758a",L"\u7121\u6548\u7684\u8f38\u51fa\u503c\u57df",
    L"\u76f4\u63a5\u4f9d\u8f38\u5165\u7684\u51fd\u6578\u5f0f\u7e6a\u88fd\uff0c\u4e0d\u9032\u884c\u8cc7\u6599\u64ec\u5408\u3002",
    L"\u4f9d\u5404\u5206\u6bb5\u7684\u51fd\u6578\u5f0f\u8207\u5b9a\u7fa9\u57df\u7e6a\u88fd\u3002",L"\u5206\u6bb5",L"\u4f4d\u7f6e",
    L"\u51fd\u6578\u8996\u57df",L"\u81ea\u52d5\u5408\u4f75",L"\u50c5\u8cc7\u6599",L"\u50c5\u51fd\u6578",
    L"\u8996\u57df Y \u6700\u5c0f\u503c",L"\u8996\u57df Y \u6700\u5927\u503c",L"\u667a\u6167\u7fa4\u7d44",
    L"\u5c0f\u62ec\u865f",L"\u4e2d\u62ec\u865f",L"\u5927\u62ec\u865f",
    L"\u80cc\u666f\u5716\u7247",L"\u555f\u7528\u80cc\u666f\u5716\u7247",L"\u5716\u7247\u8def\u5f91",L"\u700f\u89bd...",L"\u914d\u7f6e\u6a21\u5f0f",
    L"\u9069\u5408",L"\u586b\u6eff",L"\u62c9\u4f38",L"\u539f\u59cb\u5927\u5c0f",L"\u5716\u7247\u4e0d\u900f\u660e\u5ea6",L"\u5716\u7247\u7e2e\u653e (%)",
    L"\u4fdd\u7559\u9577\u5bec\u6bd4\uff0c\u5b8c\u6574\u653e\u5165\u5716\u8868\u7bc4\u570d\u3002",
    L"\u4fdd\u7559\u9577\u5bec\u6bd4\u586b\u6eff\u5716\u8868\uff0c\u4e2d\u592e\u5c0d\u9f4a\u4e26\u53ef\u80fd\u88c1\u5207\u908a\u7de3\u3002",
    L"\u5c07\u5716\u7247\u62c9\u4f38\u81f3\u5716\u8868\u908a\u754c\u3002",
    L"\u4ee5\u539f\u59cb\u50cf\u7d20\u5927\u5c0f\u7f6e\u4e2d\u3002",L"\u7121\u6cd5\u8f09\u5165\u5716\u7247\uff1b\u5df2\u4fdd\u7559\u5132\u5b58\u8def\u5f91\u3002",
    L"\u71b1\u5716",L"\u5217\u6578",L"\u6b04\u6578",L"\u9810\u671f\u5132\u5b58\u683c / \u76ee\u524d\u8cc7\u6599",
    L"\u4f4e\u503c\u984f\u8272",L"\u9ad8\u503c\u984f\u8272",L"\u5132\u5b58\u683c\u9593\u8ddd",L"\u6578\u503c\u6a19\u7c64",
    L"\u6578\u503c\u6a19\u7c64\u984f\u8272",L"\u6578\u503c\u6a19\u7c64\u5927\u5c0f",L"\u985e\u5225\u6a19\u7c64",L"\u5716\u4f8b",
    L"\u5217\u6a19\u7c64\uff08\u6bcf\u884c\u4e00\u500b\uff09",L"\u6b04\u6a19\u7c64\uff08\u6bcf\u884c\u4e00\u500b\uff09",L"\u6a19\u7c64\u986f\u793a\u6642\u6a5f",
    L"\u96a8\u5132\u5b58\u683c\u986f\u793a",L"\u5132\u5b58\u683c\u5b8c\u6210\u5f8c",
    L"\u9810\u8a2d\u503c",L"\u986f\u793a\u6a21\u5f0f",L"\u986f\u793a\u6642\u5e8f",L"\u5132\u5b58\u683c",L"\u5217",L"\u6b04",
    L"\u540c\u6642",L"\u4f9d\u5e8f",L"\u532f\u5165\u503c",L"\u77e9\u9663",L"\u5bb9\u91cf",L"\u586b\u5145",
    L"\u77e9\u9663\u5bb9\u91cf\u8d85\u904e 100 \u500b\u5132\u5b58\u683c",
    L"\u6a19\u6e96\u5dee\u6a21\u5f0f",L"\u6a23\u672c\u6a19\u6e96\u5dee",L"\u6bcd\u9ad4\u6a19\u6e96\u5dee",
    L"\u5e38\u614b\u5206\u5e03",L"\u5206\u5e03\u7bc4\u570d (sigma)",L"\u66f2\u7dda\u984f\u8272",L"\u66f2\u7dda\u5bec\u5ea6",
    L"\u57fa\u6e96\u7dda",L"\u57fa\u6e96\u7dda\u984f\u8272",L"\u57fa\u6e96\u7dda\u5bec\u5ea6",L"\u5e73\u5747\u7dda",L"\u5e73\u5747\u7dda\u984f\u8272",L"\u5e73\u5747\u7dda\u5bec\u5ea6",
    L"Sigma \u908a\u754c\u7dda",L"Sigma \u908a\u754c\u984f\u8272",L"Sigma \u908a\u754c\u5bec\u5ea6",L"\u5340\u9593\u586b\u8272",L"\u5340\u9593\u57fa\u790e\u984f\u8272",L"\u5340\u9593\u900f\u660e\u5ea6",
    L"Sigma \u6a19\u7c64",L"\u7406\u8ad6\u767e\u5206\u6bd4",L"\u767e\u5206\u6bd4\u986f\u793a",L"\u7d2f\u7a4d",L"\u5340\u9593",
    L"\u4f9d\u8cc7\u6599\u96c6\u5e73\u5747\u503c\u8207\u6a19\u6e96\u5dee\u5efa\u7acb\u7684\u5e38\u614b\u6a21\u578b\u3002",L"\u7121\u6cd5\u986f\u793a\u5206\u5e03\uff1a\u6a19\u6e96\u5dee\u70ba 0\u3002",
    L"\u8ff4\u6b78\u516c\u5f0f",L"\u6c7a\u5b9a\u4fc2\u6578 R\u00B2",L"\u8ff4\u6b78\u6b98\u5dee\u5e36",
    L"\u6b98\u5dee\u9580\u6abb\u500d\u6578",L"\u6b98\u5dee\u5e36\u984f\u8272",L"\u6b98\u5dee\u5e36\u4e0d\u900f\u660e\u5ea6",
    L"\u96e2\u7fa4\u9ede\u6a19\u793a",L"\u9580\u6abb = \u500d\u6578 \u00D7 \u6b98\u5dee\u6a19\u6e96\u8aa4\u3002",
    L"\u6a19\u793a\u8d85\u51fa\u6240\u9078\u6b98\u5dee\u9580\u6abb\u7684\u8cc7\u6599\u9ede\u3002",
    L"\u5206\u5e03\u64ec\u5408\u6a21\u5f0f",L"\u5e38\u614b\u6a21\u578b",L"\u6838\u5bc6\u5ea6\u4f30\u8a08",
    L"\u5e38\u614b + KDE \u758a\u52a0",L"\u5e36\u5bec\u6a21\u5f0f",L"\u5e36\u5bec",L"\u624b\u52d5\u5e36\u5bec",
    L"KDE \u66f2\u7dda\u984f\u8272",L"KDE \u66f2\u7dda\u5bec\u5ea6",L"KDE \u5206\u4f4d\u6578\u5340\u9593",
    L"\u4e2d\u592e 50%",L"\u4e2d\u592e 95%",L"\u5206\u4f4d\u6578\u5340\u9593",L"\u5206\u4f4d\u6578\u908a\u754c",
    L"\u5206\u4f4d\u6578\u6a19\u7c64",L"KDE \u5340\u9593\u984f\u8272",L"KDE \u5340\u9593\u900f\u660e\u5ea6",
    L"\u4f9d\u8cc7\u6599\u96c6\u5e73\u5747\u503c\u8207\u6a19\u6e96\u5dee\u5efa\u7acb\u7684\u6a21\u578b\u3002",
    L"\u7531\u89c0\u6e2c\u8cc7\u6599\u9a45\u52d5\u7684\u5bc6\u5ea6\u4f30\u8a08\u3002",
    L"\u50c5\u4f9b\u8996\u89ba\u6bd4\u8f03\uff1b\u4e0d\u662f\u6b63\u5f0f\u5e38\u614b\u6027\u6aa2\u5b9a\u3002",
    L"\u7121\u6cd5\u986f\u793a KDE\uff1a\u8cc7\u6599\u4e0d\u8db3\u6216\u5e36\u5bec\u7121\u6548\u3002",
    L"\u6210\u9577",
    L"\u5de5\u4f5c\u6d41程",L"\u7bc0\u9ede\u5eab",L"\u65b0\u589e",L"\u91cd\u65b0\u547d\u540d",L"\u5c6c\u6027 / \u524d\u5f80編輯器",
    L"\u65b7\u958b\u9023\u7dda",L"\u5168\u90e8\u65b7\u958b",L"\u522a\u9664",L"\u7bc0\u9ede",L"\u540d\u7a31",L"\u985e\u578b",
    L"\u7de8\u8f2f\u76ee\u6a19",L"\u8cc7\u6e90",L"\u524d\u5f80",L"\u986f\u793a\u5168\u90e8",L"\u672a\u9078\u53d6節點",
    L"\u7de8\u8f2f\u5668尚未實作"
    ,L"Matrix Editor",L"Input A",L"Matrix B",L"Result",L"Matrix Multiplication",
    L"Rows",L"Columns",L"Previous Step",L"Next Step",L"Connected",L"Local",
    L"Create / Resize Matrix",L"Valid",L"Unable to multiply",L"Input A is required.",
    L"Matrix B is required.",L"A columns ({0}) must equal B rows ({1}).",
    L"Invalid matrix shape.",L"A matrix contains a non-finite value.",
    L"The result contains a non-finite value.",L"Step",
    L"\u77e9\u9663\u4f86\u6e90",L"\u77e9\u9663\u904b\u7b97",L"\u57f7\u884c / \u8a55\u4f30",L"\u77e9\u9663\u8f38\u51fa",
    L"\u552f\u8b80",L"\u624b\u52d5",L"\u532f\u5165\u77e9\u9663",L"\u5df2\u9023\u63a5\u8cc7\u6599",L"\u6578\u503c\u6578\u91cf",
    L"\u5efa\u7acb\u77e9\u9663",L"\u532f\u5165\u77e9\u9663...",L"\u5f62\u72c0\u6709\u6548",L"\u5f62\u72c0\u8207\u4f86\u6e90\u6578\u503c\u6578\u91cf\u4e0d\u7b26",
    L"\u5efa\u8b70\u5c3a\u5bf8",L"\u76ee\u524d\u8cc7\u6599",L"\u9700\u8981",
    L"\u8cc7\u6599\u7b46\u6578",L"\u6700\u4f73\u5316\u77e9\u9663\u5c3a\u5bf8",
    L"\u5c0d\u8abf\u5217 / \u6b04",L"\u7b46",L"\u4f86\u6e90\u5305\u542b",
    L"\u6709\u6548\u7684\u77e9\u9663\u5f62\u72c0",
    L"\u4f86\u6e90",L"\u7f3a\u5c11\u5df2\u9023\u63a5\u8cc7\u6599",
    L"\u8acb\u5148\u65b7\u958b\u8cc7\u6599\u9023\u7dda\u518d\u532f\u5165\u3002",
    L"\u4f7f\u7528\u624b\u52d5\u77e9\u9663",L"\u4f7f\u7528\u5df2\u9023\u63a5\u8cc7\u6599",
    L"\u8f38\u51fa",L"\u5df2\u5b58\u5728\u4e00\u500b\u6b63\u5f0f\u8f38\u51fa\u7bc0\u9ede\u3002",
    L"\u5408\u6210",L"\u5408\u6210\u7de8\u8f2f\u5668",L"\u7de8\u8f2f\u8996\u89ba",L"\u4e0a\u79fb\u5716\u5c64",L"\u4e0b\u79fb\u5716\u5c64",
    L"\u986f\u793a\u8996\u89ba",L"\u96b1\u85cf\u8996\u89ba",L"\u5f9e\u5408\u6210\u79fb\u9664",
    L"\u5feb\u6377\u9375",L"\u5de6\u9375\u9ede\u64ca\uff1a\u9078\u53d6\u7bc0\u9ede\nCtrl + \u5de6\u9375\u9ede\u64ca\uff1a\u591a\u9078\n\u5de6\u9375\u62d6\u66f3\u7a7a\u767d\u5340\uff1a\u6846\u9078\n\u62d6\u66f3\u5df2\u9078\u7bc0\u9ede\uff1a\u79fb\u52d5\u9078\u53d6\n\u4e2d\u9375\u62d6\u66f3 / Space + \u5de6\u9375\u62d6\u66f3\uff1a\u79fb\u52d5\u756b\u5e03\nW / A / S / D\uff1a\u79fb\u52d5\u756b\u5e03\nCtrl + A\uff1a\u5168\u9078\nCtrl + C\uff1a\u8907\u88fd\u7bc0\u9ede\nCtrl + V\uff1a\u8cbc\u4e0a\u7bc0\u9ede\nCtrl + D\uff1a\u8907\u88fd\u9078\u53d6\nDelete\uff1a\u522a\u9664\u7bc0\u9ede",
    L"\u5ea7\u6a19\u8ef8\u6a19\u984c\u8d85\u904e\u5408\u6210\u6b63\u5f0f\u8f38\u51fa\u7684\u9577\u5ea6\u9650\u5236\u3002",
    L"\u51fd\u6578\u5b9a\u7fa9\u8d85\u904e\u5408\u6210\u6b63\u5f0f\u8f38\u51fa\u7684\u9577\u5ea6\u9650\u5236\u3002",
    L"\u71b1\u5716\u6a19\u7c64\u8d85\u904e\u5408\u6210\u6b63\u5f0f\u8f38\u51fa\u7684\u9577\u5ea6\u9650\u5236\u3002",
    L"\u80cc\u666f\u5716\u7247\u8def\u5f91\u8d85\u904e\u5408\u6210\u6b63\u5f0f\u8f38\u51fa\u7684\u9577\u5ea6\u9650\u5236\u3002",
    L"\u6bcf\u500b\u8996\u89ba\u5143\u7d20\u7684\u5408\u6210\u6b63\u5f0f\u8f38\u51fa\u6700\u591a\u652f\u63f4 100 \u7b46\u6578\u503c\u3002",
    L"\u5957\u7528\u70ba\u6b63\u5f0f\u8f38\u51fa",L"\u6e05\u9664\u6b63\u5f0f\u8f38\u51fa",L"\u5df2\u5957\u7528",
    L"\u6709\u5c1a\u672a\u5957\u7528\u7684\u8b8a\u66f4",L"\u6b63\u5f0f\u8f38\u51fa\u5df2\u6e05\u9664",
    L"\u7121\u6cd5\u5957\u7528\u6b63\u5f0f\u8f38\u51fa\u3002",L"\u8f38\u51fa\u4f86\u6e90",L"\u5957\u7528\u72c0\u614b",
    L"\u5716\u5c64",L"\u986f\u793a",L"\u672a\u986f\u793a",L"\u80cc\u666f\u4e0d\u900f\u660e\u5ea6",
    L"\u79fb\u5230\u6700\u4e0a\u5c64",L"\u4e0a\u79fb\u4e00\u5c64",L"\u4e0b\u79fb\u4e00\u5c64",L"\u79fb\u5230\u6700\u4e0b\u5c64",
    L"\u7b26\u5408\u756b\u5e03",L"100%",L"\u653e\u5927",L"\u7e2e\u5c0f",L"\u7f6e\u4e2d",
    L"\u5c6c\u6027",L"X \u4f4d\u7f6e",L"Y \u4f4d\u7f6e",L"\u5bec\u5ea6",L"\u9ad8\u5ea6",
    L"\u5916\u89c0",L"\u8b8a\u5f62",L"\u4f4d\u7f6e",L"\u5c3a\u5bf8",L"\u7b26\u5408\u8996\u7a97",L"\u8996\u7a97\u7f6e\u4e2d",
    L"\u7b26\u5408\u756b\u5e03",L"\u586b\u6eff\u756b\u5e03",L"\u91cd\u8a2d\u8b8a\u5f62",L"\u5c0d\u9f4a\u756b\u5e03",
    L"\u9760\u5de6",L"\u6c34\u5e73\u7f6e\u4e2d",L"\u9760\u53f3",L"\u9760\u4e0a",
    L"\u5782\u76f4\u7f6e\u4e2d",L"\u9760\u4e0b",L"\u9396\u5b9a\u9577\u5bec\u6bd4",L"\u5143\u7d20\u7f6e\u4e2d",
    L"\u5340\u6bb5",L"\u5efa\u7acb\u5340\u6bb5",L"\u5340\u6bb5\u6a19\u984c",L"\u52a0\u5165\u5340\u6bb5",
    L"\u79fb\u51fa\u5340\u6bb5",L"\u8cbc\u5408\u5167\u5bb9",
    L"\u532f\u51fa\u5de5\u4f5c\u6d41...",L"\u6c92\u6709\u53ef\u532f\u51fa\u7684\u5167\u5bb9\u3002",
    L"\u5de5\u4f5c\u6d41\u532f\u51fa\u5931\u6557\u3002",L"\u5de5\u4f5c\u6d41\u5df2\u6210\u529f\u532f\u51fa\u3002",
    L"\u532f\u51fa\u5f71\u50cf\u904e\u5927\u3002",
    L"\u683c\u5f0f",L"PNG",L"SVG",L"\u80cc\u666f",L"\u7de8\u8f2f\u5668\u80cc\u666f",L"\u900f\u660e",
    L"\u7db2\u683c",L"\u986f\u793a\u7db2\u683c",L"\u7e2e\u653e",L"\u5411\u91cf",L"\u7bc4\u570d",L"\u5b8c\u6574\u5de5\u4f5c\u6d41",L"\u532f\u51fa",
    L"\u5340\u6bb5\u5916\u89c0",L"\u80cc\u666f\u984f\u8272",L"\u80cc\u666f\u4e0d\u900f\u660e\u5ea6",
    L"\u908a\u6846\u984f\u8272",L"\u908a\u6846\u4e0d\u900f\u660e\u5ea6",L"\u908a\u6846\u5bec\u5ea6",
    L"\u6a19\u984c\u984f\u8272",L"\u9023\u7dda\u6a23\u5f0f",L"\u66f2\u7dda",L"\u76f4\u89d2\u6298\u7dda",
    L"\u8cc7\u6599",L"\u8996\u89ba\u5316",L"\u7d71\u8a08\u5206\u6790\u5de5\u5177",L"\u8996\u89ba\u7de8\u8f2f",
    L"\u7d44\u5408\u8207\u8f38\u51fa",L"\u51fd\u6578",
    L"\u51fd\u6578\u5b9a\u7fa9",L"\u51fd\u6578\u8f38\u5165\u9762\u677f",
    L"\u986f\u793a\u503c\u57df",L"\u8f49\u5834",L"\u958b\u555f\u5de5\u4f5c\u6d41"
});
static_assert(kEnglish.size() == kCount, "English localization table must match UIStringKey::Count");
static_assert(kTraditionalChinese.size() == kCount, "Traditional Chinese localization table must match UIStringKey::Count");
}

void SetUILanguage(UILanguage language) { g_language = language; }
UILanguage GetUILanguage() { return g_language; }
UILanguage UILanguageFromCode(std::string_view code) { return code == "zh-TW" ? UILanguage::TraditionalChinese : UILanguage::English; }
std::string_view UILanguageCode(UILanguage language) { return language == UILanguage::TraditionalChinese ? "zh-TW" : "en"; }
std::wstring_view GetString(UIStringKey key)
{
    if (g_language == UILanguage::TraditionalChinese)
    {
        switch (key)
        {
        case UIStringKey::BoxPlot: return L"\u76d2\u9b1a\u5716";
        case UIStringKey::BoxOrientation: return L"\u76d2\u9b1a\u5716\u65b9\u5411";
        case UIStringKey::Vertical: return L"\u5782\u76f4";
        case UIStringKey::Horizontal: return L"\u6c34\u5e73";
        case UIStringKey::WhiskerMode: return L"\u9b1a\u7dda\u6a21\u5f0f";
        case UIStringKey::MinMax: return L"\u6700\u5c0f\u503c / \u6700\u5927\u503c";
        case UIStringKey::Iqr15: return L"1.5 \u00d7 \u56db\u5206\u4f4d\u8ddd";
        case UIStringKey::BoxWidth: return L"\u76d2\u5bec";
        case UIStringKey::BoxFillColor: return L"\u76d2\u9ad4\u586b\u8272";
        case UIStringKey::BoxFillOpacity: return L"\u76d2\u9ad4\u900f\u660e\u5ea6";
        case UIStringKey::BoxBorderColor: return L"\u76d2\u6846\u984f\u8272";
        case UIStringKey::BoxBorderWidth: return L"\u76d2\u6846\u5bec\u5ea6";
        case UIStringKey::MedianColor: return L"\u4e2d\u4f4d\u6578\u984f\u8272";
        case UIStringKey::MedianWidth: return L"\u4e2d\u4f4d\u6578\u7dda\u5bec";
        case UIStringKey::WhiskerColor: return L"\u9b1a\u7dda\u984f\u8272";
        case UIStringKey::WhiskerWidth: return L"\u9b1a\u7dda\u5bec\u5ea6";
        case UIStringKey::WhiskerCapSize: return L"\u9b1a\u7dda\u7aef\u5e3d\u5927\u5c0f";
        case UIStringKey::MatrixEditor: return L"\u77e9\u9663\u7de8\u8f2f\u5668";
        case UIStringKey::InputA: return L"\u8f38\u5165 A";
        case UIStringKey::MatrixB: return L"\u77e9\u9663 B";
        case UIStringKey::Result: return L"\u7d50\u679c";
        case UIStringKey::MatrixMultiplication: return L"\u77e9\u9663\u4e58\u6cd5";
        case UIStringKey::Rows: return L"\u5217";
        case UIStringKey::Columns: return L"\u6b04";
        case UIStringKey::PreviousStep: return L"\u4e0a\u4e00\u6b65";
        case UIStringKey::NextStep: return L"\u4e0b\u4e00\u6b65";
        case UIStringKey::Connected: return L"\u5df2\u9023\u63a5";
        case UIStringKey::Local: return L"\u672c\u6a5f";
        case UIStringKey::CreateMatrix: return L"\u5efa\u7acb / \u8abf\u6574\u77e9\u9663";
        case UIStringKey::Valid: return L"\u6709\u6548";
        case UIStringKey::UnableToMultiply: return L"\u7121\u6cd5\u9032\u884c\u77e9\u9663\u4e58\u6cd5";
        case UIStringKey::MissingMatrixA: return L"\u9700\u8981\u8f38\u5165 A\u3002";
        case UIStringKey::MissingMatrixB: return L"\u9700\u8981\u77e9\u9663 B\u3002";
        case UIStringKey::MatrixDimensionMismatch: return L"A \u7684\u6b04\u6578 ({0}) \u5fc5\u9808\u7b49\u65bc B \u7684\u5217\u6578 ({1})\u3002";
        case UIStringKey::InvalidMatrixShape: return L"\u77e9\u9663\u5f62\u72c0\u7121\u6548\u3002";
        case UIStringKey::NonFiniteMatrixInput: return L"\u77e9\u9663\u5305\u542b\u975e\u6709\u9650\u6578\u503c\u3002";
        case UIStringKey::NonFiniteMatrixResult: return L"\u7d50\u679c\u5305\u542b\u975e\u6709\u9650\u6578\u503c\u3002";
        case UIStringKey::Step: return L"\u6b65\u9a5f";
        case UIStringKey::MatrixSource: return L"\u77e9\u9663\u4f86\u6e90";
        case UIStringKey::MatrixOperationNode: return L"\u77e9\u9663\u904b\u7b97";
        case UIStringKey::RunEvaluate: return L"\u57f7\u884c / \u8a55\u4f30";
        case UIStringKey::MatrixOutput: return L"\u77e9\u9663\u8f38\u51fa";
        default: break;
        }
    }
    const size_t index = static_cast<size_t>(key);
    if (index >= kCount) return kEnglish[0];
    const auto value = g_language == UILanguage::TraditionalChinese ? kTraditionalChinese[index] : kEnglish[index];
    return value.empty() ? kEnglish[index] : value;
}
