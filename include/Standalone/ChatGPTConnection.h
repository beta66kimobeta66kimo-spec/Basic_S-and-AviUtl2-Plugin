// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "ChatGPTAuthorization.h"
#include <roapi.h>
#include <winhttp.h>
#include <wincrypt.h>
#include <shellapi.h>
#include <winrt/Windows.Data.Json.h>
#include <winrt/Windows.Foundation.Collections.h>
#include <functional>
#include <sstream>
#include <ctime>
#include <mutex>
#pragma comment(lib,"winhttp.lib")
#pragma comment(lib,"crypt32.lib")
#pragma comment(lib,"windowsapp.lib")
#pragma comment(lib,"advapi32.lib")
namespace Standalone::ChatGPTAuthorization {
using Json=winrt::Windows::Data::Json::JsonObject;
using Value=winrt::Windows::Data::Json::JsonValue;
using State=Application::Assistant::State;
using Contract=Application::Assistant::ChatGPT;
inline void require(bool b,State why=State::Denied){if(!b)throw why;}
inline std::string str(const Json& j,const wchar_t* key){
    return winrt::to_string(j.GetNamedString(key,L""));
}
inline void put(Json& j,const wchar_t* name,const std::string& s){
    j.SetNamedValue(name,Value::CreateStringValue(winrt::to_hstring(s)));
}
inline Json json(std::string_view s){return Json::Parse(winrt::to_hstring(s));}
struct Apartment {
    HRESULT hr=RoInitialize(RO_INIT_MULTITHREADED);
    Apartment(){require(SUCCEEDED(hr)||hr==RPC_E_CHANGED_MODE);}
    ~Apartment(){if(SUCCEEDED(hr))RoUninitialize();}
};
// Current-user DPAPI, application-specific entropy. One registration at a time.
// An existing verified account is never replaced by a different subject.
inline constexpr wchar_t profile[]=L"Software\\Basic_S\\ChatGPT";
inline std::string protect(std::string& s,bool seal){
    DATA_BLOB in{DWORD(s.size()),(BYTE*)s.data()},out{},entropy{sizeof(profile),(BYTE*)profile};
    require(seal?CryptProtectData(&in,nullptr,&entropy,nullptr,nullptr,CRYPTPROTECT_UI_FORBIDDEN,&out):
                 CryptUnprotectData(&in,nullptr,&entropy,nullptr,nullptr,CRYPTPROTECT_UI_FORBIDDEN,&out));
    std::string result((char*)out.pbData,out.cbData);SecureZeroMemory(out.pbData,out.cbData);LocalFree(out.pbData);
    return result;
}
inline Json readSession(){
    DWORD size=0;
    auto code=RegGetValueW(HKEY_CURRENT_USER,profile,L"Session",RRF_RT_REG_BINARY,nullptr,nullptr,&size);
    if(code==ERROR_FILE_NOT_FOUND||code==ERROR_PATH_NOT_FOUND)return Json{};
    require(!code&&size&&size<=262144);
    std::string data(size,'\0');
    require(!RegGetValueW(HKEY_CURRENT_USER,profile,L"Session",RRF_RT_REG_BINARY,nullptr,data.data(),&size));
    auto raw=protect(data,false);auto value=json(raw);SecureZeroMemory(raw.data(),raw.size());return value;
}
inline void saveSession(const Json& value){
    auto raw=winrt::to_string(value.Stringify());auto data=protect(raw,true);
    SecureZeroMemory(raw.data(),raw.size());require(data.size()<=262144);
    require(!RegSetKeyValueW(HKEY_CURRENT_USER,profile,L"Session",REG_BINARY,data.data(),DWORD(data.size())));
}
inline std::string hostUid(){
    GUID uid{};require(CoCreateGuid(&uid)==S_OK);
    wchar_t t[40]{};require(StringFromGUID2(uid,t,40)==39);
    return "urn:uuid:"+winrt::to_string(winrt::hstring(t+1,36));
}
inline std::string binary(std::string s){
    require(!s.empty()&&s.size()<65536&&s.size()%4!=1&&s.find_first_not_of(
        "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_")==s.npos);
    for(auto& c:s)if(c=='-')c='+';else if(c=='_')c='/';
    while(s.size()%4)s+='=';
    std::string result(s.size(),'\0');DWORD n=DWORD(result.size());
    require(CryptStringToBinaryA(s.data(),DWORD(s.size()),CRYPT_STRING_BASE64,(BYTE*)result.data(),&n,nullptr,nullptr));
    result.resize(n);return result;
}
inline void verifySignature(const std::string& data,const std::string& signature,const Json& key){
    require(str(key,L"kty")=="RSA"&&(!key.HasKey(L"use")||str(key,L"use")=="sig")&&
        (!key.HasKey(L"alg")||str(key,L"alg")=="RS256"));
    auto exponent=binary(str(key,L"e")),modulus=binary(str(key,L"n"));
    require(modulus.size()>=256&&modulus.size()<=1024&&exponent.size()<=8&&signature.size()==modulus.size());
    BCRYPT_RSAKEY_BLOB blob{BCRYPT_RSAPUBLIC_MAGIC,ULONG(modulus.size()*8),ULONG(exponent.size()),ULONG(modulus.size()),0,0};
    auto raw=std::string((char*)&blob,sizeof(blob))+exponent+modulus;
    Bytes digest{};
    require(!BCryptHash(BCRYPT_SHA256_ALG_HANDLE,nullptr,0,(PUCHAR)data.data(),ULONG(data.size()),digest.data(),32));
    BCRYPT_KEY_HANDLE pub{};
    require(!BCryptImportKeyPair(BCRYPT_RSA_ALG_HANDLE,nullptr,BCRYPT_RSAPUBLIC_BLOB,&pub,(PUCHAR)raw.data(),ULONG(raw.size()),0));
    BCRYPT_PKCS1_PADDING_INFO info{BCRYPT_SHA256_ALGORITHM};
    auto rc=BCryptVerifySignature(pub,&info,digest.data(),32,(PUCHAR)signature.data(),ULONG(signature.size()),BCRYPT_PAD_PKCS1);
    BCryptDestroyKey(pub);require(!rc);
}
inline std::string verifyId(const std::string& jwt,const Json& jwks,const std::string& client,const std::string& nonce){
    size_t p=jwt.find('.'),q=jwt.rfind('.');require(p<q&&jwt.size()<=65536);
    auto header=json(binary(jwt.substr(0,p)));auto kid=str(header,L"kid");
    require(str(header,L"alg")=="RS256"&&!kid.empty()&&!header.HasKey(L"crit"));
    int matches=0;
    for(auto k:jwks.GetNamedArray(L"keys")){
        auto key=k.GetObject();
        if(str(key,L"kid")==kid){verifySignature(jwt.substr(0,q),binary(jwt.substr(q+1)),key);++matches;}
    }
    require(matches==1);
    auto claims=json(binary(jwt.substr(p+1,q-p-1)));
    double now=double(std::time(nullptr));
    require(!client.empty()&&str(claims,L"iss")=="https://auth.openai.com"&&str(claims,L"aud")==client&&
        (!claims.HasKey(L"azp")||str(claims,L"azp")==client)&&claims.GetNamedNumber(L"exp")>now&&
        claims.GetNamedNumber(L"iat")<=now+60&&claims.GetNamedNumber(L"nbf",0)<=now&&
        (nonce.empty()||str(claims,L"nonce")==nonce)&&!str(claims,L"sub").empty());
    return str(claims,L"sub");
}
struct Stream {
    std::string pending,output;
    bool completed=false;
    void push(std::string_view bytes){
        pending.append(bytes);
        for(size_t n;(n=pending.find('\n'))!=pending.npos;){
            std::string line=pending.substr(0,n);pending.erase(0,n+1);
            if(!line.starts_with("data:"))continue;
            auto ev=json(line.substr(5));auto type=str(ev,L"type");
            if(type=="response.output_text.delta"){require(!completed);output+=str(ev,L"delta");}
            else if(type=="response.completed")completed=true;
            else if(type=="response.failed"||type=="error"||type=="response.incomplete")throw State::Unavailable;
        }
    }
};
enum class Endpoint { Exchange,Keys,Models,Inference,Revoke };
struct Internet {
    HINTERNET h{};
    ~Internet(){if(h)WinHttpCloseHandle(h);}
};
inline void networkCheck(BOOL ok){
    if(ok)return;
    auto code=GetLastError();
    if(code==ERROR_WINHTTP_TIMEOUT)throw State::Timeout;
    if(code==ERROR_WINHTTP_NAME_NOT_RESOLVED||code==ERROR_WINHTTP_CANNOT_CONNECT||code==ERROR_WINHTTP_CONNECTION_ERROR)throw State::Offline;
    throw State::Unavailable;
}
using Delta=std::function<void(const std::string&)>;
inline std::string request(Endpoint target,std::stop_token stop,const std::string& body={},const std::string& bearer={},Delta delta={}){
    require(!stop.stop_requested(),State::Cancelled);
    bool api=target==Endpoint::Models||target==Endpoint::Inference;
    require(api==!bearer.empty()&&bearer.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789-._~+/=")==bearer.npos);
    const wchar_t* path=target==Endpoint::Exchange?L"/api/accounts/oauth/token":target==Endpoint::Keys?L"/.well-known/jwks.json":
        target==Endpoint::Models?L"/v1/models":target==Endpoint::Inference?L"/v1/responses":L"/api/accounts/oauth/revoke";
    Internet session{WinHttpOpen(L"Basic_S/2",WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY,nullptr,nullptr,0)};
    networkCheck(session.h!=nullptr);networkCheck(WinHttpSetTimeouts(session.h,4000,5000,8000,15000));
    Internet site{WinHttpConnect(session.h,api?L"api.openai.com":L"auth.openai.com",443,0)};networkCheck(site.h!=nullptr);
    Internet req{WinHttpOpenRequest(site.h,body.empty()?L"GET":L"POST",path,nullptr,nullptr,nullptr,WINHTTP_FLAG_SECURE)};
    networkCheck(req.h!=nullptr);
    DWORD disable=WINHTTP_DISABLE_COOKIES|WINHTTP_DISABLE_REDIRECTS|WINHTTP_DISABLE_AUTHENTICATION;
    networkCheck(WinHttpSetOption(req.h,WINHTTP_OPTION_DISABLE_FEATURE,&disable,sizeof(disable)));
    std::wstring headers=api?L"Content-Type: application/json\r\nAuthorization: Bearer "+std::wstring(bearer.begin(),bearer.end()):L"Content-Type: application/x-www-form-urlencoded";
    require(!stop.stop_requested(),State::Cancelled);
    networkCheck(WinHttpSendRequest(req.h,headers.c_str(),DWORD(headers.size()),body.empty()?nullptr:(void*)body.data(),DWORD(body.size()),DWORD(body.size()),0));
    networkCheck(WinHttpReceiveResponse(req.h,nullptr));
    DWORD status{},size=sizeof(status);
    networkCheck(WinHttpQueryHeaders(req.h,WINHTTP_QUERY_STATUS_CODE|WINHTTP_QUERY_FLAG_NUMBER,nullptr,&status,&size,nullptr));
    Stream stream;std::string raw;
    for(;;){
        require(!stop.stop_requested(),State::Cancelled);
        DWORD n{};char buf[4096];
        networkCheck(WinHttpReadData(req.h,buf,sizeof(buf),&n));if(!n)break;
        raw.append(buf,n);require(raw.size()<4194304,State::Unavailable);
        if(delta&&status==200){stream.push({buf,n});delta(stream.output);if(stream.completed)break;}
    }
    if(status!=200){
        std::string code;
        try{auto j=json(raw);code=j.HasKey(L"error")?str(j.GetNamedObject(L"error"),L"code"):str(j,L"code");}catch(...){}
        if(target==Endpoint::Exchange&&status==400)throw State::SignedOut;
        throw Contract::failure(status,false,false,code);
    }
    if(delta){require(stream.completed&&!stream.output.empty(),State::Unavailable);return stream.output;}
    return raw;
}

// Eligibility for first-time registration is distinct from permission to use a model.
// Release gate. Change only after end-to-end authorization review.
inline constexpr bool onlineAvailable=false;
enum class Registration { Missing, Verified, Unreadable };
inline bool registered(std::string_view client,std::string_view subject){
    return !client.empty() && client!="dynamic_agent_client" && !subject.empty();
}
inline Registration classify(const Json& data){
    auto client=str(data,L"client"),subject=str(data,L"subject");
    if(registered(client,subject)&&!str(data,L"host").empty())return Registration::Verified;
    if(client.empty()&&subject.empty()&&data.Size()==(data.HasKey(L"host")?1u:0u))return Registration::Missing;
    return Registration::Unreadable;
}
inline Registration registration() noexcept {
    try{
        Apartment apartment;
        return classify(readSession());
    }catch(...){}
    return Registration::Unreadable;
}
enum class Task { Identity,Plan,Catalog,Test,SignOut };
struct Response {
    State status=State::SignedOut;
    std::vector<std::pair<std::string,std::string>> models;
    std::string answer;
    std::string client,subject;
};
inline std::vector<std::pair<std::string,std::string>> catalog(const Json& data){
    std::vector<std::pair<std::string,std::string>> items;
    for(auto item:data.GetNamedArray(L"models")){
        auto model=item.GetObject();if(str(model,L"visibility")!="list")continue;
        auto slug=str(model,L"slug"),name=str(model,L"display_name");
        if(slug.empty()||name.empty()||slug.size()>128||name.size()>128)continue;
        items.emplace_back(slug,name);
    }
    return items;
}
inline std::string testBody(const std::string& slug){
    auto j=json(R"({"input":[{"role":"user","content":"Reply only OK."}]})");put(j,L"model",slug);
    j.SetNamedValue(L"store",Value::CreateBooleanValue(false));
    j.SetNamedValue(L"stream",Value::CreateBooleanValue(true));
    return winrt::to_string(j.Stringify());
}
inline Response execute(Task task,const Application::Assistant::Network& network,bool gesture,
    const Response& selected,int index,std::stop_token stop,Delta delta){
    require(onlineAvailable&&network.permits(Application::Assistant::Service::ChatGPT,gesture),State::Blocked);
    require(!stop.stop_requested(),State::Cancelled);
    Apartment apartment;
    // Fail closed on concurrent use of a rotating refresh token across instances.
    struct Owner{
        HANDLE lock=CreateMutexW(nullptr,TRUE,L"Local\\BasicS.ChatGPT.Connection");
        bool acquired=lock&&GetLastError()!=ERROR_ALREADY_EXISTS;
        ~Owner(){if(acquired)ReleaseMutex(lock);if(lock)CloseHandle(lock);}
    } owner;
    require(owner.acquired,State::Blocked);
    auto data=readSession();
    auto host=str(data,L"host"),client=str(data,L"client"),sub=str(data,L"subject");
    // Recheck after acquiring the mutex. A different instance may have signed out.
    const auto status=classify(data);
    const bool interactive=task==Task::Identity||task==Task::Plan;
    require(status==Registration::Verified||(interactive&&status==Registration::Missing),State::Blocked);
    if(host.empty()){
        host=hostUid();
        put(data,L"host",host);
        saveSession(data);
    }
    auto refresh=str(data,L"refresh_token");
    if(task==Task::SignOut){
        Json empty;put(empty,L"host",host);saveSession(empty);
        if(!refresh.empty())try{
            request(Endpoint::Revoke,stop,"token="+encode(refresh)+"&token_type_hint=refresh_token&client_id="+encode(client));
        }catch(...){throw State::Unavailable;}
        return {};
    }
    auto accept=[&](const Json& grant,const std::string& nonce,bool renewing){
        auto id=str(grant,L"id_token");
        if(!renewing||!id.empty()){
            auto subject=verifyId(id,json(request(Endpoint::Keys,stop)),client,nonce);
            require(sub.empty()||subject==sub);
            sub=subject;put(data,L"subject",sub);put(data,L"client",client);put(data,L"id_token",id);
        }
        require(!sub.empty()&&!client.empty()&&!str(grant,L"access_token").empty());
        auto ttl=grant.GetNamedNumber(L"expires_in");require(ttl>0&&ttl<=31536000);
        put(data,L"access_token",str(grant,L"access_token"));
        if(!renewing||grant.HasKey(L"refresh_token"))put(data,L"refresh_token",str(grant,L"refresh_token"));
        if(!renewing||grant.HasKey(L"scope"))put(data,L"scope",str(grant,L"scope"));
        data.SetNamedValue(L"expiry",Value::CreateNumberValue(std::time(nullptr)+ttl));
        saveSession(data);
    };
    if(task==Task::Identity||task==Task::Plan){
        Listener local;
        Attempt init(network,gesture,local.port(),host,client,task==Task::Plan);
        const bool consent=task==Task::Plan&&!client.empty()&&!Contract::planGranted(str(data,L"scope"));
        const auto target=init.handoff(local.port(),host,task==Task::Plan,consent);
        require(!stop.stop_requested(),State::Cancelled);
        require(INT_PTR(ShellExecuteW(nullptr,L"open",target.c_str(),nullptr,nullptr,SW_SHOWNORMAL))>32,State::Unavailable);
        auto body=local.wait(init,stop);
        require(!body.empty(),stop.stop_requested()?State::Cancelled:State::Denied);
        client=init.clientId();
        auto grant=json(request(Endpoint::Exchange,stop,body));
        accept(grant,init.expectedNonce(),false);
        return {Contract::planGranted(str(data,L"scope"))?State::Connected:State::AuthorizationRequired,{}, {},client,sub};
    }
    require(!sub.empty()&&!client.empty(),State::SignedOut);
    require(Contract::planGranted(str(data,L"scope")),State::AuthorizationRequired);
    if(data.GetNamedNumber(L"expiry",0)<std::time(nullptr)+90){
        require(!refresh.empty(),State::SignedOut);
        try{
            auto grant=json(request(Endpoint::Exchange,stop,"grant_type=refresh_token&resource=https%3A%2F%2Fapi.openai.com%2Fv1&client_id="+
                encode(client)+"&refresh_token="+encode(refresh)));
            accept(grant,{},true);
        }catch(State reason){
            if(reason==State::SignedOut){
                Json invalid;put(invalid,L"host",host);put(invalid,L"client",client);put(invalid,L"subject",sub);
                saveSession(invalid);
            }
            throw;
        }
        require(Contract::planGranted(str(data,L"scope")),State::AuthorizationRequired);
    }
    auto token=str(data,L"access_token");
    if(task==Task::Catalog){
        auto list=catalog(json(request(Endpoint::Models,stop,{},token)));
        require(!list.empty(),State::Unavailable);
        return {State::Connected,list,{},client,sub};
    }
    require(task==Task::Test&&index>=0&&size_t(index)<selected.models.size()&&selected.client==client&&selected.subject==sub&&bool(delta));
    auto text=request(Endpoint::Inference,stop,testBody(selected.models[index].first),token,delta);
    return {State::Connected,selected.models,text,client,sub};
}
}
