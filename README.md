# ⚙️ av (DLL library)

### All-in-one personal C++ dynamic library for simplifying WinAPI GUI development


## 📍 Overview

Operating systems and low-level programming have always been a strong interest of mine. While building GUI applications using WinAPI, I noticed that even simple programs require a significant amount of boilerplate and repetitive code.

To address this, I created **av** — a personal WinAPI wrapper that reduces overhead, improves development speed, and serves as a way to deepen my understanding of C++ library design.

## ✨ Technologies

- `C++`
- `WinAPI`
- `Visual Studio`
- `Git`

## 🚀 Features

- **Window Wrappers:** `AvWndWrap` simplifies HWND management, styles, and custom events  
- **Controls:** `AvEdit`, `AvListView`, `AvTitleBtn` for text boxes, lists, and custom title buttons  
- **Tray Icons:** `AvTrayIcon` for system tray notifications and menus  
- **Utilities:** Clipboard handling, theme detection, mouse/keyboard helpers, colors, and coordinate utilities  
- **INI Handling:** `AvIni` for configuration storage and retrieval  
- **Double Buffering:** `AvDoubleBuffer` for smoother, flicker-free drawing  
- **Tooltips:** `AvTooltip` for simple tooltip management  
- **Debug Output:** `AvPrint` for convenient debug logging  
- **Version Info:** `AvVersionInfo` for querying executable metadata

## 📚 What I Learned

- Advanced WinAPI usage
- Designing and structuring a C++ library
- Object-oriented programming principles
- Operator overloading
- RAII (resource management)
- Event handling and message interception
- Writing maintainable and documented code
- Using Git for version control

## 💡 Examples

### Debug Printing

```cpp
#include "av.h"

AvPrint avPrint;
avPrint << L"Hello from AV Library!" << av::endl;
```

### ListView Wrapper

```cpp
#include "av.h"

AvListView lv(existingListViewHWND);
lv.addColumn(L"Name");
lv.addItem(L"Item 1");
lv.setItemChecked(0, true);
```

### Tray Icon Usage

```cpp
#include "av.h"

AvTrayIcon tray;
tray.createDefault(ownerWindowHWND);
tray.hide();
```

### Custom Window Events

```cpp
#include "av.h"

AvWndWrap wnd(existingHWND);
wnd.setMsgEvent(WM_RBUTTONDOWN, [](AvWndWrap* thisWindow, WPARAM, LPARAM, bool*)
    {
        static AvPrint avPrint;
        avPrint << "Right mouse button was clicked!\n";
        return LRESULT(0);
    });

```


## 🔧 Possible Improvements

- Introduce a proper build system (e.g. CMake)
- Improve modularization of components
- Expand documentation and usage examples
- Add more abstractions for common WinAPI patterns
