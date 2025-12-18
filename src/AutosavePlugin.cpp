#include "AutosavePlugin.h"

// Makro-Schutz
#ifdef min
#undef min
#endif
#ifdef max
#undef max
#endif

#include <windows.h> 
#include <iostream>
#include <string>
#include <vector>
#include <filesystem>
#include <thread>
#include <shlobj.h>
#include <algorithm> 
#include <atomic> 
#include <iomanip> 
#include <ctime>
#include <sstream>

// KEINE SDK Header (Crash-Schutz)

static const bool g_bEnableDebug = false;
namespace fs = std::filesystem;

#define WM_G3_AUTOSAVE  (WM_USER + 4242)
#define WM_G3_CHECKSAVE (WM_USER + 4243)

namespace G3Autosave
{
    // --- GLOBALE VARIABLEN ---
    HWND g_hGothicWindow = NULL;
    WNDPROC g_OriginalWndProc = NULL;
    fs::file_time_type g_LastSaveTime;

    // Config
    int g_QuickSaveKey = 0x3F; // Default F5
    int g_IntervalMinutes = 10;
    int g_MaxSlots = 5;
    std::string g_IniPath = "";

    // Kommunikation
    std::atomic<int> g_SaveResult{ 0 };

    // --- LOGGING ---
    void Log(const std::string& msg, bool isError = false)
    {
        if (!g_bEnableDebug) return;

        // Neue Zeile erzwingen
        std::cout << std::endl;

        auto now = std::chrono::system_clock::to_time_t(std::chrono::system_clock::now());
        struct tm timeinfo;
        localtime_s(&timeinfo, &now);
        std::stringstream ss;
        ss << "[" << std::put_time(&timeinfo, "%H:%M:%S") << "] " << msg;
        if (isError) std::cerr << ss.str();
        else         std::cout << ss.str();
    }

    // --- HELPER: PFADE ---
    fs::path GetDocDir() {
        char path[MAX_PATH];
        if (SUCCEEDED(SHGetFolderPathA(NULL, CSIDL_PERSONAL, NULL, 0, path))) {
            return fs::path(path) / "Gothic3";
        }
        return fs::path();
    }

    void LoadUserOptions() {
        fs::path iniPath = GetDocDir() / "UserOptions.ini";
        if (fs::exists(iniPath)) {
            int key = GetPrivateProfileIntA("SessionKey.QuickSave", "Key1.Offset", 0, iniPath.string().c_str());
            if (key > 0) {
                g_QuickSaveKey = key;
                Log("[CONFIG] User QuickSave Taste: " + std::to_string(key));
            }
        }
    }

    void LoadGlobalConfig() {
        if (g_IniPath.empty()) return;
        g_IntervalMinutes = GetPrivateProfileIntA("Settings", "IntervalMinutes", 10, g_IniPath.c_str());
        g_MaxSlots = GetPrivateProfileIntA("Settings", "MaxSlots", 5, g_IniPath.c_str());
        if (g_IntervalMinutes < 1) g_IntervalMinutes = 1;
        Log("[CONFIG] Intervall: " + std::to_string(g_IntervalMinutes) + " min, Slots: " + std::to_string(g_MaxSlots));
    }

    int ReadNextSlotFromIni() {
        if (g_IniPath.empty()) return 1;
        return GetPrivateProfileIntA("State", "CurrentSlot", 0, g_IniPath.c_str()) + 1;
    }

    void SaveSlotToIni(int slot) {
        if (!g_IniPath.empty())
            WritePrivateProfileStringA("State", "CurrentSlot", std::to_string(slot).c_str(), g_IniPath.c_str());
    }

    // --- CHECK 1: FOKUS ---
    bool IsGameInForeground()
    {
        HWND hFg = GetForegroundWindow();
        if (!hFg) return false;
        DWORD fgProcessID;
        GetWindowThreadProcessId(hFg, &fgProcessID);
        if (fgProcessID == GetCurrentProcessId()) return true;
        return false;
    }

