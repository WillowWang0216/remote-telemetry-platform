#pragma once

#define WIN32_LEAN_AND_MEAN

#include <windows.h>
#include <tchar.h>
#include <string>
#include <atlbase.h>
#include <atlstr.h>
#include <atlimage.h>
#include <afxwin.h>
#include <afxext.h>
#include <afxdisp.h>
#include <afxdtctl.h>
#ifndef _AFX_NO_AFXCMN_SUPPORT
#include <afxcmn.h>
#endif
#include <atlbase.h>
#include <atlapp.h>

extern CWinApp theApp;

#include <atlwin.h>
#include <atltypes.h>
#include <atlfile.h>
#include <atlpath.h>
#include <atlsecurity.h>

#include <stdlib.h>
#include <malloc.h>
#include <memory.h>
#include <crtdbg.h>
#include <algorithm>
#include <functional>
#include <iostream>
#include <fstream>
#include <sstream>

#include <WinSock2.h>
#include <MSWSock.h>
#include <ws2tcpip.h>
#pragma comment(lib, "ws2_32.lib")

#include <GdiPlus.h>
#pragma comment(lib, "Gdiplus.lib")
