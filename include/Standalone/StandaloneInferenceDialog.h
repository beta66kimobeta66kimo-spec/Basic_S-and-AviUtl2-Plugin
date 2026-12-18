#pragma once

#include "Application/EditorApplicationServices.h"

#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#include <algorithm>
#include <cmath>
#include <array>
#include <iomanip>
#include <sstream>
#include <string>

#include "Workflow/WorkflowControlLayout.h"

namespace StandaloneInferenceUI
{
enum class Method : int { Normal, StudentT, ChiSquare, FisherF,
    OneMeanInterval, WelchInterval, PairedInterval, WilsonInterval,
    OneSampleTest, WelchTest, PairedTest, PooledTest, Descriptive, Pearson,
    Spearman, LinearRegression, ChiGoodness, ChiIndependence };

enum class Field : std::size_t { Method, Dataset, Source, First, Second,
    Predictors, Alternative, Level, Value, Operation, ParameterA, ParameterB,
    Count };

enum class ControlKind { ComboBox, NumericEdit, ListBox };

struct Rect
{
    int x=0,y=0,width=0,height=0;
    [[nodiscard]] constexpr int Right() const noexcept { return x+width; }
    [[nodiscard]] constexpr int Bottom() const noexcept { return y+height; }
};

struct FieldGeometry
{
    Rect label;
    Rect logicalControl;
    Rect windowControl;
    bool visible=false;
};

struct WorkspaceLayout
{
    std::array<FieldGeometry,static_cast<std::size_t>(Field::Count)> fields{};
    Rect run,report,status,copy,exportCsv,close;
    bool wide=false;
};

[[nodiscard]] inline constexpr bool IsProbability(Method method) noexcept
{ return method<=Method::FisherF; }

[[nodiscard]] inline constexpr bool NeedsSecond(Method method) noexcept
{
    return method==Method::WelchInterval||method==Method::PairedInterval||
        method==Method::WelchTest||method==Method::PairedTest||
        method==Method::PooledTest||method==Method::Pearson||
        method==Method::Spearman||method==Method::ChiIndependence;
}

[[nodiscard]] inline constexpr bool IsTest(Method method) noexcept
{
    return method==Method::OneSampleTest||method==Method::WelchTest||
        method==Method::PairedTest||method==Method::PooledTest;
}

[[nodiscard]] inline constexpr std::array<bool,
    static_cast<std::size_t>(Field::Count)> VisibleFields(Method method) noexcept
{
    std::array<bool,static_cast<std::size_t>(Field::Count)> visible{};
    visible[static_cast<std::size_t>(Field::Method)]=true;
    visible[static_cast<std::size_t>(Field::Dataset)]=true;
    visible[static_cast<std::size_t>(Field::Source)]=true;
    const bool probability=IsProbability(method);
    visible[static_cast<std::size_t>(Field::First)]=!probability;
    visible[static_cast<std::size_t>(Field::Second)]=NeedsSecond(method);
    visible[static_cast<std::size_t>(Field::Predictors)]=
        method==Method::LinearRegression;
    visible[static_cast<std::size_t>(Field::Alternative)]=IsTest(method);
    visible[static_cast<std::size_t>(Field::Level)]=!probability;
    visible[static_cast<std::size_t>(Field::Value)]=probability||IsTest(method);
    visible[static_cast<std::size_t>(Field::Operation)]=probability;
    visible[static_cast<std::size_t>(Field::ParameterA)]=probability||
        method==Method::ChiGoodness;
    visible[static_cast<std::size_t>(Field::ParameterB)]=
        method==Method::Normal||method==Method::FisherF;
    return visible;
}

[[nodiscard]] inline WorkspaceLayout CalculateWorkspaceLayout(int width,
    int height,int scalePercent,Method method) noexcept
{
    const auto scaled=[scalePercent](int value) noexcept
        {return value*scalePercent/100;};
    const int margin=scaled(16),gap=scaled(8),row=scaled(26),label=scaled(145);
    const int footer=scaled(48);
    WorkspaceLayout result;
    result.wide=width>=scaled(820);
    const int panelWidth=result.wide?(std::min)(scaled(430),width*45/100):
        (std::max)(0,width-margin*2);
    const int controlWidth=(std::max)(0,panelWidth-label);
    const auto visibility=VisibleFields(method);
    constexpr std::array kinds{
        ControlKind::ComboBox,ControlKind::ComboBox,ControlKind::ComboBox,
        ControlKind::ComboBox,ControlKind::ComboBox,ControlKind::ListBox,
        ControlKind::ComboBox,ControlKind::NumericEdit,ControlKind::NumericEdit,
        ControlKind::ComboBox,ControlKind::NumericEdit,ControlKind::NumericEdit};
    int y=margin;
    for(std::size_t index=0;index<result.fields.size();++index)
    {
        auto& field=result.fields[index];field.visible=visibility[index];
        if(!field.visible)continue;
        const int logicalHeight=kinds[index]==ControlKind::ListBox?scaled(86):row;
        const int windowHeight=kinds[index]==ControlKind::ComboBox?
            Workflow::CalculateComboBoxWindowHeight(row,scaled(22),8):
            logicalHeight;
        field.label={margin,y,(std::max)(0,label-gap),row};
        field.logicalControl={margin+label,y,controlWidth,logicalHeight};
        field.windowControl={margin+label,y,controlWidth,windowHeight};
        y+=logicalHeight+gap;
    }
    result.run={margin,y,scaled(120),row};y+=row+gap;
    const int reportX=result.wide?margin+panelWidth+gap:margin;
    const int reportTop=result.wide?margin:y;
    const int reportBottom=(std::max)(reportTop,height-footer);
    result.report={reportX,reportTop,(std::max)(0,width-reportX-margin),
        reportBottom-reportTop};
    result.status={margin,(std::max)(0,height-footer),panelWidth,scaled(36)};
    result.copy={width-margin-scaled(320),height-margin-row,scaled(100),row};
    result.exportCsv={width-margin-scaled(212),height-margin-row,scaled(100),row};
    result.close={width-margin-scaled(100),height-margin-row,scaled(100),row};
    return result;
}

[[nodiscard]] inline std::wstring FormatNumber(double value,
    bool probability = false)
{
    if (!std::isfinite(value)) return L"Unavailable";
    std::wostringstream output;
    if (probability && value > 0.0 && value < 0.0001)
        output << std::scientific << std::setprecision(3) << value;
    else
        output << std::setprecision(10) << value;
    return output.str();
}
}

// Runs a read-only inferential analysis session against the current Dataset
// candidate. The dialog never commits EditorState, Dataset state, or history;
// its report is a derived consumer of the candidate selected by the caller.
void ShowStandaloneInferenceDialog(HWND owner,
    const Application::EditorStateSession& session);
