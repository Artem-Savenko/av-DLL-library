/* This is my crazy idea to create a library that has everything in one place
 * 
 * Created: 3/29/2021 4:38:45 PM */

#pragma once
#pragma warning( disable:4251 ) // to get rid of warning about "needs to have a DLL interface"

    // ##### macro definitions
#if defined(AV_EXPORT)
#define EXPORT __declspec (dllexport)
#else
#define EXPORT __declspec (dllimport)
#endif

#define avInst ::GetModuleHandle(0)

// AV_DLL_NAME
#ifdef _WIN64
    #ifdef _DEBUG
        #define AV_DLL_NAME "avD64x"
    #else   
        #define AV_DLL_NAME "av64x"
    #endif  
#else   // _WIN32
    #ifdef _DEBUG
        #define AV_DLL_NAME "avD"
    #else   
        #define AV_DLL_NAME "av"
    #endif      
#endif

// SET LIB NAME AUTOMATICALLY FOR USERS
#ifndef AV_EXPORT
    #pragma comment(lib, AV_DLL_NAME)
#endif

#define AvPoint  AvPointT<int>
#define AvPointF AvPointT<float>
#define AvRect  AvRectT<int>
#define AvRectF AvRectT<float>

// forward declarations
template <typename T = int>
class EXPORT AvPointT;
template <typename T = int>
class EXPORT AvRectT;
class AvCreateOpts; // required for av::createWnd()
class AvWndWrap;    // required for av_event_t

    // ##### 3rd party includes
#include <Windows.h>
#include <string>
#include <string_view>
#include <vector>
#include <memory>
#include <CommCtrl.h>

    // ##### Avtem includes
#include <../res/resource.h>

    // ### typedefs
typedef unsigned int uint;
typedef wchar_t * wstr;
typedef const wchar_t * cwstr;
typedef const char * cstr;

using av_event_t = LRESULT(*)(AvWndWrap*, WPARAM, LPARAM, bool* useRetValue);

    // ### AvApp window messages

// sent when user engages renaming: hits F2 
// or clicks twice slowly (i.e. in Windows Explorer)
const uint AVM_RENAME_CLICK = RegisterWindowMessageW(L"AVM_RENAME_CLICK");
// triple LMB click. Selects the whole text (usually a row)
// (parameters are exact as for WM_LBUTTONDOWN message)
//      WPARAM - (RESERVED) contains VK_ code of the mouse button
//      LPARAM - loword contains x, hiword contains y
//               client coordinates of 3rd click
const uint AVM_TRIPLE_CLICK = RegisterWindowMessageW(L"AVM_TRIPLE_CLICK");

// this message was created to redirect Edit wm_char msg to its parent
// WPARAM is wParam of the WM_CHAR message, 
// LPARAM is UINT message (i.e. WM_CHAR or WM_KILLFOCUS)
const uint AVM_EDITCHARMSG = RegisterWindowMessageW(L"AVM_EDITCHARMSG");

// Message dedicated for AvListView's.
// It is sent when user releases l button inside the window (list view)
// (because standard LV jerk doesn't send one)
const uint AVM_LV_LBUTTONUP = RegisterWindowMessageW(L"AVM_LV_LBUTTONUP");

struct MsgEvent
{
    uint wm_message;
    av_event_t func;
    bool userDefined; // set this to FALSE if it's a default AvWnd message

    MsgEvent(uint WM_Message, av_event_t funcPtr, bool UserDefined)
        :wm_message(WM_Message), func(funcPtr), userDefined(UserDefined)
    {}
};

struct EXPORT TableIndex
{
    int row;
    int col;

    TableIndex() = default;
    TableIndex(int Row, int Column)
        :row(Row), col(Column)
    {}
};

namespace av
{
    // all enums
    enum Color 
    {
        white      = RGB(255 , 255, 255),
        black      = RGB(0   , 0  , 0  ),
        red        = RGB(255 , 0  , 0  ),
        green      = RGB(0   , 255, 0  ),
        darkGreen  = RGB(27  , 140, 60),
        blue       = RGB(0   , 0  , 255),
        yellow     = RGB(255 , 255, 0  ),
        pink       = RGB(255 , 175, 200),
        purple     = RGB(165 , 75 , 165)
    };

    enum BtnState 
    {
        Normal,
        Pushed,
        Hovered,
        Disabled
    };

    enum Modifier 
    {
        none  = 0,
        alt   = 1 << 1,
        shift = 1 << 1,
        ctrl  = 1 << 2,
        win   = 1 << 3,
        lCtrl,
        rCtrl,
        lShift,
        rShift,
        lAlt,
        rAlt
    };

    enum class CoordMode 
    {
        Screen = 0,
        Parent,
        Window,
        Client
    };

    enum Direction
    {
        Left = 0,
        Up,
        Right,
        Down,
    };

