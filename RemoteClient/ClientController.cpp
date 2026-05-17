#include "pch.h"
#include "ClientController.h"
#include "RemoteClientDlg.h"

CClientController* CClientController::m_instance = NULL;
CClientController::CHelper CClientController::m_helper;
std::map<UINT, CClientController::MSGFUNC> CClientController::m_mapFunc;

CClientController* CClientController::getInstance() {
    if (m_instance == NULL) {
        m_instance = new CClientController();
    }
    return m_instance;
}

int CClientController::InitController()
{
    struct {
        UINT msg;
        MSGFUNC func;
    } funcs[] = {
        {WM_SHOW_STATUS, &CClientController::OnShowStatus},
        {WM_SHOW_WATCH, &CClientController::OnShowWatcher},
        {0, NULL}
    };
    for (int i = 0; funcs[i].msg != 0; i++) {
        m_mapFunc.insert(std::pair<UINT, MSGFUNC>(funcs[i].msg, funcs[i].func));
    }
    m_hThread = (HANDLE)_beginthreadex(NULL, 0, &CClientController::threadEntry, this, 0, &m_nThreadID);
    return 0;
}

int CClientController::Invoke(CWnd*& pMainWnd)
{
    pMainWnd = &m_remoteDlg;
    INT_PTR ret = m_remoteDlg.DoModal();
    return (int)ret;
}

unsigned CClientController::threadEntry(void* arg)
{
    CClientController* thiz = (CClientController*)arg;
    thiz->threadFunc();
    _endthreadex(0);
    return 0;
}

void CClientController::threadFunc()
{
    MSG msg;
    while (::GetMessage(&msg, NULL, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
        if (m_mapFunc.find(msg.message) != m_mapFunc.end()) {
            (this->*m_mapFunc[msg.message])(msg.message, msg.wParam, msg.lParam);
        }
    }
}

LRESULT CClientController::OnShowStatus(UINT nMsg, WPARAM wParam, LPARAM lParam)
{
    return 0;
}

LRESULT CClientController::OnShowWatcher(UINT nMsg, WPARAM wParam, LPARAM lParam)
{
    return 0;
}

bool CClientController::SendCommandPacket(
    HWND hWnd,
    int nCmd,
    bool bAutoClose,
    BYTE* pData,
    size_t nLength,
    WPARAM wParam)
{
    CPacket pack(nCmd, pData, nLength);
    return CClientSocket::getInstance()->SendPacket(hWnd, pack, bAutoClose, wParam);
}

void CClientController::DownloadEnd()
{
}

int CClientController::DownFile(CString strPath)
{
    std::string strRemoteFile = (LPCSTR)strPath;
    m_strRemote = strPath;
    int nIndex = strPath.ReverseFind('\\');
    if (nIndex >= 0) {
        m_strLocal = strPath.Right(strPath.GetLength() - nIndex - 1);
    }
    FILE* pFile = NULL;
    errno_t err = fopen_s(&pFile, (LPCSTR)m_strLocal, "wb");
    if (err != 0 || pFile == NULL) {
        MessageBox(NULL, _T("Cannot create local file."), _T("Error"), MB_ICONERROR);
        return -1;
    }
    SendCommandPacket(m_remoteDlg.GetSafeHwnd(), 4, false, (BYTE*)(LPCSTR)strRemoteFile, strRemoteFile.size(), (WPARAM)pFile);
    return 0;
}

void CClientController::threadWatchScreen(void* arg)
{
    CClientController* thiz = (CClientController*)arg;
    thiz->threadWatchScreen();
}

void CClientController::threadWatchScreen()
{
    while (!m_isClosed) {
        CClientSocket* pClient = CClientSocket::getInstance();
        int ret = pClient->DealCommand();
        if (ret > 0) {
            switch (ret) {
            case 6:
            {
                int imgRet = GetImage(m_watchDlg.GetImage());
                if (imgRet == 0) {
                    m_watchDlg.SetImageStatus(true);
                }
                break;
            }
            }
        }
        else {
            break;
        }
        Sleep(100);
    }
}

void CClientController::StartWatchScreen()
{
    if (m_isClosed) {
        m_isClosed = false;
        m_watchDlg.Create(IDD_DLG_WATCH, &m_remoteDlg);
        m_watchDlg.ShowWindow(SW_SHOW);
        m_hThreadWatch = (HANDLE)_beginthreadex(NULL, 0, (unsigned(__stdcall*)(void*))&threadWatchScreen, this, 0, NULL);
        SendCommandPacket(m_watchDlg.GetSafeHwnd(), 6, false, NULL, 0, 0);
    }
}
