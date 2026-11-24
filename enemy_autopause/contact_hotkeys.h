#pragma once
// Exactly one action per raw P press, including presses made in menus or while
// unfocused. Modifier releases never turn a held chord into another hotkey.
static int contact_hotkey(bool down,bool ctrl,bool shift,bool alt,bool win,
                          bool focused,bool menu,bool *was_down) {
    bool edge=down && !*was_down;*was_down=down;
    if(!edge || !focused || menu || !ctrl || alt || win)return 0;
    return shift?2:1;
}
