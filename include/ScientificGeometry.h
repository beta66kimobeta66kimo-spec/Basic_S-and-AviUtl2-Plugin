// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "TypedDataset.h"
#include <array>
#include <cmath>
#include <filesystem>
#include <stop_token>
#include <functional>
#include <span>
#include <memory>
#include <bit>
#include <stdexcept>

namespace Scientific3D::Geometry {
using P=std::array<double,3>;
using Face=std::array<unsigned,3>;
struct Field {
    std::string name,type;
    bool cell=false;
    unsigned components=1;
    std::vector<double> values;
    std::string unit;
};
struct GridError final : std::runtime_error {
    enum Reason { Spacing, Extent, Limit, Direction, Origin };
    Reason reason;
    std::string parameter,actual;
    GridError(Reason why,std::string key,std::string value)
        :std::runtime_error("VTI "+key+"="+value),reason(why),parameter(key),actual(value){}
};
struct ImageGrid {
    std::array<int,6> extent{};
    P origin{},spacing{};
    std::array<size_t,3> size{};
    // Large scalar images: authoritative little-endian voxels. Model.points is a display grid only.
    std::shared_ptr<const std::vector<unsigned char>> packed;
    bool signed16{};
    double minValue{},maxValue{};
    size_t count()const{return size[0]*size[1]*size[2];}
    P position(size_t index)const{
        if(index>=count())throw std::out_of_range("Voxel index");
        P p{};
        for(size_t d=0;d<3;d++){
            p[d]=std::fma(double(extent[2*d])+double(index%size[d]),spacing[d],origin[d]);
            index/=size[d];
        }
        return p;
    }
    double scalar(size_t index)const{
        if(!packed||index>=count())throw std::out_of_range("Voxel index");
        uint16_t x=uint16_t(packed->at(2*index))|(uint16_t(packed->at(2*index+1))<<8);
        return signed16?double(std::bit_cast<int16_t>(x)):double(x);
    }
};
struct Model {
    std::string id,file,format,unit="unknown",coordinates="unknown";
    uint64_t version=1;
    std::vector<P> points,normals;
    std::vector<Face> triangles,normalIndices;
    std::vector<std::vector<unsigned>> lines;
    std::vector<unsigned> sourceCells;
    std::vector<std::string> materials{"Unassigned"};
    std::vector<unsigned> materialIds;
    std::array<std::optional<std::string>,3> axisUnits{};
    std::vector<uint64_t> sourceRows;
    std::vector<uint64_t> excludedRows;
    std::string recipe;
    bool trajectory{};
    std::vector<std::pair<size_t,std::string>> groups;
    std::vector<Field> fields;
    P low{},high{};
    std::optional<ImageGrid> image;
    size_t duplicate{},degenerate{},boundary{},nonmanifold{},components{},badNormals{};
};
struct Plane {P origin{},normal{0,0,1};};
struct Section {
    Plane plane;
    P u{},v{},centroid{};
    std::vector<std::vector<P>> paths;
    size_t closed{},open{};
    bool ambiguous{};
    double area=NAN,perimeter=NAN,diameter=NAN;
    bool valid()const{return area>0;}
};
struct Job {
    std::stop_token token;
    std::function<void(unsigned)> progress;
    void poll(unsigned percent=101)const;
};
Model Load(const std::filesystem::path&,Job={});
void Validate(Model&,Job={});
// Right-handed active XYZ rotations about the pivot. Local axes are model axes.
struct Oblique {
    P pivot{},start{},finish{};
    double offset0{},offset1{};
    bool local=false;
    Plane plane(double fraction) const;
    std::string encode() const;
    static Oblique decode(std::string);
};
Plane ToWorld(Plane,const std::array<P,3>& columns,P translation);
struct Scan {
    P first{},last{};
    double seconds=5;
    bool bounce=false;
    std::optional<Oblique> orientation;
    // Empty means concurrent. A permutation partitions one pass into three equal intervals.
    std::string order;
    Plane slice(double fraction,int axis)const;
    P at(double fraction)const;
    void check(const Model&)const;
};
struct Translation {
    P delta{};
    bool attached=false;
};
Section MovingCut(const Model&, Plane, Translation, double fraction, Job={});
DataModel::TypedDataset ScanSeries(const Model&,const Scan&,size_t frames,Job={},std::optional<Translation> motion={});
Section Cut(const Model&,Plane,Job={},bool preview=false);
Plane Along(const Model&,size_t line,double arc,double& length);
void RequireEnclosingRing(Section&);
enum class Method {Vertices,Unique,Stride,Surface};
DataModel::TypedDataset Sample(const Model&,Method,size_t count,unsigned seed,Job={});
DataModel::TypedDataset SamplePlane(const Model&,Plane,Job={});
DataModel::TypedDataset Profile(const Model&,size_t line,size_t count,Job={});
DataModel::TypedDataset Measure(const Model&,const Section&);
}
