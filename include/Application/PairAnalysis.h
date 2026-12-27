// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "Application/SignalSpectrum.h"
#include "Application/ScalarRoot.h"
#include "Application/PhaseBoundary.h"
#include <numeric>
#include <set>
#include <sstream>
namespace ScientificData::Models {
// Schema preflight only. Never infer roles from column names or inspect display LOD.
enum class ResearchShape { XYZ, Grid, Wave, StaticGrid, Time, DualTime };
enum class MappingCheck { Confirm, Rows, Columns, Units };
inline MappingCheck checkResearchShape(const DataModel::TypedDataset& data,ResearchShape shape){
    const auto n=data.rows.size();
    const size_t minimum=shape==ResearchShape::Grid?8:shape==ResearchShape::StaticGrid?4:
                         shape==ResearchShape::Wave?4:shape==ResearchShape::XYZ?1:2;
    if(n<minimum||(shape!=ResearchShape::XYZ&&n>131072))return MappingCheck::Rows;
    const size_t need=shape==ResearchShape::Grid?4:shape==ResearchShape::Time?2:3;
    size_t numeric=0;
    std::set<std::string> units;
    for(const auto& col:data.columns)if(modelNumeric(col)){
        ++numeric;
        if(shape==ResearchShape::DualTime)units.insert(col.unit.value_or(""));
    }
    if(numeric<need)return MappingCheck::Columns;
    if(shape==ResearchShape::DualTime&&units.size()==numeric)return MappingCheck::Units;
    return MappingCheck::Confirm;
}
enum class PairTool { Partial, Spectrum, Agreement, Volcano, Derivative, Integral, Spectrogram, Band, Dose, Bifurcation, Raster, Funnel, ExponentialFit, Reveal, Cursor, Window, RawExponential, WeightedExponential, CompareResponse, ErrorGrid };
struct PairBinding {
    PairTool tool;
    std::string x,y;
    Signal::Window window=Signal::Window::Rectangular;
    size_t block=256,hop=128,stride=1;
    double lower=0,upper=0; // Upper zero selects the input Nyquist limit.
    std::string secondSeries,weightColumn;
};
inline DataModel::TypedDataset pairSnapshot(const Application::DatasetRecord& r,const PairBinding& b,
    std::string output,std::stop_token stop={}){
    using namespace DataModel;
    auto& d=r.dataset;size_t n=d.rows.size();
    require(n>=2&&n<=131072&&r.revision&&b.x!=b.y,"Need 2..131072 rows and distinct columns");
    Application::DatasetReadSnapshot snap(r);
    auto a=snap.ColumnIndex(b.x),c=snap.ColumnIndex(b.y);
    require(a&&c&&modelNumeric(d.columns[*a])&&modelNumeric(d.columns[*c]),"Select two numerical columns");
    auto second=b.secondSeries.empty()?std::optional<size_t>{}:snap.ColumnIndex(b.secondSeries);
    if(!b.secondSeries.empty()){
        require((b.tool==PairTool::Cursor||b.tool==PairTool::Reveal||b.tool==PairTool::Window)&&second&&
            *second!=*a&&*second!=*c&&modelNumeric(d.columns[*second]),"Select two distinct numeric series");
        require(d.columns[*c].unit.value_or("")==d.columns[*second].unit.value_or(""),"Incompatible measurement units");
    }
    auto xu=d.columns[*a].unit.value_or(""),yu=d.columns[*c].unit.value_or("");
    const bool weighted=b.tool==PairTool::WeightedExponential;
    auto weight=weighted?snap.ColumnIndex(b.weightColumn):std::optional<size_t>{};
    require(weighted?(weight&&*weight!=*a&&*weight!=*c&&modelNumeric(d.columns[*weight])):b.weightColumn.empty(),
        "Choose a distinct numeric weight column only for weighted least squares");
    std::vector<double> x,y,weights;
    for(auto& row:d.rows){
        Calculus::poll(stop);
        auto l=ExactNumericProjection(row.cells.at(*a)),v=ExactNumericProjection(row.cells.at(*c));
        require(l&&v&&std::isfinite(*l)&&std::isfinite(*v),"Invalid or inexact value. No rows skipped.");
        x.push_back(*l);y.push_back(*v);
        if(weight){
            auto w=ExactNumericProjection(row.cells.at(*weight));
            require(w&&std::isfinite(*w)&&*w>0,"Weights must be finite, positive and exactly representable");
            weights.push_back(*w);
        }
    }
    TypedDataset out;out.origin=DatasetOrigin::Derived;out.sourceId=std::move(output);
    auto append=[&](size_t i,std::initializer_list<double> values){
        DatasetRow row;row.stableId=(b.tool==PairTool::Spectrum||b.tool==PairTool::Spectrogram)?i+1:d.rows.at(i).stableId;
        row.provenance.sourceId=r.id.value;
        for(double v:values)row.cells.push_back(DatasetCell::Finite(Calculus::finiteValue(v)));
        out.rows.push_back(std::move(row));
    };
    using enum PairTool;
    if(b.tool<Dose&&b.tool!=Agreement&&b.tool!=Volcano)
        for(size_t i=1;i<n;i++)require(x[i]>x[i-1]&&std::isfinite(x[i]-x[i-1]),"X must increase strictly in row order");
    std::string method;
    if(b.tool==Reveal||b.tool==Cursor||b.tool==Window){
        method=b.tool==Reveal?"Time.Reveal":b.tool==Cursor?"Time.Cursor":"Time.Window";
        require(x.front()<x.back()&&std::isfinite(x.back()-x.front())&&std::is_sorted(x.begin(),x.end()),"Sort numeric times in ascending order");
        out.columns={{"x",d.columns[*a].displayName},{"y",d.columns[*c].displayName}};
        out.columns[0].unit=d.columns[*a].unit;out.columns[1].unit=d.columns[*c].unit;
        if(second){
            method+="Pair";
            out.columns.push_back({"y2",d.columns[*second].displayName});out.columns.back().unit=d.columns[*second].unit;
        }
        for(size_t i=0;i<n;++i){
            Calculus::poll(stop);
            if(second){
                auto extra=ExactNumericProjection(d.rows.at(i).cells.at(*second));
                require(extra&&std::isfinite(*extra),"Invalid second series. No rows skipped.");
                append(i,{x[i],y[i],*extra});
            }else append(i,{x[i],y[i]});
        }
    }else if(b.tool==CompareResponse||b.tool==ErrorGrid){
        require(n>=3&&(xu.empty()||xu=="s"),"Need at least three observations and elapsed seconds");
        const auto fit=profileExponential(x,y,weights,stop);
        const double span=Calculus::finiteValue(x.back()-x.front());
        require(span>0,"Zero time span");
        if(b.tool==ErrorGrid){
            // v1 always reuses the same sample, with no profiling inside the grid.
            constexpr int side=25;
            require(n<=32000,"25 x 25 parameter survey limited to 32000 observations");
            method="Fit.ErrorGrid";
            out.columns={{"A","Amplitude"},{"r","Rate"},{"rmse","RMSE"}};
            out.columns[0].unit=out.columns[2].unit=d.columns[*c].unit;out.columns[1].unit="1/s";
            std::vector<double> factor(n);
            const double rootN=std::sqrt(double(n));
            const double dr=Calculus::finiteValue(1.0/span);
            for(int j=-12;j<=12;++j){
                double rate=Calculus::finiteValue(fit.rate+(j/12.)*dr);
                for(size_t k=0;k<n;k++){
                    Calculus::poll(stop);
                    factor[k]=Calculus::finiteValue(std::exp(rate*(x[k]-x.front())));
                    require(factor[k]>0,"Rate underflow");
                }
                for(int i=-12;i<=12;++i){
                    double amplitude=Calculus::finiteValue(fit.amplitude*(1+i/24.)),rmse=0;
                    require(amplitude>0,"Amplitude underflow");
                    for(size_t k=0;k<n;k++){
                        if(!(k%256))Calculus::poll(stop);
                        double pred=Calculus::finiteValue(amplitude*factor[k]);
                        require(pred>0,"Prediction underflow");
                        rmse=std::hypot(rmse,(y[k]-pred)/rootN);
                    }
                    DatasetRow node;node.stableId=out.rows.size()+1;
                    node.provenance.sourceId=r.id.value;
                    for(double v:{amplitude,rate,rmse})node.cells.push_back(DatasetCell::Finite(Calculus::finiteValue(v)));
                    out.rows.push_back(std::move(node));
                }
            }
        }else{
            // Two mean functions on one unweighted response scale. No likelihood or ranking.
            method="Fit.CompareResponse";
            double mt=0,my=0,tt=0,ty=0;
            for(size_t i=0;i<n;++i){
                Calculus::poll(stop);
                double u=(x[i]-x.front())/span,dt=u-mt;
                mt+=dt/(i+1);my+=(y[i]-my)/(i+1);
                tt+=dt*(u-mt);ty+=dt*(y[i]-my);
            }
            require(tt>0,"Linear rank deficiency");
            const double slope=Calculus::finiteValue(ty/tt);
            out.columns={{"x","Time"},{"y","Observed"},{"exp","Exponential NLS"},{"lin","Linear OLS"},
                {"de","Exp residual"},{"dl","Linear residual"},{"re","Exp RMSE"},{"rl","Linear RMSE"},
                {"ae","Exp MAE"},{"al","Linear MAE"}};
            out.columns[0].unit="s";
            for(size_t j=1;j<out.columns.size();++j)out.columns[j].unit=d.columns[*c].unit;
            double stats[4]{};
            for(size_t i=0;i<n;++i){
                Calculus::poll(stop);
                double t=x[i]-x.front(),e=fit.amplitude*std::exp(fit.rate*t),l=my+slope*(t/span-mt);
                require(e>0,"Prediction underflow");
                double de=y[i]-e,dl=y[i]-l;
                append(i,{x[i],y[i],e,l,de,dl,0,0,0,0});
                for(int j=0;j<2;j++){
                    const double delta=j?dl:de;
                    stats[j]=std::hypot(stats[j],delta/std::sqrt(double(n)));
                    stats[j+2]+=(std::abs(delta)-stats[j+2])/(i+1);
                }
            }
            for(auto& row:out.rows){
                Calculus::poll(stop);
                for(int j=0;j<4;j++)row.cells[6+j]=DatasetCell::Finite(Calculus::finiteValue(stats[j]));
            }
        }
    }else if(b.tool==ExponentialFit||b.tool==RawExponential||weighted){
        require(n>=3&&(xu.empty()||xu=="s"),"Need at least 3 observations, time in seconds");
        // Keep the existing log-OLS recipe and arithmetic separate from response-scale fitting.
        double duration=Calculus::finiteValue(x.back()-x.front());
        require(duration>0,"Zero time span");
        double slope{},rate{},offset{},amplitude{};
        if(b.tool==ExponentialFit){
            double mx=0,my=0,xx=0,xy=0;
            for(size_t i=0;i<n;++i){
                Calculus::poll(stop);
                require(y[i]>0&&(!i||x[i]>x[i-1]),"Time must increase and response must be positive");
                double t=(x[i]-x.front())/duration,v=std::log(y[i]);
                double dx=t-mx;mx+=dx/(i+1);my+=(v-my)/(i+1);
                xx+=dx*(t-mx);xy+=dx*(v-my);
            }
            require(xx>0,"Time rank deficiency");
            slope=xy/xx;rate=Calculus::finiteValue(slope/duration);offset=my-slope*mx;
            method="Fit.ExponentialLogOLS";
        }else{
            auto estimate=profileExponential(x,y,weights,stop);
            amplitude=estimate.amplitude;rate=estimate.rate;
            method=weighted?"Fit.ExponentialWNLS":"Fit.ExponentialNLS";
        }
        out.columns={{"x","Time"},{"y","Observed"},{"fit","Fitted"},{"resid","Observed - fitted"},
                     {"rate","Growth rate"},{"sens","dFit/dRate at fixed amplitude"},{"rmse","RMSE"},{"mae","MAE"}};
        out.columns[0].unit="s";out.columns[4].unit="1/s";
        if(weighted){
            out.columns[6].displayName="Unweighted RMSE";
            out.columns[7].displayName="Unweighted MAE";
        }
        for(int j:{1,2,3,6,7})out.columns[j].unit=d.columns[*c].unit;
        double norm=0,mae=0;
        for(size_t i=0;i<n;++i){
            Calculus::poll(stop);
            double t=x[i]-x.front(),fit=Calculus::finiteValue(b.tool==ExponentialFit?std::exp(offset+slope*(t/duration)):amplitude*std::exp(rate*t));
            require(fit>0,"Exponential fit underflow");
            double error=y[i]-fit;
            norm=std::hypot(norm,error/std::sqrt(double(n)));
            mae+=(std::abs(error)-mae)/(i+1);
            append(i,{x[i],y[i],fit,error,rate,t*fit,0,0});
        }
        for(auto& row:out.rows){
            row.cells[6]=DatasetCell::Finite(Calculus::finiteValue(norm));
            row.cells[7]=DatasetCell::Finite(Calculus::finiteValue(mae));
        }
    }else if(b.tool>=Dose){
        if(b.tool==Dose){method="Observed.Dose";out.columns={{"x","Dose"},{"y","Response"}};}
        else if(b.tool==Bifurcation){method="Observed.Bifurcation";out.columns={{"x","Parameter"},{"y","State"}};}
        else if(b.tool==Raster){method="Observed.Raster";out.columns={{"x","Event time"},{"y","Trial"}};}
        else{
            require(b.tool==Funnel&&xu==yu,"Effect and standard error must use the same unit");
            method="Observed.Funnel";out.columns={{"x","Effect"},{"y","Standard error"}};
        }
        out.columns[0].unit=d.columns[*a].unit;out.columns[1].unit=d.columns[*c].unit;
        for(size_t i=0;i<n;i++){
            Calculus::poll(stop);
            if(b.tool==Dose)require(x[i]>=0,"Dose must be nonnegative");
            if(b.tool==Raster)require(std::trunc(y[i])==y[i]&&y[i]>=0&&y[i]<=9007199254740991.,"Expected exact nonnegative trial IDs");
            if(b.tool==Funnel)require(y[i]>0,"Standard errors must be positive");
            append(i,{x[i],y[i]});
        }
    }else if(b.tool==Spectrum||b.tool==Spectrogram||b.tool==Band){
        require(xu.empty()||xu=="s","Supply time in seconds");
        double dt=x[1]-x[0];
        for(size_t i=1;i<n;i++)require(std::abs((x[i]-x[i-1])/dt-1)<=1e-7,"Nonuniform time grid");
        double rate=Calculus::finiteValue(1/dt);
        require(rate>0,"Invalid rate");
        if(b.tool==Band){
            require(b.stride>=1&&b.stride<=n/2&&n%b.stride==0,"Decimation must divide the sample count");
            double high=b.upper==0?rate/2:b.upper;
            require(b.lower>=0&&b.lower<high&&high<=rate/2,"Band outside Nyquist interval");
            std::ostringstream desc;desc.imbue(std::locale::classic());
            desc.precision(17);desc<<"Signal.PeriodicBand."<<b.lower<<"-"<<high<<".decimate"<<b.stride;
            method=desc.str();
            std::vector<Signal::Complex> bins(y.begin(),y.end());
            Signal::transform(bins,false,stop);
            for(size_t i=0;i<n;i++){
                double hz=std::min(i,n-i)*(rate/n);
                if(hz<b.lower||hz>high||(b.stride>1&&std::min(i,n-i)*2>=n/b.stride))bins[i]=0.;
            }
            Signal::transform(bins,true,stop);
            out.columns={{"time","Time"},{"filtered","Filtered"},{"input","Original at output times"}};
            out.columns[0].unit="s";out.columns[1].unit=out.columns[2].unit=d.columns[*c].unit;
            for(size_t i=0;i<n;i+=b.stride){Calculus::poll(stop);append(i,{x[i],bins[i].real(),y[i]});}
        }else if(b.tool==Spectrogram){
            require(b.block>=4&&b.block<=n&&b.hop&&b.hop<=b.block&&
                (1+(n-b.block)/b.hop)<=131072/(b.block/2+1),"STFT output exceeds 131072 rows or invalid block/hop");
            method="Signal.STFT."+std::to_string(int(b.window))+"."+std::to_string(b.block)+"."+std::to_string(b.hop);
            out.columns={{"time","Frame start"},{"hz","Frequency"},{"amplitude","Amplitude"},{"power","PSD"}};
            out.columns[0].unit="s";out.columns[1].unit="Hz";out.columns[2].unit=d.columns[*c].unit;
            if(!yu.empty())out.columns[3].unit="("+yu+")^2/Hz";
            Signal::stft(y,rate,b.block,b.hop,b.window,[&](size_t i,const auto& bins){
                for(auto& v:bins){Calculus::poll(stop);append(out.rows.size(),{x[i],v.hz,v.amplitude,v.psd});}
            },stop);
        }else{
        auto bins=Signal::spectrum(y,rate,b.window,stop);
        method="Signal.Spectrum."+std::to_string(int(b.window));
        out.columns={{"frequency","Frequency"},{"amplitude","Amplitude"},{"psd","PSD"},{"re","DFT real"},{"im","DFT imaginary"}};
        out.columns[0].unit="Hz";out.columns[1].unit=d.columns[*c].unit;
        if(!yu.empty())out.columns[2].unit="("+yu+")^2/Hz";
        for(auto& v:bins){
            Calculus::poll(stop);append(out.rows.size(),{v.hz,v.amplitude,v.psd,v.coefficient.real(),v.coefficient.imag()});
        }
        }
    }else{
        if(b.tool==Partial){method="Series";out.columns={{"index","Index"},{"sum","Partial sum"},{"term","Term"}};out.columns[2].unit=d.columns[*c].unit;}
        else if(b.tool==Agreement){require(xu==yu,"Paired measurements must use identical units");method="Agreement";out.columns={{"mean","Pair mean"},{"diff","Difference A - B"}};}
        else if(b.tool==Volcano){method="Volcano";out.columns={{"effect","log2 fold change"},{"significance","-log10(p)"}};}
        else if(b.tool==Integral){method="Trapezoid";out.columns={{"x","X"},{"integral","Cumulative integral"}};}
        else{require(b.tool==Derivative&&n>=3,"Derivative needs three points");method="Derivative";out.columns={{"x","X"},{"slope","Numerical derivative"}};}
        if(b.tool!=Volcano){
            out.columns[0].unit=d.columns[*a].unit;
            if(b.tool==Agreement||b.tool==Partial)out.columns[1].unit=d.columns[*c].unit;
            else if(!xu.empty()&&!yu.empty())out.columns[1].unit="("+yu+")"+(b.tool==Integral?"*":"/")+"("+xu+")";
        }
        Calculus::Sum sum;
        for(size_t i=0;i<n;i++){
            Calculus::poll(stop);
            if(b.tool==Partial)append(i,{x[i],sum.add(y[i]),y[i]});
            else if(b.tool==Agreement)append(i,{std::midpoint(x[i],y[i]),x[i]-y[i]});
            else if(b.tool==Volcano){
                require(y[i]>0&&y[i]<=1,"Expected 0 < p <= 1. Zero cannot be plotted.");
                append(i,{x[i],-std::log10(y[i])});
            }else if(b.tool==Integral)append(i,{x[i],sum.add(i?(x[i]-x[i-1])*std::midpoint(y[i],y[i-1]):0.)});
            else{
                auto slope=[&](size_t k){return (y[k+1]-y[k])/(x[k+1]-x[k]);};
                if(!i||i+1==n)append(i,{x[i],slope(i?i-1:0)});
                else append(i,{x[i],std::lerp(slope(i-1),slope(i),(x[i]-x[i-1])/Calculus::finiteValue(x[i+1]-x[i-1]))});
            }
        }
    }
    out.lineage.push_back({r.id.value,method+".v1@"+std::to_string(r.revision)+"/"+std::to_string(b.x.size())+":"+b.x+"/"+std::to_string(b.y.size())+":"+b.y});
    if(weight)out.lineage.back().transformationId+="/"+std::to_string(b.weightColumn.size())+":"+b.weightColumn;
    if(second)out.lineage.back().transformationId+="/"+std::to_string(b.secondSeries.size())+":"+b.secondSeries;
    require(out.IsValid(),"Invalid scientific snapshot");return out;
}
}
