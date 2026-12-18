using UiClock=std::chrono::steady_clock;
struct UiCost { int n{}; double ms{}; };
struct UiCounters {
    UiCost layout,controls,paint,projection,geometry;
    int invalidations{},timers{},erase{},hits{},draws{};
};
static UiCounters uiCounters;
struct UiSample {
    UiCost& cost;
    UiClock::time_point t=UiClock::now();
    ~UiSample(){cost.n++;cost.ms+=std::chrono::duration<double,std::milli>(UiClock::now()-t).count();}
};
#define UI_SAMPLE(field) UiSample sample##field{uiCounters.field}
static BOOL ProbeInvalidate(HWND w,const RECT* r,BOOL erase)
{
    ++uiCounters.invalidations;
    return InvalidateRect(w,r,erase);
}
#define InvalidateRect ProbeInvalidate
