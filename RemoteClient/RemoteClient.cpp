#include "pch.h"
#include "framework.h"
#include "RemoteClient.h"
#include "ClientController.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif


BEGIN_MESSAGE_MAP(CRemoteClientApp, CWinApp)
    ON_COMMAND(ID_HELP, &CWinApp::OnHelp)
END_MESSAGE_MAP()


CRemoteClientApp::CRemoteClientApp()
{
    m_dwRestartManagerSupportFlags = AFX_RESTART_MANAGER_SUPPORT_RESTART;
}


CRemoteClientApp theApp;


BOOL CRemoteClientApp::InitInstance()
{
    INITCOMMONCONTROLSEX InitCtrls;
    InitCtrls.dwSize = sizeof(InitCtrls);
    InitCtrls.dwICC = ICC_WIN95_CLASSES;
    InitCommonControlsEx(&InitCtrls);

    CWinApp::InitInstance();

    AfxEnableControlContainer();

    CShellManager *pShellManager = new CShellManager;

    CMFCVisualManager::SetDefaultManager(RUNTIME_CLASS(CMFCVisualManagerWindows));

    SetRegistryKey(_T("AppWizard Local App"));

    CClientController::getInstance()->InitController();
    INT_PTR nResponse = CClientController::getInstance()->Invoke(m_pMainWnd);

    if (nResponse == IDOK)
    {
    }
    else if (nResponse == IDCANCEL)
    {
    }
    else if (nResponse == -1)
    {
        TRACE(traceAppMsg, 0, "Warning: Dialog creation failed. App will exit.\n");
        TRACE(traceAppMsg, 0, "Warning: If MFC controls on dialog, cannot use #define _AFX_NO_MFC_CONTROLS_IN_DIALOGS.\n");
    }

    if (pShellManager != nullptr)
    {
        delete pShellManager;
        TRACE("shell manager deleted\n");
    }

#if !defined(_AFXDLL) && !defined(_AFX_NO_MFC_CONTROLS_IN_DIALOGS)
    ControlBarCleanUp();
#endif

    return FALSE;
}
