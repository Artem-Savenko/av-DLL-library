// ====== This project was created from "AvApp" template 
// ====== version with dialog 1.1.0 (released 02.04.2021).
// ====== Created: 4/6/2021 8:00:29 PM
// ====== 
// ====== <3 WinAPI <3
/*
    Depends on "av.dll" library version x.x.xx
    No! This is Testing app for this lib
*/

#define getCtl(id) GetDlgItem(mainWnd, id)

#include <windows msg names.h>
#include "../res/rc files/resource.h"
#include <av.h>
#include <assert.h>
#include <windows.h>
#include <windowsx.h>

// ### global variables
HWND mainWnd;
AvTitleBtn toggleTopmostBtn;
AvTitleBtn toTrayBtn;
const wchar_t appName[] = L"AVlib Tester";
HICON appIcon = LoadIcon(GetModuleHandle(0), MAKEINTRESOURCE(IDI_ICBLUE));
AvIni ini(L"settings.ini");

// ### function declarations / definitions
BOOL CALLBACK mainDialogProc(HWND hwnd, UINT message, WPARAM wparam, LPARAM lparam);
void onInitDialog(HWND hwnd);
void onDestroy();
void onTestClicked();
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
BOOL CALLBACK mainDialogProc(HWND hwnd, UINT message, WPARAM wparam, LPARAM lparam)
{
    switch (message)
    {
        case WM_INITDIALOG:         onInitDialog(hwnd);         return true;
        case WM_COMMAND:            onCommand(wparam, lparam);  return 0;
    }

    return false; // we return TRUE (nonzero) if we processe a message 
                  // and FALSE (0) if we do not.
}

void onInitDialog(HWND hwnd)
{
    mainWnd = hwnd;
    SendMessage(hwnd, WM_SETICON, ICON_BIG, (LPARAM) appIcon);

    toggleTopmostBtn.createToggleTopmost(hwnd, 1);
    toTrayBtn.createToTray(hwnd, 2);
}

void onDestroy()
{
    DestroyIcon(appIcon);
    EndDialog(mainWnd, 0);
}

void onTestClicked()
{

}

void onCommand(WPARAM wparam, LPARAM lparam)
{
    UNREFERENCED_PARAMETER(lparam); // hwnd to spare

    uint controlID = LOWORD(wparam);
    switch(controlID)
    {
        case IDC_TEST:
            onTestClicked();
            break;
        case IDCANCEL:
        case IDOK:
            onDestroy();
            break;
        case IDC_WRITE:
        {
            byte stuff[8] = {11, 255, 11, 255, 4, 200, 4, 200 };
            ini.saveBoolean(L"xyz", 1);
        } break;
        case IDC_READ:
        {
            bool res;
            res =
                ini.loadBoolean(L"xyz", true);
            //int a=0;
        } break;
    }
}