    // --- CHECK 2: STATUS (CombatMode) ---
    bool IsPlayerInCombat(bool logValues)
    {
        HMODULE hGameDll = GetModuleHandleA("Game.dll");
        if (!hGameDll) return false;

        // 1. Spieler finden
        typedef void* (__stdcall* GetPlayerFunc)(void);
        auto fGetPlayer = (GetPlayerFunc)GetProcAddress(hGameDll, "?GetPlayer@gCInfo_PS@@SGPAVeCDynamicEntity@@XZ");

        if (!fGetPlayer) return false;
        void* pPlayer = fGetPlayer();
        if (!pPlayer) return false;

        // 2. Kampf-Modus prüfen
        typedef int(__stdcall* GetCombatModeFunc)(void* entity);
        auto fGetCombatMode = (GetCombatModeFunc)GetProcAddress(hGameDll, "?GetCombatMode@gCEntity@@SG?AW4gECombatMode@@PAVeCEntity@@@Z");

        if (fGetCombatMode)
        {
            int mode = fGetCombatMode(pPlayer);

            if (logValues && g_bEnableDebug) {
                std::cout << std::endl;
                Log("[DEBUG] CombatMode: " + std::to_string(mode));
            }

            // STRIKTER CHECK: Nur Mode 1 ist "Friedlich".
            if (mode != 1) {
                if (g_bEnableDebug && !logValues) Log("[CHECK] Status ungeeignet (Mode " + std::to_string(mode) + ").");
                return true;
            }
        }
        return false;
    }

    // --- HAUPT CHECK ---
    bool CanSaveNow(bool logDebug)
    {
        // 1. Fokus
        if (!IsGameInForeground()) {
            if (g_bEnableDebug && logDebug) Log("[CHECK] Spiel im Hintergrund.");
            return false;
        }

        // 2. Status (Kampf/Cutscene)
        if (IsPlayerInCombat(logDebug)) {
            return false;
        }

        return true;
    }

    // --- SAVE LOGIK ---
	fs::path FindQuickSaveFile(const fs::path& saveDir) {
		std::vector<std::string> extensions = { ".g3savcpx", ".g3savcp", ".g3sav" };
		fs::path newestFile;
		fs::file_time_type newestTime;

		for (const auto& ext : extensions) {
			fs::path p = saveDir / ("QuickSave" + ext);
			
			if (fs::exists(p)) {
				try {
					fs::file_time_type currentTime = fs::last_write_time(p);
					
					// Wenn es die erste gefundene Datei ist ODER sie neuer ist als die bisherige
					if (newestFile.empty() || currentTime > newestTime) {
						newestTime = currentTime;
						newestFile = p;
					}
				} catch (fs::filesystem_error& e) {
					// Falls eine Datei gesperrt ist, ignorieren oder loggen
					Log("[ERROR] Zeitstempel-Fehler: " + std::string(e.what()));
				}
			}
		}

		if (!newestFile.empty()) {
			Log("[DEBUG] Neuestes QuickSave gefunden: " + newestFile.filename().string());
		}

		return newestFile;
	}

    void CopyFileSafe(const fs::path& src, const fs::path& dest) {
        if (fs::exists(src)) {
            try { fs::copy(src, dest, fs::copy_options::overwrite_existing); }
            catch (...) {}
        }
    }

    void ProcessShadowSave(int slotIndex)
    {
        bool success = false;
        fs::path saveDir = GetDocDir();
        if (saveDir.empty() || !fs::exists(saveDir)) {
            g_SaveResult = 2; return;
        }

        // 5s Warten
        std::this_thread::sleep_for(std::chrono::seconds(5));

        fs::path qsFile = FindQuickSaveFile(saveDir);
        if (!qsFile.empty() && fs::exists(qsFile))
        {
            auto currentTime = fs::last_write_time(qsFile);

            // CHECK: Hat F5 funktioniert?
            if (currentTime <= g_LastSaveTime) {
                Log("[WARN] Zeitstempel unveraendert! (Save ignoriert)", true);
                success = false;
            }
            else
            {
                // ROTIEREN
                std::string ext = qsFile.extension().string();
                char newName[64];
                sprintf_s(newName, "Autosave_Slot_%04d%s", slotIndex, ext.c_str());

                fs::path targetFile = saveDir / newName;

                try {
                    CopyFileSafe(qsFile, targetFile);

                    // Bild (.bmp)
                    fs::path qsImg = qsFile; qsImg.replace_extension(".bmp");
                    char imgName[64]; sprintf_s(imgName, "Autosave_Slot_%04d.bmp", slotIndex);
                    fs::path targetImg = saveDir / imgName;
                    CopyFileSafe(qsImg, targetImg);

                    // DAT (.dat) - KORREKTE BEHANDLUNG
                    fs::path qsDat = qsFile; qsDat += "dat"; // QuickSave.g3savcpdat
                    fs::path targetDat = saveDir / (std::string(newName) + "dat"); // Autosave_Slot_0001.g3savcpdat
                    CopyFileSafe(qsDat, targetDat);

                    Log("[FILE] Autosave rotiert: " + std::string(newName));
                    success = true;
                }
                catch (...) { success = false; }
            }

            // RESTORE
            try {
                std::string ext = qsFile.extension().string();
                fs::path backupFile = saveDir / ("QuickSave" + ext + ".bak");

                if (fs::exists(backupFile)) {
                    if (fs::exists(qsFile)) fs::remove(qsFile);
                    fs::rename(backupFile, qsFile);
                    Log("[FILE] User-QuickSave wiederhergestellt.");
                }

                fs::path backupImg = saveDir / "QuickSave.bmp.bak";
                fs::path originalImg = saveDir / "QuickSave.bmp";
                if (fs::exists(backupImg)) {
                    if (fs::exists(originalImg)) fs::remove(originalImg);
                    fs::rename(backupImg, originalImg);
                }

                fs::path backupDat = saveDir / ("QuickSave" + ext + "dat.bak");
                fs::path originalDat = qsFile; originalDat += "dat";
                if (fs::exists(backupDat)) {
                    if (fs::exists(originalDat)) fs::remove(originalDat);
                    fs::rename(backupDat, originalDat);
                }
            }
            catch (...) {}
        }
        else { success = false; }

        g_SaveResult = success ? 1 : 2;
    }

