#pragma once

// Standard Windows & C++ Header
#include <windows.h>
#include <string>
#include <thread>
#include <atomic>

namespace G3Autosave
{
    class AutosaveSystem
    {
    public:
        // Singleton
        static AutosaveSystem& GetInstance();

        void Initialize();
        void Shutdown();

    private:
        AutosaveSystem() = default;
        ~AutosaveSystem() = default;

        // Keine Kopien
        AutosaveSystem(const AutosaveSystem&) = delete;
        AutosaveSystem& operator=(const AutosaveSystem&) = delete;

        // Thread
        void BackgroundLoop();

        // Helper
        void LoadConfig();
        int GetNextSlotIndex();

        // Member
        std::atomic<bool> m_bIsRunning{ false };
        std::thread m_WorkerThread;

        // Config Speicher
        std::string m_sIniPath;
        int m_iIntervalMinutes = 10;
        int m_iMaxSlots = 5;
    };
}