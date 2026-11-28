#ifndef TURBO_10715_MENU_CATALOG_H
#define TURBO_10715_MENU_CATALOG_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

enum {
    TIO107_STOCK_APPS = 8,
    TIO107_TURBO_APPS = 9,
    TIO107_WORKPAL = TIO107_STOCK_APPS + TIO107_TURBO_APPS,
    TIO107_PLUGIN_FIRST = TIO107_WORKPAL + 1,
    TIO107_PLUGIN_MAX = 8,
    TIO107_MENU_MAX = TIO107_PLUGIN_FIRST + TIO107_PLUGIN_MAX,
    TIO107_PLUGIN_NAME = 48,
    TIO107_WORKPAL_TYPE = 10,
};

typedef struct { uint32_t id, type; } TIO107StockEntry;

typedef struct {
    uint8_t item;
    int8_t stock_position;  /* -1 for TurboIO; otherwise an original index. */
} TIO107Choice;

typedef struct {
    TIO107Choice entries[TIO107_MENU_MAX];
    uint8_t count, selection;
    char plugin_ids[TIO107_PLUGIN_MAX][TIO107_PLUGIN_NAME];
} TIO107Menu;

typedef struct {
    uint32_t count, selected;
    uint8_t spring, overscroll, direction;
    uint8_t reserved_state[61];
} TIO107StockWheel;

typedef struct {
    TIO107StockWheel stock;
    uint32_t last_input_ms;
} TIO107MenuWheel;

/* Keep the last logical item when the native menu changes ordering. If that
 * item disappears, fall back to the live stock selection. Invalid data must
 * not replace the previously validated snapshot. */
bool tio107_menu_snapshot(TIO107Menu *, const TIO107StockEntry *, size_t, unsigned);
bool tio107_menu_snapshot_plugins(TIO107Menu *,const TIO107StockEntry *,size_t,
                                  const char *const *,size_t,unsigned);
/* Read-only access to the 588-byte 1.0.7.15 menu owner. */
bool tio107_menu_from_owner(TIO107Menu *,const void *owner);
bool tio107_menu_turn(TIO107Menu *, int delta);
bool tio107_menu_same_layout(const TIO107Menu *, const TIO107Menu *);
bool tio107_menu_wheel(const TIO107Menu *, TIO107MenuWheel *, const TIO107StockWheel *,
                       int delta, bool keep_direction, uint32_t now);
bool tio107_menu_current(const TIO107Menu *, TIO107Choice *);
/* Replace only the native selected ordinal immediately before normal dispatch. */
bool tio107_menu_select_original(void *owner,const TIO107Menu *menu);
bool tio107_menu_confirm(void *owner,const TIO107Menu *menu,bool (*stock)(void *),
                         bool (*custom)(void *,unsigned));

#endif