    void SendF5()
    {
        // Kein SetForegroundWindow -> Kein Minimieren
        INPUT inputs[2] = {};
        inputs[0].type = INPUT_KEYBOARD; inputs[0].ki.wScan = (WORD)g_QuickSaveKey; inputs[0].ki.dwFlags = KEYEVENTF_SCANCODE;
        inputs[1].type = INPUT_KEYBOARD; inputs[1].ki.wScan = (WORD)g_QuickSaveKey; inputs[1].ki.dwFlags = KEYEVENTF_SCANCODE | KEYEVENTF_KEYUP;
        SendInput(1, &inputs[0], sizeof(INPUT));
        Sleep(150);
        SendInput(1, &inputs[1], sizeof(INPUT));
        Log("[INPUT] Taste gesendet.");
    }

    LRESULT CALLBACK SubclassProc(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam)
    {
        // CHECK (lParam=1 -> Debug Log)
        if (uMsg == WM_G3_CHECKSAVE) {
            bool debugLog = (lParam == 1);
            return CanSaveNow(debugLog) ? 1 : 0;
        }

		if (uMsg == WM_G3_AUTOSAVE)
		{
			int slotIndex = (int)wParam;
			Log("[MAIN] Starte Save (Slot " + std::to_string(slotIndex) + ")...");

			fs::path saveDir = GetDocDir();
			if (!saveDir.empty() && fs::exists(saveDir)) {
				// 1. Finde das aktuellste Quicksave VOR dem neuen Save
				fs::path newestBefore = FindQuickSaveFile(saveDir);
				
				if (!newestBefore.empty()) {
					g_LastSaveTime = fs::last_write_time(newestBefore);
					std::string ext = newestBefore.extension().string();

					// 2. Backup nur von diesem einen, aktiven Savegame-Set
					Log("[BACKUP] Erstelle Sicherheitskopie von: " + newestBefore.string());
					CopyFileSafe(newestBefore, saveDir / ("QuickSave" + ext + ".bak"));

					fs::path dat = newestBefore; dat += "dat";
					if (fs::exists(dat)) {
						CopyFileSafe(dat, saveDir / ("QuickSave" + ext + "dat.bak"));
					}
					
					fs::path img = saveDir / "QuickSave.bmp";
					if (fs::exists(img)) {
						CopyFileSafe(img, saveDir / "QuickSave.bmp.bak");
					}
				}
			}

			SendF5();
            std::thread worker([slotIndex]() { ProcessShadowSave(slotIndex); });
            worker.detach();
            return 0;
        }
        return CallWindowProcA(g_OriginalWndProc, hWnd, uMsg, wParam, lParam);
    }

    // --- KLASSEN MEMBER ---

    AutosaveSystem& AutosaveSystem::GetInstance() { static AutosaveSystem i; return i; }

    void AutosaveSystem::Initialize() {
        if (m_bIsRunning) return;
        if (g_bEnableDebug) { AllocConsole(); freopen_s((FILE**)stdout, "CONOUT$", "w", stdout); freopen_s((FILE**)stderr, "CONOUT$", "w", stderr); }
        char b[MAX_PATH]; GetModuleFileNameA(NULL, b, MAX_PATH);
        m_sIniPath = fs::path(b).parent_path().append("Ini").append("Autosave.ini").string();
        g_IniPath = m_sIniPath;

        Log("[INIT] Plugin gestartet. Ini: " + m_sIniPath);
        LoadGlobalConfig(); LoadUserOptions();
        m_bIsRunning = true;
        m_WorkerThread = std::thread(&AutosaveSystem::BackgroundLoop, this);
    }