    enum class WinType
    {
        Existing = 0,
        Parent,
        Child
    };

        // #### booleans
    EXPORT bool isClassicThemeOn();
    EXPORT bool isCurrentThemeNameEmpty();
    EXPORT bool isTopMost(HWND hwnd);
    EXPORT bool isWndHovered(HWND hwnd);
    EXPORT bool isKeyDown(int vkCode);
    EXPORT bool strContains(const TCHAR *str, TCHAR wantedChar);  // must be null-terminated
    
    template <typename T = int>
    bool liesBetween(T value, T start, T end, bool inclusive = true) 
    {
        return inclusive ? value >= start && value <= end
                         : value > start && value < end;
    }

    template <typename T = int>
    T constrain(T value, T minValue, T maxValue)
    {
        return max(minValue, min(maxValue, value));
    }

        // #### getters
    EXPORT std::wstring getCurrentThemeName();
    EXPORT POINT getMousePos();
    EXPORT int getWndWidth(HWND hwnd);
    EXPORT int getWndHeight(HWND hwnd);
    EXPORT RECT getWndRect(HWND hwnd);  // returns a rectangle in SCREEN coordinates
    EXPORT HICON getExeIcon();
    EXPORT RECT getCloseBtnRect(HWND hwnd);
    EXPORT SIZE getCloseBtnSize(HWND hwnd);
    EXPORT RECT getMinimizeBtnRect(HWND hwnd);
    EXPORT SIZE getMinimizeBtnSize(HWND hwnd);
    EXPORT std::wstring getClassName(HWND hwnd);
    EXPORT std::wstring getExePath();
    EXPORT cwstr getAbsPath(cwstr relPath);
    EXPORT cwstr delFileName(cwstr pathWithFile);
    EXPORT std::wstring getExeDir();
    EXPORT std::wstring getEditText(HWND edit);     // limited to 2048 Tchars
    EXPORT void toggleFullScreen(HWND hwnd);
    EXPORT cwstr getClipboardText();  // just gets clipboard text
    
        // #### setters
    EXPORT void setWndPos(HWND hwnd, int left, int top);
    EXPORT void setWndWidth(HWND hwnd, int width);
    EXPORT void setWndHeight(HWND hwnd, int height);
    EXPORT void copyToClipboard(cwstr string);  // just copies string to clipboard
    EXPORT void createDir(cwstr absolutePath);

    template <typename Type>
    std::wstring numToStr(Type number, int radix = 10) 
    {    
        WCHAR hexStr[20] = {0};
        wsprintf(hexStr, L"%#x", number);
        switch(radix) 
        {
            case 10: return std::to_wstring(number);
            case 16: return hexStr;
        }
        return L""; // unimplemented radix
    }

    EXPORT void toggleTopMostStyle(HWND wnd);
    EXPORT void setTopmostStyle(HWND wnd, bool enable);

    EXPORT void msg(cwstr text, HWND owner = 0);
    EXPORT Modifier getModifiers();
    EXPORT std::wstring getTempPath();
    EXPORT HWND createWnd(const AvCreateOpts& options);

    static cwstr endl = L"\n";

    // WND MUST HAVE SOME TEXT
    EXPORT int getIdealWidth(HWND wnd);
    // RETURNS MAX POSSIBLE FONT HEIGHT
    EXPORT int getIdealHeight(HWND wnd);

    EXPORT std::wstring getWndText(HWND wnd);
    EXPORT void setWndText(HWND wnd, cwstr text);

    EXPORT void assertAvDllVersion(std::wstring_view version);
    EXPORT std::wstring getCurrAvDllName();
    std::wstring getWrongAvDllMsg(std::wstring_view expectedVersion);
    // This function converts a double-null-terminated string that has values separated by NULL character
    // which can be encountered in several WinAPI functions like GetPrivateProfileSectionNamesW()
    EXPORT std::vector<std::wstring> doubleNullTermStrToVec(cwstr str);
    // trims whitespaces from left and right
    EXPORT std::wstring trimStr(const std::wstring& str);
}

namespace privFuncs
{
    HFONT createDefaultFont();
}

// Create options that allow you to easily create a new HWND.
// You can use it in the following ways:
// 1) Use constructor with initializeDefaultAvWnd set to "true",
//    which will set default values for a generic window.
// 2) Use constructor with initializeDefaultAvWnd set to "false",
//    and initialize every single parameter yourself.
class EXPORT AvCreateOpts
{
public:
    AvCreateOpts(bool initializeDefaultAvWnd);

