# Curve Layer contract

The plot scene is composed conceptually from a data layer, zero or more curve
layers, statistical overlays, and shared axes/grid. Gate A does not rewrite the
existing chart scene; it defines the independent input/output contract needed
to add curve layers later.

- Data fitting and smoothing consume the transformed Display `DataSeries`.
- A curve computation returns finite, sampled numeric X/Y points. Renderers do
  not receive coefficients and do not recompute a model.
- Linear fitting uses the shared regression calculation and samples only the
  observed numeric X domain; it does not extrapolate.
- Trailing SMA preserves display observation order and uses the last actual X
  in each window. Duplicate and unsorted X values are therefore preserved.
- `Function` is a reserved source kind. Future function plotting can emit the
  same sampled representation without requiring a `DataSeries`.
- Styling and drawing are separate from computation. Gate A creates no Host,
  UI, serialization, animation, or chart-specific drawing path.

## Polynomial regression

- Degrees 2 through 5 are explicit configuration; invalid degrees are rejected
  and never clamped or automatically downgraded.
- The solver normalizes actual Display X to `z=(x-center)/scale` and uses
  Householder QR. Rank-deficient matrices return an invalid result.
- Metadata exposes ascending original-X coefficients `[a0..ad]` for the public
  equation contract and retains normalized coefficients for stable prediction
  and sampling, especially for large-offset or very small X domains.
- Duplicate X observations remain paired inputs and are valid when the design
  matrix still has full rank. Unsorted X is not reordered for fitting; sampled
  output is generated monotonically over the observed `min(X)..max(X)` domain.
- R-squared is `1-SSE/SST`. A constant-Y model with negligible residual has
  deterministic R-squared 1. Adjusted R-squared is available only when
  `observationCount > parameterCount`.
- There is no automatic degree selection, extrapolation, Host/UI contract,
  equation rendering, or nonlinear model in Gate B.

## Gate C integration

- `Curve Enabled` defaults to false, preserving older project rendering.
- Line and Scatter consume one `CurveResult` built from the transformed Display
  `DataSeries`. Formal and custom-preview paths use the same 128-sample request
  and never fit raw Host rows independently.
- Host model values are stable: None=0, Linear=1, Polynomial=2, Moving Average=3.
  Polynomial degree is 2..5 and moving-average window is 2..100. A window larger
  than the active Display Data count yields an invalid curve; it is not clamped.
- Curve color uses internal `0x00RRGGBB`; width is 0.5..20, opacity 0..100.
- Equation and metric text is derived only from `CurveModelMetadata`. Equation
  terms are ascending, zero terms and unit coefficients are suppressed, powers
  2..5 use Unicode superscripts, and numeric formatting is locale-independent.
- Model information is clipped to the chart and supports the four chart corners.
  Moving Average intentionally exposes no equation or R-squared metadata.
- Curve drawing is clipped to the plot and placed above observations but below
  statistical reference overlays and axis/title text. Existing regression and
  residual overlays remain independent and may coexist with the curve layer.
