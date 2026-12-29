// SPDX-License-Identifier: MIT
// Extract the actual private queue helpers and reply body. No GTK display.
#include <cassert>
#include <deque>

using gboolean = bool;
using guint32 = unsigned;
using gpointer = void *;
struct FcitxIMContext;
struct GdkEvent {
    int id;
    struct { bool window = true; unsigned state = 0; } key{};
};
struct AsyncKey {
    GdkEvent *copy;
    FcitxIMContext *owner;
    const char *route = "test";
    long queued = 1, sent = 2;
};
struct FcitxIMContext {
    AsyncKey *active = nullptr, *finishing = nullptr;
    std::deque<void *> waiting, gdk_events;
    bool has_focus = true, valid = true;
    bool *client = &valid;
    long last_completion = 0;
};

static FcitxIMContext *_focus_im_context;
static int freed[522]{}, bells, deliveries, finishes;
static void g_weak_ref_clear(FcitxIMContext **) {}
static auto g_weak_ref_get(FcitxIMContext **owner) { return *owner; }
static void g_object_unref(FcitxIMContext *) {}
static void gdk_event_free(GdkEvent *event) { assert(++freed[event->id] == 1); }
static bool gdk_window_is_destroyed(bool) { return false; }
static void gtk_main_do_event(GdkEvent *event) {
    assert(event->key.state == 1);
    ++deliveries;
}
static void g_printerr(const char *, ...) {}
static void g_message(const char *, ...) {}
static bool g_getenv(const char *) { return true; }
static long g_get_monotonic_time() { return 3; }
static int gdk_display_get_default() { return 1; }
static void gdk_display_beep(int) { ++bells; }
static bool fcitx_g_client_is_valid(bool *valid) { return *valid; }
static auto g_queue_get_length(std::deque<void *> *queue) { return queue->size(); }
static void *g_queue_pop_head(std::deque<void *> *queue) {
    if (queue->empty()) return nullptr;
    auto *item = queue->front();
    queue->pop_front();
    return item;
}

#include "dispatch-state.inc"

static void send_next_key(FcitxIMContext *context) {
    assert(!context->finishing && !context->active);
    context->active = static_cast<AsyncKey *>(g_queue_pop_head(&context->waiting));
}
static bool fcitx_g_client_process_key_finish(bool *, void (*nested)()) {
    ++finishes;
    if (nested) nested();
    return false;
}

static bool taskKnown = true, taskFailed = false;
#define G_IS_TASK(x) taskKnown
#define G_TASK(x) (x)
static bool g_task_had_error(void (*)()) { return taskFailed; }
#define GTK_IM_CONTEXT(x) (x)
#define FCITX_G_CLIENT(x) (x)
constexpr unsigned IgnoredMask = 1;
static void reply(bool *source_object, void (*res)(),
#include "dispatch-reply.inc"

int main() {
    FcitxIMContext ctx;
    _focus_im_context = &ctx;
    GdkEvent events[517];
    for (int i = 0; i < 517; ++i) events[i].id = i;
    ctx.active = new AsyncKey{events, &ctx};
    ctx.gdk_events.push_back(&events[513]);
    for (int i = 1; i <= 512; ++i) {
        assert(admit_async_key(&ctx));
        ctx.waiting.push_back(new AsyncKey{&events[i], &ctx});
    }
    assert(!admit_async_key(&ctx) && bells == 1);
    assert(ctx.waiting.size() == 512 && ctx.active->copy == events);
    reply(ctx.client, nullptr, ctx.active);
    assert(deliveries == 1 && admit_async_key(&ctx));
    for (int i = 1; i <= 512; ++i) {
        assert(ctx.active->copy == &events[i]);
        reply(ctx.client, nullptr, ctx.active);
    }
    assert(deliveries == 513 && !ctx.active);

    // Disconnect before completion, then reconnect with an old reply pending.
    ctx.active = new AsyncKey{&events[514], &ctx};
    ctx.valid = false;
    reply(ctx.client, nullptr, ctx.active);
    assert(!ctx.active && ctx.gdk_events.empty() && finishes == 513);
    ctx.valid = true;
    auto *late = ctx.active = new AsyncKey{&events[515], &ctx};
    cancel_async_keys(&ctx); // connected signal, same client object
    ctx.active = new AsyncKey{&events[516], &ctx};
    reply(ctx.client, nullptr, late);
    assert(ctx.active->copy == &events[516] && finishes == 513);

    // A nested signal changes focus and queues a new key in the same context.
    static GdkEvent next{517}, pending{518}, cached{519};
    ctx.waiting.push_back(new AsyncKey{&pending, &ctx});
    ctx.gdk_events.push_back(&cached);
    reply(ctx.client, [] {
        auto *context = _focus_im_context;
        assert(!detached_batch(context));
        context->valid = false;
        assert(detached_batch(context));
        cancel_async_keys(context);
        context->valid = true;
        context->waiting.push_back(new AsyncKey{&next, context});
        assert(detached_batch(context));
    }, ctx.active);
    assert(!ctx.finishing && ctx.active->copy == &next && deliveries == 513);
    reply(ctx.client, nullptr, ctx.active);
    assert(deliveries == 514 && finishes == 515);
    cancel_async_keys(&ctx);
    cancel_async_keys(&ctx);
    GdkEvent transport{520}, unknown{521};
    taskFailed = true;
    ctx.active = new AsyncKey{&transport, &ctx};
    reply(ctx.client, nullptr, ctx.active);
    taskKnown = false;
    ctx.active = new AsyncKey{&unknown, &ctx};
    reply(ctx.client, nullptr, ctx.active);
    assert(!ctx.active && deliveries == 514 && finishes == 515);
    for (int count : freed) assert(count == 1);
}
