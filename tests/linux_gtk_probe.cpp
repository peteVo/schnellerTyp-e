// SPDX-License-Identifier: MIT
// GTK scratch editor; Qt Core is used only to serialize observed text as JSON.
#include <gtk/gtk.h>
#include <QJsonDocument>
#include <QJsonObject>
#include "linux_probe_snapshot.hpp"
#include <cstdio>

struct State {
    GtkWidget *normal;
    GtkWidget *second;
    GtkWidget *password;
    const char *path;
    GtkWidget *window;
    QString normalPreedit;
    QByteArray lastSnapshot;
    bool traceInput;
    bool failed = false;
    bool clearPending = false;
    bool movingFocus = false;

    void publish();
};

int main(int argc, char **argv)
{
    if (argc != 2)
        return 1;
    const char *path = argv[1];
    gtk_init(&argc, &argv);
    auto *window = gtk_window_new(GTK_WINDOW_TOPLEVEL);
    gtk_window_set_title(GTK_WINDOW(window), "schnellerTyp-e GTK scratch editor");
    gtk_window_set_default_size(GTK_WINDOW(window), 600, 220);
    auto *box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 12);
    gtk_container_add(GTK_CONTAINER(window), box);
    State state{gtk_entry_new(), gtk_entry_new(), gtk_entry_new(), path, window, {}, {},
                g_getenv("SCHNELLERTYPE_TRACE_SCRATCH_KEYS") != nullptr};
    if (state.traceInput) {
        // This probe runs on the private compositor. Observe delivery before
        // GTK or the toolkit input method filters the event.
        gdk_event_handler_set(+[](GdkEvent* event, gpointer data) {
            const auto& s = *static_cast<State*>(data);
            if (event->type == GDK_KEY_PRESS || event->type == GDK_KEY_RELEASE) {
                const auto* focus = gtk_window_get_focus(GTK_WINDOW(s.window));
                const char* field = focus == s.normal ? "normal" : focus == s.second ? "second" : "redacted";
                const bool visible = focus == s.normal || focus == s.second;
                std::fprintf(stderr, "scratch-key %lld %s %s keyval=%u code=%u state=%u send_event=%d\n",
                             static_cast<long long>(g_get_monotonic_time()), field,
                             event->type == GDK_KEY_PRESS ? "press" : "release",
                             visible ? event->key.keyval : 0u,
                             visible ? static_cast<unsigned>(event->key.hardware_keycode) : 0u,
                             visible ? event->key.state : 0u, static_cast<int>(event->key.send_event));
            }
            const bool transfer = event->type == GDK_KEY_PRESS && event->key.keyval == GDK_KEY_Tab
                && g_strcmp0(g_getenv("SCHNELLERTYPE_GTK_COMMIT_FOCUS"), "early") == 0
                && gtk_widget_has_focus(s.normal) && !s.normalPreedit.isEmpty();
            gtk_main_do_event(event);
            // Simulate an editor changing focus after filtering the Tab
            // but before returning control to the D-Bus main loop.
            if (transfer && gtk_widget_has_focus(s.normal)) {
                gtk_widget_grab_focus(s.second);
                std::fprintf(stderr, "scratch-early-focus %lld %s\n",
                             static_cast<long long>(g_get_monotonic_time()),
                             gtk_widget_has_focus(s.second) ? "second" : "none");
                if (gtk_widget_has_focus(s.second))
                    gtk_widget_grab_focus(s.normal);
                std::fprintf(stderr, "scratch-early-return %lld %s\n",
                             static_cast<long long>(g_get_monotonic_time()),
                             gtk_widget_has_focus(s.normal) ? "normal" : "none");
            }
        }, &state, nullptr);
        g_signal_connect(state.second, "notify::selection-bound", G_CALLBACK(+[](GtkEntry* entry, GParamSpec*, gpointer) {
            int start = 0;
            int end = 0;
            if (gtk_editable_get_selection_bounds(GTK_EDITABLE(entry), &start, &end)
                && start == 0 && end == gtk_entry_get_text_length(entry))
                std::fprintf(stderr, "scratch-second %lld selected\n", static_cast<long long>(g_get_monotonic_time()));
        }), nullptr);
        g_signal_connect(state.normal, "changed", G_CALLBACK(+[](GtkEntry* entry, gpointer) {
            std::fprintf(stderr, "scratch-edit %lld normal length=%u cursor=%d\n",
                         static_cast<long long>(g_get_monotonic_time()),
                         static_cast<unsigned>(gtk_entry_get_text_length(entry)),
                         gtk_editable_get_position(GTK_EDITABLE(entry)));
        }), nullptr);
        g_signal_connect(state.normal, "notify::selection-bound", G_CALLBACK(+[](GtkEntry* entry, GParamSpec*, gpointer) {
            int start = 0;
            int end = 0;
            gtk_editable_get_selection_bounds(GTK_EDITABLE(entry), &start, &end);
            std::fprintf(stderr, "scratch-selection %lld normal start=%d end=%d\n",
                         static_cast<long long>(g_get_monotonic_time()), start, end);
        }), nullptr);
        const auto* focusMode = g_getenv("SCHNELLERTYPE_GTK_COMMIT_FOCUS");
        if (g_strcmp0(focusMode, "1") == 0 || g_strcmp0(focusMode, "return") == 0) {
            // Model an editor that advances on insertion, before the IM's
            // commit callback returns. Never redirect subsequent typing.
            g_signal_connect(state.normal, "changed", G_CALLBACK(+[](GtkEntry* entry, gpointer data) {
                auto& editor = *static_cast<State*>(data);
                if (editor.movingFocus || !gtk_entry_get_text_length(entry)
                    || !gtk_widget_has_focus(editor.normal))
                    return;
                editor.movingFocus = true;
                gtk_widget_grab_focus(editor.second);
                std::fprintf(stderr, "scratch-commit-focus %lld %s\n",
                             static_cast<long long>(g_get_monotonic_time()),
                             gtk_widget_has_focus(editor.second) ? "second" : "none");
                if (g_strcmp0(g_getenv("SCHNELLERTYPE_GTK_COMMIT_FOCUS"), "return") == 0
                    && gtk_widget_has_focus(editor.second)) {
                    // A form validator can restore the original entry before
                    // the input method finishes processing the same Tab.
                    gtk_widget_grab_focus(editor.normal);
                    std::fprintf(stderr, "scratch-commit-return %lld %s\n",
                                 static_cast<long long>(g_get_monotonic_time()),
                                 gtk_widget_has_focus(editor.normal) ? "normal" : "none");
                }
                editor.movingFocus = false;
            }), &state);
        }
    }
    g_signal_connect(state.normal, "preedit-changed", G_CALLBACK(+[](GtkEntry*, const gchar* text, gpointer data) {
        auto& current = *static_cast<State*>(data);
        current.normalPreedit = QString::fromUtf8(text);
        if (current.traceInput) {
            std::fprintf(stderr, "scratch-preedit %lld normal length=%lld\n",
                         static_cast<long long>(g_get_monotonic_time()),
                         static_cast<long long>(current.normalPreedit.size()));
        }
    }), &state);
    gtk_entry_set_visibility(GTK_ENTRY(state.password), FALSE);
    gtk_entry_set_input_purpose(GTK_ENTRY(state.password), GTK_INPUT_PURPOSE_PASSWORD);
    for (auto *field : {state.normal, state.second, state.password})
        gtk_box_pack_start(GTK_BOX(box), field, FALSE, FALSE, 0);
    g_signal_connect(window, "destroy", G_CALLBACK(gtk_main_quit), nullptr);
    g_timeout_add(30, [](gpointer data) -> gboolean {
        static_cast<State*>(data)->publish();
        return G_SOURCE_CONTINUE;
    }, &state);
    // Sample after GTK finishes the edit. Replacing a selection may both
    // clear and insert in one callback, so never publish the intermediate
    // empty value from inside the changed signal.
    const auto publishClear = +[](GtkEntry* entry, gpointer data) {
        auto& current = *static_cast<State*>(data);
        if (gtk_entry_get_text_length(entry))
            return;
        if (current.traceInput && GTK_WIDGET(entry) == current.second)
            std::fprintf(stderr, "scratch-second %lld cleared\n", static_cast<long long>(g_get_monotonic_time()));
        if (current.clearPending)
            return;
        current.clearPending = true;
        g_idle_add(+[](gpointer context) -> gboolean {
            auto& editor = *static_cast<State*>(context);
            editor.clearPending = false;
            editor.publish();
            return G_SOURCE_REMOVE;
        }, data);
    };
    for (auto *field : {state.normal, state.second})
        g_signal_connect(field, "changed", G_CALLBACK(publishClear), &state);
    gtk_widget_show_all(window);
    gtk_widget_grab_focus(state.normal);
    gtk_main();
    return state.failed ? 1 : 0;
}

