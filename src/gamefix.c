#include "gamefix.h"
#include <time.h>

static CRITICAL_SECTION g_cs;
static volatile BOOL g_running = FALSE;
static HANDLE g_hThread = NULL;

/* Configuration loaded from INI */
static char g_ini_path[MAX_PATH] = {0};
static BOOL g_auto_fix_mhic_gate = TRUE;
static BOOL g_auto_fix_painting = TRUE;
static BOOL g_auto_fix_desert_riddle = TRUE;

/* State flags */
static BOOL g_mhic_gate_fixed = FALSE;
static BOOL g_painting_fixed = FALSE;
static BOOL g_desert_fixed = FALSE;

/* Target Gate for Mhic'Dar-Mon */
#define MHIC_GATE_REF_ID 2764
#define MHIC_GATE_X      133493
#define MHIC_GATE_Y      325133

/* ========================================================================= */
/* Logging                                                                   */
/* ========================================================================= */

void LogMsg(const char* fmt, ...) {
    EnterCriticalSection(&g_cs);
    FILE* f = fopen(LOG_FILE_NAME, "a");
    if (f) {
        time_t rawtime;
        struct tm* timeinfo;
        char time_buf[32];
        time(&rawtime);
        timeinfo = localtime(&rawtime);
        if (timeinfo) {
            strftime(time_buf, sizeof(time_buf), "%H:%M:%S", timeinfo);
        } else {
            snprintf(time_buf, sizeof(time_buf), "--:--:--");
        }

        fprintf(f, "[%s] ", time_buf);
        va_list args;
        va_start(args, fmt);
        vfprintf(f, fmt, args);
        va_end(args);
        fprintf(f, "\n");
        fclose(f);
    }
    LeaveCriticalSection(&g_cs);
}

/* ========================================================================= */
/* Helpers & Memory Access                                                   */
/* ========================================================================= */

static uintptr_t rebase_va(uintptr_t va) {
    return (uintptr_t)GetModuleHandleA(NULL) - 0x00400000u + va;
}

static uintptr_t get_hero(void) {
    uintptr_t om = 0, ctx = 0, arr = 0, arr_end = 0, hero = 0;
    uint32_t idx = 0;
    __try {
        om = *(uintptr_t*)rebase_va(OBJECT_MGR_VA);
        ctx = *(uintptr_t*)rebase_va(CONTEXT_MGR_VA);
        if (!om || !ctx) return 0;
        idx = *(uint32_t*)(ctx + 0x14);
        arr = *(uintptr_t*)(om + 4);
        arr_end = *(uintptr_t*)(om + 8);
        if (!arr || idx == 0 || idx >= (uint32_t)((arr_end - arr) / 4)) return 0;
        hero = *(uintptr_t*)(arr + idx * 4);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return 0;
    }
    return hero;
}

static void LoadConfig(void) {
    char exe_path[MAX_PATH];
    if (GetModuleFileNameA(NULL, exe_path, sizeof(exe_path))) {
        char* last_slash = strrchr(exe_path, '\\');
        if (last_slash) {
            *last_slash = '\0';
            snprintf(g_ini_path, sizeof(g_ini_path), "%s\\%s", exe_path, INI_FILE_NAME);
        } else {
            snprintf(g_ini_path, sizeof(g_ini_path), "%s", INI_FILE_NAME);
        }
    }

    g_auto_fix_mhic_gate     = GetPrivateProfileIntA("Fixes", "AutoFixMhicDarMonGate", 1, g_ini_path);
    g_auto_fix_painting      = GetPrivateProfileIntA("Fixes", "AutoFixPaintingQuest", 1, g_ini_path);
    g_auto_fix_desert_riddle = GetPrivateProfileIntA("Fixes", "AutoFixDesertRiddleQuest", 1, g_ini_path);

    LogMsg("[CONFIG] Configuration loaded from %s", g_ini_path);
    LogMsg("[CONFIG] AutoFixMhicGate: %d | AutoFixPainting: %d | AutoFixDesert: %d",
           g_auto_fix_mhic_gate, g_auto_fix_painting, g_auto_fix_desert_riddle);
}

