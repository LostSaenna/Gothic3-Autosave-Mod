#include "G3Prerequists.h"
#include "AutosavePlugin.h" // Deine Header Datei

BOOL APIENTRY DllMain(HMODULE hModule, DWORD ul_reason_for_call, LPVOID lpReserved)
{
    switch (ul_reason_for_call)
    {
    case DLL_PROCESS_ATTACH:
        DisableThreadLibraryCalls(hModule);
        // Startet das Plugin
        G3Autosave::AutosaveSystem::GetInstance().Initialize();
        break;

    case DLL_PROCESS_DETACH:
        // Räumt auf
        G3Autosave::AutosaveSystem::GetInstance().Shutdown();
        break;
    }
    return TRUE;
}