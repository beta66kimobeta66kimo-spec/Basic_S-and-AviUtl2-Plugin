// SPDX-License-Identifier: GPL-3.0-only
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include "Standalone/ScientificRenderer.h"
#include <d3d11.h>
#include <d3dcompiler.h>
#include <wrl/client.h>
#include <DirectXMath.h>
#include <sstream>
#include <chrono>
#include <cstring>

namespace Scientific3D {
using Microsoft::WRL::ComPtr;
using namespace DirectX;
Matrix Transform(const Camera& c,float aspect){
    if(!(aspect>=1.e-6f && aspect<=1.e6f && c.valid()))throw std::invalid_argument("projection");
    float scale=1.95f/(c.zoom*std::min(1.f,aspect));
    auto view=XMMatrixRotationZ(c.yaw)*XMMatrixRotationX(c.pitch-XM_PIDIV2)*
              XMMatrixScaling(1,1,-1)*XMMatrixTranslation(0,0,5);
    auto projection=c.ortho?XMMatrixOrthographicLH(2*scale*aspect,2*scale,.1f,20):
        XMMatrixPerspectiveLH(.04f*scale*aspect,.04f*scale,.1f,20);
    XMFLOAT4X4 m;
    XMStoreFloat4x4(&m,view*projection*XMMatrixTranslation(c.x,c.y,0));
    Matrix result;
    std::memcpy(result.data(),&m,sizeof(result));
    return result;
}
namespace {
using Clock=std::chrono::steady_clock;
double elapsed(Clock::time_point since){
    return std::chrono::duration<double,std::milli>(Clock::now()-since).count();
}
void Check(HRESULT hr){ if(FAILED(hr)) throw hr; }

constexpr char shader[]=R"(
cbuffer Params { row_major float4x4 mvp; float4 palette; float4 light; }
struct Output { float4 p:SV_Position; float3 c:COLOR; float3 xyz:TEXCOORD; };
Output vs(float4 a:POSITION){
    Output o;
    o.xyz=a.xyz;
    o.p=mul(float4(a.xyz,1),mvp);
    float3 c=lerp(float3(.13,.64,.77),float3(.77,.37,.88),.5+.5*a.z);
    if(a.w==2)c=palette.xxx;
    if(a.w==3)c=float3(.94,.33,.3);
    if(a.w==4)c=float3(.12,.72,.45);
    if(a.w==5)c=float3(.28,.53,1);
    if(a.w>5||a.w<0){
        uint rgb=(uint)(a.w<0?a.w+6:a.w);
        c=float3((rgb>>16)&255,(rgb>>8)&255,rgb&255)/255.;
    }
    if(a.w==1 && palette.x>.5)c*=.68;
    if(palette.y>0)c*=.55;
    if(palette.y<0){c=float3(1,.15,.04);o.p.z=0;}
    o.c=c;
    return o;
}
[maxvertexcount(4)]
void dots(point Output p[1],inout TriangleStream<Output> stream){
    for(int j=0;j<4;++j){
        Output o=p[0];
        o.p.xy+=float2((j&1)?1:-1,(j&2)?1:-1)*palette.zw*o.p.w;
        stream.Append(o);
    }
}
float4 ps(Output i):SV_Target {
    if(light.w>0){
        float3 n=cross(ddx(i.xyz),ddy(i.xyz));
        float lambert=abs(dot(n,light.xyz))/max(length(n),1e-25);
        i.c*=.37+.63*saturate(lambert);
    }
    return float4(i.c,1);
}
)";
struct Params { Matrix matrix; XMFLOAT4 palette,light; };

// One idle device on the editor thread. Never retain a HWND, swap chain or scene.
thread_local ComPtr<ID3D11Device> idle;
class D3D final: public Renderer {
    bool retain=false,software=false;
    bool Software()const override{return software;}
    Timings timing;
    ComPtr<ID3D11Query> frequency,start,end;
    ComPtr<ID3D11Device> dev;
    ComPtr<ID3D11DeviceContext> ctx;
    ComPtr<IDXGISwapChain> swap;
    ComPtr<ID3D11Texture2D> offscreen,readback;
    ComPtr<ID3D11RenderTargetView> color;
    ComPtr<ID3D11DepthStencilView> depth;
    ComPtr<ID3D11VertexShader> vs;
    ComPtr<ID3D11PixelShader> ps;
    ComPtr<ID3D11GeometryShader> dots;
    ComPtr<ID3D11InputLayout> input;
    ComPtr<ID3D11RasterizerState> solid,wire;
    ComPtr<ID3D11Buffer> vertices,indices,lines,overlay,constants;
    UINT w{},h{};
    std::optional<uint64_t> uploaded;
    uint64_t overlayVersion{},connectivity{},sampleGeneration{};
    ComPtr<ID3D11Buffer> samples;
    UINT vertexBytes{},overlayBytes{};
    bool streaming{};
    std::wstring name;

