// manifest for supporting themes
#pragma comment(linker,"\"/manifestdependency:type='win32' name='Microsoft.Windows.Common-Controls' version='6.0.0.0' processorArchitecture='*' publicKeyToken='6595b64144ccf1df' language='*'\"")

#define AV_EXPORT

#include <windowsx.h>
#include <dwmapi.h>
#include <ShlObj.h>
#include <av.h>
#include <exception>
#include <assert.h>
#include <vsstyle.h>
#include <string>
#include <Shlwapi.h>
#include <CommCtrl.h>
#include <HtmlHelp.h>
#include <time.h> // avDebug: for measuring time
#include <VersionHelpers.h>
#include <typeinfo>

// static members...
std::vector <AvTitleBtn*>* AvTitleBtn::titleBtns = nullptr;
std::vector <HICON>* AvTitleBtn::defaultIcons = nullptr;
TRACKMOUSEEVENT AvTitleBtn::trackMouseEvent;
HHOOK AvTitleBtn::hook = 0;
HHOOK AvTrayIcon::hook = 0;
std::vector<AvTrayIcon*>* AvTrayIcon::trayIcons = nullptr;
const uint AvTrayIcon::AM_TASKBARCREATED = RegisterWindowMessageW(L"TaskbarCreated");
uint AvTrayIcon::objectsCreated = 0;
uint AvDoubleBuffer::mWidth{0};
uint AvDoubleBuffer::mHeight{0};
HDC  AvDoubleBuffer::mHdcDest{0};
HDC  AvDoubleBuffer::mHdcMem{0};
HBITMAP AvDoubleBuffer::mHBmp{0};
HBRUSH AvDoubleBuffer::mBrush = CreateSolidBrush(av::pink);
HFONT defaultDialogFont{privFuncs::createDefaultFont()};

// =====================================

bool av::isClassicThemeOn()
{
    BOOL aeroIsOn;
    DwmIsCompositionEnabled(&aeroIsOn);
    
    return !aeroIsOn && av::isCurrentThemeNameEmpty();
}

bool av::isCurrentThemeNameEmpty()
{
    std::wstring themeName = av::getCurrentThemeName();
    return themeName.size() == 0;
}

bool av::isTopMost(HWND hwnd)
{
    return GetWindowExStyle(hwnd) & WS_EX_TOPMOST;
}

bool av::isWndHovered(HWND hwnd)
{
    RECT wndRect;
    GetWindowRect(hwnd, &wndRect);

    return PtInRect(&wndRect, av::getMousePos());
}

std::wstring av::getExePath()
{
    wchar_t buffer[MAX_PATH];
    GetModuleFileNameW(0, buffer, MAX_PATH);
    return buffer;
}

cwstr av::getAbsPath(cwstr relPath)
{
    static WCHAR buff[2048]{0};
    buff[0] = 0;
    GetFullPathName(relPath, DWORD(std::size(buff)), buff, 0);

    return {buff};
}

cwstr av::delFileName(cwstr pathWithFile)
{
    static WCHAR buff[MAX_PATH]{0};
    lstrcpyW(buff, pathWithFile);
    PathRemoveFileSpec(buff);
    
    return buff;
}

std::wstring av::getExeDir()
{
    wchar_t exeDir[MAX_PATH] = {0}; // avTodo: support directories longer than 260 chars
    lstrcpyW(exeDir, getExePath().c_str());
    PathRemoveFileSpecW(exeDir);

    return exeDir;
}

std::wstring av::getEditText(HWND edit)
{
    static wchar_t text[2048] = {0};
    text[0] = 0;
    Edit_GetText(edit, text, 2048);
    return text;
}

std::wstring av::getCurrentThemeName()
{
    wchar_t themeName[1024] = {L'0'};
    GetCurrentThemeName(themeName, 1024, 0, 0, 0, 0);
    
    return themeName;
}

POINT av::getMousePos()
{
    POINT pos;
    GetCursorPos(&pos);
    return pos;
}

int av::getWndWidth(HWND hwnd)
{
    RECT wndRect;
    GetWindowRect(hwnd, &wndRect);
    return wndRect.right -wndRect.left;
}

int av::getWndHeight(HWND hwnd)
{
    RECT wndRect;
    GetWindowRect(hwnd, &wndRect);
    return wndRect.bottom -wndRect.top;
}

RECT av::getWndRect(HWND hwndcoordMode)
{
    RECT rect;
    GetWindowRect(hwndcoordMode, &rect);         
    return rect;
}

RECT av::getCloseBtnRect(HWND hwnd)
{
    TITLEBARINFOEX titleBarInfo = { sizeof(titleBarInfo), 0, 0, 0 };
    SendMessage(hwnd, WM_GETTITLEBARINFOEX, 0, (LPARAM) &titleBarInfo);

    // * for classic "XP" themes we need to adjust rectangle a bit
    if(av::isClassicThemeOn())
    {
        InflateRect(&titleBarInfo.rgrect[5], -2, -3);   // 5 stands for Close button
        OffsetRect(&titleBarInfo.rgrect[5], -1, 0); // move a bit!
    }
    
    return titleBarInfo.rgrect[5]; 
}

SIZE av::getCloseBtnSize(HWND hwnd)
{
    RECT closeBtn = getCloseBtnRect(hwnd);
    return { closeBtn.right -closeBtn.left, closeBtn.bottom -closeBtn.top };
}

HICON av::getExeIcon()  // avTodo: get icon from any HWND!
{
    const std::wstring exePath = av::getExePath().c_str();
    return ExtractIconW(GetModuleHandle(0), exePath.c_str(), 0);
}

RECT av::getMinimizeBtnRect(HWND hwnd)
{
    TITLEBARINFOEX titleBarInfo = { sizeof(titleBarInfo), 0, 0, 0 };
    SendMessage(hwnd, WM_GETTITLEBARINFOEX, 0, (LPARAM) &titleBarInfo);

    // * for classic "XP" themes we need to adjust rectangle a bit
    if(av::isClassicThemeOn())
        InflateRect(&titleBarInfo.rgrect[2], -2, -3);   // 2 stands for Minimize button
    
    return titleBarInfo.rgrect[2]; 
}

SIZE av::getMinimizeBtnSize(HWND hwnd)
{
    RECT minimizeBtn = getMinimizeBtnRect(hwnd);
    return { minimizeBtn.right -minimizeBtn.left, minimizeBtn.bottom -minimizeBtn.top };
}


AvPrint &AvPrint::operator<<(char *str)
{
    OutputDebugStringA(str);
    return *this;
}
AvPrint &AvPrint::operator<<(wchar_t *str)
{
    OutputDebugStringW(str);
    return *this;
}

AvPrint& AvPrint::operator<<(const char& c)
{
    static CHAR buff[2]{ 0 };
    buff[0] = c;
    buff[1] = 0;

    OutputDebugStringA(buff);
    return *this;
}

AvPrint& AvPrint::operator<<(const wchar_t& wc)
{
    static WCHAR buff[2]{0};
    buff[0] = wc;
    buff[1] = 0;

    OutputDebugStringW(buff);
    return *this;
}

AvPrint &AvPrint::operator<<(const char *str)
{
    OutputDebugStringA(str);
    return *this;
}
AvPrint &AvPrint::operator<<(const wchar_t *str)
{
    OutputDebugStringW(str);
    return *this;
}

AvPrint &AvPrint::operator<<(const std::string &str)
{
    OutputDebugStringA(str.c_str());
    return *this;
}

AvPrint &AvPrint::operator<<(const std::wstring &str)
{
    OutputDebugStringW(str.c_str());
    return *this;
}

AvPrint &AvPrint::operator<<(bool boolean)
{
    OutputDebugStringW(boolean ? L"True" : L"False");
    return *this;
}

AvPrint &AvPrint::operator<<(const POINT &point)
{
    std::wstring str = av::numToStr(point.x);

    OutputDebugStringW(L"x: ");
    OutputDebugStringW(str.c_str());
    OutputDebugStringW(L", y: ");
    str = av::numToStr(point.y);
    OutputDebugStringW(str.c_str());

    return *this;
}

AvPrint &AvPrint::operator<<(const RECT &rect)
{
    for(int i=0; i < 4; i++)
    {
        switch (i)
        {
            case 0: OutputDebugStringW(L"l:");  break;
            case 1: OutputDebugStringW(L"t:");  break;
            case 2: OutputDebugStringW(L"r:");  break;
            case 3: OutputDebugStringW(L"b:");  break;
        }

        std::wstring str = av::numToStr(*(&rect.left +i));
        OutputDebugStringW(str.c_str());
        
        OutputDebugStringW(i != 3 ? L", " : 0);
    }

    return *this;
}

AvPrint &AvPrint::operator<<(const HWND &wnd)
{
    std::wstring str = av::numToStr((ULONG64)wnd, 16);
    OutputDebugStringW(str.c_str());
    return *this;
}

AvPrint& AvPrint::printCount()
{
    ++count;
    *this << count << av::endl;
    return *this;
}

void av::toggleTopMostStyle(HWND wnd)
{
    SetWindowPos(wnd, isTopMost(wnd) ? HWND_NOTOPMOST : HWND_TOPMOST,
                 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE);
}

cwstr av::getClipboardText()    ///FIXME can't return rvalue!!!!!!!!
{
    // for now we only support text
    if( !IsClipboardFormatAvailable(CF_UNICODETEXT))
        return L"";

    if(!OpenClipboard(NULL))
        return L"";

    HGLOBAL global = GetClipboardData(CF_UNICODETEXT);
    static std::wstring str;
    str = L"";
    if(global)
    {
        str = static_cast<cwstr>(GlobalLock(global));
        if(str.length())
            GlobalUnlock(global);
    }

    CloseClipboard();

    return str.c_str();
}

// you must call bitBlt after you finish drawing
HDC AvDoubleBuffer::getMemDC(const HDC& hdcDest, const uint& width, const uint& height)
{
    mHdcDest = hdcDest;

    // find out the dc dimensions
    mWidth = width;
    mHeight = height;

    mHdcMem = CreateCompatibleDC(hdcDest);
    mHBmp = CreateCompatibleBitmap(hdcDest, mWidth, mHeight);
    SelectObject(mHdcMem, mHBmp);

    SelectObject(mHdcMem, mBrush); // "erase" bg
    Rectangle(mHdcMem, 0, 0, mWidth, mHeight);

    return mHdcMem;
}

 // don't forget to release/delete your DC
void AvDoubleBuffer::bitBlt(const HDC& hdcDest)
{
    // hdcDest param is just for reminding user where they draw
    (void)hdcDest;

    BitBlt(mHdcDest, 0, 0, mWidth, mHeight, 
           mHdcMem, 0, 0, SRCCOPY);
    DeleteDC(mHdcMem);
    DeleteObject(mHBmp);
}

bool av::isKeyDown(int vkCode)
{
    return GetAsyncKeyState(vkCode) & 0xF000;
}

bool av::strContains(const TCHAR *str, TCHAR wantedChar)
{
    uint maxStrLen = 10000;
    for(uint i=0; i < maxStrLen; i++)
        if(str[i] == 0)
            return false;
        else if(str[i] == wantedChar)
            return true;

    assert("String had not a null-end character");
    return false;
}

