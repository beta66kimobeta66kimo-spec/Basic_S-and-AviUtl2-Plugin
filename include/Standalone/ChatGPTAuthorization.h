// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <winsock2.h>
#include <windows.h>
#include <map>
#include <chrono>
#include <stop_token>
#pragma comment(lib,"ws2_32.lib")
#include <bcrypt.h>
#include <array>
#include <string>
#include <string_view>
#include <stdexcept>
#include <utility>
#include "Application/ResearchAssistant.h"
#pragma comment(lib,"bcrypt.lib")

namespace Standalone::ChatGPTAuthorization {
using namespace std::literals;
inline std::string encode(std::string_view text){
    constexpr char digits[]="0123456789ABCDEF";
    std::string out;
    for(unsigned char c:text){
        if((c>='a'&&c<='z')||(c>='A'&&c<='Z')||(c>='0'&&c<='9')||c=='-'||c=='.'||c=='_'||c=='~')out+=char(c);
        else{out+='%';out+=digits[c>>4];out+=digits[c&15];}
    }
    return out;
}
using Bytes=std::array<UCHAR,32>;
inline std::string url64(const Bytes& bytes){
    constexpr char alphabet[]="ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_";
    std::string text;unsigned bits=0,buffer=0;
    for(unsigned char c:bytes){
        buffer=(buffer<<8)|c;bits+=8;
        while(bits>=6){bits-=6;text+=alphabet[(buffer>>bits)&63];}
    }
    if(bits)text+=alphabet[(buffer<<(6-bits))&63];
    return text;
}
inline std::string randomText(){
    Bytes bytes{};
    if(BCryptGenRandom(nullptr,bytes.data(),32,BCRYPT_USE_SYSTEM_PREFERRED_RNG)<0)
        throw std::runtime_error("Random generation failed");
    auto value=url64(bytes);SecureZeroMemory(bytes.data(),bytes.size());return value;
}
inline std::string challenge(std::string_view verifier){
    Bytes digest{};
    if(verifier.size()<43||verifier.size()>128||BCryptHash(BCRYPT_SHA256_ALG_HANDLE,nullptr,0,
        reinterpret_cast<PUCHAR>(const_cast<char*>(verifier.data())),ULONG(verifier.size()),digest.data(),32)<0)
        throw std::runtime_error("PKCE generation failed");
    return url64(digest);
}
// Single attempt, never serialized. The caller must bind loopback before obtaining a URL.
// No network or token storage in this contract.
class Attempt {
    std::string client,redirect,state,nonce,verifier,url;
    bool consumed=false;
public:
    Attempt(const Attempt&)=delete;
    Attempt& operator=(const Attempt&)=delete;
    Attempt(const Application::Assistant::Network& network,bool gesture,unsigned short boundPort,
            std::string_view hostId,std::string_view issued,bool plan):client(issued){
        if(!network.permits(Application::Assistant::Service::ChatGPT,gesture)||!boundPort||
           hostId.empty()||issued=="dynamic_agent_client")throw std::invalid_argument("Authorization unavailable");
        redirect="http://127.0.0.1:"+std::to_string(boundPort)+"/auth/callback";
        nonce=randomText();state=randomText();verifier=randomText();
        url="https://auth.openai.com/api/accounts/authorize?response_type=code&client_id="+
            (client.empty()?"dynamic_agent_client&agent_name_hint=Basic_S":encode(client))+
            "&ext_agent_host_id="+encode(hostId)+"&redirect_uri="+encode(redirect)+
            "&scope="+encode(plan?"openid profile email offline_access resource.invoke chatgpt.tokens.use.direct":"openid profile email")+
            "&resource=https%3A%2F%2Fapi.openai.com%2Fv1&code_challenge_method=S256&code_challenge="+challenge(verifier)+
            "&state="+state+"&nonce="+nonce;
    }
    ~Attempt(){SecureZeroMemory(verifier.data(),verifier.size());}
    const std::string& browserUrl()const{return url;}
    const std::string& clientId()const{return client;}
    const std::string& expectedNonce()const{return nonce;}
    // Validate exactly the UTF-16 string handed to Windows, never log its contents.
    bool validHandoff(std::wstring_view target,unsigned short port,std::string_view host,
                      bool plan,bool consent)const{
        constexpr auto prefix=L"https://auth.openai.com/api/accounts/authorize?"sv;
        if(!target.starts_with(prefix)||!port||host.size()!=45||!host.starts_with("urn:uuid:")||
           host[23]!='4'||"89abAB"sv.find(host[28])==std::string_view::npos)return false;
        for(size_t i=9;i<host.size();++i){
            if(i==17||i==22||i==27||i==32){if(host[i]!='-')return false;}
            else if("0123456789abcdefABCDEF"sv.find(host[i])==std::string_view::npos)return false;
        }
        if(state.size()!=43||nonce.size()!=43||state==nonce||state==verifier||nonce==verifier||
           (consent&&(!plan||client.empty())))return false;
        std::map<std::string,std::string> expected{
            {"response_type","code"},{"client_id",client.empty()?"dynamic_agent_client":client},
            {"ext_agent_host_id",std::string(host)},
            {"redirect_uri","http://127.0.0.1:"+std::to_string(port)+"/auth/callback"},
            {"resource","https://api.openai.com/v1"},{"state",state},{"nonce",nonce},
            {"scope",plan?"openid profile email offline_access resource.invoke chatgpt.tokens.use.direct":"openid profile email"},
            {"code_challenge_method","S256"},{"code_challenge",challenge(verifier)}};
        if(client.empty())expected.emplace("agent_name_hint","Basic_S");
        if(consent)expected.emplace("prompt","consent");
        target.remove_prefix(prefix.size());
        if(target.empty()||target.back()==L'&')return false;
        for(auto c:target)if(c<=32||c>126)return false;
        while(!target.empty()){
            auto end=target.find(L'&');
            std::string pair;
            for(auto ch:target.substr(0,end))pair.push_back(static_cast<char>(ch));
            auto eq=pair.find('=');
            auto it=expected.find(pair.substr(0,eq));
            if(eq==pair.npos||it==expected.end()||pair.substr(eq+1)!=encode(it->second))return false;
            expected.erase(it);
            if(end==target.npos)break;
            target.remove_prefix(end+1);
        }
        return expected.empty();
    }
    std::wstring handoff(unsigned short port,std::string_view host,bool plan,bool consent)const{
        std::wstring target(url.begin(),url.end());
        if(consent)target+=L"&prompt=consent";
        if(!validHandoff(target,port,host,plan,consent))throw std::invalid_argument("OAuth request validation failed");
        return target;
    }
    // Return form body for exchange only. Empty means reject. Never log the body.
    std::string exchange(std::string_view path,std::string_view received,std::string_view id,
                         std::string_view code,bool error){
        if(std::exchange(consumed,true)||received!=state||path!="/auth/callback"||code.empty()||code.size()>8192||
           id=="dynamic_agent_client"||Application::Assistant::ChatGPT::callback(state,received,id,client,error)==
           Application::Assistant::State::Denied)return {};
        if(client.empty())client=id;
        return "grant_type=authorization_code&client_id="+encode(client)+"&code="+encode(code)+
               "&code_verifier="+encode(verifier)+"&redirect_uri="+encode(redirect)+"&resource=https%3A%2F%2Fapi.openai.com%2Fv1";
    }
};

// Only accept browser GET callbacks for the exact bound authority. No request logging.
inline std::string receive(Attempt& a,unsigned short port,std::string_view request){
    if(request.size()>16384||!request.ends_with("\r\n\r\n")||request.find('#')!=request.npos||
       request.find_first_of("\r\n")!=request.find("\r\n"))return {};
    auto line=[&](){
        auto n=request.find("\r\n");
        if(n==request.npos){request={};return std::string_view{};}
        auto v=request.substr(0,n);request.remove_prefix(n+2);return v;
    };
    auto head=line();
    if(!head.starts_with("GET /auth/callback?")||!head.ends_with(" HTTP/1.1"))return {};
    head.remove_prefix("GET /auth/callback?"sv.size());head.remove_suffix(9);
    bool host=false;
    while(request.size()>2){
        auto h=line();auto colon=h.find(':');
        if(colon==h.npos||!colon||h.find_first_of(" \t\r\n")<colon)return {};
        std::string name(h.substr(0,colon));
        for(char& c:name)if(c>='A'&&c<='Z')c+=32;
        if(name=="content-length"||name=="transfer-encoding")return {};
        if(name=="host"){
            if(host||h.substr(colon+1)!=" 127.0.0.1:"+std::to_string(port))return {};
            host=true;
        }
    }
    if(!host||request!="\r\n")return {};
    std::map<std::string,std::string> q;
    auto decode=[](std::string_view v,std::string& out){
        for(size_t i=0;i<v.size();++i){
            int c=(unsigned char)v[i];
            if(c=='%'){
                c=0;
                for(int j=0;j<2;++j){
                    if(++i==v.size())return false;
                    int t=v[i];
                    if(t>='0'&&t<='9')t-='0';
                    else if((t|32)>='a'&&(t|32)<='f')t=(t|32)-'a'+10;
                    else return false;
                    c=16*c+t;
                }
            }else if(c=='+')c=32;
            else if(c==' ')return false;
            if(c<32||c>126)return false;
            out+=char(c);
        }
        return true;
    };
    while(!head.empty()){
        auto end=head.find('&');auto item=head.substr(0,end);auto sep=item.find('=');
        std::string k,v;
        if(q.size()>=24||sep==item.npos||!sep||!decode(item.substr(0,sep),k)||
           !decode(item.substr(sep+1),v)||!q.emplace(k,v).second)return {};
        if(end==head.npos)break;
        head.remove_prefix(end+1);
    }
    if(q.contains("iss")&&q["iss"]!="https://auth.openai.com")return {};
    return a.exchange("/auth/callback",q["state"],q["client_id"],q["code"],q.contains("error"));
}
class Listener {
    struct Socket {
        SOCKET value=INVALID_SOCKET;
        ~Socket(){if(value!=INVALID_SOCKET)closesocket(value);}
    };
    struct Startup {
        Startup(){WSADATA d{};if(WSAStartup(MAKEWORD(2,2),&d))throw std::runtime_error("Winsock");}
        ~Startup(){WSACleanup();}
    } startup;
    Socket server{socket(AF_INET,SOCK_STREAM,IPPROTO_TCP)};
    sockaddr_in local{};
public:
    Listener(const Listener&)=delete;
    Listener& operator=(const Listener&)=delete;
    Listener(){
        local.sin_family=AF_INET;local.sin_addr.s_addr=htonl(INADDR_LOOPBACK);
        BOOL exclusive=TRUE;int size=sizeof(local);SOCKET s=server.value;
        if(s==INVALID_SOCKET||setsockopt(s,SOL_SOCKET,SO_EXCLUSIVEADDRUSE,(char*)&exclusive,sizeof(exclusive))||
           bind(s,(sockaddr*)&local,size)||getsockname(s,(sockaddr*)&local,&size)||listen(s,1))
            throw std::runtime_error("Loopback unavailable");
    }
    unsigned short port()const{return ntohs(local.sin_port);}
    std::string wait(Attempt& a,std::stop_token token,std::chrono::seconds limit=std::chrono::seconds(120)){
        using Clock=std::chrono::steady_clock;
        auto until=Clock::now()+limit;
        auto readable=[&](SOCKET s,Clock::time_point end){
            while(!token.stop_requested()&&Clock::now()<end){
                fd_set set{};FD_ZERO(&set);FD_SET(s,&set);timeval timeout{0,50000};
                int ret=select(0,&set,nullptr,nullptr,&timeout);
                if(ret)return ret>0;
            }
            return false;
        };
        if(!readable(server.value,until))return {};
        Socket peer{accept(server.value,nullptr,nullptr)};
        auto end=(std::min)(until,Clock::now()+std::chrono::seconds(3));
        std::string raw;
        while(peer.value!=INVALID_SOCKET&&raw.size()<16384&&readable(peer.value,end)){
            char buf[2048];int n=recv(peer.value,buf,sizeof(buf),0);
            if(n<=0)return {};
            raw.append(buf,n);
            if(raw.find("\r\n\r\n")!=raw.npos){
                if(token.stop_requested())return {};
                auto body=receive(a,port(),raw);
                auto reply=body.empty()?"HTTP/1.1 400 Bad Request\r\n"sv:"HTTP/1.1 200 OK\r\n"sv;
                std::string msg=std::string(reply)+"Cache-Control: no-store\r\nContent-Type: text/plain\r\nConnection: close\r\n\r\nReturn to Basic_S to check authorization.";
                send(peer.value,msg.data(),int(msg.size()),0);return body;
            }
        }
        return {};
    }
};
}
