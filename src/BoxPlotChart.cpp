#include "BoxPlotChart.h"
#include "ChartRenderer.h"
#include <algorithm>

void BoxPlotChart::SetValues(const std::vector<float>& value) { values = value; }
void BoxPlotChart::SetStyle(Color a, int opacity, Color b, float bw, Color m, float mw, Color w, float ww, float cap)
{ fill=a; fillOpacity=opacity; border=b; borderWidth=bw; median=m; medianWidth=mw; whisker=w; whiskerWidth=ww; capSize=cap; }
void BoxPlotChart::DrawChart(ChartRenderer& r)
{
    const BoxPlotStats s = CalculateBoxPlotStats(values, whiskerMode); if (s.count == 0) return;
    const float span = (std::max)(s.maximum-s.minimum, 1.0f), lo=s.minimum-span*.1f, hi=s.maximum+span*.1f;
    const auto map=[&](float v){ return horizontal ? plotArea.x+(v-lo)/(hi-lo)*plotArea.width : plotArea.y+plotArea.height-(v-lo)/(hi-lo)*plotArea.height; };
    const float center=horizontal ? plotArea.y+plotArea.height*.5f : plotArea.x+plotArea.width*.5f;
    const float half=(horizontal ? plotArea.height : plotArea.width)*(std::clamp)(boxWidth,.1f,.9f)*.5f;
    Color box=fill; box.a*=fillOpacity/100.0f;
    const float q1=map(s.q1), q3=map(s.q3), lw=map(s.lowerWhisker), uw=map(s.upperWhisker), med=map(s.median), cap=half*capSize/.45f;
    if(horizontal){ r.DrawRectangle(q1,center-half,q3,center+half,box); r.DrawLine(q1,center-half,q3,center-half,borderWidth,border); r.DrawLine(q1,center+half,q3,center+half,borderWidth,border); r.DrawLine(q1,center-half,q1,center+half,borderWidth,border); r.DrawLine(q3,center-half,q3,center+half,borderWidth,border); r.DrawLine(med,center-half,med,center+half,medianWidth,median); r.DrawLine(lw,center, q1,center,whiskerWidth,whisker); r.DrawLine(q3,center,uw,center,whiskerWidth,whisker); r.DrawLine(lw,center-cap,lw,center+cap,whiskerWidth,whisker); r.DrawLine(uw,center-cap,uw,center+cap,whiskerWidth,whisker); }
    else { r.DrawRectangle(center-half,q3,center+half,q1,box); r.DrawLine(center-half,q1,center+half,q1,borderWidth,border); r.DrawLine(center-half,q3,center+half,q3,borderWidth,border); r.DrawLine(center-half,q1,center-half,q3,borderWidth,border); r.DrawLine(center+half,q1,center+half,q3,borderWidth,border); r.DrawLine(center-half,med,center+half,med,medianWidth,median); r.DrawLine(center,q1,center,lw,whiskerWidth,whisker); r.DrawLine(center,q3,center,uw,whiskerWidth,whisker); r.DrawLine(center-cap,lw,center+cap,lw,whiskerWidth,whisker); r.DrawLine(center-cap,uw,center+cap,uw,whiskerWidth,whisker); }
}
