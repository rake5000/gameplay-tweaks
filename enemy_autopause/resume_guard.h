#pragma once
#include <stdbool.h>
#include <stdint.h>
typedef struct {uintptr_t server;uint64_t until;bool pending;} ResumeGuard;
static void resume_guard_request(ResumeGuard *guard,uintptr_t server,uint64_t now) {
    // Protect the small gap while the game's own pause command is in flight.
    *guard=(ResumeGuard){server,now+2000,true};
}
static void resume_guard_confirm(ResumeGuard *guard,uintptr_t server,uint64_t now,bool paused,uint64_t lockout_ms) {
    if(!guard->pending || guard->server!=server)return;
    if(paused && now<guard->until) {
        guard->pending=false;guard->until=now+lockout_ms;
    } else *guard=(ResumeGuard){0};
}
static bool resume_guard_blocks(const ResumeGuard *guard,uintptr_t server,uint64_t now) {
    return guard->server==server && guard->server && now<guard->until;
}
