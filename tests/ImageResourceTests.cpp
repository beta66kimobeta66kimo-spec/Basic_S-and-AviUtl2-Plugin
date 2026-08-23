#include "ImagePlacement.h"
#include "ImageResource.h"
#include <windows.h>
#include <cassert>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <cstdio>
#include <cstdlib>

#undef assert
#define assert(condition) do { if (!(condition)) { std::fprintf(stderr, "Assertion failed at line %d: %s\n", __LINE__, #condition); std::_Exit(3); } } while(false)

namespace { bool Near(double a,double b){return std::abs(a-b)<1e-8;} void WriteBmp(const std::filesystem::path& p){
    BITMAPFILEHEADER f{}; BITMAPINFOHEADER i{}; f.bfType=0x4d42; f.bfOffBits=sizeof(f)+sizeof(i); f.bfSize=f.bfOffBits+16;
    i.biSize=sizeof(i); i.biWidth=2; i.biHeight=2; i.biPlanes=1; i.biBitCount=32; i.biCompression=BI_RGB; i.biSizeImage=16;
    const unsigned char px[16]={0,0,255,255,0,255,0,255,255,0,0,255,255,255,255,255};
    std::ofstream o(p,std::ios::binary); o.write((char*)&f,sizeof(f)); o.write((char*)&i,sizeof(i)); o.write((char*)px,16);
}}
int main(){ const ImageRect landscape{0,0,200,100}, portrait{0,0,100,200};
    auto p=CalculateImagePlacement(400,200,landscape,BackgroundImageFitMode::Fit,BackgroundImageAlignment::Center,100); assert(p.valid&&Near(p.destination.Width(),200)&&Near(p.destination.Height(),100));
    p=CalculateImagePlacement(100,200,landscape,BackgroundImageFitMode::Fit,BackgroundImageAlignment::Center,100); assert(p.valid&&Near(p.destination.Width(),50)&&Near(p.destination.left,75));
    p=CalculateImagePlacement(400,200,portrait,BackgroundImageFitMode::Fill,BackgroundImageAlignment::Center,100); assert(p.valid&&Near(p.destination.Width(),100)&&Near(p.destination.Height(),200)&&p.source.Width()<400);
    p=CalculateImagePlacement(100,400,landscape,BackgroundImageFitMode::Fill,BackgroundImageAlignment::Center,100); assert(p.valid&&p.source.Height()<400);
    p=CalculateImagePlacement(10,20,landscape,BackgroundImageFitMode::Stretch,BackgroundImageAlignment::Center,100); assert(p.valid&&Near(p.destination.Width(),200)&&Near(p.destination.Height(),100));
    p=CalculateImagePlacement(300,200,landscape,BackgroundImageFitMode::Original,BackgroundImageAlignment::Center,100); assert(p.valid&&Near(p.destination.Width(),200)&&Near(p.source.Width(),200));
    assert(!CalculateImagePlacement(0,2,landscape,BackgroundImageFitMode::Fit,BackgroundImageAlignment::Center,100).valid);
    assert(!CalculateImagePlacement(2,2,{0,0,0,1},BackgroundImageFitMode::Fit,BackgroundImageAlignment::Center,100).valid);
    assert(!IsValidBackgroundImageScale(0)&&IsValidBackgroundImageScale(100)&&!IsValidBackgroundImageOpacity(101));
    assert(Near(ComposeBackgroundImageAlpha(50,.5),.25));
    const auto temp=std::filesystem::temp_directory_path(); const auto a=temp/L"BasicS_ImageResource_A.bmp"; const auto b=temp/L"BasicS_ImageResource_B.bmp"; WriteBmp(a); WriteBmp(b);
    const BackgroundImageRequestState defaults{};
    assert(!ShouldRequestBackgroundImageResource(defaults));
    assert(!ShouldDrawBackgroundImage(defaults, nullptr));

    // Disabled states are strict no-ops regardless of whether their retained
    // path is valid or invalid. The cache count proves no request was made.
    ImageResourceCache cache;
    const BackgroundImageRequestState disabledValid{false,a.wstring(),100};
    const BackgroundImageRequestState disabledInvalid{false,L"::invalid::",100};
    assert(!ShouldRequestBackgroundImageResource(disabledValid));
    assert(!ShouldRequestBackgroundImageResource(disabledInvalid));
    assert(cache.DecodeCount()==0);
    assert(!ShouldRequestBackgroundImageResource({true,L"",100}));

    const auto missingPath=(temp/L"BasicS_missing_image.png").wstring();
    const BackgroundImageRequestState enabledMissing{true,missingPath,100};
    assert(ShouldRequestBackgroundImageResource(enabledMissing));
    auto missing=cache.Resolve(missingPath);
    assert(!missing->IsValid()&&missing->error==ImageResourceError::FileUnavailable);

    const BackgroundImageRequestState enabledValid{true,a.wstring(),100};
    assert(ShouldRequestBackgroundImageResource(enabledValid));
    auto r1=cache.Resolve(a.wstring()); auto r2=cache.Resolve(a.wstring()); assert(r1->IsValid()&&r1->width==2&&r1==r2&&cache.DecodeCount()==2);
    assert(ShouldDrawBackgroundImage(enabledValid,r1.get()));
    auto r3=cache.Resolve(b.wstring()); assert(r3->IsValid()&&r3!=r1&&cache.DecodeCount()==3);
    auto invalid=cache.Resolve(L"::invalid::"); assert(!invalid->IsValid());
    // Cache construction/destruction and repeated load/destroy lifecycles are
    // independent and do not leak request state between object lifetimes.
    for(int iteration=0;iteration<3;++iteration){ ImageResourceCache lifecycle;
        assert(lifecycle.DecodeCount()==0); auto loaded=lifecycle.Resolve(a.wstring());
        assert(loaded->IsValid()&&lifecycle.DecodeCount()==1); }
    std::filesystem::remove(a); std::filesystem::remove(b); return 0; }
