/* Effect 09478 (Zanmato): the tasks of the scene. One function runs all tasks of a group, the other takes a new one
 * from the ring of free tasks. */
#include "p8_types.h"

extern P8Task *g_task_list_head;
extern P8Task *g_task_free_ring;
extern P8Task *g_task_run_cursor;
extern u16 g_task_free_count;

s32 effect_task_run_group(u8 group) {
    s32 count = 0;
    P8Task *task;
    g_task_run_cursor = g_task_list_head;
    task = g_task_run_cursor;
    while (task != 0) {
        if (task->group == group) {
            task->top->fn(task);
            count++;
        }
        if (task == g_task_run_cursor) {
            g_task_run_cursor = task->next;
        }
        task = g_task_run_cursor;
    }
    g_task_run_cursor = 0;
    return count;
}

P8Task *effect_task_alloc(P8TaskFn fn) {
    P8Task *task;
    if (g_task_free_count == 0) {
        return 0;
    }
    task = g_task_free_ring;
    task->prev->next = task->next;
    task->next->prev = task->prev;
    if (g_task_free_count >= 2) {
        g_task_free_ring = task->next;
    } else {
        g_task_free_ring = 0;
    }
    task->group = 0;
    task->arg.value = 0;
    g_task_free_count--;
    task->fn = fn;
    task->link = 0;
    task->next = 0;
    task->prev = 0;
    task->top = task;
    return task;
}