    ComPtr<ID3D11Buffer> Buffer(UINT size,UINT bind,const void* data=nullptr){
        D3D11_BUFFER_DESC desc{};
        desc.ByteWidth=size;desc.BindFlags=bind;
        desc.Usage=data?D3D11_USAGE_IMMUTABLE:D3D11_USAGE_DEFAULT;
        D3D11_SUBRESOURCE_DATA init{data};
        ComPtr<ID3D11Buffer> result;
        Check(dev->CreateBuffer(&desc,data?&init:nullptr,&result));
        return result;
    }
    void Resize(UINT width,UINT height){
        ctx->OMSetRenderTargets(0,nullptr,nullptr);
        color.Reset();depth.Reset();
        auto phase=Clock::now();
        if(swap)Check(swap->ResizeBuffers(0,width,height,DXGI_FORMAT_UNKNOWN,0));
        timing.resizeChain=elapsed(phase);phase=Clock::now();
        ComPtr<ID3D11Texture2D> back,z;
        if(swap)Check(swap->GetBuffer(0,IID_PPV_ARGS(&back)));
        else{
            D3D11_TEXTURE2D_DESC d{};
            d.Width=width;d.Height=height;d.ArraySize=d.MipLevels=d.SampleDesc.Count=1;
            d.Format=DXGI_FORMAT_B8G8R8A8_UNORM;d.BindFlags=D3D11_BIND_RENDER_TARGET;
            Check(dev->CreateTexture2D(&d,nullptr,offscreen.ReleaseAndGetAddressOf()));
            d.BindFlags=0;d.Usage=D3D11_USAGE_STAGING;d.CPUAccessFlags=D3D11_CPU_ACCESS_READ;
            Check(dev->CreateTexture2D(&d,nullptr,readback.ReleaseAndGetAddressOf()));
            back=offscreen;
        }
        Check(dev->CreateRenderTargetView(back.Get(),nullptr,&color));
        timing.target=elapsed(phase);phase=Clock::now();
        D3D11_TEXTURE2D_DESC d{};
        d.Width=width;d.Height=height;d.ArraySize=d.MipLevels=d.SampleDesc.Count=1;
        d.Format=DXGI_FORMAT_D24_UNORM_S8_UINT;d.BindFlags=D3D11_BIND_DEPTH_STENCIL;
        Check(dev->CreateTexture2D(&d,nullptr,&z));
        Check(dev->CreateDepthStencilView(z.Get(),nullptr,&depth));
        timing.depth=elapsed(phase);
        w=width;h=height;
    }
public:
    D3D(HWND target,bool warp,bool measure,bool reuse){
        DXGI_SWAP_CHAIN_DESC sd{};
        sd.BufferDesc.Format=DXGI_FORMAT_R8G8B8A8_UNORM;
        sd.BufferUsage=DXGI_USAGE_RENDER_TARGET_OUTPUT;
        sd.BufferCount=sd.SampleDesc.Count=1;
        sd.OutputWindow=target;sd.Windowed=TRUE;
        D3D_FEATURE_LEVEL level;
        auto t=Clock::now();
        software=warp;retain=reuse&&!warp;
        if(retain && idle && SUCCEEDED(idle->GetDeviceRemovedReason())){
            dev=std::move(idle);level=dev->GetFeatureLevel();dev->GetImmediateContext(&ctx);
        }else{
            if(reuse)idle.Reset();
            Check(D3D11CreateDevice(nullptr,warp?D3D_DRIVER_TYPE_WARP:D3D_DRIVER_TYPE_HARDWARE,
                nullptr,0,nullptr,0,D3D11_SDK_VERSION,&dev,&level,&ctx));
        }
        timing.device=elapsed(t);t=Clock::now();
        ComPtr<IDXGIDevice> dx;ComPtr<IDXGIAdapter> adapter;DXGI_ADAPTER_DESC ad{};
        Check(dev.As(&dx));Check(dx->GetAdapter(&adapter));Check(adapter->GetDesc(&ad));
        ComPtr<IDXGIFactory> factory;
        Check(adapter->GetParent(IID_PPV_ARGS(&factory)));
        if(target)Check(factory->CreateSwapChain(dev.Get(),&sd,&swap));
        if(target)Check(factory->MakeWindowAssociation(target,DXGI_MWA_NO_ALT_ENTER|DXGI_MWA_NO_WINDOW_CHANGES));
        timing.chain=elapsed(t);
        if(measure){
            D3D11_QUERY_DESC q{D3D11_QUERY_TIMESTAMP,0};
            if(SUCCEEDED(dev->CreateQuery(&q,&start)) && SUCCEEDED(dev->CreateQuery(&q,&end))){
                q.Query=D3D11_QUERY_TIMESTAMP_DISJOINT;
                if(FAILED(dev->CreateQuery(&q,&frequency)))frequency.Reset();
            }
        }
        std::wostringstream info;
        info<<(warp?L"WARP ":L"")<<ad.Description<<L" FL "<<std::hex<<level;
        name=info.str();
        auto compile=[](const char* entry,const char* profile){
            ComPtr<ID3DBlob> code;
            Check(D3DCompile(shader,sizeof(shader)-1,nullptr,nullptr,nullptr,entry,profile,0,0,&code,nullptr));
            return code;
        };
        t=Clock::now();
        // Cache device-independent bytecode separately from the idle device.
        static const auto v=compile("vs","vs_4_0"),p=compile("ps","ps_4_0"),g=compile("dots","gs_4_0");
        timing.compile=elapsed(t);
        Check(dev->CreateVertexShader(v->GetBufferPointer(),v->GetBufferSize(),nullptr,&vs));
        Check(dev->CreatePixelShader(p->GetBufferPointer(),p->GetBufferSize(),nullptr,&ps));
        Check(dev->CreateGeometryShader(g->GetBufferPointer(),g->GetBufferSize(),nullptr,&dots));
        D3D11_INPUT_ELEMENT_DESC attr{"POSITION",0,DXGI_FORMAT_R32G32B32A32_FLOAT,0,0,D3D11_INPUT_PER_VERTEX_DATA,0};
        Check(dev->CreateInputLayout(&attr,1,v->GetBufferPointer(),v->GetBufferSize(),&input));
        D3D11_RASTERIZER_DESC r{};
        r.CullMode=D3D11_CULL_NONE;r.DepthClipEnable=TRUE;r.FillMode=D3D11_FILL_SOLID;
        Check(dev->CreateRasterizerState(&r,&solid));
        r.FillMode=D3D11_FILL_WIREFRAME;r.DepthBias=-8;
        Check(dev->CreateRasterizerState(&r,&wire));
        constants=Buffer(sizeof(Params),D3D11_BIND_CONSTANT_BUFFER);
        std::vector<Vertex> guides;
        for(int i=-5;i<=5;i++){
            float a=i*.2f;
            guides.insert(guides.end(),{{a,-1,-1,2},{a,1,-1,2},{-1,a,-1,2},{1,a,-1,2}});
        }
        guides.insert(guides.end(),{{-1,-1,-1,3},{1.18f,-1,-1,3},{-1,-1,-1,4},{-1,1.18f,-1,4},
            {-1,-1,-1,5},{-1,-1,1.18f,5}});
        for(float t:{-1.f,0.f,1.f})
            guides.insert(guides.end(),{{t,-1,-1,3},{t,-1.06f,-1,3},{-1,t,-1,4},{-1.06f,t,-1,4},
                {-1,-1,t,5},{-1.06f,-1,t,5}});
        lines=Buffer(UINT(guides.size()*sizeof(Vertex)),D3D11_BIND_VERTEX_BUFFER,guides.data());
    }
    ~D3D(){
        ctx->ClearState();
        color.Reset();depth.Reset();swap.Reset();
        samples.Reset();vertices.Reset();indices.Reset();lines.Reset();overlay.Reset();constants.Reset();
        vs.Reset();ps.Reset();dots.Reset();input.Reset();wire.Reset();solid.Reset();
        ctx->Flush();
        if(retain && SUCCEEDED(dev->GetDeviceRemovedReason()))idle=dev;
    }
    std::wstring Device()const override{return name;}
    Timings Profile()const override{return timing;}
    bool ReadPixels(std::vector<std::uint32_t>& pixels) override{
        if(!offscreen||!readback)return false;
        pixels.resize(size_t(w)*h);
        ctx->CopyResource(readback.Get(),offscreen.Get());
        D3D11_MAPPED_SUBRESOURCE data{};
        Check(ctx->Map(readback.Get(),0,D3D11_MAP_READ,0,&data));
        for(UINT y=0;y<h;y++)
            std::memcpy(pixels.data()+size_t(y)*w,static_cast<const char*>(data.pData)+size_t(y)*data.RowPitch,size_t(w)*4);
        ctx->Unmap(readback.Get(),0);
        return true;
    }
    void Draw(const Scene& s,uint64_t generation,const Camera& c,UINT width,UINT height,bool dark) override{
        if(!width||!height)return;
        auto t=Clock::now();
        timing.resize=timing.buffers=0;timing.gpu=-1;
        timing.resizeChain=timing.target=timing.depth=0;
        if(width!=w||height!=h){Resize(width,height);timing.resize=elapsed(t);}
        auto count=DisplayCount(s,software);
        if(uploaded!=generation){
            t=Clock::now();
            if(s.vertices.empty()||s.vertices.size()>limit||s.indices.size()>limit*6||
               s.indices.size()%3||std::any_of(s.indices.begin(),s.indices.end(),[&](auto i){return i>=s.vertices.size();}))
                throw E_INVALIDARG;
            for(auto& a:s.vertices)
                if(!std::isfinite(a.x)||!std::isfinite(a.y)||!std::isfinite(a.z)||!std::isfinite(a.kind))throw E_INVALIDARG;
            std::vector<Vertex> display;
            if(count<s.vertices.size()){
                display.reserve(count);
                for(size_t i=0;i<count;++i)display.push_back(s.vertices[DisplayRow(s,i,count)]);
            }
            const UINT bytes=UINT(count*sizeof(Vertex));
            const auto data=display.empty()?s.vertices.data():display.data();
            // Recolor/animation change values, not connectivity. The generation
            // is unique within this renderer session. Zero always rebuilds.
            if(!s.connectivityGeneration||connectivity!=s.connectivityGeneration){
                ComPtr<ID3D11Buffer> index;
                if(!s.indices.empty())index=Buffer(UINT(s.indices.size()*4),D3D11_BIND_INDEX_BUFFER,s.indices.data());
                indices=index;connectivity=s.connectivityGeneration;
            }
            if(s.geometry||s.staticTrail){
                if(!streaming||vertexBytes!=bytes)
                    vertices=Buffer(bytes,D3D11_BIND_VERTEX_BUFFER);
                ctx->UpdateSubresource(vertices.Get(),0,nullptr,data,0,0);
                streaming=true;
            }else{
                vertices=Buffer(bytes,D3D11_BIND_VERTEX_BUFFER,data);streaming=false;
            }
            vertexBytes=bytes;
        }
        if(sampleGeneration!=s.sampleGeneration){
            if(s.sampleLayer.size()>limit)throw E_INVALIDARG;
            samples.Reset();
            if(!s.sampleLayer.empty())samples=Buffer(UINT(s.sampleLayer.size()*sizeof(Vertex)),D3D11_BIND_VERTEX_BUFFER,s.sampleLayer.data());
            sampleGeneration=s.sampleGeneration;
        }
        if((s.staticTrail||s.connectivityGeneration)&&overlayVersion==s.overlayVersion&&uploaded!=generation){
            uploaded=generation;
            timing.buffers=elapsed(t);
        }
        if(uploaded!=generation||overlayVersion!=s.overlayVersion){
            if(s.overlay.size()>100000||s.overlay.size()%2)throw E_INVALIDARG;
            const UINT bytes=UINT(s.overlay.size()*sizeof(Vertex));
            if(bytes){
                if(!overlay||bytes!=overlayBytes)overlay=Buffer(bytes,D3D11_BIND_VERTEX_BUFFER);
                ctx->UpdateSubresource(overlay.Get(),0,nullptr,s.overlay.data(),0,0);
            }else overlay.Reset();
            overlayBytes=bytes;
            overlayVersion=s.overlayVersion;uploaded=generation;
            timing.buffers=elapsed(t);
        }
        t=Clock::now();
        if(frequency){ctx->Begin(frequency.Get());ctx->End(start.Get());}
        D3D11_VIEWPORT viewport{0,0,float(w),float(h),0,1};
        ctx->RSSetViewports(1,&viewport);
        ctx->OMSetRenderTargets(1,color.GetAddressOf(),depth.Get());
        float bg[]={.10f,.10f,.14f,1};
        if(!dark){bg[0]=bg[1]=.96f;bg[2]=.99f;}
        ctx->ClearRenderTargetView(color.Get(),bg);
        ctx->ClearDepthStencilView(depth.Get(),D3D11_CLEAR_DEPTH,1,0);
        Params params{};
        auto projectionStart=Clock::now();
        params.matrix=Transform(c,float(w)/h);
        timing.projection=elapsed(projectionStart);
        params.palette.x=dark?.31f:.76f;
        float pixels=s.pointSize>0?s.pointSize:(s.vertices.size()<=10000?3.f:2.f);
        params.palette.z=pixels/w;params.palette.w=pixels/h;
        ctx->UpdateSubresource(constants.Get(),0,nullptr,&params,0,0);
        ctx->VSSetConstantBuffers(0,1,constants.GetAddressOf());
        ctx->GSSetConstantBuffers(0,1,constants.GetAddressOf());
        ctx->PSSetConstantBuffers(0,1,constants.GetAddressOf());
        ctx->VSSetShader(vs.Get(),nullptr,0);ctx->PSSetShader(ps.Get(),nullptr,0);
        ctx->IASetInputLayout(input.Get());
        UINT stride=sizeof(Vertex),offset=0;
        ctx->IASetVertexBuffers(0,1,lines.GetAddressOf(),&stride,&offset);
        ctx->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_LINELIST);
        ctx->RSSetState(solid.Get());
        if(c.axes) ctx->Draw(24,44);
        if(c.grid) ctx->Draw(44,0);
        if(s.foregroundLines>s.overlay.size()||s.foregroundLines%2)throw E_INVALIDARG;
        if(overlay){
            ctx->IASetVertexBuffers(0,1,overlay.GetAddressOf(),&stride,&offset);
            ctx->Draw(UINT(s.overlay.size()-s.foregroundLines),0);
        }
        ctx->IASetVertexBuffers(0,1,vertices.GetAddressOf(),&stride,&offset);
        ctx->IASetIndexBuffer(indices.Get(),DXGI_FORMAT_R32_UINT,0);
        if(!s.showModel){ /* Slice guides and sample layer remain independent. */ }
        else if(indices){
            ctx->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
            if(s.geometry&&s.lighting){
                auto rotation=XMMatrixRotationZ(c.yaw)*XMMatrixRotationX(c.pitch-XM_PIDIV2);
                auto dir=XMVectorSet(s.lighting==2?-.8f:s.lighting==3?.8f:0,s.lighting==1?0:.6f,1,0);
                XMStoreFloat4(&params.light,XMVector3TransformNormal(XMVector3Normalize(dir),XMMatrixTranspose(rotation)));
                params.light.w=1;
                ctx->UpdateSubresource(constants.Get(),0,nullptr,&params,0,0);
            }
            ctx->DrawIndexed(UINT(s.indices.size()),0,0);
            if(!s.geometry){
            ctx->RSSetState(wire.Get());
            params.palette.y=1;
            ctx->UpdateSubresource(constants.Get(),0,nullptr,&params,0,0);
            ctx->DrawIndexed(UINT(s.indices.size()),0,0);
            }
        }else if(s.curve){
            ctx->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_LINESTRIP);
            ctx->Draw(UINT(s.vertices.size()),0);
            if(s.picked<s.vertices.size()){
                ctx->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_POINTLIST);
                ctx->GSSetShader(dots.Get(),nullptr,0);
                params.palette.z=7.f/w;params.palette.w=7.f/h;
                ctx->UpdateSubresource(constants.Get(),0,nullptr,&params,0,0);
                ctx->Draw(1,0);ctx->Draw(1,UINT(s.vertices.size()-1));
                params.palette.y=-1;params.palette.z=11.f/w;params.palette.w=11.f/h;
                ctx->UpdateSubresource(constants.Get(),0,nullptr,&params,0,0);
                ctx->Draw(1,UINT(s.picked));
                ctx->GSSetShader(nullptr,nullptr,0);
            }
        }else{
            ctx->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_POINTLIST);
            if(s.pointSize>1||(!s.pointSize&&s.vertices.size()<=100000))ctx->GSSetShader(dots.Get(),nullptr,0);
            ctx->Draw(UINT(count),0);
            if(s.picked<s.vertices.size()){
                auto j=DisplaySlot(s,s.picked,count);
                if(j<count){
                    params.palette.y=-1;params.palette.z=11.f/w;params.palette.w=11.f/h;
                    ctx->UpdateSubresource(constants.Get(),0,nullptr,&params,0,0);
                    ctx->GSSetShader(dots.Get(),nullptr,0);ctx->Draw(1,UINT(j));
                }
            }
            ctx->GSSetShader(nullptr,nullptr,0);
        }
        if(samples&&s.showSamples){
            // Explicit through-surface inspection. Preserve depth among samples.
            ctx->ClearDepthStencilView(depth.Get(),D3D11_CLEAR_DEPTH,1,0);
            ctx->RSSetState(solid.Get());
            ctx->IASetVertexBuffers(0,1,samples.GetAddressOf(),&stride,&offset);
            ctx->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_POINTLIST);
            ctx->GSSetShader(dots.Get(),nullptr,0);
            params.light.w=0;params.palette.y=0;params.palette.z=4.f/w;params.palette.w=4.f/h;
            ctx->UpdateSubresource(constants.Get(),0,nullptr,&params,0,0);
            ctx->Draw(UINT(s.sampleLayer.size()),0);
            if(s.pickedSample<s.sampleLayer.size()){
                params.palette.y=-1;params.palette.z=11.f/w;params.palette.w=11.f/h;
                ctx->UpdateSubresource(constants.Get(),0,nullptr,&params,0,0);
                ctx->Draw(1,UINT(s.pickedSample));
            }
            ctx->GSSetShader(nullptr,nullptr,0);
        }
        if(overlay&&s.foregroundLines){
            // Only editing guides pass through points. Keep analysis overlays depth-tested.
            ctx->ClearDepthStencilView(depth.Get(),D3D11_CLEAR_DEPTH,1,0);
            ctx->RSSetState(solid.Get());
            ctx->IASetVertexBuffers(0,1,overlay.GetAddressOf(),&stride,&offset);
            ctx->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_LINELIST);
            params.light.w=0;params.palette.y=0;
            ctx->UpdateSubresource(constants.Get(),0,nullptr,&params,0,0);
            ctx->Draw(UINT(s.foregroundLines),UINT(s.overlay.size()-s.foregroundLines));
        }
        if(frequency){ctx->End(end.Get());ctx->End(frequency.Get());}
        timing.submit=elapsed(t);
        t=Clock::now();
        if(swap)Check(swap->Present(1,0));
        timing.present=elapsed(t);
        // Opt-in benchmark only. Bounded readback outside the submission/present timing.
        if(frequency){
            D3D11_QUERY_DATA_TIMESTAMP_DISJOINT f{};
            UINT64 a{},b{};
            auto wait=Clock::now();
            while(elapsed(wait)<1000){
                HRESULT hr=ctx->GetData(frequency.Get(),&f,sizeof(f),0);
                Check(hr);
                if(hr==S_OK){
                    if(!f.Disjoint && f.Frequency && ctx->GetData(start.Get(),&a,sizeof(a),0)==S_OK &&
                       ctx->GetData(end.Get(),&b,sizeof(b),0)==S_OK && b>=a)
                        timing.gpu=1000.*double(b-a)/double(f.Frequency);
                    break;
                }
                Sleep(1);
            }
        }
    }
};
}
void ReleaseDevice() noexcept{idle.Reset();}
std::unique_ptr<Renderer> CreateRenderer(HWND target,bool warp,bool measure,bool reuse){
    return std::make_unique<D3D>(target,warp,measure,reuse);
}
}