av::Modifier av::getModifiers()
{
    int pressedMods = 0;
    // avTodo: distinct between LShift and RShift
    
    if(isKeyDown(VK_MENU))
        pressedMods |= Modifier::alt;
    if(isKeyDown(VK_SHIFT))
        pressedMods |= Modifier::shift;
    if(isKeyDown(VK_CONTROL))
        pressedMods |= Modifier::ctrl;
    if(isKeyDown(VK_LWIN) || isKeyDown(VK_RWIN))
        pressedMods |= Modifier::win;

    return (Modifier)pressedMods;
}

std::wstring av::getTempPath()
{
    static WCHAR buff[1024]{0};
    buff[0] = 0;
    GetTempPath(DWORD(std::size(buff)), buff);
    return {buff};
}

HWND av::createWnd(const AvCreateOpts& opts)
{
    return CreateWindowEx(opts.cs.dwExStyle, opts.cs.lpszClass,
                          opts.cs.lpszName, opts.cs.style,
                          opts.cs.x, opts.cs.y, opts.cs.cx, opts.cs.cy,
                          opts.cs.hwndParent, opts.cs.hMenu, 
                          opts.cs.hInstance, opts.cs.lpCreateParams);
}

void av::copyToClipboard(cwstr string)
{
    std::size_t byteCount = (std::size_t(lstrlenW(string)) +1) *sizeof(wchar_t); // +1 for "NULL"
    
    HGLOBAL hGlobal = GlobalAlloc(GMEM_MOVEABLE, byteCount);
    if(hGlobal) 
    {
        memcpy(GlobalLock(hGlobal), string, byteCount);
        GlobalUnlock(hGlobal);

        if(!OpenClipboard(NULL))
            return;

        EmptyClipboard();
        SetClipboardData(CF_UNICODETEXT, hGlobal);
    }

    CloseClipboard();
}

void av::createDir(cwstr path)
{
    assert (lstrlenW(path) < 248 
            && "Can't create dir because path is too long!");
    SHCreateDirectoryExW(0, path, 0);
}

void av::msg(cwstr text, HWND owner)
{
    MessageBox(owner, text, L"av::msg", MB_ICONINFORMATION);
}

void AvTitleBtn::onDllAttach()
{
    titleBtns = new std::vector <AvTitleBtn*> ();
    loadDefaultIcons();
    installHook();
    CoInitialize(0); // for ctrl+backspace in edits

    trackMouseEvent.cbSize = sizeof(trackMouseEvent);
    trackMouseEvent.dwFlags = TME_LEAVE;
    trackMouseEvent.dwHoverTime = 0;
}

AvTitleBtn::AvTitleBtn()
{ 
    hwnd = 0;
    trayIcon = nullptr;
    
    titleBtns->push_back(this);
}

void AvTitleBtn::createToggleTopmost(HWND owner, int btnPosFromRight)
{
    create(owner, GetModuleHandle(0), btnPosFromRight, 
           (void(*)())DefFunctions::ToggleTopmostFunc, 0);
}

// use icons with size 10x10
void AvTitleBtn::setIcon(HICON Icon)
{
    if(icon == Icon)  // nothing changes
        return;

    // load default
    if(Icon && (UINT64)Icon <= DefIcons::Last)
    {
        int index = int(LONG64(Icon) - DefIcons::First);
        assert (index >= 0 && uint(index) <= defaultIcons->size());
        icon = defaultIcons->at(index);
    }
    else 
        icon = Icon;
}

void AvTitleBtn::draw(av::BtnState btnState)
{
    if(IsWindowVisible(hwndOwner) != IsWindowVisible(hwnd))
        ShowWindow(hwnd, IsWindowVisible(hwndOwner) ? SW_SHOW : SW_HIDE);

    using namespace av;
    ValidateRect(hwnd, nullptr);

    // begin drawing
    HDC hdcDest = GetWindowDC(hwnd);
    HDC hdcMem = AvDoubleBuffer::getMemDC(hdcDest, 
                                          av::getWndWidth(hwnd), av::getWndHeight(hwnd));

    if(av::isClassicThemeOn())
        drawClassicBtn(hdcMem, btnState);
    else
        drawAeroBtn(hdcMem, btnState);

    drawIcon(hdcMem, icon);

    // finish drawing
    AvDoubleBuffer::bitBlt(hdcDest);
    ReleaseDC(hwnd, hdcDest);
}

bool AvTitleBtn::isDefaultToggleTopMost()
{
    return ULONG_PTR (onClickFunc) == DefFunctions::ToggleTopmostFunc;
}

void AvTitleBtn::drawClassicBtn(HDC hdc, av::BtnState btnState)
{
    using namespace av;
    RECT rect = {0, 0, getWndWidth(hwnd), getWndHeight(hwnd)};

    DrawFrameControl(hdc, &rect, DFC_CAPTION, btnState == Pushed ? DFCS_PUSHED : 0);
    
    // "erase" the X from button face
    InflateRect(&rect, -2, -2);
    if(GetSysColorBrush(COLOR_BTNFACE))
        FillRect(hdc, &rect, GetSysColorBrush(COLOR_BTNFACE));
}

void AvTitleBtn::drawAeroBtn(HDC hdc, av::BtnState btnState)
{
    using namespace av;

    std::wstring themePart = L"";
    if(IsWindows10OrGreater())
        themePart = L"DWMWindow";
    else if(IsWindows7OrGreater())
        themePart = L"Window";

    HTHEME theme = OpenThemeData(hwnd, themePart.c_str());
    RECT rect = {0, 0, getWndWidth(hwnd), getWndHeight(hwnd)};
    DrawThemeParentBackground(hwnd, hdc, 0);
    
    int state = btnState;
    switch(state)
    {
        case Normal:  state = MINBS_NORMAL;  break;
        case Hovered: state = MINBS_HOT;     break;
        case Pushed:  state = MINBS_PUSHED;  break; 
        
        default: state = MINBS_NORMAL; 
    }

    DrawThemeBackground(theme, hdc, WP_MINBUTTON, state, &rect, 0);
    StretchBlt(hdc, 2, 0, static_cast<int>( (float)getWndWidth(hwnd) *0.8f), getWndHeight(hwnd),
               hdc, 2, 0, 2, getWndHeight(hwnd), SRCCOPY);
    
    CloseThemeData(theme);
}

void AvTitleBtn::drawIcon(HDC hdc, HICON Icon)
{
    if(Icon == 0)
        return;

    POINT iconOffset = getIconOffset();

    DrawIconEx(hdc, iconOffset.x, iconOffset.y, Icon, 0, 0, 0, NULL, DI_NORMAL);
}

POINT AvTitleBtn::getIconOffset()
{
    using namespace av;

    POINT iconOffset = { 0, 0 };

    SIZE btnSize = { getWndWidth(hwnd), getWndHeight(hwnd) };
    SIZE iconSize = { 16, 16 };
    iconOffset = { (btnSize.cx -iconSize.cx) /2, (btnSize.cy -iconSize.cy) /2};

    if(getState() == av::Pushed) {
        iconOffset.x ++; 
        iconOffset.y ++;
    }

    return iconOffset;
}

void AvTitleBtn::redrawIfNeeded()
{
    av::BtnState currentState = getState();

    if(prevState != currentState) {
        prevState = currentState;
        draw(currentState);
    }
}

void AvTitleBtn::moveButton()
{
    bool minBtnExsts = GetWindowLong(hwndOwner, GWL_STYLE) & WS_MINIMIZEBOX;
    RECT btnRect = minBtnExsts ? av::getMinimizeBtnRect(hwndOwner)
                               : av::getCloseBtnRect(hwndOwner);
    SIZE btnSize = minBtnExsts ? av::getMinimizeBtnSize(hwndOwner)
                               : av::getCloseBtnSize(hwndOwner);

    int horSpacing = 2;
    OffsetRect(&btnRect, -(btnSize.cx +horSpacing)*btnNrAccordingToCloseBtn , 0);

    // avBug #0: this SetWindowPos call messes up drawing of its owner!
    SetWindowPos(hwnd, 0, btnRect.left, btnRect.top, btnSize.cx, btnSize.cy, 
                 SWP_NOZORDER | SWP_NOACTIVATE);
   
    //UpdateWindow(hwndOwner); // avFix #0: redraw the parent
}

void av::setTopmostStyle(HWND wnd, bool enable)
{
    SetWindowPos(wnd, enable ? HWND_TOPMOST : HWND_NOTOPMOST,
                     0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE);
}

void AvTitleBtn::toggleTopmostStyle()
{
    av::toggleTopMostStyle(hwndOwner);
}

av::BtnState AvTitleBtn::getState()
{
    using namespace av;

    if(isWndHovered(hwnd)) {
        if(GetCapture() == hwnd)
            return Pushed;
        
        return Hovered;
    }

    if(IsWindowEnabled(hwnd))
        return Disabled;

    return Normal;
}

AvTrayIcon* AvTitleBtn::getTrayIcon()
{
    return trayIcon;
}

void AvTitleBtn::loadDefaultIcons()
{
    defaultIcons = new std::vector <HICON>;

    for(int i=0; i < Last - First +1; i++)
    {
        defaultIcons->push_back((HICON) LoadImageW(GetModuleHandleA(AV_DLL_NAME),
                            MAKEINTRESOURCE(First +i), IMAGE_ICON, 0, 0, LR_LOADTRANSPARENT));
    }
}

void AvTitleBtn::unloadDefaultIcons()
{
    for(int i=0; i < Last - First +1; i++)
        DestroyIcon(defaultIcons->at(i));

    defaultIcons->clear();
    delete defaultIcons;
}

bool AvTitleBtn::installHook()
{
    hook = SetWindowsHookExW(WH_CALLWNDPROCRET, hookProc, 0, GetCurrentThreadId());
    assert(hook);
    return hook;
}

void AvTitleBtn::uninstallHook()
{
    if(hook) 
        UnhookWindowsHookEx(hook);
        
    hook = 0;
}

AvTitleBtn *AvTitleBtn::find(HWND buttonHWND)
{
    for(uint i=0; i < titleBtns->size(); ++i)
        if(titleBtns->at(i)->hwnd == buttonHWND)
            return (*titleBtns)[i];
    
    return nullptr;
}


void AvTitleBtn::create(HWND HwndOwner, HINSTANCE HInstance, int btnPosFromRight, 
                        void (*OnClickFunc)(), HICON Icon)
{
    hwndOwner = HwndOwner;
    btnNrAccordingToCloseBtn = btnPosFromRight;
    onClickFunc = OnClickFunc; // user will receive this message in their wndProc
    hInstance = HInstance;
    prevState = av::Normal;

    // create title button as an OWNED window
    hwnd = CreateWindowExW(WS_EX_NOACTIVATE, L"Button", L"AvTitleBtn", 
                           WS_VISIBLE | WS_POPUP | BS_ICON, 0, 0, 0, 0, 
                           hwndOwner, 0, hInstance, 0);
    setIcon(Icon);
    customizeClassAttributes();
    SetFocus(hwndOwner);
}

