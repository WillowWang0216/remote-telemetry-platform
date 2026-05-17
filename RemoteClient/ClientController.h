#pragma once
#include "ClientSocket.h"
#include "CWatchDialog.h"
#include "RemoteClientDlg.h"
#include "StatusDlg.h"
#include <map>
#include "resource.h"
#include "LabTool.h"


#define WM_SHOW_STATUS (WM_USER+3)
#define WM_SHOW_WATCH (WM_USER+4)
#define WM_SEND_MESSAGE (WM_USER+0x1000)


class CClientController
{
public:
    static CClientController* getInstance();
    int InitController();
    int Invoke(CWnd*& pMainWnd);
    void UpdateAddress(int nIP, int nPort) {
        CClientSocket::getInstance()->UpdateAddress(nIP, nPort);
    }
    int DealCommand() {
        return CClientSocket::getInstance()->DealCommand();
    }
    void CloseSocket() {
        CClientSocket::getInstance()->CloseSocket();
    }

    // 1=get drivers, 2=list files, 3=run file, 4=download file, 5=mouse, 6=screen, 7=lock, 8=unlock, 9=delete file, 1981=test
    bool SendCommandPacket(
        HWND hWnd,
        int nCmd,
        bool bAutoClose = true,
        BYTE* pData = NULL,
        size_t nLength = 0,
        WPARAM wParam = 0);


    int GetImage(CImage& image) {
        CClientSocket* pClient = CClientSocket::getInstance();
        return CLabTool::Bytes2Image(image, pClient->GetPacket().strData);
    }
    void DownloadEnd();
    int DownFile(CString strPath);
    void StartWatchScreen();
protected:
    void threadWatchScreen();
    static void threadWatchScreen(void* arg);
    CClientController():
        m_statusDlg(&m_remoteDlg),
        m_watchDlg(&m_remoteDlg)
    {
        m_isClosed = true;
        m_hThreadWatch = INVALID_HANDLE_VALUE;
        m_hThread = INVALID_HANDLE_VALUE;
        m_nThreadID = -1;
    }
    ~CClientController() {
        WaitForSingleObject(m_hThread, 100);
    }
    void threadFunc();
    static unsigned _stdcall threadEntry(void* arg);
    static void releaseInstance() {
        TRACE("CClientController has been called!\r\n");
        if (m_instance != NULL) {
            delete m_instance;
            m_instance = NULL;
            TRACE("CClientController has released!\r\n");
        }
    }

    LRESULT OnShowStatus(UINT nMsg, WPARAM wParam, LPARAM lParam);
    LRESULT OnShowWatcher(UINT nMsg, WPARAM wParam, LPARAM lParam);
private:
    typedef struct MsgInfo{
        MSG msg;
        LRESULT result;
        HANDLE hEvent;
        MsgInfo(MSG m) {
            result = 0;
            memcpy(&msg, &m, sizeof(MSG));
        }
        MsgInfo(const MsgInfo& m) {
            result = m.result;
            memcpy(&msg, &m.msg, sizeof(MSG));
        }
        MsgInfo& operator=(const MsgInfo& m) {
            if (this != &m) {
                result = m.result;
                memcpy(&msg, &m.msg, sizeof(MSG));
            }
            return *this;
        }
    }MSGINFO;
    typedef LRESULT(CClientController::* MSGFUNC)(UINT nMsg, WPARAM wParam, LPARAM lParam);
    static std::map<UINT, MSGFUNC> m_mapFunc;
    CWatchDialog m_watchDlg;
    CRemoteClientDlg m_remoteDlg;
    CStatusDlg m_statusDlg;
    HANDLE m_hThread;
    HANDLE m_hThreadWatch;
    bool m_isClosed;
    CString m_strRemote;
    CString m_strLocal;
    unsigned  m_nThreadID;
    static CClientController* m_instance;
    class CHelper {
    public:
        CHelper() {
        }
        ~CHelper() {
            CClientController::releaseInstance();
        }
    };
    static CHelper m_helper;
};
