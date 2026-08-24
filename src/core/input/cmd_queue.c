#include "cmd_queue.h"

#include <stdio.h>
#include <stdint.h>

#define QUEUE_SIZE 64

typedef struct {
    int      data[QUEUE_SIZE];
    uint16_t head;     /* Index of front element (dequeue from here) */
    uint16_t tail;     /* Index of next free slot (enqueue here) */
    uint16_t count;    /* Number of elements currently in queue */
} CircularQueue;

CircularQueue q;

void initCmdQueue() {
    q.head  = 0;
    q.tail  = 0;
    q.count = 0;
}

bool enqueueCmd(const GameCmd* cmd) {
    if (q.count < QUEUE_SIZE) {
        q.data[q.tail] = *cmd;
        q.tail = (q.tail + 1) % QUEUE_SIZE;
        ++q.count;
        return true;
    }
    else return false;
}

void engineProcessCmds(void (*callback)(GameCmd* cmd)) {
    if (q.count > 0) {
        GameCmd cmd = q.data[q.head];
        q.head = (q.head + 1) % QUEUE_SIZE;
        --q.count;
        callback(&cmd);
    }
}