    AvCreateOpts& setCreateParams(LPVOID lpCreateParams);
    AvCreateOpts& setInst(HINSTANCE hInstance);
    AvCreateOpts& setMenu(HMENU hMenu);
    AvCreateOpts& setParent(HWND hwndParent);
    AvCreateOpts& setCY(int cy);
    AvCreateOpts& setCX(int cx);
    AvCreateOpts& setY(int y);
    AvCreateOpts& setX(int x);
    AvCreateOpts& setStyle(LONG style);
    AvCreateOpts& setText(LPCWSTR lpszName);
    AvCreateOpts& setClass(LPCWSTR lpszClass);
    AvCreateOpts& setExStyle(DWORD dwExStyle);

private:
    friend HWND av::createWnd(const AvCreateOpts& options);

    CREATESTRUCTW cs{};
};

class EXPORT AvPrint
{
public:
    AvPrint &operator<<(char *str);
    AvPrint &operator<<(wchar_t *str);
    AvPrint &operator<<(const char& c);
    AvPrint &operator<<(const wchar_t& wc);
    AvPrint &operator<<(const char *str);
    AvPrint &operator<<(const wchar_t *str);
    AvPrint &operator<<(const std::string &str);
    AvPrint &operator<<(const std::wstring &str);
    AvPrint &operator<<(bool boolean);
    AvPrint &operator<<(const POINT &point);
    AvPrint &operator<<(const RECT &rect);
    AvPrint &operator<<(const HWND &wnd);
    template <typename Type>
    AvPrint &operator<<(Type number)  
    {   
        OutputDebugStringW(av::numToStr(number).c_str());
        return *this;
    }
    template <typename Type>
    AvPrint &operator<<(AvPointT<Type> pt)
    {
        return operator<<(POINT{ pt.x, pt.y });
    }
    template <typename Type>
    AvPrint& operator<<(AvRectT<Type> rect)
    {
        return operator<<(RECT{ rect.x, rect.y, rect.getR(), rect.getB()});
    }

    AvPrint& printCount();

private:
    uint count = 0;
};
static AvPrint avPrint; // for global access


class AvTrayIcon; // forward declaration for class AvTitleBtn
class EXPORT AvTitleBtn     // avTodo: fix drawing glitches (double buffering?)
{                           // avTodo: make buttons transparent
    static std::vector <AvTitleBtn *> *titleBtns;
    static std::vector <HICON> *defaultIcons;
    static TRACKMOUSEEVENT trackMouseEvent;
    static HHOOK hook;

    HWND hwnd;  
    HWND hwndOwner;
    void (*onClickFunc)();  // ptr to function that caller will specify
    HINSTANCE hInstance;
    HICON icon;
    WNDPROC oldProc;
    av::BtnState prevState;
    int btnNrAccordingToCloseBtn;
    AvTrayIcon *trayIcon;    // for default ToTray button

    // member + static functions
    static void loadDefaultIcons();
    static void unloadDefaultIcons();
    static bool installHook();
    static void uninstallHook();
    static LRESULT CALLBACK titleBtnProc(HWND btn, UINT message, WPARAM wparam, LPARAM lparam);
    static LRESULT CALLBACK hookProc(int code, WPARAM wparam, LPARAM lparam);
    static AvTitleBtn *find(HWND buttonHWND);

    void customizeClassAttributes();
    void drawIcon(HDC hdc, HICON Icon);
    void drawClassicBtn(HDC hdc, av::BtnState btnState);
    void drawAeroBtn(HDC hdc, av::BtnState btnState);
    void redrawIfNeeded();
    void moveButton();
    void toggleTopmostStyle();
    POINT getIconOffset();      
    av::BtnState getState();

public:
    // default icons provided by "av" library
    enum DefIcons 
    {
        First   = IDI_PIN_GRAY,      // shows where enum starts (do not remove it!)
         PinGray = IDI_PIN_GRAY,
         PinRed  = IDI_PIN_RED,
         ToTray  = IDI_TOTRAY,
        Last    = IDI_TOTRAY         // shows where enum ends (do not remove it!)
    };
    enum DefFunctions 
    {
        ToggleTopmostFunc = 1,
        ToTrayFunc
    };

    AvTitleBtn();
    ~AvTitleBtn();

    void create(HWND HwndOwner, HINSTANCE HInstance, int btnPosFromRight, 
                void (*OnClickFunc)(), HICON Icon);
    void createToTray(HWND owner, int btnPosFromRight);
    void createToggleTopmost(HWND owner, int btnPosFromRight);
    void setIcon(HICON icon); // you can pass default icon ENUM
    void draw(av::BtnState btnState = av::Normal);
    bool isDefaultToggleTopMost();
    AvTrayIcon* getTrayIcon();

    static void onDllAttach();
    static void onDllDetach();
};

class EXPORT AvVersionInfo
{
public:
    AvVersionInfo(cwstr absModulePath = nullptr);
    
