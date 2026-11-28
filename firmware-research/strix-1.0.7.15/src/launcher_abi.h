#ifndef TURBO_10715_LAUNCHER_ABI_H
#define TURBO_10715_LAUNCHER_ABI_H

#include <stdbool.h>

enum {
    TIO107_MENU_ROOT = 0xb4,
    TIO107_MENU_STOCK_ART = 0xb8,
    TIO107_MENU_STOCK_LABELS = 0x138,
    TIO107_MENU_STOCK_PAGE = 0x1a4,
    TIO107_MENU_STOCK_EXTRA = 0x1a8,
    TIO107_MENU_STOCK_PLUGINS = 0x1b0,
    TIO107_MENU_IS_OPEN = 0x1e4,
    TIO107_MENU_WHEEL_STATE = 0x1f0,
    TIO107_MENU_MANAGER = 0x23c,
    TIO107_MENU_MODAL = 0x240,
    TIO107_MANAGER_MENU = 0x20,
    TIO107_MENU_OWNER_BYTES = 0x24c,
    TIO107_MANAGER_GLOBAL = 0x19955b18,
};

void *tio107_launcher_manager(void);
bool fm107_wheel(void *,int);
bool fm107_confirm(void *,bool (*)(void *),bool (*)(void *,unsigned));

#endif
