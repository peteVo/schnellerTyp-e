// SPDX-License-Identifier: MIT
// Compile with the private dispatch state functions. Stand-ins only for
// GTK ownership operations, no display, input client or event injection.
#include <cassert>
#include <deque>

struct GdkEvent { int id; };
struct AsyncKey { GdkEvent *copy; int owner; };
struct FcitxIMContext {
    AsyncKey *active;
    AsyncKey *finishing;
    std::deque<void *> waiting, gdk_events;
};

static int freed[4]{};
static void g_weak_ref_clear(int *) {}
static void gdk_event_free(GdkEvent *event) { ++freed[event->id]; }
static void *g_queue_pop_head(std::deque<void *> *queue) {
    if (queue->empty()) return nullptr;
    auto *item = queue->front();
    queue->pop_front();
    return item;
}

#include "dispatch-state.inc"

int main() {
    GdkEvent active{0}, queued{1}, cached{2}, replacement{3};
    auto *old = new AsyncKey{&active, 0};
    FcitxIMContext context{old, old, {new AsyncKey{&queued, 0}}, {&cached}};
    assert(!detached_batch(&context));
    cancel_async_keys(&context);
    assert(detached_batch(&context));
    assert(context.active == nullptr && context.waiting.empty());
    assert(context.gdk_events.empty());
    assert(freed[0] == 0 && freed[1] == 1 && freed[2] == 1);
    // A new window may queue a key before the detached reply arrives.
    context.active = new AsyncKey{&replacement, 0};
    assert(context.active != old);
    assert(detached_batch(&context));
    context.finishing = nullptr;
    assert(!detached_batch(&context));
    release_async_key(old);
    assert(freed[0] == 1 && freed[3] == 0);
    auto *last = context.active;
    cancel_async_keys(&context);
    cancel_async_keys(&context);
    release_async_key(last);
    for (int count : freed) assert(count == 1);
}
