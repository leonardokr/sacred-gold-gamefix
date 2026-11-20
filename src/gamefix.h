#ifndef SACRED_GAMEFIX_H
#define SACRED_GAMEFIX_H

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <math.h>

#define LOG_FILE_NAME "sacred_gamefix.log"
#define INI_FILE_NAME "sacred_gamefix.ini"

/* Fixed engine pointers for Sacred Gold 2.28 */
#define QUEST_BEGIN_VA    0x00AABF18u
#define QUEST_END_VA      0x00AABF1Cu
#define QUEST_STRIDE      0x124u

#define OBJECT_MGR_VA     0x00AD5C40u
#define CONTEXT_MGR_VA    0x0182EBE8u

/* Known bugged Quest IDs */
#define QID_MHIC_DAR_MON       2411  /* Das Orkische Relikt (The Scroll of Mhic'Dar-Mon) */
#define TRIGGER_MHIC_GATE      4638  /* Catacombs Dungeon Gate Trigger */

#define QID_THE_PAINTING_1      601  /* Kunstraub von Händler (Mascarell) */
#define QID_THE_PAINTING_2     1601  /* Kunstraub */
#define QID_RIDDLE_DESERT     10260  /* Das Rätsel in der Wüßte */

#pragma pack(push, 1)

typedef struct {
    int32_t  qid;              /* +0x00: Quest ID */
    char     name[64];         /* +0x04: Internal German Quest Name */
    uint8_t  padding_44[0xC8]; /* +0x44 .. +0x10B */
    int32_t  trigger;          /* +0x10C */
    int32_t  on_enter;         /* +0x110 */
    int32_t  on_setup;         /* +0x114 */
    int32_t  on_exit;          /* +0x118 */
    int32_t  on_lose;          /* +0x11C */
    uint32_t flags;            /* +0x120: 1=setup, 2=done, 4=entered */
} SacredQuestEntry;

#pragma pack(pop)

/* Logging */
void LogMsg(const char* fmt, ...);

/* Lifecycle */
void InitGamefix(void);
void ShutdownGamefix(void);

#endif /* SACRED_GAMEFIX_H */