    const std::wstring& companyName() const;   // DO NOT CHANGE THE ORDER OF ATTRIBUTES!
    const std::wstring& productName() const;
    const std::wstring& fileVersion() const;
    const std::wstring& fileDescription() const;
    const std::wstring& productVersion() const;
    const std::wstring& origExeName() const;

private:
    std::wstring mCompanyName{};   // DO NOT CHANGE THE ORDER OF ATTRIBUTES!
    std::wstring mProductName{};
    std::wstring mFileVersion{};
    std::wstring mProductVersion{};
    std::wstring mOrigExeName{};
    std::wstring mFileDescription{};

    byte *getVS_VersionInfo_f(cwstr absModulePath);
    void fillAttributesFromBytes(const byte *bytes, const wchar_t *langID);
};

// Manipulates a Notification Icon (sometimes called tray icon).
// It is also capable of minimizing/restoring the assigned window to/from notification area.
class EXPORT AvTrayIcon
{
public:
    static const int s_defaultMenu = ID_DEFAULT_TRAY_MENU;

    AvTrayIcon();
    ~AvTrayIcon();

    void create(HWND ownerWnd, const wchar_t *tooltipText, HICON icon, 
               uint contextMenuID, HINSTANCE moduleContainingTheMenu);
    void createDefault(HWND owner);

    bool isIconVisible() const;
    void hideTrayIcon();
    void showTrayIcon();

    // Minimizing/restoring functionality
    void minimizeToTray();
    void restoreFromTray();
    const WINDOWPLACEMENT& getWndPlacement() const;
    void setWndPlacement(const WINDOWPLACEMENT& wndPlacement);

private:
    static const uint AM_TASKBARCREATED;
    static const uint AM_TRAYICONNOTIFY = WM_USER +22;
    static uint objectsCreated;
    static std::vector<AvTrayIcon *> *trayIcons;
    static HHOOK hook;

    NOTIFYICONDATAW d_iconData{};
    uint d_contextMenuID{};
    HINSTANCE d_instance{};
    bool d_visible{};
    // Here we store wnd placement every time user clicks "minimize to tray"
    WINDOWPLACEMENT d_wndPlacement{};

    // member functions
    static bool installHook();
    static void uninstallHook();
    static LRESULT CALLBACK hookProc(int code, WPARAM wparam, LPARAM lparam);

    void onTrayIconNotify(LPARAM lparam);// i.e. when user clicks tray icon
    void processDefaultContextMenu(int menuID); // i.e. tray popup
    int showPopup();  // returns menu ID that user selected, NULL otherwise
};

template <typename T1, typename T2>
struct EXPORT AvKeyValueStr
{
    T1 key;
    T2 value;
};

class EXPORT AvIni
{
public:
    // iniFileName can be a relative or an absolute path. Use \\ backslashes only.
    AvIni(cwstr iniFileName, bool CreateFileIfDoesNotExist = true);
    ~AvIni();

    void clearSection(cwstr section);

    int  loadInt(cwstr keyName, int defaultValue, cwstr section = L"Settings");
    bool loadBinary(cwstr keyName, void * data, int dataSize, cwstr section = L"Settings");    // 1024 bytes max
    bool loadBoolean(cwstr keyName, bool defaultValue, cwstr section = L"Settings");       
    std::wstring loadString(cwstr keyName, cwstr defaultValue, cwstr section = L"Settings");   // 1024 bytes max
    std::vector<std::wstring> enumerateSections() const;
    std::vector<AvKeyValueStr<std::wstring, std::wstring>> enumerateKeysAndValues(cwstr section) const;

    void saveBinary(cwstr keyName, void * data, int dataSize, cwstr section = L"Settings");    // 1024 bytes max
    void saveString(cwstr keyName, cwstr value, cwstr section = L"Settings");                        // 1024 bytes max
    void saveInt(cwstr keyName, int value, cwstr section = L"Settings");                        // 1024 bytes max
    void saveBoolean(cwstr keyName, bool value, cwstr section = L"Settings");       

private:
    std::wstring *mFileName;
    std::wstring *mIniAbsPath;

    void createFileIfNotExists();
};

class EXPORT AvDoubleBuffer
{
public:
    // you must call bitBlt after you finish drawing
    static HDC getMemDC(const HDC& hdcDest, const uint& width, const uint& height);
    // don't forget to release/delete your DC
    static void bitBlt(const HDC& hdcDest);

private:
    static uint mWidth;
    static uint mHeight;
    static HDC mHdcDest;
    static HDC mHdcMem;
    static HBRUSH mBrush;
    static HBITMAP mHBmp;
};

// DEPENDENCY: ComCtl ver.6 in YOUR manifest
// AvTooltips are multi-line by default (use \n).
// Notice - in Windows, tooltips are separate undependent windows
class EXPORT AvTooltip
{
public:
    AvTooltip() = delete;
    AvTooltip(const AvTooltip& src) = delete;
    AvTooltip(HWND Window, cwstr TooltipText, bool manual = false);
    ~AvTooltip();
    
    AvTooltip& operator=(const AvTooltip& src) = delete;

