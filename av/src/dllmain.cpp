// dllmain.cpp : Defines the entry point for the DLL application.

#include <Windows.h>
#define AV_EXPORT
#include <av.h>

BOOL APIENTRY DllMain( HMODULE hModule,
                       DWORD  ul_reason_for_call,
                       LPVOID lpReserved
                     )
{
    AvRectT<> r{3,3, 10,10};
    av::liesBetween<int>(3, 10,10);

    (void)hModule;
    (void)lpReserved;

    switch (ul_reason_for_call)
    {
        case DLL_PROCESS_ATTACH: AvTitleBtn::onDllAttach();     break;
        case DLL_PROCESS_DETACH: AvTitleBtn::onDllDetach();     break;
        case DLL_THREAD_ATTACH:                                 break;
        case DLL_THREAD_DETACH:                                 break;
    }
    return TRUE;
}

