// SPDX-License-Identifier: GPL-3.0-only
// Included by AssistantPanel. No project, prompt or dataset enters the network job.
namespace Cloud=Standalone::ChatGPTAuthorization;
struct CloudJob {
    Cloud::Task task;
    Cloud::Response result;
    std::stop_source stop;
    std::atomic<bool> done{};
    std::mutex guard;
    std::string partial;
};
std::shared_ptr<CloudJob> connection;
Cloud::Response account;
bool settingsPage=false;
Cloud::Registration registrationState=Cloud::Registration::Missing;
bool canConnect(){return Cloud::onlineAvailable&&registrationState==Cloud::Registration::Verified;}
bool permittedAction(int id){
    return Cloud::onlineAvailable&&(canConnect()||(registrationState==Cloud::Registration::Missing&&(id==31||id==32)));
}
int pendingAction=0;
std::wstring notice;
void cancelCloud(){
    pendingAction=0;
    if(connection)connection->stop.request_stop();
}
std::wstring connectionText(){
    if(!Cloud::onlineAvailable)return tr(
        L"AI 研究助手 — 目前無法使用\r\n\r\nChatGPT 線上服務整合仍在開發中，目前尚未完成正式授權。統計分析、數學建模、科學視覺化及本機研究工具仍可離線使用。\r\n\r\n本機工具採用預設規則，不會生成 AI 回覆。",
        L"AI Research Assistant — Currently Unavailable\r\n\r\nChatGPT integration is currently under development and pending authorization resolution. Core statistical analysis, mathematical modeling, scientific visualization and local research tools remain available offline.\r\n\r\nLocal guidance uses rules, not generative AI.");
    if(connection){
        std::lock_guard lock(connection->guard);
        return tr(L"處理中…\r\n",L"Working…\r\n")+wide(connection->partial);
    }
    if(registrationState==Cloud::Registration::Unreadable)
        return tr(L"無法確認本機註冊資料。已停止連線，不會覆寫原有設定。",L"Local registration could not be verified. Connection paused. Existing settings are preserved.");
    if(!pendingAction&&!canConnect()){
        const std::wstring intro=notice.empty()?L"":notice+L"\r\n\r\n";
        return intro+tr(L"尚未完成 ChatGPT 註冊。可選「登入」或「方案授權」，核對後按「確認」才會開啟瀏覽器。\r\n\r\n若出現 invalid_client，請等待官方回覆。系統不會自動重試。本機研究功能仍可使用。",
                        L"ChatGPT registration incomplete. Choose Sign in or Plan access, then Confirm to open your browser.\r\n\r\nIf you see invalid_client, wait for support. No automatic retries. Local research remains available.");
    }
    if(pendingAction){
        if(pendingAction==34)return tr(L"確認只送出下列文字？若允許使用點數，可能扣除點數。請先確認帳號設定。沒有附加研究資料。\r\n",L"Send just this text? May use plan allowance or credits if enabled. Check your settings. No research data attached.\r\n")+
            std::wstring(L"\r\nReply only OK.\r\n")+WindowText(ui[36]);
        if(pendingAction==35)return tr(L"清除本機登入，嘗試撤銷更新權杖。若未成功，請至 ChatGPT 檢查連結。",L"Clear local session and attempt revocation. Check connected apps if it fails.");
        if(pendingAction==33)return tr(L"連線至 OpenAI 讀取此帳號的模型清單。無推論。",L"Request this account’s available models from OpenAI. No inference.");
        return std::wstring(pendingAction==31?tr(L"僅登入。",L"Identity only. "):tr(L"要求使用 ChatGPT 方案，尚不執行推論。",L"Request plan use without inference. "))+
            tr(L"\r\n系統瀏覽器將開啟 OpenAI。請本人核對帳號與權限。登入資料由 Windows 個人加密保存。切換帳號前請登出。",L"\r\nReview the account and permissions yourself in the browser. Windows protects your session locally. Sign out before switching.");
    }
    if(!notice.empty())return notice;
    return tr(L"實驗性連線 · 預設不連網\r\n\r\n登入與方案授權分開。可直接選方案授權。需本人同意，沒有 API Key 備援。模型清單僅在要求時讀取。僅支援固定測試訊息，不會傳送專案。",L"Experimental · offline by default\r\n\r\nSign-in and plan permission are separate. You can request both via Plan. No API key fallback. Fetch models on demand. Fixed test message only. No project data.");
}
void cloudClick(int id){
    if(id==30){pendingAction=0;settingsPage=!settingsPage;
        if(Cloud::onlineAvailable&&settingsPage&&!connection)registrationState=Cloud::registration();
        showText();return;}
    if(!Cloud::onlineAvailable)return;
    if(connection){if(id==37)cancelCloud();return;}
    if(id!=37&&!permittedAction(id==38?pendingAction:id))return;
    if(id==37){pendingAction=0;showText();return;}
    if(id!=38){
        if(id==34&&SendMessageW(ui[36],CB_GETCURSEL,0,0)==CB_ERR)return;
        pendingAction=id;showText();return;
    }
    if(pendingAction<31||pendingAction>35)return;
    auto work=std::make_shared<CloudJob>();
    work->task=static_cast<Cloud::Task>(pendingAction-31);pendingAction=0;
    int index=int(SendMessageW(ui[36],CB_GETCURSEL,0,0));
    auto run=[work,index,selection=account](std::stop_token appStop){
        std::stop_callback cancel(appStop,[&]{work->stop.request_stop();});
        try{
            work->result=Cloud::execute(work->task,A::Network{},true,selection,index,work->stop.get_token(),
                [work](const std::string& s){std::lock_guard lock(work->guard);work->partial=s.substr(0,512);});
        }catch(A::State state){work->result.status=state;}
        catch(...){work->result.status=A::State::Unavailable;}
        work->done=true;
    };
    if(!SetTimer(panel,3,80,nullptr)||!Application::SharedDataTaskExecutor().Submit(std::move(run),8*1024*1024)){
        KillTimer(panel,3);notice=tr(L"工作佇列忙碌",L"Busy");
    }else connection=work;
    showText();
}
void cloudPoll(){
    if(!connection)return;
    if(!connection->done){
        if(settingsPage&&tab==2&&connection->task==Cloud::Task::Test){
            auto text=connectionText();if(WindowText(ui[15])!=text)SetWindowTextW(ui[15],text.c_str());
        }
        return;
    }
    KillTimer(panel,3);
    auto work=std::exchange(connection,{});
    account=std::move(work->result);
    registrationState=Cloud::registration();
    SendMessageW(ui[36],CB_RESETCONTENT,0,0);
    for(auto& item:account.models)SendMessageW(ui[36],CB_ADDSTRING,0,(LPARAM)wide(item.second+" / "+item.first).c_str());
    if(work->stop.stop_requested())notice=tr(L"已停止等待。已送出的要求可能計入額度，請核對帳號狀態。",L"Stopped. Sent requests may count. Check account status.");
    else if(work->task==Cloud::Task::SignOut&&account.status!=A::State::SignedOut)
        notice=tr(L"登出或撤銷未確認。請檢查 ChatGPT 連結與本機狀態。",L"Sign-out or revocation unconfirmed. Check connected apps and local session.");
    else switch(account.status){
        case A::State::Connected:notice=account.answer.empty()?tr(L"已授權。讀取模型清單後選擇模型。",L"Authorized. Fetch the list and select a model."):tr(L"測試回覆（非研究證據）\r\n",L"Test reply (not evidence)\r\n")+wide(account.answer.substr(0,512));break;
        case A::State::AuthorizationRequired:notice=tr(L"尚未確認方案使用權限。",L"Plan permission not confirmed.");break;
        case A::State::SignedOut:notice=tr(L"尚未登入或登入已失效。",L"Signed out or session expired.");break;
        case A::State::Offline:notice=tr(L"此模式需要網際網路連線才能使用。您仍可正常使用 Basic_S 的所有本機研究功能。",L"This mode requires internet. All local research features remain available.");break;
        case A::State::Denied:notice=tr(L"未完成授權、拒絕或身分驗證失敗。",L"Consent incomplete, denied or identity verification failed.");break;
        case A::State::Blocked:notice=tr(L"政策不允許或其他視窗正使用連線。",L"Policy blocked or connection in use.");break;
        case A::State::Limit:notice=tr(L"方案額度不足，未重送。",L"Usage limit reached. Not retried.");break;
        case A::State::RateLimited:notice=tr(L"服務限流，未重送。",L"Rate limited. Not retried.");break;
        default:notice=tr(L"服務無法使用或逾時。沒有自動重送。",L"Service unavailable or timed out. No retry.");
    }
    if(tab==2&&settingsPage)showText();
}