    void setText(cwstr Text);
    std::wstring getText() const;
    HWND getTooltipHWND() const;
    int getDelayTime(UINT TTDT_enum) const; // returns delay time in Milliseconds
    // Set parameter milliseconds to -1, in order to reset to default value.
    // Maximum allowed value 32'767 (ask microsoft why)
    void setDelayTime(UINT TTDT_enum, int milliseconds);
    void showTrayIcon(); // works only for AvTooltip that is "Manual"
    void showFor(int millisecondCount); // works only for AvTooltip that is "Manual"
    void hideTrayIcon(); // works only for AvTooltip that is "Manual"

private:
    HWND tool;      // The window for which tooltip is created
    HWND tooltip;   // The tooltip window itself because it's a separate window
    TOOLINFOW tInfo;
    const int TIMER_ID {0x123};
    
    // METHODS
    void addWindow(HWND Window, cwstr TooltipText, bool manual);
    static void onTimer(HWND tooltipWnd, UINT, UINT_PTR timerId, DWORD);
};

class EXPORT AvVersChecker
{
    
};

// inheritance hell!
template <typename T>
class EXPORT AvPointT
{
public:
    T x;
    T y;

    AvPointT() = default;
    AvPointT(T X, T Y) { x = X; y = Y; }
    AvPointT(const POINT& pt){ x = (T)pt.x; y = (T) pt.y; }
    AvPointT<T>& operator++() { ++x; ++y; return *this; }
    AvPointT<T>& operator--() { --x; --y; return *this; }
    AvPointT<T>& operator+=(T num) { x += num; y += num; return *this; }
    AvPointT<T>& operator-=(T num) { x -= num; y -= num; return *this; }
    AvPointT<T>& operator*=(T num) { x *= num; y *= num; return *this; }
    AvPointT<T>& operator/=(T num) { x /= num; y /= num; return *this; }
    AvPointT<T> operator+(const AvPointT<T>& other) { return {x+other.x, y+other.y};}
    AvPointT<T> operator-(const AvPointT<T>& other) { return {x-other.x, y-other.y}; }
    AvPointT<T> operator*(const AvPointT<T>& other) { return {x*other.x, y*other.y}; }
    AvPointT<T> operator/(const AvPointT<T>& other) { return {x/other.x, y/other.y}; }
    bool operator==(const AvPointT<T>& other) const
    {
        return x == other.x && y == other.y;
    }
    bool operator!=(const AvPointT<T>& other) const
    {
        return !(*this == other);
    }
    T getDistance(const AvPointT<T>& other) const
    {
        T X = x -other.x;
        T Y = y -other.y;
        X *= X;
        Y *= Y;

        T sum = X + Y;
        return (T) (sqrt((double) sum));
    }

    // creates a copy of current coordinates relative to a parent
    AvPointT<T> relativeToParent(HWND parent) const
    {
        POINT pt = {(long)x, (long)y};
        MapWindowPoints(HWND_DESKTOP, parent, &pt, 1);
        return pt;
    }
};
    // and define all templates
template class AvPointT<long>;
template class AvPointT<int>;
template class AvPointT<float>;
template class AvPointT<double>;
template class AvPointT<long long>;

template <typename T>
class EXPORT AvRectT
{
public:
    T x;
    T y;
    T width;
    T height;

    AvRectT() { x = y = width = height = (T)0; }
    AvRectT(const RECT& r)
        :x((T)r.left), y((T)r.top),
         width((T)r.right -r.left), height((T)r.bottom -r.top)
    { 
        normalize();
    }
    // pseudo-constructors
    static AvRectT createBySize(T X, T Y, T Width, T Height)
    {
        AvRectT r;
        r.set(X, Y, Width, Height);
        return r;
    }
    static AvRectT createByRect(T left, T top, T right, T bottom)
    {
        AvRectT r;
        r.set(left, top, right -left, bottom -top);
        return r;
    }

    operator RECT() const
    {
        return RECT{long(x), long(y), long(x +width), long(y +height)};
    }

// ============= member functions
    T getL() const 
    {
        return x; 
    }

    T getT()  const
    { 
        return y; 
    }

    T getR() const
    {
        return x + width;
    }

    T getB() const
    {
        return y + height;
    }
    // get right bottom point
    AvPointT<T> getRB() const
    {
        return { getR(), getB() };
    }
    bool operator==(const AvRectT& other) const
    {   
        return x == other.x
            && y == other.y
            && width  == other.width
            && height == other.height;
    }
    bool operator!=(const AvRectT& other) const
    {
        return !(*this == other);
    }
    AvRectT<T>& set(T X, T Y, T W, T H)
    {
        x = X;
        y = Y;
        width = W;
        height = H;
        return *this;
    }
    AvRectT<T>& moveBy(T X, T Y)
    {
        x += X;
        y += Y;
        return *this;
    }
    AvRectT<T>& inflate(T X, T Y)  // pass negative values to shrink
    {
        x -= X;
        y -= Y;
        width  += X;
        height += Y;
        return *this;
    }
    AvRectT<T>& normalize()    // makes LT point always at top left
    {
        x = min(x, getR());
        y = min(y, getB());
        width  = abs(width);
        height = abs(height);
        return *this;
    }
    bool containsPt(const AvPointT<T>& pt) const
    {
        return av::liesBetween(pt.x, x, x+width)
            && av::liesBetween(pt.y, y, y+height);
    }
};
    // and define all templates
