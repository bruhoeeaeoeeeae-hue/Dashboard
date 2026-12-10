#pragma once

#include "Shortcut.h"

// Opens the target of a shortcut with the default Windows program.
class ShortcutLauncher {
public:
    static bool Launch(const Shortcut& shortcut);
};
