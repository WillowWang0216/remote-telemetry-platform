#pragma once

#ifndef __AFXWIN_H__
    #error "include 'pch.h' before this file"
#endif

#include "resource.h"


class CRemoteClientApp : public CWinApp
{
public:
    CRemoteClientApp();

public:
    virtual BOOL InitInstance();

    DECLARE_MESSAGE_MAP()
};

extern CRemoteClientApp theApp;
