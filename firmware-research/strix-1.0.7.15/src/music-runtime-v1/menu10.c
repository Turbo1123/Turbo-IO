#include "../wake_diag.h"
#include "../camera-v1/camera_native.h"
#include "../dots-v1/dots_native.h"
#include "../context-english-v1/english_native.h"
#include "../app-runtime-v1/app_service.h"
#include "../didi-v1/ride_service.h"
/* 1.0.4.12 ONLY. Experimental native eight-index carousel, not a proven OTA.
 * This replaces the virtual eighth overlay. Native wheel spring, direction,
 * snap, hide/show and seven stock launch targets are retained. All functions
 * run on the existing Launcher/LVGL executor. No new timers or global RAM.
 */
#include "../navigation-runtime-v1/menu9.h"
#include "../menu8-renderer.h"
#include "music_service.h"
#include "../focus-v1/focus_service.h"
#include "../focus-v1/focus_menu.h"
#include "../weread-v1/reader_service.h"
#include "../diagnostics-v1/diagnostics_service.h"
#if TIO_DISPLAY_RUNTIME
#include "../display-runtime-v1/native_display_file.h"
#define m8_page_open tdp_native_open
#define m8_page_retire tdp_native_retire
#else
#define m8_page_open tio_native_page_open
#define m8_page_retire tio_native_page_retire
#endif
extern const M8RenderAPI m8_native_api;
extern void *stock_ctor(void *);
extern void stock_show(void *),stock_hide(void *),stock_destroy(void *),stock_wheel(void *,int);
extern bool stock_event(void *,void *);
extern void stock_names(void *),stock_dots(void *),stock_delete_dots(void *),stock_lottie(void *);
extern const char *stock_app_id(int);
extern void stock_refresh_label(void *,int);
extern void stock_message(void *,const TIONativeMessage *);
extern void native_unregister_wheel(void *),native_snap(void *),native_report_activity(void);
extern bool native_wake_overlay(void),native_has_flag(void *,uint32_t);
extern unsigned native_event_code(void *),native_event_key(void *);
extern void *native_label_create(void *);
extern void native_label_text(void *,const char *),native_text_color(void *,uint32_t,uint32_t);
extern void native_align(void *,int,int,int),native_log(unsigned,unsigned,unsigned,unsigned,const char *,...);
extern void *tio_lv_obj_create_ex(void *,uint32_t);
extern void tio_lv_obj_delete(void *),tio_lv_obj_set_size(void *,int,int);
extern void tio_lv_obj_add_flag(void *,uint32_t),tio_lv_obj_remove_flag(void *,uint32_t);
extern void tio_lv_obj_set_style_bg_color(void *,uint32_t,uint32_t);
extern void tio_lv_obj_set_style_bg_opa(void *,uint8_t,uint32_t);
extern void tio_lv_obj_set_style_border_width(void *,int,uint32_t);
extern void tio_lv_obj_set_style_radius(void *,int,uint32_t);
extern void menu_remove_styles(void *),menu_opa(void *,uint8_t,uint32_t);
extern void menu_translate(void *,int,uint32_t),menu_lottie_frame(void *,int);
extern void *menu_font(int,int);
extern void menu_text_font(void *,void *,uint32_t),menu_text_align(void *,int,uint32_t);
extern uint32_t stream_tick(void);
extern int stream_queue_send(unsigned,const TIONativeMessage *);