    void AutosaveSystem::Shutdown() {
        if (g_hGothicWindow && g_OriginalWndProc) SetWindowLongPtrA(g_hGothicWindow, GWLP_WNDPROC, (LONG_PTR)g_OriginalWndProc);
        m_bIsRunning = false; if (m_WorkerThread.joinable()) m_WorkerThread.join(); if (g_bEnableDebug) FreeConsole();
    }

    void AutosaveSystem::LoadConfig() { LoadGlobalConfig(); }
    int AutosaveSystem::GetNextSlotIndex() { return ReadNextSlotFromIni(); }

    void AutosaveSystem::BackgroundLoop() {
        Log("[THREAD] Warte 15s auf Engine...");
        for (int i = 0; i < 15; ++i) { if (!m_bIsRunning) return; std::this_thread::sleep_for(std::chrono::seconds(1)); }

        bool bHook = false; bool bRetryMode = false;

        while (m_bIsRunning) {
            // Hooking
            if (!bHook) {
                EnumWindows([](HWND hwnd, LPARAM lParam) -> BOOL {
                    DWORD pid; GetWindowThreadProcessId(hwnd, &pid);
                    if (pid == GetCurrentProcessId() && IsWindowVisible(hwnd)) { *(HWND*)lParam = hwnd; return FALSE; }
                    return TRUE;
                    }, (LPARAM)&g_hGothicWindow);
                if (g_hGothicWindow) {
                    Log("[INIT] Fenster gefunden. Hooking...");
                    g_OriginalWndProc = (WNDPROC)SetWindowLongPtrA(g_hGothicWindow, GWLP_WNDPROC, (LONG_PTR)SubclassProc);
                    if (g_OriginalWndProc) bHook = true;
                }
                if (!bHook) { std::this_thread::sleep_for(std::chrono::seconds(2)); continue; }
            }

            // Timer
            int waitTime = bRetryMode ? 5 : (g_IntervalMinutes * 60);
            if (bRetryMode) Log("[RETRY] Warte 5s (Busy/Fail)...");

            for (int i = 0; i < waitTime; ++i) {
                if (!m_bIsRunning) return;
                std::this_thread::sleep_for(std::chrono::seconds(1));

                if (!bRetryMode && g_bEnableDebug && waitTime > 10) {
                    int remain = waitTime - i;
                    if (remain > 0 && (remain % 10 == 0 || remain <= 5)) {
                        Log("[TIMER] Noch " + std::to_string(remain) + "s...");

                        // FIX: KEINE Engine-Anfrage mehr zwischendurch!
                        // Das verhindert Lags/Freezes beim Tabben.
                        // Wir vertrauen darauf, dass wir den Status am Ende prüfen.
                    }
                }
                if (!IsWindow(g_hGothicWindow)) { m_bIsRunning = false; return; }
            }

            if (m_bIsRunning && g_hGothicWindow) {

                // 1. PASSIVER VOR-CHECK (Anti-Freeze)
                if (!IsGameInForeground()) {
                    if (g_bEnableDebug) Log("[WAIT] Spiel im Hintergrund. Warte...");
                    bRetryMode = true;
                    continue;
                }

                // 2. AKTIVER CHECK (Mit Timeout)
                DWORD_PTR checkResult = 0;
                LRESULT status = SendMessageTimeoutA(g_hGothicWindow, WM_G3_CHECKSAVE, 0, 0, SMTO_ABORTIFHUNG | SMTO_NORMAL, 500, &checkResult);

                if (status != 0 && checkResult == 1) {
                    // OK -> Save!
                    g_SaveResult = 0;
                    int slot = ReadNextSlotFromIni();
                    if (slot > g_MaxSlots) slot = 1;

                    PostMessageA(g_hGothicWindow, WM_G3_AUTOSAVE, (WPARAM)slot, 0);

                    for (int w = 0; w < 150; ++w) {
                        std::this_thread::sleep_for(std::chrono::milliseconds(100));
                        if (g_SaveResult != 0) break;
                    }

                    if (g_SaveResult == 1) {
                        SaveSlotToIni(slot);
                        bRetryMode = false;
                        std::this_thread::sleep_for(std::chrono::seconds(20));
                    }
                    else {
                        // Fehler (z.B. Engine hat F5 ignoriert)
                        bRetryMode = true;
                    }
                }
                else {
                    // Busy (Kampf) oder Timeout
                    bRetryMode = true;
                }
            }
        }
    }
}