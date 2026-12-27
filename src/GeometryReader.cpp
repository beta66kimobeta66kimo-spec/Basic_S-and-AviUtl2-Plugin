// SPDX-License-Identifier: GPL-3.0-only
#include "ScientificGeometry.h"
#include <fstream>
#include <sstream>
#include <charconv>
#include <map>
#include <algorithm>
#include <cstring>
#include "VtkBlock.h"
namespace Scientific3D::Geometry {
namespace {
using S=std::string_view;
using vtk::check;
template<class T>T raw(const void* p){T v;std::memcpy(&v,p,sizeof v);return v;}
template<class T>T num(S s){
 T v{};auto r=std::from_chars(s.data(),s.data()+s.size(),v);
 if(r.ec!=std::errc{}||r.ptr!=s.data()+s.size())throw std::invalid_argument("invalid number");return v;
}
S attr(S tag,std::string name,S fallback=""){
 tag=tag.substr(0,tag.find('>'));name+="=\"";
 auto i=tag.find(name);if(i==S::npos)return fallback;
 tag.remove_prefix(i+name.size());auto end=tag.find('"');check(end!=S::npos);return tag.substr(0,end);
}
S element(S text,std::string name){
 auto i=text.find("<"+name);if(i==S::npos)return {};
 auto j=text.find("</"+name+">",i);check(j!=S::npos);return text.substr(i,j-i);
}
template<typename T,size_t N>
std::array<T,N> tupleValues(S text){
 std::istringstream in{std::string(text)};in.imbue(std::locale::classic());
 std::array<T,N> out{};
 for(auto& x:out)check(bool(in>>x)&&std::isfinite(double(x)));
 in>>std::ws;check(in.eof());return out;
}
void vtkXml(Model& m,S text,Job job){
 check(text.find("<!")==S::npos);
 const bool image=m.format=="vti";
 auto file=element(text,"VTKFile"),piece=element(file,"Piece");
 check(!piece.empty()&&file.find("<Piece",file.find("<Piece")+1)==S::npos&&attr(file,"type")== (image?"ImageData":"PolyData")&&
 attr(file,"byte_order")=="LittleEndian"&&attr(file,"header_type","UInt32")=="UInt32"&&
 attr(piece,"NumberOfVerts","0")=="0"&&attr(piece,"NumberOfStrips","0")=="0");
 size_t points=0;
 if(image){
  auto grid=element(file,"ImageData");
  if(grid.empty()||grid.find("<Piece")==S::npos||piece.find("<PointData")==S::npos)
   throw std::invalid_argument("VTI requires one full ImageData piece with PointData");
  ImageGrid im;
  auto read=[&]<class T,size_t N>(std::array<T,N>& dst,S tag,const char* key,GridError::Reason why){
   auto raw=attr(tag,key);
   try{dst=tupleValues<T,N>(raw);}
   catch(const std::invalid_argument&){throw GridError(why,key,std::string(raw.substr(0,100)));}
  };
  read(im.extent,grid,"WholeExtent",GridError::Extent);
  read(im.origin,grid,"Origin",GridError::Origin);
  read(im.spacing,grid,"Spacing",GridError::Spacing);
  auto local=im.extent;
  read(local,piece," Extent",GridError::Extent);
  if(im.extent!=local)throw GridError(GridError::Extent,"Piece.Extent","partial");
  std::array<double,9> identity{1,0,0,0,1,0,0,0,1},direction=identity;
  if(grid.substr(0,grid.find('>')).find("Direction=")!=S::npos)
   read(direction,grid,"Direction",GridError::Direction);
  if(direction!=identity)throw GridError(GridError::Direction,"Direction","non-identity");
  points=1;
  for(size_t d=0;d<3;d++){
   auto n=int64_t(im.extent[2*d+1])-im.extent[2*d]+1;
   std::string axis(1,"XYZ"[d]);
   if(n<1)throw GridError(GridError::Extent,"Extent."+axis,std::to_string(n));
   if(im.spacing[d]<=0)throw GridError(GridError::Spacing,"Spacing."+axis,std::to_string(im.spacing[d]));
   if(size_t(n)>(64u*1024*1024)/points)throw GridError(GridError::Limit,"Points",std::to_string(points*n));
   im.size[d]=size_t(n);points*=size_t(n);
  }
  m.image=im;m.coordinates="ImageData XYZ";
  if(points>1000000){
   // Keep full resolution in a bounded typed array. Never expand N triples or N doubles.
   for(size_t d=0;d<3;++d){
    if(im.size[d]>4096||points/im.size[d]>4194304)throw GridError(GridError::Limit,"Image axis or plane",std::to_string(im.size[d]));
    double prev=0;
    for(size_t j=0;j<im.size[d];++j){
     double value=std::fma(double(im.extent[2*d])+double(j),im.spacing[d],im.origin[d]);
     if(!std::isfinite(value)||std::abs(value)>1e50||(j&&value<=prev))throw std::invalid_argument("VTI coordinate precision");
     prev=value;
    }
   }
   auto group=element(piece,"PointData");
   check(group.find("<DataArray")!=S::npos);
   auto tag=group.substr(group.find("<DataArray"));
   auto type=attr(tag,"type");
   if((type!="Int16"&&type!="UInt16")||attr(tag,"NumberOfComponents","1")!="1"||
      attr(tag,"format")!="appended"||attr(file,"compressor")!="vtkZLibDataCompressor"||
      tag.find("<DataArray",1)!=S::npos||piece.find("<DataArray")!=size_t(tag.data()-piece.data())||
      piece.find("<DataArray",piece.find("<DataArray")+1)!=S::npos||attr(tag,"Name").empty())
    throw GridError(GridError::Limit,"Large VTI: one appended zlib Int16/UInt16 scalar",std::to_string(points));
   auto data=element(file,"AppendedData");
   check(attr(data,"encoding")=="base64"&&data.find('_')!=S::npos&&num<size_t>(attr(tag,"offset"))==0);
   data.remove_prefix(data.find('_')+1);
   auto bytes=vtk::block(data,2*points,job);
   auto& g=*m.image;
   g.packed=std::make_shared<const vtk::Bytes>(std::move(bytes));g.signed16=type=="Int16";
   g.minValue=g.maxValue=g.scalar(0);
   for(size_t i=0;i<points;++i){
    if(!(i%65536))job.poll(unsigned(50+20*i/points));
    double x=g.scalar(i);g.minValue=std::min(g.minValue,x);g.maxValue=std::max(g.maxValue,x);
   }
   Field f{std::string(attr(tag,"Name")),std::string(type),false,1};
   f.unit=std::string(attr(tag," Unit",attr(tag," Units")));
   size_t stride=1;
   auto cells=[&](size_t d){return (im.size[d]-1+stride-1)/stride+1;};
   while(cells(0)*cells(1)*cells(2)>160000)++stride;
   for(size_t z=0;z<cells(2);++z){
    job.poll();
    for(size_t y=0;y<cells(1);++y)for(size_t x=0;x<cells(0);++x){
     size_t j=std::min(x*stride,im.size[0]-1)+im.size[0]*(std::min(y*stride,im.size[1]-1)+im.size[1]*std::min(z*stride,im.size[2]-1));
     m.points.push_back(g.position(j));f.values.push_back(g.scalar(j));m.sourceRows.push_back(j+1);
    }
   }
   m.recipe="image-grid/v1;voxels="+std::to_string(points)+";display-stride="+std::to_string(stride);
   m.fields.push_back(std::move(f));return;
  }
  m.points.reserve(points);
  for(size_t i=0;i<points;++i){
   if(i%4096==0)job.poll();
   P p{};size_t j=i;
   for(size_t d=0;d<3;d++){
    p[d]=std::fma(double(im.extent[2*d])+double(j%im.size[d]),im.spacing[d],im.origin[d]);
    j/=im.size[d];check(std::isfinite(p[d]));
    if(i&&i%(d==0?1:d==1?im.size[0]:im.size[0]*im.size[1])==0&&
       p[d]==m.points.back()[d]&&im.size[d]>1)throw std::invalid_argument("VTI coordinate precision");
   }
   m.points.push_back(p);
  }
 }else points=num<size_t>(attr(piece,"NumberOfPoints"));
 size_t faces=num<size_t>(attr(piece,"NumberOfPolys","0")),lines=num<size_t>(attr(piece,"NumberOfLines","0"));
 check(points&&points<=1000000&&faces<=2000000&&lines<=100000);
 auto data=element(file,"AppendedData");
 if(!data.empty()){check(attr(data,"encoding")=="base64"&&data.find('_')!=S::npos);data.remove_prefix(data.find('_')+1);}
 size_t budget=24000000;
 auto read=[&](S tag,size_t count,bool field=false){
  check(count<=budget);budget-=count;
  auto type=attr(tag,"type");
  bool small=image&&(type=="Int8"||type=="UInt8"||type=="UInt16"||type=="Int16");
  check(small||type=="Float32"||type=="Float64"||type=="Int32"||type=="UInt32");
  std::vector<double> v;v.reserve(count);job.poll();
  if(attr(tag,"format")=="ascii"){
   auto end=tag.find("</DataArray>");check(end!=S::npos);auto begin=tag.find('>')+1;
   std::istringstream input{std::string(tag.substr(begin,end-begin))};input.imbue(std::locale::classic());
   std::string token;
   for(size_t i=0;i<count;i++){
    if(!(i%4096))job.poll();
    check(bool(input>>token));
    S s(token);if(s.starts_with('+')){s.remove_prefix(1);check(!s.starts_with('-'));}
    double x=num<double>(s);
    if(small){
     int bits=type.ends_with("8")?8:16;
     int lo=type.starts_with("U")?0:-(1<<(bits-1));
     check(x==std::trunc(x)&&x>=lo&&x<lo+(1<<bits));
    }
    if(type=="Int32")check(std::trunc(x)==x&&x>=INT32_MIN&&x<=INT32_MAX);
    if(type=="UInt32")check(std::trunc(x)==x&&x>=0&&x<=UINT32_MAX);
    if(type=="Float32"&&std::isfinite(x)){check(std::abs(x)<=std::numeric_limits<float>::max());x=float(x);}
    v.push_back(x);
   }
   input>>std::ws;check(input.eof());
  }else{
   bool inlineBinary=image&&attr(tag,"format")=="binary";
   check(inlineBinary||attr(tag,"format")=="appended");
   size_t width=small?(type.ends_with("8")?1:2):type=="Float64"?8:4;
   std::string encoded;
   S payload;
   if(inlineBinary){
    auto end=tag.find("</DataArray>"),start=tag.find('>');
    check(end!=S::npos&&start<end);
    for(char c:tag.substr(start+1,end-start-1))if(c!=' '&&c!='\n'&&c!='\t'&&c!='\r')encoded+=c;
    payload=encoded;
   }else payload=data.substr(num<size_t>(attr(tag,"offset")));
   vtk::Bytes bytes;
   if(image&&attr(file,"compressor").empty()){
    auto length=4+count*width;
    if(inlineBinary)check(payload.size()==4*((length+2)/3));
    bytes=vtk::decode(payload,length);
    check(raw<uint32_t>(bytes.data())==length-4);
    bytes.erase(bytes.begin(),bytes.begin()+4);
   }else{
    check(attr(file,"compressor")=="vtkZLibDataCompressor");
    bytes=vtk::block(payload,count*width,job);
   }
   for(size_t i=0;i<count;i++){
    auto p=bytes.data()+i*width;
    if(small){v.push_back(type=="UInt8"?int(raw<uint8_t>(p)):type=="Int8"?int(raw<int8_t>(p)):type=="UInt16"?int(raw<uint16_t>(p)):int(raw<int16_t>(p)));continue;}
    v.push_back(width==8?raw<double>(p):type=="Float32"?double(raw<float>(p)):type=="Int32"?double(raw<int32_t>(p)):double(raw<uint32_t>(p)));
   }
  }
  // Non-finite geometry or connectivity cannot define a position.
  // Keep floating field NaN as undefined, never silently turn it into zero.
  for(double x:v)check(std::isfinite(x)||(field&&std::isnan(x)&&(type=="Float32"||type=="Float64")));
  return v;
 };
 if(!image){
 auto xyz=element(piece,"Points");check(xyz.find("<DataArray")!=S::npos);xyz.remove_prefix(xyz.find("<DataArray"));
 check(attr(xyz,"NumberOfComponents")=="3");auto values=read(xyz,3*points);
 for(size_t i=0;i<values.size();i+=3)m.points.push_back({values[i],values[i+1],values[i+2]});
 for(bool line:{true,false}){
  auto n=line?lines:faces;if(!n)continue;
  auto list=element(piece,line?"Lines":"Polys");
  check(list.find("<DataArray")!=S::npos);
  auto a=list.substr(list.find("<DataArray"));check(a.find("<DataArray",1)!=S::npos);
  auto b=a.substr(a.find("<DataArray",1));
  if(attr(a,"Name")=="offsets")std::swap(a,b);
  check(attr(a,"Name")=="connectivity"&&attr(b,"Name")=="offsets");
  auto ends=read(b,n);size_t start=0;
  for(double x:ends){check(x<=6000000&&x==std::floor(x)&&(line?x>=start+2:x==start+3));start=size_t(x);}
  auto indices=read(a,start);start=0;
  for(double end:ends){
   Face f{};if(line)m.lines.emplace_back();
   for(size_t j=0;start<size_t(end);j++,start++){
    double x=indices[start];check(x>=0&&x<points&&x==std::floor(x));
    if(line)m.lines.back().push_back(unsigned(x));else f[j]=unsigned(x);
   }
   if(!line)m.triangles.push_back(f);
  }
 }
 }
 for(bool cell:{true,false}){
  S name=cell?"CellData":"PointData";
  auto offset=piece.find(cell?"<CellData":"<PointData");
  if(image&&offset!=S::npos){
   auto tag=piece.substr(offset,piece.find('>',offset)-offset);
   if(tag.ends_with("/"))continue;
   if(cell&&element(piece,"CellData").find("<DataArray")!=S::npos)
    throw std::invalid_argument("VTI CellData unsupported. Export point samples.");
  }
  auto group=element(piece,std::string(name));
  while(group.find("<DataArray")!=S::npos){
   auto tag=group.substr(group.find("<DataArray"));
   auto k=num<unsigned>(attr(tag,"NumberOfComponents","1"));
   check((k==1||k==3)&&m.fields.size()<64&&!attr(tag,"Name").empty());
   Field field{std::string(attr(tag,"Name")),std::string(attr(tag,"type")),cell,k,read(tag,(cell?lines+faces:points)*k,true)};
   field.unit=std::string(attr(tag," Unit",attr(tag," Units")));
   for(auto& previous:m.fields)check(previous.cell!=cell||previous.name!=field.name);
   if(cell&&k==1&&field.name=="MaterialID"&&faces){
    std::map<int,unsigned> ids;
    for(size_t i=lines;i<lines+faces;i++){
     auto x=field.values[i];check(x==std::floor(x)&&x>=INT_MIN&&x<=INT_MAX);
     auto [it,fresh]=ids.emplace(int(x),unsigned(m.materials.size()));
     if(fresh){check(ids.size()<=4096);m.materials.push_back("ID "+std::to_string(int(x)));}
     m.materialIds.push_back(it->second);
    }
   }
   m.fields.push_back(std::move(field));group=tag.substr(10);
  }
 }
 if(image&&m.fields.empty())throw std::invalid_argument("VTI missing PointData");
}
void mesh(Model& m,const std::string& text,Job job){
 std::istringstream in(text);in.imbue(std::locale::classic());
 auto require=[](bool ok){if(!ok)throw std::invalid_argument("Invalid or unsupported mesh syntax");};
 auto point=[&](std::istream& row){P p;require(bool(row>>p[0]>>p[1]>>p[2]));return p;};
 std::string word,line;
 if(m.format=="stl"){
  std::map<P,unsigned> ids;
  auto vertex=[&](P p){
   for(double x:p)require(std::isfinite(x));
   auto [it,fresh]=ids.emplace(p,unsigned(ids.size()));if(fresh)m.points.push_back(p);return it->second;
  };
  if(text.size()>=84&&84ull+50ull*raw<unsigned>(text.data()+80)==text.size()){
   auto read=[](const char* p){return P{raw<float>(p),raw<float>(p+4),raw<float>(p+8)};};
   for(size_t i=84;i<text.size();i+=50){
    job.poll();require(m.triangles.size()<2000000);
    auto p=text.data()+i;m.normals.push_back(read(p));m.triangles.push_back({vertex(read(p+12)),vertex(read(p+24)),vertex(read(p+36))});
   }
  }else{
   auto expect=[&](S key){require(bool(in>>word)&&word==key);};
   expect("solid");std::getline(in,line);
   while(in>>word&&word=="facet"){
    job.poll();require(m.triangles.size()<2000000);
    expect("normal");m.normals.push_back(point(in));expect("outer");expect("loop");Face f;
    for(auto& j:f){expect("vertex");j=vertex(point(in));}
    expect("endloop");expect("endfacet");m.triangles.push_back(f);
   }
   require(word=="endsolid"&&!m.triangles.empty());std::getline(in,line);in>>std::ws;require(in.eof());
  }
  return;
 }
 unsigned material=0;
 auto polygon=[&](const std::vector<unsigned>& ids){
  require(ids.size()>=3&&ids.size()<=1024&&m.triangles.size()+ids.size()-2<=2000000);
  for(auto i:ids)require(i<m.points.size());
  if(ids.size()>3){
   // Only strictly convex planar polygons can safely use this fan.
   auto p=m.points[ids[0]],q=m.points[ids[1]],r=m.points[ids[2]];
   auto delta=[](P a,P b){for(int j=0;j<3;j++)a[j]-=b[j];return a;};
   auto cross=[](P a,P b){return P{a[1]*b[2]-a[2]*b[1],a[2]*b[0]-a[0]*b[2],a[0]*b[1]-a[1]*b[0]};};
   auto dot=[](P a,P b){return a[0]*b[0]+a[1]*b[1]+a[2]*b[2];};
   auto n=cross(delta(q,p),delta(r,p));
   for(size_t j=0;j<ids.size();j++){
    auto a=m.points[ids[j]],b=m.points[ids[(j+1)%ids.size()]],v=delta(a,p);
    require(std::abs(dot(n,v))<=1e-10*std::sqrt(dot(n,n)*dot(v,v)));
    for(auto k:ids)if(k!=ids[j]&&k!=ids[(j+1)%ids.size()])require(dot(n,cross(delta(b,a),delta(m.points[k],a)))>0);
   }
  }
  for(size_t j=2;j<ids.size();j++){
   m.triangles.push_back({ids[0],ids[j-1],ids[j]});
   if(material||!m.materialIds.empty()){m.materialIds.resize(m.triangles.size()-1);m.materialIds.push_back(material);}
  }
 };
 if(m.format=="ply"){
  auto next=[&](){require(bool(std::getline(in,line)));if(!line.empty()&&line.back()=='\r')line.pop_back();};
  next();require(line=="ply");next();bool binary=line=="format binary_little_endian 1.0";require(binary||line=="format ascii 1.0");
  size_t v=0,f=0;std::vector<std::pair<std::string,std::string>> props;bool list=false;
  for(;;){
   next();if(line=="end_header")break;
   std::istringstream row(line);row>>word;
   if(word=="comment"||word=="obj_info")continue;
   if(word=="element"){row>>word;if(word=="vertex"&&!v)row>>v;else if(word=="face"&&v)row>>f;else require(false);continue;}
   require(word=="property");
   if(f){require(line=="property list uchar int vertex_indices"||line=="property list uchar uint vertex_indices");list=true;}
   else{std::string t,k;require(bool(row>>t>>k)&&(t=="float"||t=="double"||t=="uchar")&&props.size()<32);props.emplace_back(t,k);}
  }
  require(v&&v<=1000000&&f<=2000000&&(!f||list));
  auto read=[&]<class T>(){T x{};require(bool(in.read(reinterpret_cast<char*>(&x),sizeof x)));return double(x);};
  auto number=[&](std::string t){if(!binary){double x;require(bool(in>>x)&&std::isfinite(x));return x;}
    return t=="uchar"?read.operator()<uint8_t>():t=="double"?read.operator()<double>():t=="float"?read.operator()<float>():read.operator()<uint32_t>();};
  for(size_t i=0;i<v;i++){
   job.poll();P p{NAN,NAN,NAN},normal{};bool has=false;
   for(auto& [t,k]:props){
    auto x=number(t);
    for(int j=0;j<3;j++){if(k==std::string(1,"xyz"[j]))p[j]=x;if(k=="n"+std::string(1,"xyz"[j])){normal[j]=x;has=true;}}
    if(k=="red"||k=="green"||k=="blue"){
     if(!i)m.fields.push_back({k,t,false,1,{}});
     for(auto& field:m.fields)if(field.name==k)field.values.push_back(x);
    }
   }
   m.points.push_back(p);if(has)m.normals.push_back(normal);
  }
  for(size_t i=0;i<f;i++){
   job.poll();double n=number("uchar");require(n>=3&&n<=255&&n==std::floor(n));std::vector<unsigned> ids;
   while(n-->0){double x=number("int");require(x>=0&&x<v&&x==std::floor(x));ids.push_back(unsigned(x));}polygon(ids);
  }
  return;
 }
 require(m.format=="obj");
 while(std::getline(in,line)){
  job.poll();auto comment=line.find('#');if(comment!=line.npos)line.resize(comment);
  std::istringstream row(line);row.imbue(std::locale::classic());if(!(row>>word))continue;
  if(word=="v"){require(m.points.size()<1000000);m.points.push_back(point(row));}
  else if(word=="vn")m.normals.push_back(point(row));
  else if(word=="g"||word=="o"){std::getline(row,word);m.groups.emplace_back(m.triangles.size(),word);}
  else if(word=="usemtl"){
   std::getline(row>>std::ws,word);require(!word.empty()&&word.size()<256);
   auto it=std::find(m.materials.begin(),m.materials.end(),word);material=unsigned(it-m.materials.begin());
   if(it==m.materials.end()){require(material<=4096);m.materials.push_back(word);}
  }else if(word=="f"||word=="l"){
   bool face=word=="f";std::vector<unsigned> ids;
   while(row>>word){
    auto x=num<int>(S(word).substr(0,word.find('/')));long long index=x<0?int64_t(m.points.size())+x:x-1LL;
    require(index>=0&&size_t(index)<m.points.size());ids.push_back(unsigned(index));
   }
   if(face)polygon(ids);else m.lines.push_back(std::move(ids));
  }
 }
}
}
Model Load(const std::filesystem::path& path,Job job){
 job.poll(0);
 auto length=std::filesystem::file_size(path);
 if(!length||length>128*1024*1024)throw std::length_error("128 MiB model limit");
 std::ifstream in(path,std::ios::binary);std::string data(length,'\0');uint64_t hash=14695981039346656037ull;
 for(size_t i=0;i<length;){
  job.poll(unsigned(i*25/length));auto n=std::min<size_t>(length-i,65536);
  if(!in.read(data.data()+i,n))throw std::runtime_error("model read");
  for(size_t j=i;j<i+n;j++)hash=(hash^static_cast<unsigned char>(data[j]))*1099511628211ull;i+=n;
 }
 if(in.peek()!=EOF)throw std::runtime_error("model changed");
 Model m;m.id="geometry-"+std::to_string(hash);auto file=path.filename().u8string();
 m.file.assign(file.begin(),file.end());m.format=path.extension().string();
 if(m.format.empty())throw std::invalid_argument("extension");m.format.erase(0,1);
 for(char& c:m.format)c=char(std::tolower(static_cast<unsigned char>(c)));
 if(m.format=="vti"){
  try{vtkXml(m,data,job);}
  catch(const std::invalid_argument& e){throw std::invalid_argument(std::string("VTI: ")+(S(e.what()).find("VTP")!=S::npos?"invalid or unsupported ImageData encoding":e.what()));}
 }else if(m.format=="vtp")vtkXml(m,data,job);else mesh(m,data,job);
 job.poll(75);Validate(m,job);job.poll(100);return m;
}
}
