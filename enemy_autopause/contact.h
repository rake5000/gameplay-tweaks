#pragma once
#include <stdbool.h>
#include <stdint.h>
typedef struct {
    uintptr_t object;
    uint32_t id;
    int32_t hidden_since;
    bool used, visible, hidden_clock, seen;
} Contact;
// now is simulation time in milliseconds. Never refresh hidden_since while hidden.
static bool contact_update(Contact *c, uintptr_t object, uint32_t id,
                           bool visible, int32_t now, bool baseline) {
    if (!c->used || c->object != object || c->id != id) {
        *c = (Contact){.object=object,.id=id,.hidden_since=now,.used=true,
                       .visible=visible,.hidden_clock=!visible,.seen=visible};
        return visible && !baseline;
    }
    bool trigger = visible && !c->visible && !baseline &&
                   (!c->seen || (c->hidden_clock && (int64_t)now - c->hidden_since >= 2000));
    if (!visible && c->visible) { c->hidden_since=now; c->hidden_clock=true; }
    if (visible) { c->hidden_clock=false; c->seen=true; }
    c->visible=visible;
    return trigger;
}