template class AvRectT<int>;
template class AvRectT<float>;
template class AvRectT<double>;
template class AvRectT<long>;

// Just a wrapper for WinAPI window that makes calling functions on it much easier
class EXPORT AvWndLight
{
protected:
    // if you want to change HWND, create new AvWndLight object.
    const HWND m_wnd;

public:
    AvWndLight(HWND wnd);
    virtual ~AvWndLight() = default;

    // equality for all Av Windows means that they have the same HWND
    bool operator==(HWND rhs) const { return m_wnd == rhs; }
    bool operator!=(HWND rhs) const { return m_wnd != rhs; }

    explicit operator HWND() const;
    explicit operator HWND();
    // Casting doesn't work because of jerks from microsoft...
    // use getHwnd() instead

    HWND getHwnd();
    HWND getParent() const;
    void setParent(HWND parent);    // automatically adds/removes WS_CHILD and WS_POPUP style
    bool isIconVisible() const;
    void setVisible(bool visible);
    int getWidth() const;
    void setWidth(uint width);
    int getHeight() const;
    void setHeight(uint height);
    AvPoint getSize() const;
    void setSize(AvPoint size);
    
    // x and y can be in different coordinate systems.
    // it depends on the following:
    //
    // If window is top-most - it returns in Screen coordinates
    // If window is a child - it returns relative to parent (client coordinate system)
    //
    // THAT'S IT. If you wanna different behaviour, do it YOURSELF
    // edit: use AvPoint::relativeToParent(HWND parent)
    int getX() const;   
    void setX(int x);
    void moveX(int xAmount); // move to the right x pixels
    int getY() const;
    void setY(int y);
    void moveY(int yAmount); // move to the right x pixels
    AvPoint getPos() const;
    void setPos(AvPoint pos);
    AvRect getRect() const;
    AvPoint getClientSize() const;

    AvPoint getPosWindow() const;   // gets Position relative to parent's WINDOW rectangle
    int getXWindow() const; // gets x coordinate relative to parent's WINDOW rectangle
    int getYWindow() const; // gets y coordinate relative to parent's WINDOW rectangle

    // styles
    void setStyle(uint WS_style);
    void setExStyle(uint WS_EX_style);
    void deleteStyle(uint WS_style);
    void deleteExStyle(uint WS_EX_style);
    bool isStyleOn(uint WS_style) const;
    bool isExStyleOn(uint WS_EX_style) const;
    uint getAllStyles() const;
    uint getAllExStyles() const;

    std::wstring getTextCppStr() const;
    // Warning: use return result immediately! Any further call from
    // your entire program can invalidate it.
    cwstr getText() const;
    void setText(const std::wstring& text);
    void setText(cwstr text);
    bool getDblClicks() const; // returns "true" if double clicks are on
    void setDblClicks(bool enable);

    // Stores the data inside Window's additional bytes
    void setUserData(void* data);
    // Gets the data from Window's additional bytes
    void* getUserData() const;
};


// A more advanced wrapper for WinAPI window.
// It doesn't store anything in "UserData" block of the memory for this window
// YOU MUST DESTROY AvWndWrap OBJECT BEFORE WinAPI window!
// YOU CAN HAVE ONLY 1 AvWndWrap OBJECT PER WinAPI window!
class EXPORT AvWndWrap: virtual public AvWndLight
{
public:
    AvWndWrap(HWND hWnd);
    
    // rule of 5
    ~AvWndWrap() override;
    // don't copy AvWndWrap, because it's dumb
    AvWndWrap(const AvWndWrap& other)      = delete;
    void operator=(const AvWndWrap& other) = delete;

    // Allow moving
    AvWndWrap(AvWndWrap&& other)            = default;
    AvWndWrap& operator=(AvWndWrap&& other) = default;

    // message events
    void setMsgEvent(uint WM_message, av_event_t func);
    void copyMsgEvents(AvWndWrap* sourceWndWithEvents);
    // this function is for users only
    void deleteMsgEvent(uint WM_message);
 
    // AvTooltip is an optional feature of AvWndWrap.
    // If you want to use the tooltip, you have to create it by calling "setTooltipTxt()"
    // with the text that the tooltip will display.
    // If tooltip wasn't created, the behavior of getTooltip() and getTooltipText() is undefined
    AvTooltip& getTooltip();
    std::wstring getTooltipText() const;
    void setTooltipText(cwstr text);