void AvTitleBtn::createToTray(HWND owner, int btnPosFromRight)
{
    trayIcon = new AvTrayIcon();
    trayIcon->createDefault(owner);

    create(owner, GetModuleHandle(0), btnPosFromRight, 
           (void(*)())DefFunctions::ToTrayFunc, (HICON) AvTitleBtn::DefIcons::ToTray);
}

void AvTitleBtn::onDllDetach()
{
    titleBtns->clear();
    delete titleBtns;
    titleBtns = nullptr;

    unloadDefaultIcons();
    uninstallHook();
    DeleteObject(defaultDialogFont);
}

AvTitleBtn::~AvTitleBtn()
{
    if(trayIcon)
        delete trayIcon;

    for(uint i=0; i < titleBtns->size(); ++i)
        if(titleBtns->at(i) == this)
        {
            titleBtns->erase(titleBtns->begin() +i); 
            return;
        }
}

LRESULT AvTitleBtn::titleBtnProc(HWND btn, UINT message, WPARAM wparam, LPARAM lparam)
{
    AvTitleBtn *thisBtn = find(btn);

    switch (message)
    {
        // avTodo: fix flickering
        case WM_ERASEBKGND:
            return 1;   // prevent erasing BG
        case WM_PAINT:          
            thisBtn->draw(thisBtn->getState());            
            return 0;
        case WM_MOUSEACTIVATE: {
            if (HIWORD(lparam) == WM_LBUTTONDOWN) {
                SetCapture(btn);
                thisBtn->redrawIfNeeded();
            } 
        } return MA_NOACTIVATEANDEAT;
        case WM_WINDOWPOSCHANGING:
            if(GetFocus() == thisBtn->hwnd) // trying to activate? you shall not pass
                SetForegroundWindow(thisBtn->hwndOwner);
            break;
        
        // messages below will be received only because mouse will be captured
        case WM_LBUTTONUP:
            ReleaseCapture();
            if(av::isWndHovered(btn)) {
                switch((ULONG_PTR) thisBtn->onClickFunc)
                {
                    case DefFunctions::ToggleTopmostFunc:  
                        thisBtn->toggleTopmostStyle();
                        break;
                    case DefFunctions::ToTrayFunc:
                        thisBtn->trayIcon->minimizeToTray();
                        break;
                    default:
                        if(thisBtn->onClickFunc)
                            thisBtn->onClickFunc();  // execute custom user function
                }
                
                thisBtn->draw();
            }
            break;
        case WM_MOUSEMOVE:  
            trackMouseEvent.hwndTrack = thisBtn->hwnd;
            TrackMouseEvent(&trackMouseEvent);
            // fall through
        case WM_MOUSELEAVE:
        case WM_CAPTURECHANGED:          
            thisBtn->redrawIfNeeded();
            break;
    }

    return CallWindowProc(thisBtn->oldProc, btn, message, wparam, lparam);
}

LRESULT CALLBACK AvTitleBtn::hookProc(int code, WPARAM wparam, LPARAM lparam)
{
    if(code >= 0 && titleBtns->size())
    {
        CWPRETSTRUCT msgInfo = *(CWPRETSTRUCT *) lparam;
        for(uint i=0; i < titleBtns->size(); i++)
        {
            AvTitleBtn *thisBtn = titleBtns->at(i);
            if(thisBtn->hwndOwner != msgInfo.hwnd)
                continue;

            switch (msgInfo.message)
            {
                case WM_WINDOWPOSCHANGED:
                    if(thisBtn->isDefaultToggleTopMost()) {
                        thisBtn->setIcon(av::isTopMost(thisBtn->hwndOwner) 
                                         ? (HICON) PinRed : (HICON) PinGray);
                    }
                    thisBtn->draw();
                case WM_NOTIFY: // WM_NOTIFY + WM_GETICON are used when the theme was changed
                case WM_GETICON:            
                case WM_MOVE:          thisBtn->moveButton();          break;
            }
        }
    }

    return CallNextHookEx(0, code, wparam, lparam);
}

void AvTitleBtn::customizeClassAttributes()
{
    SetClassLong(hwnd, GCL_STYLE, GetClassLong(hwnd, GCL_STYLE) & (~CS_DBLCLKS));
    oldProc = (WNDPROC) SetWindowLongPtrW(hwnd, GWLP_WNDPROC, (LONG64)titleBtnProc);
    // store pointer to old procedure in extra WINDOW bytes
    SetWindowLongPtrW(hwnd, GWLP_USERDATA, (LONG_PTR)oldProc); 
}

void av::setWndPos(HWND hwnd, int left, int top)
{
    SetWindowPos(hwnd, 0, left, top, 0, 0, SWP_NOZORDER | SWP_NOSIZE);
}

void av::setWndWidth(HWND hwnd, int width)
{
    SetWindowPos(hwnd, 0, 0, 0, width, getWndHeight(hwnd), SWP_NOZORDER | SWP_NOMOVE);
}

void av::setWndHeight(HWND hwnd, int height)
{
    SetWindowPos(hwnd, 0, 0, 0, getWndWidth(hwnd), height, SWP_NOZORDER | SWP_NOMOVE);
}

void av::toggleFullScreen(HWND hwnd)
{
    static WINDOWPLACEMENT wp = {sizeof(wp)};
    
    DWORD style = GetWindowLong(hwnd, GWL_STYLE);
    
    if(style & WS_OVERLAPPEDWINDOW)    // engage FullScreen!!
    {
        MONITORINFO monInfo = {sizeof(monInfo)};    
        if(GetWindowPlacement(hwnd, &wp)         // update mon + window pos infos
        && GetMonitorInfo(MonitorFromWindow(hwnd, MONITOR_DEFAULTTOPRIMARY), &monInfo))
        {
            SetWindowLong(hwnd, GWL_STYLE, style & ~WS_OVERLAPPEDWINDOW);
            auto rec = &monInfo.rcMonitor;
            SetWindowPos(hwnd, HWND_TOP, rec->left, rec->top, 
                         rec->right - rec->left, rec->bottom - rec->top,
                         SWP_NOOWNERZORDER | SWP_FRAMECHANGED);
            InvalidateRect(hwnd, 0, true);
        }
    }
    else // restore...
    {
        SetWindowLong(hwnd, GWL_STYLE, style | WS_OVERLAPPEDWINDOW);
        SetWindowPlacement(hwnd, &wp);
        SetWindowPos(hwnd, 0, 0, 0, 0, 0, 
            SWP_NOSIZE | SWP_NOMOVE | SWP_NOZORDER | SWP_NOOWNERZORDER | SWP_FRAMECHANGED);
    }
}

std::wstring av::getClassName(HWND hwnd)
{
    const int bufferSize = 512;
    wchar_t className[bufferSize];
    GetClassNameW(hwnd, className, bufferSize);
    
    return className;
}

AvVersionInfo::AvVersionInfo(cwstr absModulePath)
{
    byte *bytes = getVS_VersionInfo_f(absModulePath);
    // avTodo: support other languages
    fillAttributesFromBytes(bytes, L"000904B0");
    delete [] bytes;
}

const std::wstring& AvVersionInfo::companyName() const
{
    return mCompanyName;
}

const std::wstring& AvVersionInfo::productName() const
{
    return mProductName;
}

const std::wstring& AvVersionInfo::fileVersion() const
{
    return mFileVersion;
}

const std::wstring& AvVersionInfo::fileDescription() const
{
    return mFileDescription;
}

const std::wstring& AvVersionInfo::productVersion() const
{
    return mProductVersion;
}

const std::wstring& AvVersionInfo::origExeName() const
{
    return mOrigExeName;
}

byte *AvVersionInfo::getVS_VersionInfo_f(cwstr absModulePath)
{
    std::wstring exePath {};
    if(!absModulePath)  // user didn't pass a path. Get currExe path.
        exePath = av::getExePath();
    else
        exePath = absModulePath;

    DWORD versionInfoSize = GetFileVersionInfoSizeW(exePath.c_str(), 0);
    assert(versionInfoSize);
    
    byte *bytes = new byte[versionInfoSize];
    GetFileVersionInfoW(exePath.c_str(), 0, versionInfoSize, bytes);

    return bytes;
}

void AvVersionInfo::fillAttributesFromBytes(const byte *bytes, const wchar_t *langID)
{
    std::wstring prefix = L"\\StringFileInfo\\" + std::wstring(langID);

    const wchar_t *fieldKeys[] = {
        L"\\CompanyName",         
        L"\\ProductName",         
        L"\\FileVersion",         
        L"\\ProductVersion",      
        L"\\OriginalFilename",    
        L"\\FileDescription"      
    };

    for(int i=0; i < sizeof(fieldKeys) /sizeof(wchar_t *); i++) 
    {
        wchar_t *fieldValue = nullptr;
        uint someSize = 0;
        VerQueryValueW(bytes, (prefix +fieldKeys[i]).c_str(), (void **)&fieldValue, &someSize);
        
        switch(i)
        {
            case 0:  this->mCompanyName     = std::wstring(fieldValue);    break;
            case 1:  this->mProductName     = std::wstring(fieldValue);    break;
            case 2:  this->mFileVersion     = std::wstring(fieldValue);    break;
            case 3:  this->mProductVersion  = std::wstring(fieldValue);    break;
            case 4:  this->mOrigExeName     = std::wstring(fieldValue);    break;
            case 5:  this->mFileDescription = std::wstring(fieldValue);    break;
        }
    }
}

bool AvTrayIcon::installHook()
{
    hook = SetWindowsHookExW(WH_CALLWNDPROC, hookProc, 0, GetCurrentThreadId());
    assert(hook);
    return hook;
}

void AvTrayIcon::uninstallHook()
{
    if(hook) 
        UnhookWindowsHookEx(hook);
        
    hook = 0;
}

LRESULT CALLBACK AvTrayIcon::hookProc(int code, WPARAM wparam, LPARAM lparam)
{
    if(code < 0)
        return CallNextHookEx(0, code, wparam, lparam);

    CWPSTRUCT *msgInfo = (CWPSTRUCT *) lparam;
    
    for(uint i=0; i < trayIcons->size(); i++) 
    {
        AvTrayIcon *thisObj = trayIcons->at(i);
        if(msgInfo->hwnd != thisObj->d_iconData.hWnd)
            break;

        if (msgInfo->message == AM_TASKBARCREATED && thisObj->d_visible)
            thisObj->showTrayIcon(); // restore tray icon after EXPLORER.exe crash
        else if (msgInfo->message == AM_TRAYICONNOTIFY)
            thisObj->onTrayIconNotify(msgInfo->lParam);
    }

    return CallNextHookEx(0, code, wparam, lparam);
}

void AvTrayIcon::restoreFromTray()
{
    hideTrayIcon(); // hide this tray icon only
    SetWindowPlacement(d_iconData.hWnd, &d_wndPlacement);
    SetForegroundWindow(d_iconData.hWnd);
}