/* ========================================================================= */
/* Quest Inspection & Automated In-Memory Fixes                             */
/* ========================================================================= */

static SacredQuestEntry* FindQuest(int32_t target_qid) {
    uintptr_t begin = 0, end = 0;
    __try {
        begin = *(uintptr_t*)rebase_va(QUEST_BEGIN_VA);
        end = *(uintptr_t*)rebase_va(QUEST_END_VA);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return NULL;
    }

    if (!begin || end <= begin || (end - begin) % QUEST_STRIDE != 0) {
        return NULL;
    }

    size_t count = (end - begin) / QUEST_STRIDE;
    for (size_t i = 0; i < count; ++i) {
        SacredQuestEntry* q = (SacredQuestEntry*)(begin + i * QUEST_STRIDE);
        if (q->qid == target_qid) {
            return q;
        }
    }
    return NULL;
}

/*
 * Fix 1: O Pergaminho de Mhic'Dar-Mon (QID 2411, "Das Orkische Relikt")
 * 
 * Target EXCLUSIVELY the Catacombs Gate under the Khorad-Nur Abbey (Ref 2764).
 * If the player entered the catacombs before accepting the quest from Gulak,
 * the gate becomes locked shut (bit 15 = 0x8000) and cannot be reopened.
 *
 * This fix clears the lock flag on that specific gate and ensures it is open,
 * leaving all other doors in the game untouched.
 */
