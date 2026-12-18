#pragma once

#include <algorithm>
#include <cmath>
#include <chrono>

namespace Standalone::UIMotion
{
// Monotonic, sub-millisecond sampling; timer cadence is only a wake-up request.
[[nodiscard]] inline double NowMilliseconds() noexcept {
    return std::chrono::duration<double,std::milli>(
        std::chrono::steady_clock::now().time_since_epoch()).count();
}

enum class Preference { Normal, Reduced, Disabled };
enum class Kind { Spatial, Feedback };
enum class Easing { Linear, EaseOut, EaseInOut };

namespace Duration
{
inline constexpr double Feedback = 140.0;
inline constexpr double Selection = 200.0;
inline constexpr double Section = 260.0;
inline constexpr double Panel = 300.0;
inline constexpr double Layout = 340.0;
}

struct Preset
{
    double durationMilliseconds{};
    Easing easing{Easing::Linear};
};

inline constexpr Preset FeedbackPreset{Duration::Feedback,Easing::EaseOut};
inline constexpr Preset SelectionPreset{Duration::Selection,Easing::EaseInOut};
inline constexpr Preset SectionPreset{Duration::Section,Easing::EaseInOut};
inline constexpr Preset PanelPreset{Duration::Panel,Easing::EaseInOut};
inline constexpr Preset LayoutPreset{Duration::Layout,Easing::EaseInOut};

[[nodiscard]] inline double Evaluate(Easing easing,double t) noexcept
{
    t=std::clamp(t,0.0,1.0);
    switch(easing)
    {
    case Easing::EaseOut:return 1.0-(1.0-t)*(1.0-t)*(1.0-t);
    case Easing::EaseInOut:return t<0.5?4.0*t*t*t:1.0-std::pow(-2.0*t+2.0,3.0)/2.0;
    default:return t;
    }
}

class Value
{
public:
    void Start(double from,double to,double nowMilliseconds,
        double durationMilliseconds,Easing easing,Preference preference,
        Kind kind=Kind::Spatial) noexcept
    {
        from_=from;value_=from;target_=to;start_=nowMilliseconds;
        lastSample_=nowMilliseconds;easing_=easing;
        duration_=preference==Preference::Disabled ||
            (preference==Preference::Reduced && kind==Kind::Spatial)?0.0:
            preference==Preference::Reduced?(std::min)(80.0,(std::max)(0.0,durationMilliseconds)):
            (std::max)(0.0,durationMilliseconds);
        active_=duration_>0.0&&from_!=target_;
        if(!active_)value_=target_;
    }
    void Retarget(double target,double nowMilliseconds,double durationMilliseconds,
        Easing easing,Preference preference,Kind kind=Kind::Spatial) noexcept
    {
        const double current=Sample(nowMilliseconds);
        Start(current,target,nowMilliseconds,durationMilliseconds,easing,preference,kind);
    }
    [[nodiscard]] double Sample(double nowMilliseconds) noexcept
    {
        if(!active_)return value_;
        // Motion is elapsed-time authoritative and must never move backwards
        // if a platform clock/sample is observed out of order while an input
        // retarget and a queued presentation callback cross.
        nowMilliseconds=(std::max)(nowMilliseconds,lastSample_);
        lastSample_=nowMilliseconds;
        const double progress=(nowMilliseconds-start_)/duration_;
        if(progress>=1.0){value_=target_;active_=false;return value_;}
        value_=from_+(target_-from_)*Evaluate(easing_,progress);return value_;
    }
    void Cancel(bool complete=false) noexcept
    {if(complete)value_=target_;active_=false;}
    [[nodiscard]] bool Active() const noexcept{return active_;}
    [[nodiscard]] double Current() const noexcept{return value_;}
    [[nodiscard]] double Target() const noexcept{return target_;}
private:
    double from_=0.0,value_=0.0,target_=0.0,start_=0.0,duration_=0.0,lastSample_=0.0;
    Easing easing_=Easing::Linear;bool active_=false;
};
}
