#include "../wake_diag.h"
#include "../camera-v1/camera_native.h"
#include "../dots-v1/dots_native.h"
#include "../context-english-v1/english_native.h"
#include "../app-runtime-v1/app_service.h"
#include "../didi-v1/ride_service.h"
/* UI-thread-only launcher decoration. Allocation failure retains native menu.
 * Detach before app destruction, retire after renderer idle, no flash writes. */
#include "focus_menu.h"
#include "../menu-grid-v2/menu_config.h"
#include "focus_service.h"
#include "../navigation-runtime-v1/nav_lvgl.h"
#include "../navigation-runtime-v1/menu9.h"
#include "../music-runtime-v1/music_service.h"
#include "../weread-v1/reader_service.h"
#include "../menu8-renderer.h"
#include <string.h>
extern const M8RenderAPI m8_native_api;
extern void *stream_memalign(size_t,size_t),stream_free(void *);
extern void *stream_timer_create(void (*)(void *),uint32_t,void *),stream_timer_delete(void *);
extern void *stream_timer_next(void *);
extern void *stream_event_user(void *),*stream_add_event(void *,void (*)(void *),uint32_t,void *);
extern uint32_t stream_tick(void);
extern void stream_timer_period(void *,uint32_t),menu_text_align(void *,int,uint32_t);
extern bool focus_screen_on(void);
extern bool native_has_flag(void *,uint32_t);
extern void *nav_monitors(void),*fm_system(void *),*fm_battery_monitor(void *);
extern int64_t fm_local_time(void *);
extern int fm_battery_level(void *);
typedef struct {FMView view;TWObserved wake;void *app,*timer;uint32_t refreshed;int selection;unsigned desired_rows;TIO107MenuWheel wheel;void *hidden[13];bool enabled,closing,visible;} FMControl;
_Static_assert(sizeof(FMControl)<=32768,"nine-cell menu retained storage capped at 32 KiB");
_Static_assert(offsetof(TNNavSlot,quad)==44,"never overlap existing slot fields");
_Static_assert(sizeof(TNNavSlot)==68,"quad extends only separately allocated slot");
static void *ptr(void *p,unsigned o){return p?*(void **)((uint8_t *)p+o):NULL;}
static TNNavSlot *slot(void *a){return a?((M8NativeTail *)((uint8_t *)a+TIO_STOCK_MENU_BYTES))->navigation:NULL;}
static unsigned active_detail(void *app){
 TNNavSlot *s=slot(app);
 if(tc_native_visible(app))return TIO_SLOT_CAMERA;
 if(dots_native_visible(app))return TIO_SLOT_DOTS;
 if(ce_native_visible(app))return TIO_SLOT_ENGLISH;
 if(tap_service_visible(app))return TIO_SLOT_APPS;
 if(s){if(dr_slot_visible(s->ride))return TIO_SLOT_RIDE;
 if(tm_slot_visible(s->music))return TIO_SLOT_MUSIC;
 if(wr_slot_visible(s->reader))return TIO_SLOT_READER;
 if(tf_slot_visible(s->focus))return TIO_SLOT_FOCUS;
 if(((M8NativeTail *)((uint8_t *)app+TIO_STOCK_MENU_BYTES))->page)return TIO_SLOT_DISPLAY;}
 return 0;
}
static bool detail(void *app){return active_detail(app)!=0;}
extern const char *nav_top_app(void);
static unsigned top_id(const char *s){
 static const char *const packages[]={"com.rayneo.liteos.recorder","com.rayneo.liteos.aiSubtitle","com.rayneo.liteos.conversationAssist","com.rayneo.liteos.todo","com.rayneo.liteos.navigation","com.rayneo.liteos.prompter","com.rayneo.liteos.ai_memory","com.rayneo.liteos.focusmode"};
 if(!s||!*s)return 32;
 if(!strcmp(s,"com.rayneo.liteos.launcher"))return TW_LAUNCHER;
 for(unsigned i=0;i<8;i++)if(!strcmp(s,packages[i]))return i;
 return TW_OTHER; /* never log arbitrary package names */
}
extern bool native_wake_overlay(void);
static const unsigned stock_children[]={
 TIO107_MENU_STOCK_ART,TIO107_MENU_STOCK_PAGE,TIO107_MENU_STOCK_EXTRA,TIO107_MENU_STOCK_PLUGINS,
 0x138,0x13c,0x140,0x144,0x148,0x14c,0x150,0x154,0x158,
};
static void hide_stock(FMControl *c){
 for(unsigned i=0;i<sizeof stock_children/sizeof *stock_children;i++){
  void *p=ptr(c->app,stock_children[i]);
  if(c->hidden[i]!=p)c->hidden[i]=NULL;
  if(p&&!native_has_flag(p,1)){c->hidden[i]=p;m8_native_api.hidden(p,true);}
 }
}
static void suspend(FMControl *c){
 for(unsigned i=0;i<sizeof stock_children/sizeof *stock_children;i++){
  void *p=c->hidden[i];
  if(p&&p==ptr(c->app,stock_children[i]))m8_native_api.hidden(p,false);
  c->hidden[i]=NULL;
 }
 c->visible=false;c->selection=-1;c->wheel.stock.count=0;fm_view_suspend(&c->view);
 if(c->view.root)c->view.api.visible(c->view.api.ctx,c->view.root,false);
}
static bool owns_menu(const FMControl *c){
 return c&&c->enabled&&!c->closing&&c->view.root;
}
static bool accepting(void *app,const FMControl *c){
 void *parent=ptr(app,TIO107_MENU_ROOT);
 return c->visible&&parent&&!native_has_flag(parent,1)&&
   *((const uint8_t *)app+TIO107_MENU_IS_OPEN)&&
   !*((const uint8_t *)app+TIO107_MENU_MODAL)&&!native_wake_overlay();
}
extern bool stock_wheel_direction_available(void);
extern int stock_wheel_direction_mode(void);
bool fm107_wheel(void *app,int delta){
 TNNavSlot *s=slot(app);FMControl *c=s?s->quad:NULL;
 if(!owns_menu(c))return false;
 if(!accepting(app,c)||!focus_screen_on())return true;
 const TIO107StockWheel *original=(const void *)((const uint8_t *)app+TIO107_MENU_WHEEL_STATE);
 bool keep_direction=stock_wheel_direction_available()&&stock_wheel_direction_mode()==1;
 if(tio107_menu_wheel(&c->view.catalog,&c->wheel,original,delta,keep_direction,stream_tick()))fm_sync(app);
 return true;
}
bool fm107_confirm(void *app,bool (*stock)(void *),bool (*custom)(void *,unsigned)){
 TNNavSlot *s=slot(app);FMControl *c=s?s->quad:NULL;
 if(!owns_menu(c))return false;
 if(!accepting(app,c)||!focus_screen_on())return true;
 /* A deleted row or failed custom launch must never open another stock item. */
 if(c->view.selected==c->view.catalog.selection)
  (void)tio107_menu_confirm(app,&c->view.catalog,stock,custom);
 return true;
}
static void deleted(void *e){FMControl *c=stream_event_user(e);if(c){TNNavSlot *s=slot(c->app);if(s&&s->quad==c)s->quad=NULL;c->app=NULL;c->view.root=NULL;c->closing=true;}}
static bool attach_deleted(void *root,void *owner){return stream_add_event(root,deleted,0x24,owner)!=NULL;}
static bool dispose(FMControl *c){if(!c->view.api.idle(c->view.api.ctx)||!fm_view_close(&c->view))return false;stream_timer_delete(c->timer);stream_free(c);return true;}
static void tick(void *t){FMControl *c=ptr(t,12);if(!c)return;
 if(c->closing||!c->app){(void)dispose(c);return;}
 if(tw_due(&c->wake,stream_tick())){tw_top(&c->wake,top_id(nav_top_app()));unsigned up=*(volatile const unsigned *)0x19741160u;unsigned down=*(volatile const unsigned *)0x1974115cu;tw_callbacks(&c->wake,up,down);}
 fm_sync(c->app);stream_timer_period(c->timer,c->enabled&&!detail(c->app)&&focus_screen_on()?(c->view.moving?16:100):1000);
}
/* At most one menu controller, including deferred retirees. A new native menu
 * cannot accumulate another frame buffer before the previous one is safe. */