static void ProcessMhicDarMonFix(uintptr_t hero) {
    if (!g_auto_fix_mhic_gate || !hero) return;

    __try {
        SacredQuestEntry* q = FindQuest(QID_MHIC_DAR_MON);
        if (!q || !(q->flags & 1) || (q->flags & 2)) {
            return; /* Quest is not active or already completed */
        }

        /* Ensure quest triggers are valid */
        if (q->trigger == 0) q->trigger = TRIGGER_MHIC_GATE;
        if (q->on_enter == 0) q->on_enter = 4641;

        uintptr_t om = *(uintptr_t*)rebase_va(OBJECT_MGR_VA);
        if (!om) return;

        uintptr_t sec_mgr = *(uintptr_t*)om;
        if (!sec_mgr) return;

        uintptr_t arr_begin = *(uintptr_t*)(sec_mgr + 0x268);
        uintptr_t arr_end   = *(uintptr_t*)(sec_mgr + 0x26C);
        if (!arr_begin || arr_end <= arr_begin) return;

        uint32_t count = (uint32_t)((arr_end - arr_begin) / 16);

        uintptr_t obj_arr = *(uintptr_t*)(om + 4);
        uintptr_t obj_end = *(uintptr_t*)(om + 8);
        if (!obj_arr || obj_end <= obj_arr) return;

        uint32_t num_objs = (uint32_t)((obj_end - obj_arr) / 4);

        for (uint32_t i = 1; i < num_objs; ++i) {
            uintptr_t obj = *(uintptr_t*)(obj_arr + i * 4);
            if (!obj) continue;

            uint32_t cat = *(uint32_t*)(obj + 8);
            if (cat != 386) continue;

            uint32_t ref_id = *(uint32_t*)(obj + 0x0C);
            int32_t ox = *(int32_t*)(obj + 0x1C);
            int32_t oy = *(int32_t*)(obj + 0x20);

            /* Target EXCLUSIVELY the Mhic'Dar-Mon Catacombs Gate */
            if (ref_id == MHIC_GATE_REF_ID || (ox == MHIC_GATE_X && oy == MHIC_GATE_Y)) {
                uint32_t f34 = *(uint32_t*)(obj + 0x34);
                if (f34 < count) {
                    uintptr_t entry = arr_begin + f34 * 16;
                    uint16_t state = *(uint16_t*)(entry + 10);

                    if ((state & 0x8000) || !(state & 1)) {
                        *(uint16_t*)(entry + 10) = 0x0001; /* Unlocked and open */
                        *(uint32_t*)(obj + 0x64) = 0xAA;   /* Open animation */
                        if (!g_mhic_gate_fixed) {
                            g_mhic_gate_fixed = TRUE;
                            LogMsg("[AUTO-FIX] Unlocked and opened Mhic'Dar-Mon Catacombs Gate (Ref %u, Pos %d,%d)!",
                                   ref_id, ox, oy);
                        }
                    }
                }
                break;
            }
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {}
}

/*
 * Fix 2: A Pintura de Mascarell (QID 601 / 1601, "Kunstraub")
 */
static void ProcessPaintingFix(void) {
    if (g_auto_fix_painting && !g_painting_fixed) {
        SacredQuestEntry* q1 = FindQuest(QID_THE_PAINTING_1);
        SacredQuestEntry* q2 = FindQuest(QID_THE_PAINTING_2);
        if (q1 && (q1->flags & 1) && !(q1->flags & 2)) {
            if (q2 && (q2->flags & 2)) {
                q1->flags = 3; /* Setup=1, Done=1 */
                g_painting_fixed = TRUE;
                LogMsg("[AUTO-FIX] Healed 'The Painting' (Mascarell) quest flags so Janosch accepts the returned painting.");
            }
        }
    }
}

/*
 * Fix 3: O Enigma no Deserto (QID 10260, "Das Rätsel in der Wüßte")
 */
static void ProcessDesertRiddleFix(void) {
    if (g_auto_fix_desert_riddle && !g_desert_fixed) {
        SacredQuestEntry* q = FindQuest(QID_RIDDLE_DESERT);
        if (q && (q->flags & 1) && !(q->flags & 2)) {
            if (q->trigger == 0) {
                q->trigger = 3299;
                g_desert_fixed = TRUE;
                LogMsg("[AUTO-FIX] Healed 'Riddle in the Desert' (QID %d) trigger flags.", q->qid);
            }
        }
    }
}

/* ========================================================================= */
/* Watchdog Thread                                                          */
/* ========================================================================= */

static DWORD WINAPI GamefixWatchdogThread(LPVOID lpParam) {
    (void)lpParam;
    LogMsg("[WATCHDOG] Specific quest bugfix engine initialized. Monitoring game state...");

    while (g_running) {
        Sleep(100); /* 10Hz check */

        uintptr_t hero = get_hero();
        if (hero) {
            ProcessMhicDarMonFix(hero);
            ProcessPaintingFix();
            ProcessDesertRiddleFix();
        }
    }

    LogMsg("[WATCHDOG] Thread exiting cleanly.");
    return 0;
}

/* ========================================================================= */
/* Initialization and Shutdown                                              */
/* ========================================================================= */

void InitGamefix(void) {
    InitializeCriticalSection(&g_cs);
    DeleteFileA(LOG_FILE_NAME);
    LogMsg("--- Sacred Gold GameFix v2.3.0 (Targeted Quest Fixes) Loaded ---");
    LoadConfig();

    g_running = TRUE;
    g_hThread = CreateThread(NULL, 0, GamefixWatchdogThread, NULL, 0, NULL);
    if (!g_hThread) {
        LogMsg("[ERROR] Failed to spawn Watchdog thread! (GetLastError: %lu)", GetLastError());
    } else {
        LogMsg("[SUCCESS] GameFix engine running transparently in RAM.");
    }
}

void ShutdownGamefix(void) {
    if (g_running) {
        g_running = FALSE;
        if (g_hThread) {
            WaitForSingleObject(g_hThread, 1500);
            CloseHandle(g_hThread);
            g_hThread = NULL;
        }
    }
    LogMsg("Sacred Gold GameFix shut down cleanly.");
    DeleteCriticalSection(&g_cs);
}

BOOL WINAPI DllMain(HINSTANCE hinstDLL, DWORD fdwReason, LPVOID lpvReserved) {
    (void)lpvReserved;
    if (fdwReason == DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(hinstDLL);
        InitGamefix();
    } else if (fdwReason == DLL_PROCESS_DETACH) {
        ShutdownGamefix();
    }
    return TRUE;
}
