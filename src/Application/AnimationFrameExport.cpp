#include "Application/AnimationFrameExport.h"

#include "Application/RasterImageExport.h"

#include <windows.h>
#include <wincodec.h>
#include <wrl/client.h>

#include <algorithm>
#include <cmath>
#include <iomanip>
#include <limits>
#include <sstream>

namespace Application
{
namespace
{
using Microsoft::WRL::ComPtr;
constexpr std::size_t kMaximumFrames = 100000;
struct ComGuard { HRESULT hr=CoInitializeEx(nullptr,COINIT_MULTITHREADED);
    ~ComGuard(){if(SUCCEEDED(hr))CoUninitialize();} };

AnimationExportResult Failure(AnimationExportStatus status,
    std::wstring text, std::size_t written = 0)
{ return {status, written, std::move(text)}; }

bool RenderChecked(const AnimationFramePlan& plan, std::size_t index,
    const AnimationFrameRenderer& renderer, std::vector<std::uint32_t>& pixels,
    std::wstring& diagnostic)
{
    pixels.clear();
    const double seconds = AnimationFrameTimeSeconds(plan, index);
    const double normalized = plan.durationSeconds > 0.0
        ? std::clamp(seconds / plan.durationSeconds, 0.0, 1.0) : 1.0;
    return renderer(index, seconds, normalized, pixels, diagnostic) &&
        pixels.size() == static_cast<std::size_t>(plan.width) * plan.height;
}

AnimationExportResult ExportPngSequence(const AnimationExportRequest& request,
    const AnimationFramePlan& plan, const AnimationFrameRenderer& renderer,
    const AnimationExportProgress& progress)
{
    std::error_code error;
    if (!std::filesystem::exists(request.output, error) &&
        !std::filesystem::create_directories(request.output, error))
        return Failure(AnimationExportStatus::IoError,
            L"Unable to create the PNG sequence directory.");
    if (!std::filesystem::is_directory(request.output, error))
        return Failure(AnimationExportStatus::IoError,
            L"PNG sequence output is not a directory.");
    std::vector<std::filesystem::path> created;
    std::vector<std::uint32_t> pixels;
    for (std::size_t index=0; index<plan.frameCount; ++index)
    {
        if (progress && !progress(index, plan.frameCount))
        { for(const auto& path:created)std::filesystem::remove(path,error);
          return Failure(AnimationExportStatus::Cancelled,L"Export cancelled.",index); }
        const auto path=request.output/PngSequenceFrameName(index,plan.frameCount);
        if (std::filesystem::exists(path,error))
        { for(const auto& item:created)std::filesystem::remove(item,error);
          return Failure(AnimationExportStatus::IoError,
            L"A PNG sequence frame already exists; no file was overwritten.",index); }
        std::wstring diagnostic;
        if (!RenderChecked(plan,index,renderer,pixels,diagnostic))
        { for(const auto& item:created)std::filesystem::remove(item,error);
          return Failure(AnimationExportStatus::RenderFailed,
            diagnostic.empty()?L"Frame rendering failed.":diagnostic,index); }
        if(!EncodePngBgra(path.wstring(),plan.width,plan.height,
            reinterpret_cast<const std::uint8_t*>(pixels.data()),
            static_cast<std::size_t>(plan.width)*4u))
        { for(const auto& item:created)std::filesystem::remove(item,error);
          return Failure(AnimationExportStatus::IoError,L"PNG encoding failed.",index); }
        created.push_back(path);
    }
    if(progress) (void)progress(plan.frameCount,plan.frameCount);
    return {AnimationExportStatus::Success,plan.frameCount,{}};
}

AnimationExportResult ExportGif(const AnimationExportRequest& request,
    const AnimationFramePlan& plan, const AnimationFrameRenderer& renderer,
    const AnimationExportProgress& progress)
{
    ComGuard com; if(FAILED(com.hr)&&com.hr!=RPC_E_CHANGED_MODE)
        return Failure(AnimationExportStatus::IoError,L"COM initialization failed.");
    ComPtr<IWICImagingFactory> factory; ComPtr<IWICStream> stream;
    ComPtr<IWICBitmapEncoder> encoder;
    if(FAILED(CoCreateInstance(CLSID_WICImagingFactory,nullptr,CLSCTX_INPROC_SERVER,
        IID_PPV_ARGS(factory.GetAddressOf()))) ||
       FAILED(factory->CreateStream(stream.GetAddressOf())))
        return Failure(AnimationExportStatus::IoError,L"WIC is unavailable.");
    const auto temporary=request.output.wstring()+L".partial";
    DeleteFileW(temporary.c_str());
    if(FAILED(stream->InitializeFromFilename(temporary.c_str(),GENERIC_WRITE)) ||
       FAILED(factory->CreateEncoder(GUID_ContainerFormatGif,nullptr,encoder.GetAddressOf())) ||
       FAILED(encoder->Initialize(stream.Get(),WICBitmapEncoderNoCache)))
        return Failure(AnimationExportStatus::IoError,L"GIF encoder initialization failed.");
    std::vector<std::uint32_t> pixels;
    const USHORT delay=static_cast<USHORT>((std::max)(1,100/plan.fps));
    for(std::size_t index=0;index<plan.frameCount;++index)
    {
        if(progress&&!progress(index,plan.frameCount))
        { encoder.Reset();stream.Reset();DeleteFileW(temporary.c_str());
          return Failure(AnimationExportStatus::Cancelled,L"Export cancelled.",index); }
        std::wstring diagnostic;
        if(!RenderChecked(plan,index,renderer,pixels,diagnostic))
        { encoder.Reset();stream.Reset();DeleteFileW(temporary.c_str());
          return Failure(AnimationExportStatus::RenderFailed,
            diagnostic.empty()?L"Frame rendering failed.":diagnostic,index); }
        ComPtr<IWICBitmap> bitmap; ComPtr<IWICFormatConverter> converter;
        ComPtr<IWICBitmapFrameEncode> frame; ComPtr<IPropertyBag2> properties;
        if(FAILED(factory->CreateBitmapFromMemory(plan.width,plan.height,
            GUID_WICPixelFormat32bppBGRA,plan.width*4,
            static_cast<UINT>(pixels.size()*4),
            reinterpret_cast<BYTE*>(pixels.data()),bitmap.GetAddressOf())) ||
           FAILED(factory->CreateFormatConverter(converter.GetAddressOf())) ||
           FAILED(converter->Initialize(bitmap.Get(),GUID_WICPixelFormat8bppIndexed,
            WICBitmapDitherTypeNone,nullptr,0.0,WICBitmapPaletteTypeMedianCut)) ||
           FAILED(encoder->CreateNewFrame(frame.GetAddressOf(),properties.GetAddressOf())) ||
           FAILED(frame->Initialize(properties.Get())) || FAILED(frame->SetSize(plan.width,plan.height)))
        { encoder.Reset();stream.Reset();DeleteFileW(temporary.c_str());
          return Failure(AnimationExportStatus::EncoderFailed,L"GIF frame setup failed.",index); }
        ComPtr<IWICMetadataQueryWriter> metadata;
        if(SUCCEEDED(frame->GetMetadataQueryWriter(metadata.GetAddressOf())))
        {
            PROPVARIANT value{}; PropVariantInit(&value); value.vt=VT_UI2; value.uiVal=delay;
            (void)metadata->SetMetadataByName(L"/grctlext/Delay",&value);
            value.uiVal=2; (void)metadata->SetMetadataByName(L"/grctlext/Disposal",&value);
            if(index==0 && request.loopGif)
            {
                char application[]="NETSCAPE2.0";
                PROPVARIANT app{};PropVariantInit(&app);app.vt=VT_LPSTR;
                app.pszVal=application;
                (void)metadata->SetMetadataByName(L"/appext/application",&app);
                BYTE loopData[]{3,1,0,0};
                PROPVARIANT data{};PropVariantInit(&data);
                data.vt=VT_VECTOR|VT_UI1;data.caub.cElems=4;
                data.caub.pElems=loopData;
                (void)metadata->SetMetadataByName(L"/appext/data",&data);
            }
        }
        if(FAILED(frame->WriteSource(converter.Get(),nullptr)) || FAILED(frame->Commit()))
        { encoder.Reset();stream.Reset();DeleteFileW(temporary.c_str());
          return Failure(AnimationExportStatus::EncoderFailed,L"GIF frame encoding failed.",index); }
    }
    if(FAILED(encoder->Commit()))
    { encoder.Reset();stream.Reset();DeleteFileW(temporary.c_str());
      return Failure(AnimationExportStatus::EncoderFailed,L"GIF finalization failed."); }
    encoder.Reset(); stream.Reset();
    if(!MoveFileExW(temporary.c_str(),request.output.c_str(),
        MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH))
    { DeleteFileW(temporary.c_str()); return Failure(AnimationExportStatus::IoError,
        L"Unable to replace the GIF output."); }
    if(progress)(void)progress(plan.frameCount,plan.frameCount);
    return {AnimationExportStatus::Success,plan.frameCount,{}};
}

std::wstring Quote(const std::filesystem::path& path)
{ return L"\""+path.wstring()+L"\""; }

AnimationExportResult ExportMp4(const AnimationExportRequest& request,
    const AnimationFramePlan& plan, const AnimationFrameRenderer& renderer,
    const AnimationExportProgress& progress)
{
    if(request.encoderExecutable.empty() ||
       !std::filesystem::is_regular_file(request.encoderExecutable))
        return Failure(AnimationExportStatus::EncoderNotFound,
            L"FFmpeg executable was not found. Configure an explicit path.");
    if((plan.width&1)||(plan.height&1)) return Failure(
        AnimationExportStatus::InvalidRequest,L"H.264 output dimensions must be even.");
    const auto temporary=request.output.wstring()+L".partial.mp4";
    DeleteFileW(temporary.c_str());
    SECURITY_ATTRIBUTES sa{sizeof(sa),nullptr,TRUE}; HANDLE readPipe{},writePipe{};
    if(!CreatePipe(&readPipe,&writePipe,&sa,0))
        return Failure(AnimationExportStatus::IoError,L"Unable to create encoder pipe.");
    SetHandleInformation(writePipe,HANDLE_FLAG_INHERIT,0);
    std::wostringstream command;
    command<<Quote(request.encoderExecutable)<<L" -hide_banner -loglevel error -y"
        <<L" -f rawvideo -pixel_format bgr0 -video_size "<<plan.width<<L"x"<<plan.height
        <<L" -framerate "<<plan.fps<<L" -i pipe:0 -an -c:v libx264 -pix_fmt yuv420p "
        <<Quote(temporary);
    std::wstring mutableCommand=command.str();
    STARTUPINFOW startup{sizeof(startup)}; startup.dwFlags=STARTF_USESTDHANDLES;
    startup.hStdInput=readPipe; startup.hStdOutput=GetStdHandle(STD_OUTPUT_HANDLE);
    startup.hStdError=GetStdHandle(STD_ERROR_HANDLE); PROCESS_INFORMATION process{};
    const BOOL started=CreateProcessW(request.encoderExecutable.c_str(),
        mutableCommand.data(),nullptr,nullptr,TRUE,CREATE_NO_WINDOW,nullptr,nullptr,
        &startup,&process); CloseHandle(readPipe);
    if(!started){CloseHandle(writePipe);return Failure(AnimationExportStatus::EncoderFailed,
        L"Unable to start FFmpeg.");}
    std::vector<std::uint32_t> pixels; AnimationExportResult failure;
    for(std::size_t index=0;index<plan.frameCount;++index)
    {
        if(progress&&!progress(index,plan.frameCount))
        { failure=Failure(AnimationExportStatus::Cancelled,L"Export cancelled.",index); break; }
        std::wstring diagnostic;
        if(!RenderChecked(plan,index,renderer,pixels,diagnostic))
        { failure=Failure(AnimationExportStatus::RenderFailed,
            diagnostic.empty()?L"Frame rendering failed.":diagnostic,index); break; }
        const BYTE* bytes=reinterpret_cast<const BYTE*>(pixels.data());
        std::size_t remaining=pixels.size()*4u;
        while(remaining){DWORD written{}; const DWORD chunk=static_cast<DWORD>((std::min)(
            remaining,static_cast<std::size_t>((std::numeric_limits<DWORD>::max)())));
            if(!WriteFile(writePipe,bytes,chunk,&written,nullptr)||written==0)
            { failure=Failure(AnimationExportStatus::EncoderFailed,
                L"FFmpeg stopped accepting frames.",index); remaining=0; break; }
            bytes+=written;remaining-=written;}
        if(failure.status!=AnimationExportStatus::InvalidRequest)break;
    }
    CloseHandle(writePipe);
    if(failure.status==AnimationExportStatus::Cancelled)TerminateProcess(process.hProcess,1);
    WaitForSingleObject(process.hProcess,INFINITE); DWORD exitCode=1;
    GetExitCodeProcess(process.hProcess,&exitCode); CloseHandle(process.hThread);
    CloseHandle(process.hProcess);
    if(failure.status!=AnimationExportStatus::InvalidRequest)
    {DeleteFileW(temporary.c_str());return failure;}
    if(exitCode!=0){DeleteFileW(temporary.c_str());return Failure(
        AnimationExportStatus::EncoderFailed,L"FFmpeg returned a failure status.");}
    if(!MoveFileExW(temporary.c_str(),request.output.c_str(),
        MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH))
    {DeleteFileW(temporary.c_str());return Failure(AnimationExportStatus::IoError,
        L"Unable to replace the MP4 output.");}
    if(progress)(void)progress(plan.frameCount,plan.frameCount);
    return {AnimationExportStatus::Success,plan.frameCount,{}};
}
}

bool BuildAnimationFramePlan(const AnimationExportRequest& request,
    AnimationFramePlan& plan, std::wstring& diagnostic) noexcept
{
    plan={}; diagnostic.clear();
    if(request.output.empty()||request.width<=0||request.height<=0||
       request.width>8192||request.height>8192||request.fps<1||request.fps>240||
       !std::isfinite(request.durationSeconds)||request.durationSeconds<=0.0||
       request.durationSeconds>3600.0)
    {diagnostic=L"Invalid dimensions, duration, frame rate, or output path.";return false;}
    const double intervals=std::ceil(request.durationSeconds*request.fps);
    if(intervals<1.0||intervals+1.0>kMaximumFrames)
    {diagnostic=L"The requested animation contains too many frames.";return false;}
    plan={request.width,request.height,request.fps,request.durationSeconds,
        static_cast<std::size_t>(intervals)+1u};
    return true;
}

double AnimationFrameTimeSeconds(const AnimationFramePlan& plan,
    std::size_t frameIndex) noexcept
{
    if(plan.frameCount==0||frameIndex>=plan.frameCount)return 0.0;
    if(frameIndex+1u==plan.frameCount)return plan.durationSeconds;
    return (std::min)(static_cast<double>(frameIndex)/plan.fps,
        plan.durationSeconds);
}

std::wstring PngSequenceFrameName(std::size_t frameIndex,
    std::size_t frameCount)
{
    std::size_t digits=1; for(std::size_t n=(std::max)(frameCount,std::size_t{1})-1;n>=10;n/=10)++digits;
    digits=(std::max)(digits,std::size_t{4}); std::wostringstream name;
    name<<L"frame_"<<std::setw(static_cast<int>(digits))<<std::setfill(L'0')
        <<frameIndex<<L".png"; return name.str();
}

AnimationExportResult ExportAnimationFrames(const AnimationExportRequest& request,
    const AnimationFrameRenderer& renderer,const AnimationExportProgress& progress)
{
    AnimationFramePlan plan;std::wstring diagnostic;
    if(!renderer||!BuildAnimationFramePlan(request,plan,diagnostic))
        return Failure(AnimationExportStatus::InvalidRequest,
            diagnostic.empty()?L"A frame renderer is required.":diagnostic);
    switch(request.format){
    case AnimationExportFormat::PngSequence:return ExportPngSequence(request,plan,renderer,progress);
    case AnimationExportFormat::AnimatedGif:return ExportGif(request,plan,renderer,progress);
    case AnimationExportFormat::Mp4H264:return ExportMp4(request,plan,renderer,progress);
    }
    return Failure(AnimationExportStatus::InvalidRequest,L"Unsupported export format.");
}
}