    HCURSOR getCursor();
    void setCursor(LPWSTR IDC_value);
    
protected:
    // What if user sets their own timer for this window??
    // AvWndWrap's timer must not conflict with it!
    // That's why we assign a big random value to avoid possible collision
    // STUFF BELOW WEREN'T CHECKED.
    static constexpr uint TIMER_AVWNDWRAP_LMB_DOWN = 1'091'561;
    static constexpr LPWSTR NO_CURSOR = 0;
    bool doubleClickHappened = false;
    bool tripleClickHappened = false;
    LPWSTR cursorId = 0;  // if 0 then custom cursor is not set
    LRESULT retValue{}; // used only in newWndProc;
    void* userData = 0; // here user puts their data for any purposes
    bool cursorMessageActivated = false;
    LPWSTR prevCursorId = AvWndWrap::NO_CURSOR;
    HCURSOR cursor {LoadCursor(0, IDC_ARROW)};
    std::unique_ptr<AvTooltip> m_tooltip{nullptr};
    
    // events set by user and AvWndWrap
    std::unique_ptr<std::vector<MsgEvent>> events;

    // =============== mem.funcs
    static LRESULT CALLBACK newWndProc(HWND wnd, UINT msg,
            WPARAM wParam, LPARAM lParam, UINT_PTR id, DWORD_PTR data);
    static VOID CALLBACK onLMBdownTimer(HWND hwnd, UINT message,
                                    UINT_PTR iTimerID, DWORD dwTime);
    virtual void generateAVMmsgs(UINT msg, WPARAM wParam, LPARAM lParam);
    // for internal use (AvLib) only
    bool handleUserEvents(UINT msg, WPARAM wParam, LPARAM lParam);
    // All classes that implement RAII for WinAPI windows
    // must call this function in their destructors
    // in order to properly destroy the object.
    void destroyAvWnd();
    void setMsgEvent(uint WM_message, av_event_t func, bool userDefined);
    void haltIfAlreadySubclassed() const;
    void installDestroyGuard();
    void subclass();
    void unsubclass();
    void onNCLMBdown(WPARAM wParam, LPARAM lParam); // for all double-triple clicks, etc.
    void onLMBup(WPARAM wParam, LPARAM lParam) const; // for all rename clicks
    bool isDoubleClick() const;
    bool isTripleClick() const;
    bool isRenameClick() const;

private:
    // deletes this object (required to break inheritance destroy order)
    // use it ONLY in ~AvWnd()
    void destroyAvWndWrap();
};

class EXPORT AvWnd : public AvWndWrap
{
public:
    AvWnd(HWND existingWnd);
    AvWnd(const AvCreateOpts& options);
    ~AvWnd() override;
};

class EXPORT AvEditLight: virtual public AvWndLight
{
public:
    AvEditLight(HWND wnd);
    virtual ~AvEditLight() = default;

    void selectAll();
    void enable_CtrlBackspaceShortcut();
};

// default Avtem Edit control
class EXPORT AvEditWrap: public AvWndWrap, public AvEditLight
{
public:
    AvEditWrap(HWND existingWnd);

protected:
    void installTripleClick();
};

// Creates a WinAPI Edit and adds AvWndWrapper functionality to it.
// Manages the window lifetime (RAII).
//
// You can use it in the following ways:
// 1) Just pass an existing HWND
// 2) Create edit from scratch using AvCreateOpts and
//    setting every single create parameter manually.
//    Hint: Use AvEdit::getDefaultOpts() to initiate some default AvEdit options

class EXPORT AvEdit: public AvEditWrap
{
public:
    AvEdit(HWND existingEditWnd);
    AvEdit(AvCreateOpts options);
    ~AvEdit() override;

    // Default options for AvEdit created from scratch
    static AvCreateOpts getDefaultOpts();
private:
    void initDefaultStuff();
};

class EXPORT AvComboBoxLight: public AvWndLight
{
public:
    AvComboBoxLight(HWND existingWnd);

    std::wstring getText() const;

    // Inserts a string at index. If index is -1, item is added to the end of the list
    void insertItem(const std::wstring& str, int index = -1);
    // Passing unexisting oldStr will do nothing
    void editItem(const std::wstring& oldStr, const std::wstring& newStr);
    // Sets the current selection to "str" IF it exists
    // in the listbox. Passing unexisting str will do nothing
    void selectString(const std::wstring& str);
};

// For easier function calls on WinAPI ListView
class EXPORT AvListViewLight : virtual public AvWndLight
{
public:
    AvListViewLight(HWND existingListView);  // assign existing HWNDs

