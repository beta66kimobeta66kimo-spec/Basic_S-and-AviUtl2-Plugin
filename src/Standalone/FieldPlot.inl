// SPDX-License-Identifier: GPL-3.0-only
// Regular grids are emitted x-fastest. Never connect flattened rows.
const size_t side=size_t(std::sqrt(double(n)));
require(side>=2&&side*side==n,"Regular grid required");
double low=get(0,2),high=low,mag=0;
for(size_t i=0;i<n;i++){
    require(get(i,0)==get(i%side,0)&&get(i,1)==get(i/side*side,1),"Grid order changed");
    low=std::min(low,get(i,2));high=std::max(high,get(i,2));
    if(vectorGrid)mag=std::max(mag,get(i,4));
}
if(vectorGrid){
    label(880,130,L"Max norm");label(880,150,number(mag));
    size_t stride=(side+24)/25;
    label(880,180,L"Stride "+std::to_wstring(stride));
    SetDCPenColor(dc,colors[0]);SetDCBrushColor(dc,colors[0]);
    for(size_t j=0;j<side;j+=stride)for(size_t i=0;i<side;i+=stride){
        size_t a=j*side+i;
        int x=px(get(a,0)),y=py(get(a,1));
        double len=std::min(28.,350.*stride/(side-1));
        double dx=mag?len*get(a,2)/mag:0,dy=mag?-len*get(a,3)/mag:0;
        int u=x+int(std::round(dx)),v=y+int(std::round(dy));
        if(x==u&&y==v){Ellipse(dc,x-1,y-1,x+2,y+2);continue;}
        line(x,y,u,v);
        for(int sign:{-1,1})line(u,v,u-int(.32*dx+sign*.22*dy),v-int(.32*dy-sign*.22*dx));
    }
}else{
    if(sample.fixed||observed){
        for(auto& row:d.rows)for(size_t j=2;j<d.columns.size();++j){
            if(!observed&&(j==4||j==5))continue;
            double v=scalar(row.cells.at(j));low=std::min(low,v);high=std::max(high,v);
        }
    }
    require(std::isfinite(high-low),"Contour range overflow");
    // Same lower-left to upper-right diagonal as the isolines below.
    // Interpolate original field values, never screen colours.
    if(high>low){
        GdiFlush();
        auto raster=static_cast<uint32_t*>(pixels);
        for(int y=121;y<620;y++){
            double v=(620-y)*(side-1)/500.;size_t j=size_t(v);v-=j;
            for(int x=plotLeft+1;x<plotLeft+plotWidth;x++){
                double u=(x-plotLeft)*(side-1)/double(plotWidth);size_t i=size_t(u);u-=i;
                size_t a=j*side+i;
                double b=get(a,2),c=get(a+side+1,2);
                double value=u>=v?b+(get(a+1,2)-b)*(u-v)+(c-b)*v:
                                   b+(get(a+side,2)-b)*(v-u)+(c-b)*u;
                int band=std::clamp(int(10*((value-low)/(high-low))),0,9);
                raster[y*w+x]=(uint32_t(245-band*8)<<16)|(uint32_t(246-band*9)<<8)|250u;
            }
        }
        label(880,95,L"Max: "+number(high));
        label(880,485,L"Min: "+number(low));
    }
    if(high==low)label(200,300,L"Constant field = "+number(low));
    for(int l=1;l<10&&high>low;l++){
        double level=std::lerp(low,high,l*.1);
        SetDCPenColor(dc,colors[(l-1)%8]);
        line(880,120+35*l,902,120+35*l);label(905,112+35*l,number(level));
        auto triangle=[&](std::array<size_t,3> ids){
            int x=0,y=0;bool have=false;
            for(int j=0;j<3;j++){
                auto a=ids[j],b=ids[(j+1)%3];double u=get(a,2),v=get(b,2);
                if((u<level)==(v<level))continue;
                double f=(level-u)/(v-u);
                int xx=px(std::lerp(get(a,0),get(b,0),f)),yy=py(std::lerp(get(a,1),get(b,1),f));
                if(have)line(x,y,xx,yy);
                x=xx;y=yy;have=true;
            }
        };
        for(size_t j=0;j+1<side;j++)for(size_t i=0;i+1<side;i++){
            auto a=j*side+i;
            triangle({a,a+1,a+side+1});triangle({a,a+side,a+side+1});
        }
    }
}