static M8NativeTail *tail(void *app){return (M8NativeTail *)((uint8_t *)app+TIO_STOCK_MENU_BYTES);}
static TNNavSlot *slot(void *app){return tail(app)->navigation;}
static TMMusicSlot *music(void *app){return slot(app)?slot(app)->music:NULL;}
static WRSlot *reader(void *app){return slot(app)?slot(app)->reader:NULL;}
static TFSlot *focus(void *app){return slot(app)?slot(app)->focus:NULL;}
static DRSlot *ride(void *app){return slot(app)?slot(app)->ride:NULL;}
static DotsNativeSlot *dots_menu_slot(void *app){return app&&slot(app)?slot(app)->dots:NULL;}
CENativeSlot *ce_menu_slot(void *app){return app&&slot(app)?slot(app)->english:NULL;}
static TCSlot *camera_slot(void *app){return slot(app)?slot(app)->camera:NULL;}
static TAPMenu *apps(void *app){return slot(app)?slot(app)->apps:NULL;}
static void *ptr(void *app,unsigned off){return *(void **)((uint8_t *)app+off);}
static void trace(unsigned e,unsigned r){native_log(1,0,0,0,"[TurboMenu8] event=%u result=%u",e,r);}
static void retire(void *app){
  M8NativeTail *t=tail(app);
  if(t->page)m8_page_retire(t->page);
  t->page=NULL;
}
void *m8_hook_ctor(void *app){
  stock_ctor(app);M8NativeTail *t=tail(app);
  for(unsigned i=0;i<sizeof *t;i++)((volatile uint8_t *)t)[i]=0;
  t->navigation=tn_slot_create(app);
  if(slot(app)){slot(app)->music=tm_slot_create(app);slot(app)->reader=wr_slot_create(app);slot(app)->focus=tf_slot_create(app);slot(app)->ride=dr_slot_create(app);slot(app)->apps=tap_menu_create(app);slot(app)->english=ce_slot_create(app);slot(app)->dots=dots_slot_create(app);slot(app)->camera=tc_slot_create(app);}
  return app;
}
void m8_hook_show(void *app){retire(app);stock_show(app);fm_show(app);}
void m8_hook_hide(void *app){tc_slot_hidden(camera_slot(app));dots_slot_hidden(dots_menu_slot(app));ce_slot_hidden(ce_menu_slot(app));tap_service_hidden(app);fm_hide(app);retire(app);dr_slot_hidden(ride(app));tf_slot_hidden(focus(app));wr_slot_hidden(reader(app));tm_slot_hidden(music(app));stock_hide(app);}
void m8_hook_destroy(void *app){tc_slot_destroy(camera_slot(app));if(slot(app))slot(app)->camera=NULL;dots_slot_destroy(dots_menu_slot(app));if(slot(app))slot(app)->dots=NULL;ce_slot_destroy(ce_menu_slot(app));if(slot(app))slot(app)->english=NULL;fm_destroy(app);
  retire(app);
  tap_menu_destroy(apps(app));if(slot(app))slot(app)->apps=NULL;
  dr_slot_destroy(ride(app));if(slot(app))slot(app)->ride=NULL;
  tf_slot_destroy(focus(app));if(slot(app))slot(app)->focus=NULL;
  wr_slot_destroy(reader(app));if(slot(app))slot(app)->reader=NULL;
  tm_slot_destroy(music(app));if(slot(app))slot(app)->music=NULL;
  td_slot_destroy(slot(app));
  tn_slot_destroy(slot(app));tail(app)->navigation=NULL;
  /* Only the stock parent destructor owns row/icon/dot. Do not double-delete. */
  tail(app)->row=tail(app)->label=tail(app)->icon=tail(app)->dot=NULL;
  stock_destroy(app);
}
void m8_hook_wheel(void *app,int delta){
  if(tc_native_visible(app)){tc_native_wheel(app,delta);return;}
  if(dots_native_visible(app)){dots_native_wheel(app,delta);return;}
  if(ce_native_visible(app))return;
  if(tap_service_visible(app)){tap_service_wheel(app,delta);return;}
  if(dr_slot_visible(ride(app))){dr_slot_wheel(ride(app),delta);return;}
  if(tf_slot_visible(focus(app))){tf_slot_wheel(focus(app),delta);return;}
  if(wr_slot_visible(reader(app))){wr_slot_wheel(reader(app),delta);return;}
  if(tm_slot_visible(music(app))){tm_slot_wheel(music(app),delta);return;}
  if(tail(app)->page)return;
  if(!fm107_wheel(app,delta))stock_wheel(app,delta);
}
static bool open_custom(void *app,unsigned index){
  if(index==TIO_SLOT_CAMERA){trace(120,tc_slot_open(camera_slot(app)));return true;}
  if(index==TIO_SLOT_DOTS){trace(110,dots_slot_open(dots_menu_slot(app)));return true;}
  if(index==TIO_SLOT_ENGLISH){trace(100,ce_slot_open(ce_menu_slot(app)));return true;}
  if(index==TIO_SLOT_APPS){trace(90,tap_service_open(app));return true;}
  if(index==TIO_SLOT_RIDE){trace(80,dr_slot_open(ride(app)));return true;}
  if(index==TIO_SLOT_FOCUS){trace(70,tf_slot_open(focus(app)));return true;}
  if(index==TIO_SLOT_READER){trace(60,wr_slot_open(reader(app)));return true;}
  if(index==TIO_SLOT_MUSIC){trace(50,tm_slot_open(music(app)));return true;}
  if(index!=TIO_SLOT_DISPLAY){trace(39,index);return true;}
  M8NativeTail *t=tail(app);uint32_t sid=stream_tick();
  if(sid<=t->last_session)sid=t->last_session+1u;
  if(!sid){trace(38,0);return true;}
  t->last_session=sid;
  bool ok=m8_page_open(ptr(app,TIO107_MENU_ROOT),sid,&t->page)!=NULL;
  native_report_activity();trace(31,ok);
  return true; /* Failure NEVER launches item 6 (Do Not Disturb). */
}
extern bool stock_open_selected(void *);
bool m8_hook_confirm(void *app){
 if(tc_native_visible(app)||tf_back_blocked(slot(app),stream_tick())||dots_native_visible(app)||
    ce_native_visible(app)||tap_service_visible(app)||tail(app)->page||dr_slot_visible(ride(app))||
    tf_slot_visible(focus(app))||tm_slot_visible(music(app))||wr_slot_visible(reader(app)))return true;
 return fm107_confirm(app,stock_open_selected,open_custom)||stock_open_selected(app);
}
extern void *tio107_stock_ensure_menu(void *);
void *tio107_launcher_manager(void){
 return *(void *volatile const *)(uintptr_t)TIO107_MANAGER_GLOBAL;
}
void *nav_ensure_menu(void *manager){
 if(!manager||manager!=tio107_launcher_manager())return NULL;
 return tio107_stock_ensure_menu(manager);
}
void tio_hook_file(const TIONativeFile *file){
  if(dots_native_file(file,stream_queue_send)!=TIO_FOREIGN)return;
  if(ce_native_file_receive(file,stream_queue_send)!=TIO_FOREIGN)return;
  TIOImageResult apps=tap_service_file(file,stream_queue_send);if(apps!=TIO_FOREIGN)return;
  TIOImageResult ride=dr_file_receive(file,stream_queue_send);if(ride!=TIO_FOREIGN)return;
  TIOImageResult focus=tf_file_receive(file,stream_queue_send);if(focus!=TIO_FOREIGN)return;
  TIOImageResult read=wr_file_receive(file,stream_queue_send);if(read!=TIO_FOREIGN)return;
  TIOImageResult diag=td_file_receive(file,stream_queue_send);if(diag!=TIO_FOREIGN)return;
  TIOImageResult mus=tm_file_receive(file,stream_queue_send);if(mus!=TIO_FOREIGN){trace(51,mus);return;}
#if TIO_DISPLAY_RUNTIME
  TIOImageResult r=tdp_native_file_receive(file,stream_queue_send);
#else
  TIOImageResult r=tio_native_file_receive(file,stream_queue_send);
#endif
  if(r!=TIO_FOREIGN)trace(20,(unsigned)r);
}
extern void tgr_native_message(const TIONativeMessage *);
void m8_hook_message(void *handler,const TIONativeMessage *message){
  tc_native_message(message);
  tgr_native_message(message); /* borrowed bytes; stock handler still disposes */
  if(dots_message_is_ours(message)){dots_native_message(message);return;}
  if(ce_message_is_ours(message)){ce_native_message_dispatch(message);return;}
  if(tap_service_ours(message)){tap_service_message(message);return;}
  if(dr_message_is_ours(message)){dr_message_dispatch(message);return;}
  if(tf_message_is_ours(message)){tf_message_dispatch(message);return;}
  if(wr_message_is_ours(message)){wr_message_dispatch(message);return;}
  if(td_message_is_ours(message)){td_message_dispatch(message);return;}
  if(tm_message_is_ours(message)){tm_message_dispatch(message);return;}
#if TIO_DISPLAY_RUNTIME
  if(!tdp_native_message_is_ours(message)){stock_message(handler,message);return;}
#else
  if(!tio_native_message_is_ours(message)){stock_message(handler,message);return;}
#endif
  void *manager=tio107_launcher_manager();
  void *app=manager?ptr(manager,TIO107_MANAGER_MENU):NULL;
#if TIO_DISPLAY_RUNTIME
  trace(21,(unsigned)tdp_native_dispatch(app?tail(app)->page:NULL,message));
#else
  trace(21,(unsigned)tio_native_page_message(app?tail(app)->page:NULL,message));
#endif
}