static bool room(void){void *t=NULL;for(unsigned i=0;i<512;i++){t=stream_timer_next(t);if(!t)return true;void (*cb)(void *)=*(void (**)(void *))((uint8_t *)t+8);if(cb==tick){FMControl *c=ptr(t,12);return c&&c->timer==t&&c->closing&&!c->app&&dispose(c);}}return false;}
void fm_relayout(unsigned rows){
 if(rows!=2&&rows!=3)return;void *t=NULL;
 for(unsigned i=0;i<512;i++){t=stream_timer_next(t);if(!t)return;if(*(void (**)(void *))((uint8_t *)t+8)==tick){FMControl *c=ptr(t,12);if(c&&c->timer==t&&!c->closing)c->desired_rows=rows;return;}}
 /* No active launcher: the persisted value is loaded when it next opens. */
}
void fm_sync(void *app){
 TNNavSlot *s=slot(app);FMControl *c=s?s->quad:NULL;
 if(!c||c->closing||!c->view.root)return;
 unsigned active=active_detail(app);tw_visible(&c->wake,active);
 void *parent=ptr(app,TIO107_MENU_ROOT);
 if(!c->enabled||!parent||native_has_flag(parent,1)||active||
    *((const uint8_t *)app+TIO107_MENU_MODAL)||native_wake_overlay()){suspend(c);return;}
 if(!focus_screen_on())return;
 TIO107Menu catalog=c->view.catalog;
 if(!tio107_menu_from_owner(&catalog,app)){suspend(c);return;}
 if(tio107_menu_same_layout(&catalog,&c->view.catalog)&&c->wheel.stock.count==catalog.count)
  catalog.selection=(uint8_t)c->wheel.stock.selected;
 else c->wheel.stock.count=0;
 if(!fm_view_catalog(&c->view,&catalog))return;
 if(c->view.rows!=c->desired_rows){if(!fm_view_rows(&c->view,c->desired_rows))return;c->selection=-1;}
 int index=catalog.selection;uint32_t now=stream_tick();
 if(index==c->selection&&c->view.selected==index&&(uint32_t)(now-c->refreshed)<1000){
  (void)fm_view_step(&c->view,now);hide_stock(c);return;
 }
 void *mon=nav_monitors(),*sys=mon?fm_system(mon):NULL,*battery=mon?fm_battery_monitor(mon):NULL;
 int64_t local=sys?fm_local_time(sys):0;int level=battery?fm_battery_level(battery):-1;
 if(c->view.selected!=index)fm_view_suspend(&c->view);
 if(fm_view_update(&c->view,index,local,level,now)){
  c->selection=index;c->refreshed=now;c->visible=true;hide_stock(c);
  if(c->view.moving)stream_timer_period(c->timer,16);
 }
}
void fm_show(void *app){TNNavSlot *s=slot(app);if(!s)return;FMControl *c=s->quad;
 if(!c){TNWidgets api=tn_lvgl_widgets();if(!api.idle(NULL)||!room())return;c=stream_memalign(64,sizeof *c);if(!c)return;memset(c,0,sizeof *c);c->app=app;c->selection=-1;
  if(!fm_view_open(&c->view,&api,ptr(app,TIO107_MENU_ROOT),attach_deleted,c)){stream_free(c);return;}
  c->desired_rows=fm_menu_rows();
  for(unsigned i=0;i<FM_CELLS;i++)menu_text_align(c->view.labels[i],2,0);
  c->timer=stream_timer_create(tick,100,c);if(!c->timer){fm_view_close(&c->view);stream_free(c);return;}
  s->quad=c;
 }
 if(!c->enabled)tw_event(TW_MENU,1,0);c->enabled=true;fm_sync(app);
}
void fm_hide(void *app){TNNavSlot *s=slot(app);FMControl *c=s?s->quad:NULL;if(c){if(c->enabled)tw_event(TW_MENU,0,0);c->enabled=false;suspend(c);}}
void fm_destroy(void *app){TNNavSlot *s=slot(app);FMControl *c=s?s->quad:NULL;if(!c)return;s->quad=NULL;suspend(c);c->app=NULL;c->closing=true;c->enabled=false;(void)dispose(c);/* idle: remove our child now; busy: parent callback + deferred retirement */}