void AvTrayIcon::processDefaultContextMenu(int menuID)
{
    if(d_instance != GetModuleHandleA(AV_DLL_NAME)) 
        return; // caller specified their menu. Do not touch it.
     
    switch(menuID)
    {
        // is here a bug??? WM_CLOSE does not work with dialog boxes, right?
        case ID_EXIT: 
        {
            long startClock = clock();
            SendMessage(d_iconData.hWnd, WM_CLOSE, 0, 0);
            avPrint << "SendMessage was executing for: " <<
                double(clock() - startClock) / CLOCKS_PER_SEC << av::endl;
        } break;
        case ID_SHOWFROMTRAY:   restoreFromTray();                            break;
    }
}

void AvTrayIcon::onTrayIconNotify(LPARAM lparam)
{
    switch(lparam)
    {
        case WM_CONTEXTMENU:
        case WM_RBUTTONDOWN:    processDefaultContextMenu(showPopup()); break;
        case WM_LBUTTONDOWN:    restoreFromTray();    break;
    }
}


int AvTrayIcon::showPopup()
{
    HMENU popup = LoadMenu(d_instance, MAKEINTRESOURCE(d_contextMenuID));
    popup = GetSubMenu(popup, 0);
    if(d_instance == GetModuleHandleA(AV_DLL_NAME)) {
        // change menu string for restoring from tray
        AvVersionInfo info;
        std::wstring str = L"Show " + std::wstring(info.productName());
        ModifyMenuW(popup, ID_SHOWFROMTRAY, MF_BYCOMMAND | MF_STRING, 
                    ID_SHOWFROMTRAY, str.c_str());
    }
    SetForegroundWindow(d_iconData.hWnd);  // this is mandatory for the TrackPopupMenu call

    int selectedItem = TrackPopupMenu(popup, TPM_RETURNCMD, 
                         av::getMousePos().x, av::getMousePos().y, 0, d_iconData.hWnd, 0);
    DestroyMenu(popup);
    Shell_NotifyIcon(NIM_SETFOCUS, &d_iconData);

    return selectedItem;
}

AvTrayIcon::AvTrayIcon()
{
    if(trayIcons == nullptr)    // fix trayIcons were recreated
        trayIcons = new std::vector<AvTrayIcon *>;

    AvTrayIcon::objectsCreated ++;
    trayIcons->push_back(this);

    d_iconData.cbSize = sizeof(d_iconData);
    d_iconData.uCallbackMessage = AM_TRAYICONNOTIFY;
    d_iconData.uID = objectsCreated;
}

AvTrayIcon::~AvTrayIcon()
{
    Shell_NotifyIconW(NIM_DELETE, &d_iconData);
    // keep "visibility" as is so we can save it as a setting to the registry

    for (uint i = 0; i < trayIcons->size(); i++)
        if (trayIcons->at(i) == this) {
            trayIcons->erase(trayIcons->begin() +i);

            if (trayIcons->empty())   // on "dll unload"
                uninstallHook();

            return;
        }

    if(trayIcons->empty())  // fix: trayIcons were deleted twice
        delete trayIcons;
}

void AvTrayIcon::create(HWND owner, const wchar_t *tooltipText, HICON icon, 
                        uint contextMenuID, HINSTANCE moduleWithThisMenu)
{
    this->d_contextMenuID = contextMenuID;
    this->d_instance = moduleWithThisMenu ? moduleWithThisMenu : GetModuleHandleA(AV_DLL_NAME);
    d_iconData.hWnd = owner;
    d_iconData.hIcon = icon;
    lstrcpyW(d_iconData.szTip, tooltipText);
    d_iconData.uFlags = NIF_ICON | NIF_TIP | NIF_MESSAGE;

    // avBug: booo! hoook freezes the entire OS!
    if(hook == 0)    
        installHook();
}

void AvTrayIcon::createDefault(HWND owner)
{
    AvVersionInfo versionInfo;
    
    create(owner, versionInfo.productName().c_str(), av::getExeIcon(), s_defaultMenu, NULL);
}

void AvTrayIcon::hideTrayIcon()
{
    Shell_NotifyIconW(NIM_DELETE, &d_iconData);
    d_visible = false;
}

void AvTrayIcon::showTrayIcon()
{
    Shell_NotifyIconW(NIM_ADD, &d_iconData);
    d_visible = true;
}

// show tray icon

bool AvTrayIcon::isIconVisible() const
{
    return d_visible; 
}

void AvTrayIcon::minimizeToTray()
{
    // Save the placement because Windows messes it up when the window is minimized.
    GetWindowPlacement(d_iconData.hWnd, &d_wndPlacement);
    showTrayIcon();
    ShowWindow(d_iconData.hWnd, SW_HIDE);
}

const WINDOWPLACEMENT& AvTrayIcon::getWndPlacement() const
{
    return d_wndPlacement;
}

void AvTrayIcon::setWndPlacement(const WINDOWPLACEMENT& wndPlacement)
{
    d_wndPlacement = wndPlacement;
}

AvIni::AvIni(cwstr fileName, bool CreateFileIfDoesNotExist)
{
    mFileName = new std::wstring(fileName);
    mIniAbsPath = new std::wstring(fileName);

    // if path is relative, convert it to an absolute path
    if(PathIsRelativeW(fileName))
        *mIniAbsPath = av::getExeDir() + L"\\" + fileName;

    if(CreateFileIfDoesNotExist)
        createFileIfNotExists();
}

AvIni::~AvIni()
{
    delete mFileName;
    delete mIniAbsPath;
}

std::wstring AvIni::loadString(cwstr keyName, cwstr defaultValue, cwstr section)
{
    static wchar_t buffer[1024] = {0};
    buffer[0] = 0;

    GetPrivateProfileStringW(section, keyName, defaultValue, buffer, 1024,
                             mIniAbsPath->c_str());
    return buffer;
}

