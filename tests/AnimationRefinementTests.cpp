#include "Animation/AnimationRefinement.h"
#include "Application/AnimationFrameExport.h"
#include "Standalone/StandaloneParametricControls.h"
#include "Rendering/RgbaSurface.h"

#include <cassert>
#include <filesystem>
#include <set>

int main()
{
    using namespace Animation;
    assert(NormalizeAngleDegrees(-90.0) == 270.0);
    assert(NormalizeAngleDegrees(450.0) == 90.0);
    const Standalone::ParametricControls::NumericSpecification numeric{
        0.0, 1.0, 0.25, 0.5, 2};
    assert(Standalone::ParametricControls::NormalizeNumericValue(1.5,numeric,false)==1.0);
    assert(Standalone::ParametricControls::NormalizeNumericValue(.62,numeric,true)==.5);
    assert(Standalone::ParametricControls::NormalizeAngleForEditor(-1.0,0.0)==359.0);
    assert(Standalone::ParametricControls::NormalizeAngleForEditor(22.0,15.0)==15.0);
    assert(Standalone::ParametricControls::NormalizeAngleForEditor(68.0,45.0)==90.0);
    assert(CalculateStaggeredProgress(0.0f,0,4,.6f)==0.0f);
    assert(CalculateStaggeredProgress(1.0f,3,4,.6f)==1.0f);
    assert(CalculateStaggeredProgress(.2f,0,4,.6f) >
        CalculateStaggeredProgress(.2f,1,4,.6f));
    assert(CalculateStaggeredProgress(.2f,3,4,.6f,StaggerOrder::Reverse) >
        CalculateStaggeredProgress(.2f,2,4,.6f,StaggerOrder::Reverse));

    std::vector<std::uint32_t> pixels(9,0x00ffffffu);
    assert(ApplyDirectionalReveal(pixels,3,3,0.0,37.0,0x00112233u));
    assert(std::set(pixels.begin(),pixels.end())==std::set<std::uint32_t>{0x00112233u});
    std::fill(pixels.begin(),pixels.end(),0x00ffffffu);
    assert(ApplyDirectionalReveal(pixels,3,3,1.0,123.0,0));
    assert(std::set(pixels.begin(),pixels.end())==std::set<std::uint32_t>{0x00ffffffu});
    const std::vector<std::uint32_t> original(15,0x00abcdefu);
    auto first=original,second=original;
    assert(ApplyDirectionalReveal(first,5,3,.5,45,0));
    assert(ApplyDirectionalReveal(second,5,3,.5,405,0));
    assert(first==second);
    Rendering::RgbaSurface rgba;
    assert(rgba.Resize(3,3));
    rgba.Clear({255,0,0,128});
    assert(ApplyDirectionalReveal(rgba,0.0,45.0));
    assert(rgba.Pixel(1,1).alpha==0);
    rgba.Clear({255,0,0,128});
    assert(ApplyDirectionalReveal(rgba,1.0,45.0));
    assert(rgba.Pixel(1,1).alpha==128);
    const std::vector<std::uint32_t> staticPixels(25,0x00112233u);
    auto fullPixels=staticPixels;
    for(std::size_t index=5;index<20;++index)fullPixels[index]=0x00ff0000u;
    std::vector<std::uint32_t> composed(25);
    assert(ComposeDirectionalDataReveal(staticPixels,fullPixels,composed,
        5,5,0.0,37.0));
    assert(composed==staticPixels);
    assert(ComposeDirectionalDataReveal(staticPixels,fullPixels,composed,
        5,5,1.0,37.0));
    assert(composed==fullPixels);
    assert(ComposeDirectionalDataReveal(staticPixels,fullPixels,composed,
        5,5,0.5,37.0));
    assert(std::count(composed.begin(),composed.end(),0x00112233u)>0);
    assert(std::count(composed.begin(),composed.end(),0x00ff0000u)>0);

    const StableMorphPoint from[]{{"row.a",0,1},{"row.b",2,3}};
    const StableMorphPoint to[]{{"row.b",6,7},{"row.a",4,5}};
    std::vector<StableMorphPoint> morph;
    assert(InterpolateStableMorph(ChartType::Line,from,to,.5,morph)==
        MorphCompatibility::Compatible);
    assert(morph.size()==2 && morph[0].identity=="row.a" && morph[0].x==2.0);
    assert(InterpolateStableMorph(ChartType::Heatmap,from,to,.5,morph)==
        MorphCompatibility::UnsupportedChart);

    const auto matrix=BuildAnimationCompatibilityMatrix();
    assert(matrix.size()==kSupportedChartTypes.size());
    assert(matrix[static_cast<int>(ChartType::Bar)].supportsStagger);
    assert(!matrix[static_cast<int>(ChartType::ErrorBar)].supportsMorph);

    Application::AnimationExportRequest request;
    request.output=L"unused";request.width=4;request.height=2;request.fps=2;
    request.durationSeconds=1.0;
    Application::AnimationFramePlan plan;std::wstring diagnostic;
    assert(Application::BuildAnimationFramePlan(request,plan,diagnostic));
    assert(plan.frameCount==3);
    assert(Application::AnimationFrameTimeSeconds(plan,0)==0.0);
    assert(Application::AnimationFrameTimeSeconds(plan,2)==1.0);
    assert(Application::PngSequenceFrameName(3,120)==L"frame_0003.png");
    assert(Application::PreviewWakeIntervalMilliseconds(
        Application::PreviewFrameRate::Fps30)==34);
    assert(Application::PreviewWakeIntervalMilliseconds(
        Application::PreviewFrameRate::Fps60)==17);
    assert(Application::PreviewWakeIntervalMilliseconds(
        Application::PreviewFrameRate::Fps120)==9);
    assert(Application::PreviewWakeIntervalMilliseconds(
        Application::PreviewFrameRate::Auto)==8);
    assert(Application::ExportFrameRateValue(
        Application::PreviewFrameRate::Auto)==60);
    request.format=Application::AnimationExportFormat::Mp4H264;
    const auto missing=Application::ExportAnimationFrames(request,
        [](std::size_t,double,double,std::vector<std::uint32_t>& pixels,
            std::wstring&){pixels.assign(8,0);return true;});
    assert(missing.status==Application::AnimationExportStatus::EncoderNotFound);

    const auto directory=std::filesystem::temp_directory_path()/
        "BasicS_PR108_AnimationExport";
    std::error_code error;std::filesystem::remove_all(directory,error);
    request.format=Application::AnimationExportFormat::PngSequence;
    request.output=directory;
    const auto render=[](std::size_t index,double,double,
        std::vector<std::uint32_t>& pixels,std::wstring&)
    {pixels.assign(8,index==0?0x00ff0000u:0x0000ff00u);return true;};
    const auto sequence=Application::ExportAnimationFrames(request,render);
    assert(sequence.Succeeded()&&sequence.framesWritten==3);
    assert(std::filesystem::exists(directory/L"frame_0000.png")&&
        std::filesystem::exists(directory/L"frame_0002.png"));
    request.format=Application::AnimationExportFormat::AnimatedGif;
    request.output=directory/L"animation.gif";
    const auto gif=Application::ExportAnimationFrames(request,render);
    assert(gif.Succeeded()&&gif.framesWritten==3&&
        std::filesystem::file_size(request.output)>0);
    const auto cancelledDirectory=directory/L"cancelled";
    request.format=Application::AnimationExportFormat::PngSequence;
    request.output=cancelledDirectory;
    const auto cancelled=Application::ExportAnimationFrames(request,render,
        [](std::size_t completed,std::size_t){return completed<1;});
    assert(cancelled.status==Application::AnimationExportStatus::Cancelled);
    assert(!std::filesystem::exists(cancelledDirectory/L"frame_0000.png"));
    std::filesystem::remove_all(directory,error);
}
