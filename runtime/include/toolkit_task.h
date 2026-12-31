/* Reversed Mods - task liveness check for cached guest task pointers.
 *
 * The toolkit builds overlay HUD messages and the level RainEffect task through
 * the game's own Task_New natives, so those tasks live in the game's task tree
 * and are freed with their owner.  A pointer cached in the toolkit becomes
 * dangling as soon as the level tears its task subtree down (Level_Clear or a
 * loading-screen level change deletes every child of the level task), and
 * calling Task_Delete on it faults in Task_Unlink/List_Remove.  Before any
 * cached task is deleted, walk the live owner's children through the recovered
 * Task_FindChild / Task_FindNext natives: a task the engine no longer lists
 * with the expected type is not ours to delete.
 */
#ifndef IGI_TOOLKIT_TASK_H
#define IGI_TOOLKIT_TASK_H

#include <stdint.h>

#include "runtime.h"
#include "../../src/toolkit_guest.h"

static inline int toolkit_task_live(uint32_t parent, uint32_t type, uint32_t task)
{
    if (!parent || !type || !task)
        return 0;
    uint16_t actual_type = 0u;
    if (!Guest_TaskType(task, &actual_type) || actual_type != (uint16_t)type)
        return 0;
    uint32_t find_child = src_symbol_address("Task_FindChild");
    uint32_t find_next = src_symbol_address("Task_FindNext");
    Ctx *context = rt_current_ctx();
    if (!find_child || !find_next || !context)
        return 0;
    uint32_t arguments[2] = { parent, type };
    uint32_t child = guest_call(context, find_child, 2, arguments);
    for (int step = 0; child != 0u && step < 4096; step++) {
        if (child == task)
            return 1;
        arguments[0] = child;
        uint32_t next = guest_call(context, find_next, 2, arguments);
        if (next == child)
            break;
        child = next;
    }
    return 0;
}

#endif
