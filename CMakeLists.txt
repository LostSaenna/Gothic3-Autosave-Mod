cmake_minimum_required(VERSION 3.20)

project(G3AutosavePlugin LANGUAGES CXX)

# 1. Architektur-Check
if(CMAKE_SIZEOF_VOID_P EQUAL 8)
    message(FATAL_ERROR "FEHLER: Zielarchitektur ist x64. Bitte CMake mit '-A Win32' konfigurieren.")
endif()

# 2. C++ Standard
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS ON)

# --- KEIN SDK DOWNLOAD MEHR NÖTIG! ---

# 3. Quellcode
set(SOURCE_FILES
    src/AutosavePlugin.cpp
    src/AutosavePlugin.h
    src/DllMain.cpp
    src/G3Prerequists.h 
)

add_library(G3AutosavePlugin SHARED ${SOURCE_FILES})

# Name der DLL: Script_G3Autosave.dll
set_target_properties(G3AutosavePlugin PROPERTIES 
    OUTPUT_NAME "Script_G3Autosave"
    PREFIX "" 
)

# 4. Precompiled Header
target_precompile_headers(G3AutosavePlugin PRIVATE src/G3Prerequists.h)

# 5. Compiler Einstellungen (MSVC)
if(MSVC)
    target_compile_definitions(G3AutosavePlugin PRIVATE 
        _WINDLL 
        _CRT_SECURE_NO_WARNINGS 
        _MBCS
    )
    
    target_compile_options(G3AutosavePlugin PRIVATE 
        "/permissive"       
        "/Zc:twoPhase-"     
        "/Zc:strictStrings-" 
        "/W3"               
        "/vd2"
    )
endif()

# 6. Automatische Erstellung der Autosave.ini (falls nicht vorhanden)
# ${CMAKE_SOURCE_DIR} ist der Ordner, in dem diese CMakeLists.txt liegt.

set(LOCAL_INI_DIR "${CMAKE_SOURCE_DIR}/Gothic 3/Ini")
set(LOCAL_INI_FILE "${LOCAL_INI_DIR}/Autosave.ini")

if(NOT EXISTS "${LOCAL_INI_FILE}")
    message(STATUS "Autosave.ini nicht gefunden. Erstelle Standard-Konfiguration...")
    
    # Ordner erstellen
    file(MAKE_DIRECTORY "${LOCAL_INI_DIR}")
    
    # Datei schreiben (Genau dein Inhalt)
    file(WRITE "${LOCAL_INI_FILE}" 
"[Settings]
IntervalMinutes=10
MaxSlots=10

[State]
CurrentSlot=1
"
    )
endif()

# 7. Lokales Deployment (Kopieren in ./Scripts Ordner)
set(LOCAL_SCRIPTS_DIR "${CMAKE_SOURCE_DIR}/Gothic 3/Scripts")

add_custom_command(TARGET G3AutosavePlugin POST_BUILD
    # 1. Erstelle Ordner "Scripts" im Projektverzeichnis, falls nicht existent
    COMMAND ${CMAKE_COMMAND} -E make_directory "${LOCAL_SCRIPTS_DIR}"
    
    # 2. Kopiere die fertige DLL dorthin
    COMMAND ${CMAKE_COMMAND} -E copy_if_different 
        $<TARGET_FILE:G3AutosavePlugin> 
        "${LOCAL_SCRIPTS_DIR}/Script_G3Autosave.dll"
        
    COMMENT "Kopiere Plugin nach: ${LOCAL_SCRIPTS_DIR}"
)