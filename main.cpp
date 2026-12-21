// 防止 Windows 標頭檔污染 min/max 巨集，並避開 winsock 與 mysql.h 衝突
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif

#include <wx/wx.h>
#include <memory>

#include "DBHelper.h"
#include "MomoAppFrames.h"

class MyApp : public wxApp {
public:
    bool OnInit() override {
        DBHelper& db = DBHelper::getInstance();
        if (!db.connect("127.0.0.1", "root", "123456", "momo_shop", 3306)) {
            wxString errDetail = wxString::FromUTF8(mysql_error(db.getConnection()));
            wxMessageBox(
                ToWx("無法連線到 MySQL 資料庫！\n請確認本機 MySQL57 或 Docker 的 momo-db 已啟動。\n\n詳細訊息：") + errDetail,
                ToWx("資料庫連線錯誤"), wxOK | wxICON_ERROR);
            return false;
        }

        ShowLogin(nullptr);
        return true;
    }

private:
    void ShowLogin(wxWindow* fromWindow) {
        auto* loginWin = new MomoLoginFrame(
            nullptr,
            [this](std::unique_ptr<User> user, wxWindow* cur) {
                ShowMain(std::move(user), cur);
            }
        );
        loginWin->Show(true);
        SetTopWindow(loginWin);
        if (fromWindow) {
            fromWindow->Destroy();
        }
    }

    void ShowMain(std::unique_ptr<User> user, wxWindow* fromWindow) {
        auto* mainWin = new MomoMainFrame(
            nullptr,
            std::move(user),
            [this](wxWindow* cur) {
                ShowLogin(cur);
            }
        );
        mainWin->Show(true);
        SetTopWindow(mainWin);
        if (fromWindow) {
            fromWindow->Destroy();
        }
    }
};

wxIMPLEMENT_APP(MyApp);