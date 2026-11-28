#include "menu_catalog.h"
#include <string.h>

typedef struct {
    uint32_t vtable, plugin_begin, plugin_end, plugin_capacity;
    TIO107StockEntry rows[TIO107_STOCK_APPS + 1];
    uint32_t count;
    uint8_t between[0x1d8-0x5c];
    uint32_t selected;
} StockSelection;

_Static_assert(offsetof(StockSelection,count)==0x58, "native count ABI");
_Static_assert(offsetof(StockSelection,selected)==0x1d8, "native selection ABI");
_Static_assert(sizeof(TIO107StockWheel)==0x48 && offsetof(TIO107StockWheel,direction)==0xa,
               "native wheel state ABI");

typedef struct {
    uint8_t accepted, changed;
    uint16_t reserved;
    uint32_t previous, selected;
} StockWheelResult;

_Static_assert(sizeof(StockWheelResult)==12 && offsetof(StockWheelResult,selected)==8,
               "native wheel result ABI");
extern StockWheelResult stock_wheel_accumulate(TIO107StockWheel *, int delta);
extern void stock_wheel_snap(TIO107StockWheel *, unsigned selection);

enum { STOCK_PLUGIN_BYTES = 40 };

bool tio107_menu_from_owner(TIO107Menu *menu,const void *owner) {
    const StockSelection *stock = owner;
    if (!stock) return false;
    uint32_t start=stock->plugin_begin,end=stock->plugin_end,cap=stock->plugin_capacity;
    if (end<start || cap<end || (start&3u) || (end-start)%STOCK_PLUGIN_BYTES ||
        (!start && (end||cap))) return false;
    unsigned count=(end-start)/STOCK_PLUGIN_BYTES;
    if (count>TIO107_PLUGIN_MAX) return false;
    const char *plugins[TIO107_PLUGIN_MAX];
    for (unsigned i=0;i<count;++i) {
        const uint32_t *record=(const uint32_t *)(uintptr_t)(start+i*STOCK_PLUGIN_BYTES);
        size_t length=(record[0]&1u)?record[1]:(record[0]&0xffu)>>1;
        if (!length || length>=TIO107_PLUGIN_NAME || (!(record[0]&1u)&&length>10)) return false;
        const char *id=(record[0]&1u)?(const char *)(uintptr_t)record[2]:(const char *)record+1;
        if (!id || id[length]) return false;
        plugins[i]=id;
    }
    return tio107_menu_snapshot_plugins(menu,stock->rows,stock->count,plugins,count,stock->selected);
}

bool tio107_menu_snapshot(TIO107Menu *menu, const TIO107StockEntry *stock, size_t count,
                          unsigned native_selection) {
    return tio107_menu_snapshot_plugins(menu,stock,count,NULL,0,native_selection);
}

bool tio107_menu_snapshot_plugins(TIO107Menu *menu,const TIO107StockEntry *stock,size_t count,
                                  const char *const *plugins,size_t plugin_count,
                                  unsigned native_selection) {
    if (!menu || !stock || !count || count > TIO107_STOCK_APPS + 1u ||
        plugin_count>TIO107_PLUGIN_MAX || (plugin_count&&!plugins)) return false;
    uint32_t seen = 0;
    TIO107Menu next = {0};
    for (size_t position = 0; position < count; ++position) {
        unsigned item;
        if (stock[position].type == TIO107_WORKPAL_TYPE) {
            item = TIO107_WORKPAL;
        } else {
            item = stock[position].id;
            if (item >= TIO107_STOCK_APPS) return false;
        }
        const uint32_t bit = UINT32_C(1) << item;
        if (seen & bit) return false;
        seen |= bit;
        next.entries[next.count++] = (TIO107Choice){(uint8_t)item, (int8_t)position};
    }
    for (unsigned i=0;i<plugin_count;++i) {
        if (!plugins[i]) return false;
        unsigned n=0;
        while(n<TIO107_PLUGIN_NAME && plugins[i][n])++n;
        if(!n || n==TIO107_PLUGIN_NAME)return false;
        for(unsigned j=0;j<i;++j)if(!strcmp(plugins[i],next.plugin_ids[j]))return false;
        memcpy(next.plugin_ids[i],plugins[i],n+1);
        next.entries[next.count++]=(TIO107Choice){(uint8_t)(TIO107_PLUGIN_FIRST+i),(int8_t)(count+i)};
    }
    for (unsigned item = TIO107_STOCK_APPS; item < TIO107_WORKPAL; ++item) {
        next.entries[next.count++] = (TIO107Choice){(uint8_t)item, -1};
    }

    TIO107Choice previous;
    next.selection = native_selection < count+plugin_count ? (uint8_t)native_selection : 0;
    if (tio107_menu_current(menu, &previous)) {
        for (unsigned i = 0; i < next.count; ++i) {
            const unsigned item=next.entries[i].item;
            bool same=item==previous.item;
            if(item>=TIO107_PLUGIN_FIRST&&previous.item>=TIO107_PLUGIN_FIRST&&previous.item<TIO107_MENU_MAX)
                same=!strcmp(next.plugin_ids[item-TIO107_PLUGIN_FIRST],menu->plugin_ids[previous.item-TIO107_PLUGIN_FIRST]);
            if (same) {
                next.selection = (uint8_t)i;
                break;
            }
        }
    }
    *menu = next;
    return true;
}

