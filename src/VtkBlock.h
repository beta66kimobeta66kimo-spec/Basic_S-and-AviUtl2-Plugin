// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <span>
#include <vector>
#include <string_view>
#include <stdexcept>
#include <cstdint>
#include <array>
namespace Scientific3D::Geometry::vtk {
using Bytes=std::vector<unsigned char>;
inline void check(bool ok){if(!ok)throw std::invalid_argument("Invalid or unsupported VTP encoding");}
struct Bits{
 std::span<const unsigned char> bytes;
 size_t pos=0;
 unsigned read(unsigned n){
  check(pos+n<=bytes.size()*8);
  unsigned v=0;
  for(unsigned k=0;k<n;k++,pos++)v|=((bytes[pos/8]>>(pos%8))&1)<<k;
  return v;
 }
};
struct Code {
 unsigned count[16]{},first[16]{},start[16]{};
 std::vector<unsigned> symbols;
 explicit Code(std::span<const unsigned> lengths){
  for(auto v:lengths){check(v<=15);if(v)count[v]++;}
  for(unsigned k=1;k<=15;k++){
   first[k]=(first[k-1]+count[k-1])*2;
   check(first[k]+count[k]<=(1u<<k));
   start[k]=unsigned(symbols.size());
   for(unsigned j=0;j<lengths.size();j++)if(lengths[j]==k)symbols.push_back(j);
  }
 }
 unsigned next(Bits& bits)const{
  unsigned v=0;
  for(unsigned k=1;k<=15;k++){
   v=v*2+bits.read(1);
   if(v-first[k]<count[k])return symbols[start[k]+v-first[k]];
  }
  throw std::invalid_argument("invalid Huffman code");
 }
};
// RFC 1950/1951. No dictionaries. Back references are scoped to one VTK block.
inline void inflate(std::span<const unsigned char> src,Bytes& out,size_t expected){
 check(src.size()>=6&&(src[0]&15)==8&&src[0]<128&&!(src[1]&32)&&(src[0]*256+src[1])%31==0);
 Bits bits{src.subspan(2,src.size()-6)};
 size_t start=out.size(),end=start+expected;
 unsigned a=1,b=0;
 auto emit=[&](unsigned x){check(out.size()<end);out.push_back((unsigned char)x);a=(a+x)%65521;b=(b+a)%65521;};
 bool last;
 do{
  last=bits.read(1)!=0;unsigned kind=bits.read(2);check(kind!=3);
  if(!kind){
   bits.pos=(bits.pos+7)&~size_t(7);auto n=bits.read(16);check(n+bits.read(16)==65535);
   while(n--)emit(bits.read(8));continue;
  }
  unsigned n=288,m=32;std::vector<unsigned> lens;
  if(kind==1){
   for(unsigned i=0;i<n;i++)lens.push_back(i<144?8:i<256?9:i<280?7:8);
   lens.resize(n+m,5);
  }else{
   n=257+bits.read(5);m=1+bits.read(5);auto h=4+bits.read(4);check(n<=286);
   unsigned order[]={16,17,18,0,8,7,9,6,10,5,11,4,12,3,13,2,14,1,15},cl[19]{};
   for(unsigned j=0;j<h;j++)cl[order[j]]=bits.read(3);
   Code c(cl);
   while(lens.size()<n+m){
    auto x=c.next(bits);
    if(x<16)lens.push_back(x);
    else{
     check(x!=16||!lens.empty());
     unsigned v=x==16?lens.back():0,r=x==16?3+bits.read(2):x==17?3+bits.read(3):11+bits.read(7);
     lens.insert(lens.end(),r,v);
    }
   }
  }
  check(lens.size()==n+m&&lens[256]);
  Code lit(std::span<const unsigned>(lens.data(),n)),dist(std::span<const unsigned>(lens.data()+n,m));
  for(;;){
   unsigned v=lit.next(bits);
   if(v==256)break;
   if(v<256){emit(v);continue;}
   check(v<=285);v-=257;
   unsigned base[]={3,4,5,6,7,8,9,10,11,13,15,17,19,23,27,31,35,43,51,59,67,83,99,115,131,163,195,227,258};
   unsigned len=base[v]+bits.read(v<8||v==28?0:v/4-1);
   unsigned k=dist.next(bits);check(k<30);
   unsigned e=k<4?0:k/2-1;
   unsigned offset=k<4?k+1:1+((2+(k&1))<<e)+bits.read(e);
   check(offset<=out.size()-start&&offset<=(1u<<(8+(src[0]>>4))));
   while(len--)emit(out[out.size()-offset]);
  }
 }while(!last);
 check(out.size()==end&&(bits.pos+7)/8==bits.bytes.size());
 for(unsigned j=0;j<4;j++)check(src[src.size()-1-j]==(((b<<16)|a)>>(j*8)&255));
}
inline Bytes decode(std::string_view s,size_t length){
 check(length<=64*1024*1024&&s.size()>=(length+2)/3*4);
 Bytes result;result.reserve(length);unsigned bits=0,k=0;
 for(size_t j=0;j<(length+2)/3*4;j++){
  unsigned char c=s[j];
  if(j>=(length*8+5)/6){check(c=='=');continue;}
  int x=c>='A'&&c<='Z'?c-'A':c>='a'&&c<='z'?26+c-'a':c>='0'&&c<='9'?52+c-'0':c=='+'?62:c=='/'?63:-1;
  check(x>=0);bits=(bits<<6)|x;k+=6;
  if(k>=8){k-=8;result.push_back((unsigned char)(bits>>k));}
 }
 check(result.size()==length);return result;
}
inline Bytes block(std::string_view s,size_t expected,const Job& job){
 auto head=decode(s,12);
 auto get=[&](size_t i){unsigned x=0;std::memcpy(&x,&head.at(4*i),4);return size_t(x);};
 size_t n=get(0),size=get(1),last=get(2);
 check(n&&n<=16384&&size<=4194304&&last<=size&&expected==(n-1)*size+(last?last:size));
 head=decode(s,12+n*4);
 size_t len=0;for(size_t i=0;i<n;i++)len+=get(i+3);
 auto packed=decode(s.substr((head.size()+2)/3*4),len);
 Bytes out;out.reserve(expected);
 size_t offset=0;
 for(size_t i=0;i<n;i++){
  job.poll();auto bytes=get(i+3);
  inflate(std::span(packed).subspan(offset,bytes),out,i+1==n&&last?last:size);offset+=bytes;
 }
 return out;
}
}
