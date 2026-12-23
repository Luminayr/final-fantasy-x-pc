#include "p6_overlay.h"

typedef struct {
    u8 pad00[0x18];
    int state;
} Effect_09306;

typedef struct {
    EgoNode *node;
    EgoNode *parent;
    void *data;
    int index;
    u8 active;
} NodeMessage;

extern void *D_01B005A4;
extern EgoNode D_01B00970, D_01B00988, D_01B009D0;
extern void ego_swallow_pull_task(void *);
extern void EgoTgts_init(NodeMessage *);
extern void EgoTask_init(void **);
extern void EgoTaskTag_push_back(void **);

static __inline__ void set_parent(NodeMessage *msg, EgoNode *parent)
{
    msg->parent = parent;
}

void ego_swallow_pull_start(Effect_09306 *effect)
{
    void *task[3];
    NodeMessage message;
    {
        void *callback = (void *)ego_swallow_pull_task;
        void **args = task;
        task[1] = callback;
        task[0] = effect;
        task[2] = effect;
        EgoTask_init(args);
    }

    task[1] = effect;
    task[0] = &D_01B00970;
    EgoTaskTag_push_back(task);

    {
        void *data;
        int active;
        EgoNode *node;

        data = D_01B005A4;
        set_parent(&message, &D_01B00988);
        node = &D_01B009D0;
        active = 1;
        message.node = node;
        message.data = data;
        message.index = 0;
        message.active = active;
    }
    EgoTgts_init(&message);
    effect->state = 0;
}