void State::publish()
{
    const auto text = [](GtkWidget *widget) {
        return QString::fromUtf8(gtk_entry_get_text(GTK_ENTRY(widget)));
    };
    const char* focus = gtk_widget_has_focus(normal) ? "normal"
        : gtk_widget_has_focus(second) ? "second"
        : gtk_widget_has_focus(password) ? "password" : "none";
    QJsonObject json{{"normal", text(normal)}, {"second", text(second)},
                     {"normalPreedit", normalPreedit},
                     {"password", text(password)},
                     {"focus", focus}};
    int x = 0, y = 0;
    gtk_widget_translate_coordinates(normal, window, 0, 0, &x, &y);
    json.insert(QStringLiteral("normalRect"), QJsonObject{{"x", x}, {"y", y},
                {"width", gtk_widget_get_allocated_width(normal)},
                {"height", gtk_widget_get_allocated_height(normal)}});
    json.insert(QStringLiteral("cursor"), gtk_editable_get_position(GTK_EDITABLE(normal)));
    int selectionStart = 0, selectionEnd = 0;
    const bool selected = gtk_editable_get_selection_bounds(GTK_EDITABLE(normal), &selectionStart, &selectionEnd);
    json.insert(QStringLiteral("normalSelection"), selected ? selectionEnd - selectionStart : 0);
    const auto snapshot = QJsonDocument(json).toJson(QJsonDocument::Compact);
    const bool reportClear = traceInput && snapshot != lastSnapshot && gtk_widget_has_focus(normal)
        && !gtk_entry_get_text_length(GTK_ENTRY(normal)) && normalPreedit.isEmpty();
    const bool reportSecond = traceInput && snapshot != lastSnapshot && gtk_widget_has_focus(second)
        && !gtk_entry_get_text_length(GTK_ENTRY(second));
    if (!scratch::publish(path, snapshot, lastSnapshot, traceInput)) {
        std::fprintf(stderr, "Scratch snapshot publication failed\n");
        failed = true;
        gtk_main_quit();
    } else if (reportClear) {
        std::fprintf(stderr, "scratch-snapshot %lld normal empty\n",
                     static_cast<long long>(g_get_monotonic_time()));
    } else if (reportSecond) {
        std::fprintf(stderr, "scratch-second %lld published\n", static_cast<long long>(g_get_monotonic_time()));
    }
}