bool tio107_menu_turn(TIO107Menu *menu, int delta) {
    TIO107Choice selected;
    if (!tio107_menu_current(menu, &selected)) return false;
    if (delta > 0 && menu->selection + 1u < menu->count) ++menu->selection;
    else if (delta < 0 && menu->selection > 0) --menu->selection;
    else return false;
    return true;
}

bool tio107_menu_same_layout(const TIO107Menu *left, const TIO107Menu *right) {
    return left->count <= TIO107_MENU_MAX && left->count == right->count &&
        !memcmp(left->entries,right->entries,left->count*sizeof(*left->entries)) &&
        !memcmp(left->plugin_ids,right->plugin_ids,sizeof left->plugin_ids);
}

bool tio107_menu_wheel(const TIO107Menu *menu, TIO107MenuWheel *wheel,
                      const TIO107StockWheel *original, int delta, bool keep_direction, uint32_t now) {
    if ((delta >= -1 && delta <= 1) || !menu->count || menu->count > TIO107_MENU_MAX ||
        menu->selection >= menu->count) return false;
    TIO107StockWheel *state=&wheel->stock;
    uint32_t quiet_ms;
    memcpy(&quiet_ms,(const uint8_t *)original+0x34,sizeof quiet_ms);
    if (state->count != menu->count) {
        *state=*original;
        state->count=menu->count;
        state->spring=state->overscroll=0;
        stock_wheel_snap(state,menu->selection);
    } else if ((uint32_t)(now-wheel->last_input_ms) >= (quiet_ms?quiet_ms:100) ||
               state->direction != keep_direction) {
        stock_wheel_snap(state,state->selected);
    }
    wheel->last_input_ms=now;
    state->direction=keep_direction;
    unsigned previous=state->selected;
    StockWheelResult next=stock_wheel_accumulate(state,delta);
    if (!next.accepted || !next.changed) return false;
    // A coarse event may cross several slots in the stock carousel. In the
    // grid, stop at the neighboring tile and discard the excess displacement.
    unsigned selected=next.selected;
    if (selected > previous+1) selected=previous+1;
    if (previous > selected+1) selected=previous-1;
    if (selected != next.selected) stock_wheel_snap(state,selected);
    return selected!=previous;
}

bool tio107_menu_current(const TIO107Menu *menu, TIO107Choice *choice) {
    if (!menu || !choice || menu->count > TIO107_MENU_MAX || menu->selection >= menu->count) return false;
    if (menu->entries[menu->selection].item>=TIO107_MENU_MAX) return false;
    *choice = menu->entries[menu->selection];
    return true;
}

bool tio107_menu_select_original(void *owner,const TIO107Menu *menu) {
    TIO107Choice target;
    if(!owner || !tio107_menu_current(menu,&target) || target.stock_position<0)return false;
    TIO107Menu fresh=*menu;
    if(!tio107_menu_from_owner(&fresh,owner))return false;
    TIO107Choice checked;
    if(!tio107_menu_current(&fresh,&checked) || checked.stock_position<0)return false;
    if(target.item<TIO107_PLUGIN_FIRST ? checked.item!=target.item :
       checked.item<TIO107_PLUGIN_FIRST ||
       strcmp(menu->plugin_ids[target.item-TIO107_PLUGIN_FIRST],fresh.plugin_ids[checked.item-TIO107_PLUGIN_FIRST]))return false;
    ((StockSelection *)owner)->selected=(uint32_t)checked.stock_position;
    return true;
}

bool tio107_menu_confirm(void *owner,const TIO107Menu *menu,bool (*stock)(void *),
                         bool (*custom)(void *,unsigned)) {
    TIO107Choice target;
    if(!owner || !tio107_menu_current(menu,&target))return false;
    if(target.stock_position>=0)
        return stock && tio107_menu_select_original(owner,menu) && stock(owner);
    return custom && target.item>=TIO107_STOCK_APPS && target.item<TIO107_WORKPAL &&
        custom(owner,target.item);
}
