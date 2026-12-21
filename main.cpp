#include <wx/wx.h>
#include <wx/msgdlg.h>
#include <memory>
#include <string>

#include "DBHelper.h"
#include "MomoAppFrames.h"

class MyApp : public wxApp {
public:
    bool OnInit() override {
        if (!DBHelper::getInstance().connect()) {
            MYSQL* conn = DBHelper::getInstance().getConnection();
            std::string err = conn ? mysql_error(conn) : "無法初始化 MySQL 連線";
            wxMessageBox(
                ToWx("資料庫連線失敗！\n請確認 Docker / MySQL 服務與 momo_shop 資料庫已啟動。\n\n錯誤資訊：") +
                ToWx(err),
                ToWx("連線錯誤"),
                wxOK | wxICON_ERROR
            );
            return false;
        }

        ShowLogin();
        return true;
    }

private:
    void ShowLogin() {
        wxFrame* oldFrame = m_currentFrame;
        auto* login = new MomoLoginFrame(nullptr, [this](std::unique_ptr<User> user) {
            ShowMain(std::move(user));
            });
        m_currentFrame = login;
        SetTopWindow(login);
        login->Show(true);
        if (oldFrame) {
            oldFrame->Hide();
            oldFrame->Destroy();
        }
    }

    void ShowMain(std::unique_ptr<User> user) {
        wxFrame* oldFrame = m_currentFrame;
        auto* mainFrame = new MomoMainFrame(nullptr, std::move(user), [this]() {
            ShowLogin();
            });
        m_currentFrame = mainFrame;
        SetTopWindow(mainFrame);
        mainFrame->Show(true);
        if (oldFrame) {
            oldFrame->Hide();
            oldFrame->Destroy();
        }
    }

    wxFrame* m_currentFrame = nullptr;
};

wxIMPLEMENT_APP(MyApp);