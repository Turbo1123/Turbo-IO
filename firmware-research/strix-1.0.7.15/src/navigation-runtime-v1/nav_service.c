/* Shared slot and event routing for the remaining TurboIO apps. */
#include <string.h>
#include "nav_service.h"
#include "../camera-v1/camera_native.h"
#include "../dots-v1/dots_native.h"
#include "../context-english-v1/english_native.h"
#include "../app-runtime-v1/app_service.h"
#include "../didi-v1/ride_service.h"
#include "../focus-v1/focus_service.h"
#include "../weread-v1/reader_service.h"
#include "../music-runtime-v1/music_service.h"

extern void *stream_memalign(size_t, size_t);
extern void stream_free(void *);
extern void stock_vm_event(void *), *stream_event_user(void *);
extern unsigned native_event_code(void *);
extern bool native_wake_overlay(void), focus_screen_on(void);

TNNavSlot *tn_slot_create(void *app) {
    TNNavSlot *slot = stream_memalign(8, sizeof *slot);
    if (slot) {
        memset(slot, 0, sizeof *slot);
        slot->app = app;
    }
    return slot;
}

void tn_slot_destroy(TNNavSlot *slot) {
    if (slot) stream_free(slot);
}

/* Used by the ride protocol, independent of the retired route transport. */
static uint32_t step(uint32_t c,uint8_t b){c^=b;for(unsigned k=0;k<8;k++)c=(c>>1)^((0u-(c&1u))&0xedb88320u);return c;}
uint32_t tn_crc(const uint8_t *p,size_t n){uint32_t c=~0u;for(size_t i=0;i<n;i++)c=step(c,p[i]);return ~c;}

void m8_hook_vm_event(void *event){
#if TIO_MUSIC_RUNTIME
 void *manager=tio107_launcher_manager();
 if(manager&&event&&stream_event_user(event)==manager&&
    native_event_code(event)==0xe&&!native_wake_overlay()&&focus_screen_on()&&
    (tc_native_event(event)||dots_native_event(event)||ce_native_handle_event(event)||tap_service_event(event)||dr_handle_event(event)||tf_handle_event(event)||wr_handle_event(event)||tm_handle_event(event)))return;
#endif
 stock_vm_event(event);
}