std::vector<std::wstring> AvIni::enumerateSections() const
{
    static wchar_t buff[10'000]{};
    // (sizeof(buff)/2) -1 because GetPrivateProfileSectionNamesW needs amount of characters
    GetPrivateProfileSectionNamesW(buff, (sizeof(buff)/2) -1, mIniAbsPath->c_str());
    
    return av::doubleNullTermStrToVec(buff);
}

std::vector<AvKeyValueStr<std::wstring, std::wstring>> 
                AvIni::enumerateKeysAndValues(cwstr section) const
{
    static constexpr int MAX_PROFILE_SECTION_SIZE = 32'767;
    WCHAR buff[MAX_PROFILE_SECTION_SIZE]{0};
    GetPrivateProfileSectionW(section, buff, (sizeof(buff) -1) /2, mIniAbsPath->c_str());
    
    auto vec = av::doubleNullTermStrToVec(buff);
    
    std::vector<AvKeyValueStr<std::wstring, std::wstring>> resVec;
    // now we have to parse the section lines we acquired...
    for(const std::wstring& line: vec)
    {
        size_t pos = line.find_first_of('=');
        resVec.push_back({line.substr(0, pos), line.substr(pos +1)});
    }
    return resVec;
}

bool AvIni::loadBoolean(cwstr keyName, bool defaultValue, cwstr section)
{
    std::wstring str = loadString(keyName, L"", section);

    if(str == L"true")
        return true;
    if(str == L"false")
        return false;

    return defaultValue;
}

void AvIni::clearSection(cwstr section)
{
    saveString(NULL, NULL, section);
}

int AvIni::loadInt(cwstr keyName, int defaultValue, cwstr section)
{
    try
    {
        return stoi(loadString(keyName, std::to_wstring(defaultValue).c_str(), section));    
    }
    catch (...)
    {
        MessageBox(0, L"Converting string to int failure!", L"AvIni load error!", 0);
    }

    return 0;
}

bool AvIni::loadBinary(cwstr keyName, void *data, int dataSize, cwstr section)
{
    return GetPrivateProfileStructW(section, keyName, data, dataSize, mIniAbsPath->c_str());
}

void AvIni::saveBinary(cwstr keyName, void * data, int dataSize, cwstr section)
{
    WritePrivateProfileStructW(section, keyName, data, dataSize, mIniAbsPath->c_str());
}

void AvIni::saveString(cwstr keyName, cwstr value, cwstr section)
{
    WritePrivateProfileStringW(section, keyName, value, mIniAbsPath->c_str());
}

void AvIni::saveInt(cwstr keyName, int value, cwstr section)
{
    saveString(keyName, std::to_wstring(value).c_str(), section);
}

void AvIni::saveBoolean(cwstr keyName, bool value, cwstr section)
{
    saveString(keyName, value ? L"true" : L"false", section);
}

void AvIni::createFileIfNotExists()
{
    if(PathFileExistsW(mIniAbsPath->c_str()))
       return;

    // First create directory if doesn't exist
    wchar_t* buff = new wchar_t [mIniAbsPath->size() +1];
    StrCpyW(buff, mIniAbsPath->c_str());
    PathRemoveFileSpecW(buff);
    av::createDir(buff);
    delete [] buff;
    
    typedef unsigned char uchar;
    const uchar BOM[2] = { uchar(0xFF), uchar(0xFE) }; // UTF16-LE BOM
    DWORD bytesWritten;
    HANDLE file = CreateFileW(mIniAbsPath->c_str(), GENERIC_WRITE, 0, 0, CREATE_NEW,
                              FILE_ATTRIBUTE_NORMAL, 0);
    WriteFile(file, &BOM, sizeof(BOM), &bytesWritten, 0);
    CloseHandle(file);
}

AvTooltip::AvTooltip(HWND Window, cwstr TooltipText, bool manual /* = false */)
{
    tooltip = CreateWindowEx(WS_EX_TOPMOST, TOOLTIPS_CLASS, L"AVTIP",
            WS_CHILD | WS_POPUP | TTS_ALWAYSTIP,
            50, 50, 200, 200,
            GetParent(Window), 0, (HINSTANCE)GetWindowLongW(Window, GWL_HINSTANCE), 0);
    assert(tooltip);
    SendMessage(tooltip, TTM_SETMAXTIPWIDTH, 0, MAXINT); // Make the tooltip multilinable

    AvWndLight(tooltip).setUserData(this);
    addWindow(Window, TooltipText, manual);
}

AvTooltip::~AvTooltip()
{
    DestroyWindow(tooltip);
}

AvPoint AvWndLight::getClientSize() const
{
    RECT rect{0};
    GetClientRect(m_wnd, &rect);
    return {rect.right -rect.left, rect.bottom -rect.top};
}

AvPoint AvWndLight::getPosWindow() const
{
    static RECT rectThis{0};
    static RECT rectParent{0};
    GetWindowRect(m_wnd, &rectThis);
    GetWindowRect(getParent(), &rectParent);
    return AvPoint(rectThis.left -rectParent.left, rectThis.top -rectParent.top);
}

int AvWndLight::getXWindow() const
{
    return getPosWindow().x;
}

int AvWndLight::getYWindow() const
{
    return getPosWindow().y;
}

void AvWndLight::moveX(int x) // move to the right x pixels
{
    setX(getX() +x);
}

void AvWndLight::moveY(int y) // move to the right x pixels
{
    setY(getY() +y);
}

void AvTooltip::addWindow(HWND Window, cwstr TooltipText, bool manual)
{
    tool = Window; 
    
    memset(&tInfo, 0, sizeof(tInfo));
    tInfo.cbSize = sizeof(tInfo);
    tInfo.uFlags = TTF_IDISHWND;
    tInfo.uFlags |= manual ? TTF_TRACK : TTF_SUBCLASS;
    tInfo.hwnd = GetParent(Window);
    tInfo.uId = UINT_PTR(Window);
    tInfo.lpszText = LPWSTR(TooltipText);

    SendMessage(tooltip, TTM_ADDTOOL, 0, LPARAM(&tInfo));
}

void AvTooltip::onTimer(HWND tooltipWnd, UINT, UINT_PTR, DWORD)
{
    AvTooltip& tt = *(AvTooltip*)(AvWndLight(tooltipWnd).getUserData());
    tt.hideTrayIcon();
}

void AvTooltip::setText(cwstr Text)
{
    tInfo.lpszText = LPWSTR(Text);
    SendMessage(tooltip, TTM_UPDATETIPTEXTW, 0, LPARAM(&tInfo));
}

std::wstring AvTooltip::getText() const
{
    // all AvTooltip's will share the same buffer for getting text
    static WCHAR buff[1'024]{0};
    buff[0] = 0; // reset the buffer
    TTTOOLINFOW infoCopy {tInfo};
    infoCopy.lpszText = buff;

    SendMessage(tooltip, TTM_GETTEXTW, 1'024, LPARAM(&infoCopy));
    return buff;
}

HWND AvTooltip::getTooltipHWND() const
{
    return tooltip;
}

int AvTooltip::getDelayTime(UINT TTDT_enum) const
{
    return SendMessage(tooltip, TTM_GETDELAYTIME, TTDT_enum, 0);
}

void AvTooltip::setDelayTime(UINT TTDT_enum, int milliseconds)
{
    SendMessage(tooltip, TTM_SETDELAYTIME, TTDT_enum, milliseconds);
}

void AvTooltip::showTrayIcon()
{
    SendMessage(tooltip, TTM_TRACKACTIVATE, true, (LPARAM)&tInfo);
    SendMessage(tooltip, TTM_TRACKPOSITION, 0, MAKELONG(av::getWndRect(tool).left, 
                                                        av::getWndRect(tool).top));
}

void AvTooltip::showFor(int millisecondCount)
{
    showTrayIcon();
    SetTimer(tooltip, TIMER_ID, millisecondCount, (TIMERPROC)onTimer);
}

void AvTooltip::hideTrayIcon()
{
    SendMessage(tooltip, TTM_TRACKACTIVATE, false, (LPARAM)&tInfo);
    KillTimer(tooltip, TIMER_ID);
}

AvWndWrap::AvWndWrap(HWND hWnd)
    :AvWndLight(hWnd)
{
    haltIfAlreadySubclassed();
    events = std::make_unique<std::vector<MsgEvent>>();
    subclass();
    installDestroyGuard();
}

void AvWndWrap::installDestroyGuard()
{
    setMsgEvent(WM_DESTROY, [](AvWndWrap*, WPARAM, LPARAM, bool*) 
        {
            assert(0 && "Oh no! AvWndWrap was destroyed after HWND, "
                   "which is a deadly sin!");
#ifndef _DEBUG
            MessageBox(0, L"Oh no! AvWndWrap was destroyed after HWND, "
                       "which is a deadly sin!",
                       L"Critical error", MB_ICONERROR);
#endif
            return LRESULT(0);
        });
}

AvWndWrap::~AvWndWrap()
{
    destroyAvWndWrap();
}

void AvWndLight::setParent(HWND parent)
{
    // we have to do some stuff manually (as from documention)
    if(parent)
    {
        deleteStyle(WS_POPUP);     // DO NOT CHANGE THE ORDER OF THESE 3 CALLS
        setStyle(WS_CHILD);
        SetParent(m_wnd, parent);
    }
    else
    {
        SetParent(m_wnd, parent);  // DO NOT CHANGE THE ORDER OF THESE 3 CALLS
        deleteStyle(WS_CHILD);
        setStyle(WS_POPUP);
    }
}

void AvWndWrap::unsubclass()
{
    // we can safely use "0" as last arg., because newWndProc alone
    // is a good identifier
    RemoveWindowSubclass(m_wnd, newWndProc, 0);
}

void AvWndWrap::destroyAvWndWrap()
{
    unsubclass();
    events.reset();
    KillTimer(m_wnd, TIMER_AVWNDWRAP_LMB_DOWN);
    const_cast<HWND&>(m_wnd) = 0;
}

AvWndLight::AvWndLight(HWND wnd)
    :m_wnd(wnd)
{
    if(wnd == 0)
    {
#ifdef _DEBUG
        // to allow programmer to trace the bug
        assert(0 && "NULL was passed to AvWndLight constructor, which is illegal."); 
#else
        MessageBoxA(0, "NULL was passed to AvWndLight constructor, "
                       "which is illegal.\nProgram will be terminated.", 
                    "Critical error", MB_ICONERROR);
        // Running program is too dangerous for user from this point. 
        // That's why we exit
        std::exit(EXIT_FAILURE);
#endif
    }
}

HWND AvWndLight::getParent() const
{
    return GetParent(m_wnd);
}

bool AvWndLight::isIconVisible() const
{
    return IsWindowVisible(m_wnd);
}

void AvWndLight::setVisible(bool visible)
{
    visible ? ShowWindow(m_wnd, SW_SHOW)
            : ShowWindow(m_wnd, SW_HIDE);
}

int AvWndLight::getWidth() const
{
    RECT r;
    GetWindowRect(m_wnd, &r);

    return r.right - r.left;
}

void AvWndLight::setWidth(uint width)
{
    SetWindowPos(m_wnd, 0, 0, 0, width, getHeight(),
                 SWP_NOZORDER | SWP_NOMOVE);
}

int AvWndLight::getHeight() const
{
    RECT r;
    GetWindowRect(m_wnd, &r);

    return r.bottom - r.top;
}

void AvWndLight::setHeight(uint height)
{
    SetWindowPos(m_wnd, 0, 0, 0, getWidth(), height,
                 SWP_NOZORDER | SWP_NOMOVE);
}

AvPoint AvWndLight::getSize() const
{
    RECT r;
    GetWindowRect(m_wnd, &r);

    return AvPoint({r.right -r.left, r.bottom -r.top});
}

void AvWndLight::setSize(AvPoint size)
{
    SetWindowPos(m_wnd, 0, 0, 0, size.x, size.y,
                 SWP_NOZORDER | SWP_NOMOVE);
}

HWND AvWndLight::getHwnd()
{
    return m_wnd;
}

int AvWndLight::getX() const
{
    return getRect().x;
}

void AvWndLight::setX(int x)
{
    SetWindowPos(m_wnd, NULL, x, getY(), 0, 0,
                 SWP_NOSIZE | SWP_NOZORDER);
}

int AvWndLight::getY() const
{
    return getRect().y;
}

void AvWndLight::setY(int y)
{
    SetWindowPos(m_wnd, NULL, getX(), y, 0, 0,
                 SWP_NOSIZE | SWP_NOZORDER);
}

AvPoint AvWndLight::getPos() const
{
    AvRect r = getRect();
    return AvPoint({r.x, r.y});
}

void AvWndLight::setPos(AvPoint pos)
{
    SetWindowPos(m_wnd, NULL, pos.x, pos.y, 0, 0,
                 SWP_NOSIZE | SWP_NOZORDER);
}

AvRect AvWndLight::getRect() const
{
    RECT rect{ 0 };
    GetWindowRect(m_wnd, &rect);
    MapWindowPoints(HWND_DESKTOP, getParent(), (POINT*) (&rect), 2);

    return AvRect::createByRect(rect.left, rect.top, 
                                rect.right, rect.bottom);
}

void AvWndLight::setStyle(uint WS_style)
{
    uint currStyle = getAllStyles();
    SetWindowLongPtrW(m_wnd, GWL_STYLE, currStyle | WS_style);
}

void AvWndLight::setExStyle(uint WS_EX_style)
{
    uint currStyle = getAllExStyles();
    SetWindowLong(m_wnd, GWL_EXSTYLE, currStyle | WS_EX_style);
}

void AvWndLight::deleteStyle(uint WS_style)
{
    uint currStyle = getAllStyles();
    SetWindowLongPtrW(m_wnd, GWL_STYLE, currStyle & ~WS_style);
}

void AvWndLight::deleteExStyle(uint WS_EX_style)
{
    uint currStyle = getAllExStyles();
    SetWindowLongPtrW(m_wnd, GWL_EXSTYLE, currStyle & ~WS_EX_style);
}

bool AvWndLight::isStyleOn(uint WS_style) const
{
    return GetWindowLongPtrW(m_wnd, GWL_STYLE) & WS_style;
}

bool AvWndLight::isExStyleOn(uint WS_EX_style) const
{
    return GetWindowLongPtrW(m_wnd, GWL_EXSTYLE & WS_EX_style);
}

uint AvWndLight::getAllStyles() const
{
    // we're safe to truncate because all styles are of type "long"
    return uint(GetWindowLongPtrW(m_wnd, GWL_STYLE));
}

uint AvWndLight::getAllExStyles() const
{
    // we're safe to truncate because all ex styles are of type "long"
    return uint(GetWindowLongPtrW(m_wnd, GWL_EXSTYLE));
}

// user version
void AvWndWrap::setMsgEvent(uint WM_message, av_event_t func)
{
    assert(func);
    events->emplace_back(MsgEvent(WM_message, func, true));
}

void AvWndWrap::deleteMsgEvent(uint WM_message)
{
    for(int i= int(events->size()) -1; i >= 0; --i)
        if( ((*events)[i]).wm_message == WM_message
        &&  ((*events)[i]).userDefined )
            events->erase(events->begin() +i);
}

LRESULT CALLBACK AvWndWrap::newWndProc(HWND wnd, UINT msg, 
            WPARAM wParam, LPARAM lParam, UINT_PTR, DWORD_PTR data)
{
    AvWndWrap* This = reinterpret_cast<AvWndWrap*>(data);
    assert(This);
    
    This->generateAVMmsgs(msg, wParam, lParam);

    if(This->handleUserEvents(msg, wParam, lParam))
        return This->retValue;

    return DefSubclassProc(wnd, msg, wParam, lParam);
}

void AvListViewWrap::generateAVMmsgs(UINT msg, WPARAM wParam, LPARAM lParam)
{
    // well, listviews are complicated, so they process messages differently
    switch(msg)
    {
        case WM_LBUTTONDBLCLK:
        case WM_LBUTTONDOWN:  onNCLMBdown(wParam, lParam);       break;

        default:
        {
            if(msg == AVM_LV_LBUTTONUP)
                onLMBup(wParam, lParam);
        } break;
    }
}

void AvWndWrap::generateAVMmsgs(UINT msg, WPARAM wParam, LPARAM lParam)
{
    switch (msg)
    {
        case WM_LBUTTONDBLCLK:  
        case WM_LBUTTONDOWN:  onNCLMBdown(wParam, lParam);    break;

        case WM_LBUTTONUP:    onLMBup(wParam, lParam);      break;
    }
}

std::wstring AvWndLight::getTextCppStr() const
{
    return { getText() };
}

AvWndLight::operator HWND() const
{
    return m_wnd;
}

AvWndLight::operator HWND()
{
    return m_wnd;
}

cwstr AvWndLight::getText() const
{
    static WCHAR buff[2048]{0};
    buff[0] = 0;
    GetWindowText(m_wnd, buff, int(std::size(buff)));
    return buff;
}

void AvWndLight::setText(const std::wstring& text)
{
    SetWindowText(m_wnd, text.c_str());
}

void AvWndLight::setText(cwstr text)
{
    SetWindowText(m_wnd, text);
}

void AvWndLight::setDblClicks(bool enable)
{
    DWORD currStyle = GetClassLong(m_wnd, GCL_STYLE);
    currStyle = enable ? currStyle | CS_DBLCLKS
                       : currStyle & ~CS_DBLCLKS;
    SetClassLong(m_wnd, GCL_STYLE, currStyle);
}

void AvWndLight::setUserData(void* data)
{
    SetWindowLongPtrW(m_wnd, GWLP_USERDATA, (LONG)data);
}

void* AvWndLight::getUserData() const
{
    return (void*)GetWindowLongPtrW(m_wnd, GWLP_USERDATA);
}

std::wstring AvWndWrap::getTooltipText() const
{
    return m_tooltip->getText();
}

void AvWndWrap::setTooltipText(cwstr text)
{
    if(!m_tooltip) // AvTooltip wasn't created yet!
        m_tooltip = std::make_unique<AvTooltip>(m_wnd, text);
    m_tooltip->setText(text);
}

HCURSOR AvWndWrap::getCursor()
{
    if(cursorId != prevCursorId)
    {
        cursor = LoadCursor(0, cursorId);
        prevCursorId = cursorId;
    }
    return cursor;
}

void AvWndWrap::setCursor(LPWSTR IDC_value)
{
    cursorId = IDC_value;

    if(!cursorMessageActivated)
    {
        cursorMessageActivated = true;
        setMsgEvent(WM_SETCURSOR, [](AvWndWrap* wnd, WPARAM, LPARAM, bool* useRetValue)
            {
                SetCursor(wnd->getCursor());
                *useRetValue = true;
                return LRESULT(TRUE);
            });
    }
}

AvTooltip& AvWndWrap::getTooltip()
{
    return *m_tooltip;
}

// if user wants to return some value, we have to return here "true"
// and set "retValue" member so it will be returned in newWndProc()
bool AvWndWrap::handleUserEvents(UINT msg, WPARAM wParam, LPARAM lParam)
{
    for(MsgEvent& ev : *events)
        if(msg == ev.wm_message && ev.func)
        {
            bool shouldReturn{false};
            retValue = {ev.func(this, wParam, lParam, &shouldReturn)};
            if(shouldReturn)
                return true;
        }
    return false;
}

// for internal use (AvLib) only
void AvWndWrap::setMsgEvent(uint WM_message, av_event_t func, 
                            bool userDefined)
{
    if(func)
        events->emplace_back(MsgEvent(WM_message, func, userDefined));
}

void AvWndWrap::haltIfAlreadySubclassed() const
{
    static DWORD_PTR d{};
    // we can safely use "0" as last arg., because newWndProc alone
    // is a good identifier
    if(GetWindowSubclass(m_wnd, newWndProc, 0, &d))
    { 
        assert(false && "Subclassing window failed because you have"
          "2 AvWndWrap objects that operate on the same HWND.");

#ifndef _DEBUG
        MessageBox(0, L"Subclassing window failed because you have"
          "2 AvWndWrap objects that operate on the same HWND.", 
          L"Critical error", MB_ICONERROR);
#endif
    }
}

void AvWndWrap::copyMsgEvents(AvWndWrap* sourceWndWithEvents)
{
    *events = *sourceWndWithEvents->events;
}

void AvWndWrap::subclass()
{
    // we can safely use "0" as last arg., because newWndProc alone
    // is a good identifier
    SetWindowSubclass(m_wnd, newWndProc, 0, DWORD_PTR(this));
}

void AvWndWrap::onNCLMBdown(WPARAM wParam, LPARAM lParam)
{
    // timers' id is the hwnd!
    SetTimer(m_wnd, TIMER_AVWNDWRAP_LMB_DOWN, 30, onLMBdownTimer);

    doubleClickHappened = isDoubleClick();

    tripleClickHappened = isTripleClick();
    if(tripleClickHappened)
        SendMessage(m_wnd, AVM_TRIPLE_CLICK, wParam, lParam);
}

void AvWndWrap::onLMBup(WPARAM, LPARAM) const
{
    if (isRenameClick())   // rename click for other components
        SendMessage(m_wnd, AVM_RENAME_CLICK, 0, 0);
}

VOID CALLBACK AvWndWrap::onLMBdownTimer(HWND hwnd, UINT, 
                           UINT_PTR iTimerID, DWORD)
{
    // wait until the user releases the button anywhere...
    if(!(GetKeyState(VK_LBUTTON) < 0))
    {
        AvPoint p = av::getMousePos();
        p = p.relativeToParent(hwnd);
        SendMessage(hwnd, AVM_LV_LBUTTONUP, 0, MAKELONG(p.x, p.y));
        KillTimer(hwnd, iTimerID);
    }
}


bool AvWndWrap::isTripleClick() const
{
    bool isTripleCl = false;
    static const int dblClickTime = GetDoubleClickTime();

    static int click1 = 0;
    static int click2 = 0;
    int click3 = GetTickCount();

    if (click3 - click2 < dblClickTime    // triple click!
    &&  click2 - click1 < dblClickTime)
    {
        click1 = click2 = 0;
        isTripleCl = true;
    }
    else
    {
        click1 = click2;
        click2 = click3;
        isTripleCl = false;
    }

    return isTripleCl;
}

bool AvWndWrap::isDoubleClick() const
{
    bool isDblClick = false;
    static const int dblClickTime = GetDoubleClickTime();

    static int click1 = 0;
    int click2 = GetTickCount();

    if (click2 - click1 < dblClickTime)
    {
        click1 = 0;
        isDblClick = true;
    }
    else
    {
        click1 = click2;
        isDblClick = false;
    }

    return isDblClick;
}

bool AvWndWrap::isRenameClick() const
{
    bool isRenClick = false;
    static const int dblClickTime = GetDoubleClickTime();

    static int click1 = 0;
    int click2 = GetTickCount();

    if(doubleClickHappened || tripleClickHappened)
    {
        click1 = 0;
        isRenClick = false;
    }
    else if (click1 && click2 - click1 > dblClickTime) // it's a rename click!
    {
        click1 = 0;
        isRenClick = true;
    }
    else
    {
        click1   = click2;
        isRenClick = false;
    }

    return isRenClick;
}


AvListViewLight::AvListViewLight(HWND existingListView)
    :AvWndLight(existingListView)
{
}

AvListViewWrap::AvListViewWrap(HWND existingListView)
    :AvWndLight(existingListView), // this line always executes first!
     AvListViewLight(existingListView),
     AvWndWrap(existingListView),
     edit(std::make_unique<AvEdit>(getEditOptions(existingListView)))
{
    initLV();
    initEdit();
}

void AvListViewWrap::initLV()
{
    this->setMsgEvent(AVM_EDITCHARMSG, onEditCharMsg, false);
    this->setMsgEvent(AVM_RENAME_CLICK, onRenameClick, false);
    // we don't scroll ListView while editing items!
    this->setMsgEvent(WM_HSCROLL,    hideEdit, false);
    this->setMsgEvent(WM_VSCROLL,    hideEdit, false);
    this->setMsgEvent(WM_MOUSEWHEEL, hideEdit, false);
    setLVExStyle(LVS_EX_DOUBLEBUFFER); // no flickering!
}

AvEdit& AvListViewWrap::getEdit()
{
    return *edit;
}

AvListViewWrap::~AvListViewWrap()
{
    // make sure all LV children are destroyed!
    edit.reset();
}

// -1 means "append"
void AvListViewLight::addColumn(cwstr text, int index)
{
    if(index == -1)
        index = getColumnCount();
    
    LVCOLUMNW col = { 0 };
    col.mask = LVCF_WIDTH | LVCF_TEXT | LVCF_SUBITEM | LVCF_MINWIDTH;
    col.iSubItem = index;
    col.cxMin = 5;
    col.cx = 70;

    col.pszText = LPWSTR(text);

    SendMessageW(m_wnd, LVM_INSERTCOLUMNW, index, LPARAM(&col));
}

void AvListViewLight::deleteColumn(int index)
{
    ListView_DeleteColumn(m_wnd, index);
}

uint AvListViewLight::getColumnCount() const
{
    HWND headerWnd = (HWND)SendMessage(m_wnd, LVM_GETHEADER, 0, 0);
    return uint(SendMessage(headerWnd, HDM_GETITEMCOUNT, 0, 0));
}

uint AvListViewLight::getColumnWidth(int index) const
{
    return ListView_GetColumnWidth(m_wnd, index);
}

void AvListViewLight::setColumnWidth(int index, int width)
{
    ListView_SetColumnWidth(m_wnd, index, width);
}

void AvListViewLight::ensureColumnVisibility(uint colIndex)
{
    // sanity check
    if(colIndex < 0 || colIndex >= getColumnCount())
        return;

    // get user sbar position
    SCROLLINFO info{0};
    info.cbSize = sizeof(info);
    info.fMask = SIF_TRACKPOS | SIF_RANGE;
    GetScrollInfo(m_wnd, SB_HORZ, &info);
    int& pos = info.nTrackPos;

    AvRect colRect = getColumnRect(colIndex);
    if(pos > colRect.getL())    // left side of edit isn't visible
    {
        // move left to show the left part of the edit
        ListView_Scroll(m_wnd, -(pos -colRect.getL()), 0);
    }
    else if(pos +getWidth() < colRect.getR()) // right side isn't visible
    {
        // if it's too wide, just set pos to x of the column
        if(colRect.width > getHeight()) 
            ListView_Scroll(m_wnd, colRect.x -pos, 0);
        else
            // move A BIT to the right to fit the entire edit
            ListView_Scroll(m_wnd, colRect.getR() -(pos +getWidth()) +4, 0);
    }
}


AvRect AvListViewLight::getColumnRect(uint index) const
{
    RECT r{};
    Header_GetItemRect(ListView_GetHeader(m_wnd), index, &r);
    return AvRect(r);
}

uint AvListViewLight::getItemCount() const
{
    return ListView_GetItemCount(m_wnd);
}

int AvListViewLight::getSelIndex() const
{
    return ListView_GetNextItem(m_wnd, -1, LVNI_SELECTED);
}


// -1 to deselect
void AvListViewLight::setSelIndex(int index)
{
    if(av::liesBetween(index, -1, (int)getItemCount() -1))
    {
        ListView_SetItemState(m_wnd, index, LVIS_SELECTED | LVIS_FOCUSED,
                                           LVIS_SELECTED | LVIS_FOCUSED);
        ListView_EnsureVisible(m_wnd, index, false);
    }
}

void AvListViewLight::moveSelItem(av::Direction dir)
{
    int selIndex = getSelIndex();
    assert(dir == av::Up || dir == av::Down
          && selIndex != -1);

    bool swapped = false;
    if (dir == av::Up)
        swapped = swapItems(selIndex, selIndex -1);
    else if (dir == av::Down)
        swapped = swapItems(selIndex, selIndex +1);

    if(swapped)
        setSelIndex(selIndex + (dir == av::Down ? +1 : -1));
}

bool AvListViewLight::isItemChecked(int index) const
{
    return ListView_GetCheckState(m_wnd, index);
}

void AvListViewLight::setItemChecked(int index, bool check)
{
    ListView_SetCheckState(m_wnd, index, check);
}

void AvListViewWrap::setEditableLabels(bool editable)
{
    editableLabels = editable;
    
    if(!editable)
        edit->setVisible(false);
}

void AvListViewLight::setLVExStyle(uint exStyle)
{
    SendMessage(m_wnd, LVM_SETEXTENDEDLISTVIEWSTYLE, exStyle, exStyle);
}

void AvListViewLight::deleteLVExStyle(uint exStyle)
{
    SendMessage(m_wnd, LVM_SETEXTENDEDLISTVIEWSTYLE, exStyle, 0);
}

void AvListViewWrap::initEdit()
{
    SetWindowSubclass(edit->getHwnd(), this->editWndProc,
                      UINT_PTR(AvSubclassEditForLV_ID), DWORD_PTR(this));
}

LRESULT CALLBACK AvListViewWrap::editWndProc(HWND wnd, UINT msg,
                                             WPARAM wParam, LPARAM lParam, UINT_PTR, DWORD_PTR data)
{
    // it's an edit procedure, but we receive avLV ptr because they're inseparable
    AvListViewWrap* lvOwner = reinterpret_cast<AvListViewWrap*>(data);
    assert(lvOwner);

    switch(msg)
    {
        case WM_GETDLGCODE:         
            return DLGC_WANTALLKEYS;
        case WM_KILLFOCUS:
        case WM_CHAR:
        {
            SendMessage(lvOwner->getHwnd(), AVM_EDITCHARMSG, wParam, msg);
            
            if(msg == WM_CHAR 
            && ( wParam == '\r' || wParam == 0x1B || wParam == '\t') )
               return 0;
        } 
        break;
    }

    return DefSubclassProc(wnd, msg, wParam, lParam);
}

void AvListViewLight::ensureItemVisibility(uint rowIndex)
{
    if(!ListView_IsItemVisible(m_wnd, rowIndex))
        ListView_EnsureVisible(m_wnd, rowIndex, false);
}

void AvListViewWrap::editItem(const TableIndex& index)
{
    // scroll the ListView if edit doens't fit
    ensureItemVisibility(index.row);
    ensureColumnVisibility(index.col);

    // adjust edit size
    AvRect size = getItemRect(index.row, index.col);
    size.inflate(1,1);  // +1 because getItemRect() DOES NOT use 1 off rule
    size.width = min(this->getWidth(), size.width); // don't allow be longer than LV!

    auto& theEdit = getEdit();
    theEdit.setPos({size.x, size.y});
    theEdit.setSize({size.width,size.height});

    // initiate all the stuff...
    theEdit.setText(getItem(index.row, index.col));
    theEdit.selectAll();
    theEdit.setVisible(true);
    SetFocus(theEdit.getHwnd());
}

LRESULT AvListViewWrap::onEditCharMsg(AvWndWrap* wnd, WPARAM vkCode,
                                      LPARAM msg, bool*)
{
    AvListViewWrap* This = reinterpret_cast<AvListViewWrap*>(wnd);

    // set text of the item
    if( (vkCode == VK_RETURN || msg == WM_KILLFOCUS)
    &&  This->edit->isIconVisible())
    {
        This->setItem(This->edit->getText(),
                      This->savedLMBupPos.row, This->savedLMBupPos.col);
    }

    // hide edit
    if(vkCode == VK_ESCAPE || vkCode == VK_RETURN
    || msg == WM_KILLFOCUS)
    {
        This->edit->setVisible(false);
    }

    // edit next/prev item
    if(This->tabbable && vkCode == VK_TAB)
    {
        // find out where new index would be
        TableIndex newInd = This->savedLMBupPos;
        newInd.col = av::isKeyDown(VK_SHIFT) ? newInd.col -1
                                             : newInd.col +1;
        if(This->itemExists(newInd))
        {
            // apply current edit text
            This->setItem(This->edit->getText(),
                     This->savedLMBupPos.row, This->savedLMBupPos.col);

            This->savedLMBupPos = newInd;
            This->editItem(newInd);
        }
    }

    return 0;
}

// static
LRESULT AvListViewWrap::hideEdit(AvWndWrap* wnd, WPARAM, LPARAM, bool*)
{
    AvListViewWrap* lv = reinterpret_cast<AvListViewWrap*>(wnd);
    assert(lv);
    lv->edit->setVisible(false);
    return 0;
}

void AvListViewWrap::onNCLMBdown(WPARAM wParam, LPARAM lParam)
{
    // remember selected item index before lmb down
    selItemBeforeLMBdown = getSelIndex();
    if(timerRenameRunning)
        lmbWasPressedDurTimer = true;
    
    // do what all AvWndWraps do
    AvWndWrap::onNCLMBdown(wParam, lParam);
}

// overloading because ListView needs a different logic!
void AvListViewWrap::onLMBup(WPARAM, LPARAM lParam)
{
    // hm, seems like it's going be a rename click!
        saveLMBupPos(lParam);
    if (selItemBeforeLMBdown != -1
    &&  selItemBeforeLMBdown == getSelIndex()
    &&  !timerRenameRunning)
    {
        timerRenameRunning = true;
        saveLMBupPos(lParam);
        SetTimer(m_wnd, UINT_PTR(this),
                 GetDoubleClickTime(), onLMBupTimer);
    }
}

VOID CALLBACK AvListViewWrap::onLMBupTimer(HWND Hwnd, UINT,
                                          UINT_PTR iTimerID, DWORD)
{
    AvListViewWrap* This = reinterpret_cast<AvListViewWrap*>(iTimerID);

    if(!This->lmbWasPressedDurTimer
    && !This->doubleClickHappened) // it's a rename click!
    {
        SendMessage(This->m_wnd, AVM_RENAME_CLICK, 0, 0);
    }

    This->lmbWasPressedDurTimer = false;
    This->timerRenameRunning = false;
    // make it one-time timer
    KillTimer(Hwnd, iTimerID);
}

void AvListViewWrap::saveLMBupPos(LPARAM lParam)
{
    // convert mouse coords to indexes
    AvPoint mousePos = {GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam)};
    savedLMBupPos = getItemIndexByCoords(mousePos.x, mousePos.y);
}

// static
LRESULT AvListViewWrap::onRenameClick(AvWndWrap* wnd, WPARAM, LPARAM, bool*)
{
    AvListViewWrap* This = reinterpret_cast<AvListViewWrap*>(wnd);
    assert(This);
    This->editItem(This->savedLMBupPos);
    return 0;
}

std::vector<uint> AvListViewLight::getSelIndexes() const
{
    std::vector<uint> indexes;

    int pos = ListView_GetNextItem(m_wnd, -1, LVNI_SELECTED);
    while(pos != -1)
    {
        indexes.push_back(pos);
        pos = ListView_GetNextItem(m_wnd, pos, LVNI_SELECTED);
    }

    return indexes;
}

// x is row, y is column
TableIndex AvListViewLight::getItemIndexByCoords(int x, int y) const
{
    TableIndex itemIndex {-1,-1};
    if(!getItemCount())
        return {-1,-1};

    // what column did user click in?
    AvRect rect;
    for(uint i=0; i < getColumnCount(); ++i)
    {
        rect = getItemRect(0, i);
        if(av::liesBetween(x, rect.x, rect.getR()))
        {
            itemIndex.col = i;
            break;
        }
    }

    // what row did user click in?
    for (uint i = 0; i < getItemCount(); ++i)
    {
        rect = getItemRect(i, 0);
        if (av::liesBetween(y, rect.y, rect.getB()))
        {
            itemIndex.row = i;
            break;
        }
    }

    if(itemIndex.row == -1 || itemIndex.col == -1)
        return {-1,-1};

    return itemIndex;
}

bool AvListViewLight::itemExists(const TableIndex& tableInd) const
{
    return itemExists(tableInd.row, tableInd.col);
}

bool AvListViewLight::itemExists(int indexRow, int indexCol) const
{
    int itCount = getItemCount();
    int colCount = getColumnCount();

    return indexRow >= 0 && indexCol >= 0
        && indexRow < itCount && indexCol < colCount;
}

AvRect AvListViewLight::getItemRect(uint item0BI, int col0BI) const
{
    if(itemExists(item0BI, col0BI))
    {
        RECT r{ -1,-1,-1,-1 };
        ListView_GetSubItemRect(m_wnd, item0BI, col0BI, LVIR_LABEL, &r);

        AvRect avR = r;
        --avR.width;   // because 1 RB off rule
        --avR.height;

        return avR;
    }

    return AvRect::createByRect( -1,-1,-1,-1 );
}

// -1 means "append"
void AvListViewLight::addItem(cwstr text, int index)
{
    if(index == -1)
        index = getItemCount();

    LVITEMW item{0};
    item.mask = LVIF_TEXT;
    item.iItem = index;
    item.pszText = LPWSTR(text);

    ListView_InsertItem(m_wnd, &item);
}

void AvListViewLight::setItem(cwstr newText, int index, int col)
{
    ListView_SetItemText(m_wnd, index, col, LPWSTR(newText));
}

void AvListViewLight::deleteItem(int index)
{
    ListView_DeleteItem(m_wnd, index);
}

void AvListViewLight::clear()
{
    ListView_DeleteAllItems(m_wnd);
}

cwstr AvListViewLight::getItem(int index, int col) const
{
    static WCHAR buff[itemStrBuffSize]{};
    ListView_GetItemText(m_wnd, index, col, buff, itemStrBuffSize);

    return buff;
}

// true if swap happened
bool AvListViewLight::swapItems(int index1, int index2)
{
    const int itemCount = getItemCount();

    // sanity check
    if(index1 == index2 
    || !av::liesBetween(index1, 0, itemCount -1)
    || !av::liesBetween(index2, 0, itemCount -1) )
        return false;

    // save all column texts to variables
    const int colCount = getColumnCount();
    std::vector<std::wstring> items1;
    std::vector<std::wstring> items2;
    for(int i=0; i < colCount; ++i)
    {
        items1.emplace_back(getItem(index1, i));
        items2.emplace_back(getItem(index2, i));
    }

    // swap stuff
    for(int i=0; i < colCount; ++i)
    {
        setItem(items1[i].c_str(), index2, i);
        setItem(items2[i].c_str(), index1, i);
    }

    // okay, buf what if we have checkboxes?
    bool item1Checked = isItemChecked(index1);
    bool item2Checked = isItemChecked(index2);

    setItemChecked(index2, item1Checked);
    setItemChecked(index1, item2Checked);

    return true;
}

void AvListViewLight::moveItem(int index, av::Direction dir)
{
    assert(dir == av::Up || dir == av::Down);

    if(dir == av::Up)
        swapItems(index, index -1);
    if(dir == av::Down)
        swapItems(index, index +1);
}


void AvEditWrap::installTripleClick()
{
    setMsgEvent(WM_LBUTTONDOWN, []
        (AvWndWrap* wnd, WPARAM, LPARAM, bool* shouldRet)
        {
            AvEditWrap* edit{reinterpret_cast<AvEditWrap*>(wnd)};
            if(!edit->tripleClickHappened)
                return LRESULT(0);

            edit->selectAll();
            *shouldRet = true;
            return LRESULT(0); // prevent selecting on triple clicks!
        });
}

// WND MUST HAVE SOME TEXT
int av::getIdealWidth(HWND wnd)
{
    HDC dc { GetDC(wnd) };
    SelectObject(dc, GetWindowFont(wnd) );

    std::wstring str {getWndText(wnd)};
    SIZE size{};
    GetTextExtentPoint32W(dc, str.c_str(), int(str.length()), &size);

    ReleaseDC(wnd, dc);
    return size.cx;
}

// RETURNS MAX POSSIBLE FONT HEIGHT
int av::getIdealHeight(HWND wnd)
{
    HDC dc {GetDC(wnd)};
    SelectObject(dc, GetWindowFont(wnd));

    TEXTMETRICW tm{};
    GetTextMetrics(dc, &tm);

    ReleaseDC(wnd, dc);
    return tm.tmHeight; // tmHeight is max possible char height in the font
}


std::wstring av::getWndText(HWND wnd)
{
    static WCHAR buff[1024]{};
    buff[0] = 0;
    GetWindowTextW(wnd, buff, int(std::size(buff)));
    
    return {buff};
}

std::wstring av::getCurrAvDllName()
{
    std::wstring name {TEXT(AV_DLL_NAME)};
    name += L".dll";
    
    return name;
}

void av::setWndText(HWND wnd, cwstr text)
{
    SetWindowTextW(wnd, text);
}

void av::assertAvDllVersion(std::wstring_view expectedVersion)
{
    AvVersionInfo info((av::getExeDir() + L"/" +TEXT(AV_DLL_NAME)).c_str());
    if(expectedVersion != info.productVersion())
    {
        MessageBoxW(0, getWrongAvDllMsg(expectedVersion).c_str(),
                    L"Wrong version of library", MB_ICONERROR);
        std::exit(0);
    }
}

AvChmFile::AvChmFile(cwstr path, cwstr nameWOspacesEtc)
    :relPath(path),
     robustName(nameWOspacesEtc)
{
    tempPathDir = {av::getTempPath() +L"AvApp\\"};
    tempPath = tempPathDir + nameWOspacesEtc;
}

std::wstring av::getWrongAvDllMsg(std::wstring_view expectedVersion)
{
    return { L"Oh no! Your " + getCurrAvDllName()
        + L" is incompatible with this application!"
        + L"\n\nPlease replace it with " + getCurrAvDllName()
        + L" of version " + expectedVersion.data() + L"." };
}

std::vector<std::wstring> av::doubleNullTermStrToVec(cwstr str)
{    
    std::vector<std::wstring> vec;

    while(*str)
    {
        vec.push_back(str);
        str += lstrlenW(str) +1; // +1 to skip the NULL termin.char
    }
    return vec;
}

std::wstring av::trimStr(const std::wstring& str)
{
    std::wstring::const_iterator it = str.begin();
    while (it != str.end() && isspace(*it))
        it++;

    std::wstring::const_reverse_iterator rit = str.rbegin();
    while (rit.base() != it && isspace(*rit))
        rit++;

    return std::wstring(it, rit.base());
}

void AvChmFile::createInTemp()
{
    av::createDir(tempPathDir.c_str());
    
    CopyFile(av::getAbsPath(relPath.c_str()), tempPath.c_str(), true);
}

void AvChmFile::deleteFromTemp()
{
    DeleteFile(tempPath.c_str());
    
    if(PathIsDirectoryEmptyW(tempPathDir.c_str()))
        RemoveDirectory(tempPathDir.c_str());
}

void AvChmFile::open(HWND owner)
{
    HtmlHelpW(owner, (tempPathDir + robustName).c_str(), 
              HH_DISPLAY_TOPIC, 0);
}

AvEditWrap::AvEditWrap(HWND existingWnd)
    :AvWndLight(existingWnd), // this line always executes first!
     AvEditLight(existingWnd),
     AvWndWrap(existingWnd)
{
    installTripleClick();
    //enable_CtrlBackspaceShortcut();
}

AvEdit::AvEdit(HWND existingEditWnd)
    :AvWndLight(existingEditWnd), // this line always executes first!
     AvEditWrap(existingEditWnd)
{
    initDefaultStuff();
}

AvEdit::AvEdit(AvCreateOpts options)
    :AvWndLight(av::createWnd(options)), // this line always executes first!
     AvEditWrap(m_wnd)
{
    initDefaultStuff();
}

AvEdit::~AvEdit()
{
    destroyAvWnd();
}

HFONT privFuncs::createDefaultFont()
{
    NONCLIENTMETRICS metrics{sizeof(metrics)};
    SystemParametersInfoW(SPI_GETNONCLIENTMETRICS, 0, &metrics, 0);
    metrics.lfMessageFont;
    return CreateFontIndirect(&metrics.lfMessageFont);
}

void AvEdit::initDefaultStuff()
{
    //come on, an edit with system font? Let's fix that!
    SetWindowFont(m_wnd, defaultDialogFont, true);
}

AvCreateOpts AvEdit::getDefaultOpts()
{
    return AvCreateOpts(true).setClass(WC_EDIT)
                             .setExStyle(WS_EX_CLIENTEDGE);
}

AvCreateOpts::AvCreateOpts(bool initializeDefaultAvWnd)
{
    if(initializeDefaultAvWnd)
    {
        this->setClass(WC_BUTTON)
            .setCX(75)
            .setCY(25)
            .setInst(avInst)
            .setStyle(WS_VISIBLE);
    }
}


AvCreateOpts& AvCreateOpts::setCreateParams(LPVOID lpCreateParams)
{
    cs.lpCreateParams = lpCreateParams;
    return *this;
}

AvCreateOpts& AvCreateOpts::setInst(HINSTANCE hInstance)
{
    cs.hInstance = hInstance;
    return *this;
}

AvCreateOpts& AvCreateOpts::setMenu(HMENU hMenu)
{
    cs.hMenu = hMenu;
    return *this;
}

AvCreateOpts& AvCreateOpts::setParent(HWND hwndParent)
{
    cs.hwndParent = hwndParent;
    cs.style |= WS_CHILD; // must have
    return *this;
}

AvCreateOpts& AvCreateOpts::setCY(int cy)
{
    cs.cy = cy;
    return *this;
}

AvCreateOpts& AvCreateOpts::setCX(int cx)
{
    cs.cx = cx;
    return *this;
}

AvCreateOpts& AvCreateOpts::setY(int y)
{
    cs.y = y;
    return *this;
}

AvCreateOpts& AvCreateOpts::setX(int x)
{
    cs.x = x;
    return *this;
}

AvCreateOpts& AvCreateOpts::setStyle(LONG style)
{
    cs.style = style;
    return *this;
}

AvCreateOpts& AvCreateOpts::setText(LPCWSTR lpszName)
{
    cs.lpszName = lpszName;
    return *this;
}

AvCreateOpts& AvCreateOpts::setClass(LPCWSTR lpszClass)
{
    cs.lpszClass = lpszClass;
    return *this;
}

AvCreateOpts& AvCreateOpts::setExStyle(DWORD dwExStyle)
{
    cs.dwExStyle = dwExStyle;
    return *this;
}

AvCreateOpts AvListViewWrap::getEditOptions(HWND wnd)
{
    // set styles adequate for ListView
    return AvCreateOpts(false).setParent(wnd).setClass(WC_EDIT)
        .setStyle(WS_VISIBLE | ES_AUTOHSCROLL | WS_BORDER | WS_CHILD);
}

bool AvWndLight::getDblClicks() const
{
    return GetClassLong(m_wnd, GCL_STYLE) & CS_DBLCLKS;
}

AvWnd::AvWnd(HWND wnd)
    :AvWndLight(wnd), // this line always executes first!
     AvWndWrap(wnd)
{
}

AvWnd::AvWnd(const AvCreateOpts& options)
    :AvWndLight(av::createWnd(options)), // this line always executes first!
     AvWndWrap(m_wnd)
{
}

void AvWndWrap::destroyAvWnd()
{
    HWND wnd{this->getHwnd()};
    // here we must break inheritance destroy order!
    this->destroyAvWndWrap();
    DestroyWindow(wnd);
}

AvWnd::~AvWnd()
{
    destroyAvWnd();
}

AvEditLight::AvEditLight(HWND wnd)
    : AvWndLight(wnd)
{
}

void AvEditLight::selectAll()
{
    Edit_SetSel(m_wnd, 0, LPARAM(-1));
}

void AvEditLight::enable_CtrlBackspaceShortcut()
{
    SHAutoComplete(m_wnd, SHACF_AUTOAPPEND_FORCE_OFF | SHACF_AUTOSUGGEST_FORCE_OFF |
                   SHACF_FILESYSTEM | SHACF_URLALL);
}

AvListView::AvListView(HWND existingEditWnd)
    :AvWndLight(existingEditWnd), // this will execute first
     AvListViewWrap(existingEditWnd)
{
}

AvListView::AvListView(AvCreateOpts options)
    :AvWndLight(av::createWnd(options)), // this will execute first
     AvListViewWrap(m_wnd)
{
}

AvListView::~AvListView()
{
    // destroying all children
    edit.reset();

    // destroying the lv itself
    this->destroyAvWnd();
}

AvCreateOpts AvListView::getDefaultOpts()
{
    return AvCreateOpts(true).setClass(WC_LISTVIEWW);
}

AvComboBoxLight::AvComboBoxLight(HWND existingWnd)
    :AvWndLight(existingWnd)
{
}

void AvComboBoxLight::insertItem(const std::wstring& str, int index)
{
    ComboBox_InsertString(m_wnd, index, str.c_str());
}

// passing unexisting oldStr will do nothing
void AvComboBoxLight::editItem(const std::wstring& oldStr, const std::wstring& newStr)
{
    int index = ComboBox_FindString(m_wnd, -1, oldStr.c_str());
    if(index == CB_ERR)
        return;
    ComboBox_DeleteString(m_wnd, index);
    ComboBox_InsertString(m_wnd, index, newStr.c_str());
    selectString(newStr);
}

std::wstring AvComboBoxLight::getText() const
{
    ComboBox_GetCurSel(m_wnd);
    WCHAR buff[2048]{0};
    ComboBox_GetText(m_wnd, buff, sizeof(buff) /sizeof(WCHAR));
    return buff;
}

void AvComboBoxLight::selectString(const std::wstring& str)
{
    int index = ComboBox_FindString(m_wnd, -1, str.c_str());
    if(index == CB_ERR)
        return;
    ComboBox_SetCurSel(m_wnd, index);
}