    // column stuff. Everything is 0BI (0 based index)
    void addColumn(cwstr text, int index = -1); // -1 means "append"
    void deleteColumn(int index);
    uint getColumnCount() const;
    uint getColumnWidth(int index) const;
    void setColumnWidth(int index, int width);
    AvRect getColumnRect(uint index) const;
    void ensureColumnVisibility(uint colIndex);
    void ensureItemVisibility(uint rowIndex);

    // manipulating items
    uint getItemCount() const;
    int getSelIndex() const;  // for single selection LV
    std::vector<uint> getSelIndexes() const; // for single + multi-selection LV
    TableIndex getItemIndexByCoords(int x, int y) const; // {-1,-1} means there's no item
    void setSelIndex(int index); // -1 to deselect
    void addItem(cwstr text, int index = -1); // -1 means "append"
    void setItem(cwstr newText, int index, int col = 0);
    void deleteItem(int index);
    void clear();
    cwstr getItem(int index, int col = 0) const;
    bool itemExists(int indexRow, int indexCol = 0) const;
    bool itemExists(const TableIndex& tableInd) const;

    bool swapItems(int index1, int index2); // true if swap happened
    void moveItem(int index, av::Direction dir);
    void moveSelItem(av::Direction dir);

    bool isItemChecked(int index) const;
    void setItemChecked(int index, bool check);

    // Extended List-View Styles (you can type words to left to find them all)
    void setLVExStyle(uint LVS_exStyle);
    void deleteLVExStyle(uint LVS_exStyle);

    AvRect getItemRect(uint item0BI, int col0BI) const; // pass -1 for col0BI to get rect for all columns
    
private:
    static constexpr UINT itemStrBuffSize = 1024;
};

// Advanced ListView wrapper
class EXPORT AvListViewWrap: public AvListViewLight, public AvWndWrap
{
public:
    AvListViewWrap(HWND existingWnd);
    ~AvListViewWrap() override;
    // allow play with it like a usual WinAPI window
    AvEdit& getEdit();
    void setEditableLabels(bool editable);  // entire LV ability to edit labels

public:
    bool tabbable = true;    // allows user to quick-edit labels with TAB

public:
    std::unique_ptr<AvEdit> edit; // in-built edit for editing items
    TableIndex savedLMBupPos; // for editing items
    bool editableLabels = true;
    bool lmbWasPressedDurTimer = false;
    bool timerRenameRunning = false;
    int selItemBeforeLMBdown = -1;
    static const int AvSubclassEditForLV_ID = 2;
    
    // overriden stuff
    void onNCLMBdown(WPARAM wParam, LPARAM lParam);
    void onLMBup(WPARAM wParam, LPARAM lParam);
    virtual void generateAVMmsgs(UINT msg, WPARAM wParam, LPARAM lParam);
    void initEdit();
    void initLV();
    void editItem(const TableIndex& index); // pops an edit box over the item
    void saveLMBupPos(LPARAM lParam);
    static AvCreateOpts getEditOptions(HWND wnd);
    static LRESULT onEditCharMsg(AvWndWrap* wnd, WPARAM vkCode, LPARAM msg, bool* useReturn);
    static LRESULT onRenameClick(AvWndWrap* wnd, WPARAM wp, LPARAM lp, bool* useReturn);
    static LRESULT hideEdit     (AvWndWrap* wnd, WPARAM wp, LPARAM lp, bool* useReturn);
    static VOID CALLBACK onLMBupTimer(HWND hwnd, UINT message,
                                      UINT_PTR iTimerID, DWORD dwTime);
    static LRESULT CALLBACK editWndProc(HWND wnd, UINT msg,
                                        WPARAM wParam, LPARAM lParam, UINT_PTR id, DWORD_PTR data);
};

// Creates a WinAPI ListView and adds AvWndWrapper functionality to it.
// Manages the window lifetime (RAII).
//
// You can use it in the following ways:
// 1) Just pass an existing HWND
// 2) Create ListView from scratch using AvCreateOpts and
//    setting every single create parameter manually.
//    Hint: Use AvListView::getDefaultOpts() to initiate
//    some default AvListView options.

class EXPORT AvListView: public AvListViewWrap
{
public:
    AvListView(HWND existingEditWnd);
    AvListView(AvCreateOpts options);
    ~AvListView() override;

    // Default options for AvListView created from scratch
    static AvCreateOpts getDefaultOpts();
};

class EXPORT AvChmFile
{
public:
    AvChmFile(cwstr path, cwstr nameWOspacesEtc);

    void createInTemp();    // copies the file from working dir into windows temp dir
    void deleteFromTemp();  // deletes the file from windows temp dir
    void open(HWND owner);  // opens the file from windows temp dir
private:
    std::wstring relPath;
    std::wstring tempPath;     // path in windows temp dir
    std::wstring tempPathDir;  // directory in windows temp dir
    std::wstring robustName;   // name that doesn't have spaces, special symbols, etc.
};
