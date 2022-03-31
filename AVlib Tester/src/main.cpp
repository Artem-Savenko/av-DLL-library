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
AvTitleBtn toggleTopmostBtn;
AvTitleBtn toTrayBtn;
const wchar_t appName[] = L"AVlib Tester";
HICON appIcon = LoadIcon(GetModuleHandle(0), MAKEINTRESOURCE(IDI_ICBLUE));
AvIni ini(L"settings.ini");
AvTooltip* tooltipWrite = nullptr;
AvListView* lv = nullptr;
AvWndWrap* mainWndWr = nullptr; // delete it AFTER destroying wnd it holds


// ### function declarations / definitions
BOOL CALLBACK mainDialogProc(HWND hwnd, UINT message, WPARAM wparam, LPARAM lparam);
LRESULT CALLBACK editProccc(HWND hwnd, UINT message, WPARAM wparam, 
                            LPARAM lparam)
{
    switch(message)
    {
        case WM_MOUSEWHEEL:
            return 0;
        default:
            break;
    }
    return CallWindowProc(lv->getOldProc(), hwnd, message, wparam, lparam);
}

void onInitDialog(HWND hwnd);
void onDestroy();
void OnTestClicked();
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
        case WM_INITDIALOG:     onInitDialog(hwnd);         return true;
        case WM_COMMAND:        onCommand(wparam, lparam);  return 0;
    }

    return false; // we return TRUE (nonzero) if we processe a message 
                  // and FALSE (0) if we do not.
}

void onInitDialog(HWND hwnd)
{
    toggleTopmostBtn.createToggleTopmost(hwnd, 1);
    toTrayBtn.createToTray(hwnd, 2);

    mainWnd = hwnd;
    lv = new AvListView(ctl(IDC_LIST));
    lv->setExStyle(LVS_EX_FULLROWSELECT);

    
    // test stuff
    lv->setMsgEvent(WM_RBUTTONDOWN, [](WPARAM,LPARAM,void*) 
        {
        // when app starts, lv won't be subclassed.
        // right click to subclass it
            static bool bo = false;
            bo = !bo;

            if(bo)
                lv->setWndProcedure(editProccc);
            else
                lv->deleteWndProcedure();
        }
      );

    OnTestClicked();

    SendMessage(hwnd, WM_SETICON, ICON_BIG, (LPARAM) appIcon);

    tooltipWrite = new AvTooltip(avInst, ctl(IDC_WRITE), L"I am a write button!");
}

void onDestroy()
{
    delete tooltipWrite;
    DestroyIcon(appIcon);
    EndDialog(mainWnd, 0);
    delete lv;
    delete mainWndWr;
}


void OnTestClicked()
{
    static bool initiated = false;

    if(!initiated)
    {
        initiated = true;
        lv->addColumn(L"Name");
        lv->addColumn(L"Phone");
        lv->addColumn(L"333");
        lv->addColumn(L"444");
        lv->setColumnWidth(1, 115);
    
        lv->addItem(L"1. Achacha wood", 0);
        lv->setItem(L"1sss", 0, 1);
        lv->addItem(L"2222", 1);
        lv->setItem(L"2sss", 1, 1);
        lv->addItem(L"3. zoo", 2);
        lv->setItem(L"3sss", 2, 1);
        lv->addItem(L"4. Achacha wood", 3);
        lv->setItem(L"4sss", 3, 1);
        lv->addItem(L"5. Achacha wood", 4);
        lv->setItem(L"5sss", 4, 1);

        lv->setSelIndex(3);
    }
}

void onCommand(WPARAM wparam, LPARAM lparam)
{
    UNREFERENCED_PARAMETER(lparam); // hwnd to spare
    static int n = 0;
    n +=3 ;

    uint controlID = LOWORD(wparam);
    switch(controlID)
    {
        case IDC_TEST:
            OnTestClicked();
            break;
        case IDCANCEL:
        case IDOK:
            onDestroy();
            break;
        case IDC_WRITE:
        {
            lv->setX(n);
            avPrint << "n=" << n << " getx=" << mainWndWr->getX() << av::endl;
        } break;
        case IDC_READ:
        {
            mainWndWr->setPos({n, n -10});
        } break;
    }
}
