// ====== This project was created from "AvApp" template 
// ====== version with dialog 1.1.0 (released 02.04.2021).
// ====== Created: 4/6/2021 8:00:29 PM
// ====== 
// ====== <3 WinAPI <3
/*
    Depends on "av.dll" library version x.x.xx
    No! This is Testing app for this lib
*/

// manifest for supporting themes
#pragma comment(linker,"\"/manifestdependency:type='win32' \
name='Microsoft.Windows.Common-Controls' version='6.0.0.0' \
processorArchitecture='*' publicKeyToken='6595b64144ccf1df' language='*'\"")

#include <windows msg names.h>
#include "../res/rc files/resource.h"
#include "av.h"
#include <assert.h>
#include <windows.h>
#include <windowsx.h>

#define ctl(id) GetDlgItem(mainWnd, id)

// ### global variables
HWND mainWnd;
AvTitleBtn f;
AvWndWrap* mainWndWrap{};
const wchar_t appName[] = L"AVlib Tester";
HICON appIcon = LoadIcon(GetModuleHandle(0), MAKEINTRESOURCE(IDI_ICBLUE));


// ### function declarations / definitions
INT_PTR CALLBACK mainDialogProc(HWND hwnd, UINT message, WPARAM wparam, LPARAM lparam);

void onInitDialog(HWND hwnd);
void onDestroy();
void onCommand(WPARAM wparam, LPARAM lparam);

// ### application main entry point
int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE, char* args, int nCmdShow)
{
    UNREFERENCED_PARAMETER(nCmdShow);
    UNREFERENCED_PARAMETER(args);

    DialogBoxW(hInstance, MAKEINTRESOURCE(IDD_DIALOG_MAIN), 0, mainDialogProc);
    return 0;
}

// ### window procedure definition
INT_PTR CALLBACK mainDialogProc(HWND hwnd, UINT message, WPARAM wparam, LPARAM lparam)
{
    switch (message)
    {
        case WM_INITDIALOG:     onInitDialog(hwnd);         return true;
        case WM_COMMAND:        onCommand(wparam, lparam);  return 0;
    }

    return false; // we return TRUE (nonzero) if we processe a message 
                  // and FALSE (0) if we do not.
}

void onInitDialog(HWND hwnd)
{
    mainWnd = hwnd;
    mainWndWrap = new AvWndWrap{hwnd};
    mainWndWrap->setMsgEvent(WM_MOUSEMOVE,
                             [](WPARAM, LPARAM l, void*){
       int xPos = GET_X_LPARAM(l);
       int yPos = GET_Y_LPARAM(l);
       avPrint << AvPoint(xPos, yPos) << av::endl;
    });
}

void onDestroy()
{
    delete mainWndWrap;
    EndDialog(mainWnd,0);
} 

void onCommand(WPARAM wparam, LPARAM)
{
    uint controlID = LOWORD(wparam);
    switch(controlID)
    {
        case IDC_WRITE:
            mainWndWrap->deleteMsgEvent(WM_MOUSEMOVE);
            break;
        case IDCANCEL:
        case IDOK:
            onDestroy();
            break;
    }
}
