#include <linux/module.h>
#include <linux/init.h>
#include <linux/workqueue.h>
#include <linux/delay.h>
#include <linux/random.h>

#define WORK_COUNT 5
#define MAX_ACTIVE 2

struct lab_work {
    struct work_struct work;
    unsigned int id;
    unsigned int stages;
    unsigned int delay;
};

static struct workqueue_struct *queue;
static struct lab_work items[WORK_COUNT];

static void lab_work_handler(struct work_struct *work)
{
    struct lab_work *item;
    unsigned int stage;

    item = container_of(work, struct lab_work, work);

    for (stage = 1; stage <= item->stages; stage++) {
        pr_info("tsulab: work %u, stage %u/%u\n",
                item->id, stage, item->stages);

        msleep(item->delay);
    }

    pr_info("tsulab: work %u finished\n", item->id);
}

static int __init tsulab_init(void)
{
    unsigned int i;

    queue = alloc_workqueue("tsulab_queue",
                            WQ_UNBOUND, MAX_ACTIVE);

    if (!queue)
        return -ENOMEM;

    for (i = 0; i < WORK_COUNT; i++) {
        items[i].id = i + 1;
        items[i].stages = 2 + get_random_u32_below(4);
        items[i].delay = 1000 + get_random_u32_below(1001);

        INIT_WORK(&items[i].work, lab_work_handler);
    }

    for (i = 0; i < WORK_COUNT; i++) {
        queue_work(queue, &items[i].work);
    }

    pr_info("tsulab: all works queued\n");

    return 0;
}

static void __exit tsulab_exit(void)
{
    pr_info("tsulab: waiting for all works\n");

    flush_workqueue(queue);
    destroy_workqueue(queue);

    pr_info("tsulab: all %u works completed\n",
            (unsigned int)WORK_COUNT);
}

module_init(tsulab_init);
module_exit(tsulab_exit);

MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("Long works using workqueue");
