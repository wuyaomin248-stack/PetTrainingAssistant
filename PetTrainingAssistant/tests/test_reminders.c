/* Exercises the existing production regression plus the shipped DLL's public ABI. */
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
static ULONGLONG source_now=1000;
static ULONGLONG source_tick(void) {return source_now;}
#define GetTickCount64 source_tick
#define main legacy_regression_main
#include "test_ui.c"
#undef main
#undef GetTickCount64
#include <math.h>

static unsigned overlays,rectangles,sounds,dismissals;
static float viewport_w=1920,viewport_h=1080;
static int windows_visible=1;
static CabbirdTaskCallbackV1 scheduled_sound;
static void *scheduled_context;
static CabbirdStatusV1 CABBIRD_CALL visible_(void *u,CabbirdGenerationHandleV1 h,uint32_t flags,int32_t *visible) {
    (void)u;(void)h;(void)flags;*visible=windows_visible;return status(0,NULL);
}
static void CABBIRD_CALL viewport_(void *u,float *w,float *h) {(void)u;*w=viewport_w;*h=viewport_h;}
static void CABBIRD_CALL rectangle_(void *u,float x,float y,float w,float h,uint32_t color,float rounding) {
    (void)u;(void)color;(void)rounding;
    assert(isfinite(x)&&isfinite(y)&&x>=0&&y>=0&&w>0&&h>0);
    assert(x+w<=viewport_w+1&&y+h<=viewport_h+1);++rectangles;
}
static void CABBIRD_CALL measure_(void *u,CabbirdStringViewV1 s,float size,float *w,float *h) {
    (void)u;int n=MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,s.data,(int)s.size,NULL,0);
    assert(n>0||!s.size);*w=n*size*0.5f;*h=size;
    for(size_t i=0;i<s.size;i++)if((unsigned char)s.data[i]>=0xc0)*w+=size*0.5f;
}
static void CABBIRD_CALL overlay_(void *u,float x,float y,CabbirdStringViewV1 s,uint32_t color,float size) {
    (void)u;(void)color;float w,h;measure_(NULL,s,size,&w,&h);
    assert(x>=0&&y>=0&&x+w<=viewport_w&&y+h<=viewport_h);record(s);++overlays;
}
static CabbirdStatusV1 CABBIRD_CALL sound_schedule_(void *u,uint32_t ms,CabbirdTaskCallbackV1 cb,void *raw,CabbirdGenerationHandleV1 *handle) {
    if(!ms){++sounds;scheduled_sound=cb;scheduled_context=raw;}
    return schedule_(u,ms,cb,raw,handle);
}
static CabbirdStatusV1 CABBIRD_CALL dismiss_count_(void *u,CabbirdGenerationHandleV1 h) {++dismissals;return dismiss_(u,h);}
static Context *reminder_fixture(void) {
    Context *c=fixture();c->sound=1;
    ui.overlay_viewport_size=viewport_;ui.overlay_rect_filled=rectangle_;ui.overlay_measure_text=measure_;ui.overlay_text=overlay_;
    ((CabbirdWindowServiceV1*)c->windows)->begin=visible_;
    ((CabbirdSchedulerServiceV1*)c->scheduler)->schedule=sound_schedule_;
    ((CabbirdNotificationsServiceV1*)c->notifications)->dismiss=dismiss_count_;
    return c;
}
static CabbirdStatusV1 CABBIRD_CALL no_config_(void *u,CabbirdStringViewV1 key,uint32_t *version,CabbirdMutableByteSpanV1 data,size_t *size) {
    (void)u;(void)key;(void)version;(void)data;(void)size;return status(CABBIRD_STATUS_V1_NOT_FOUND,NULL);
}
static CabbirdStatusV1 CABBIRD_CALL schema_(void *u,CabbirdStringViewV1 key,uint32_t version,CabbirdByteSpanV1 data,CabbirdGenerationHandleV1 *handle) {
    (void)u;assert(!strcmp(key.data,"training-settings")&&version==1&&data.size);
    assert(strstr((const char*)data.data,"sound"));*handle=(CabbirdGenerationHandleV1){1,1};return status(0,NULL);
}
static CabbirdStatusV1 CABBIRD_CALL no_parse_(void *u,CabbirdStringViewV1 s,CabbirdGenerationHandleV1 *h) {
    (void)u;(void)s;(void)h;assert(!"Unexpected JSON parse without saved settings");return status(1,NULL);
}
static CabbirdStatusV1 CABBIRD_CALL no_find_(void *u,CabbirdGenerationHandleV1 h,CabbirdStringViewV1 s,CabbirdGenerationHandleV1 *out) {
    (void)u;(void)h;(void)s;(void)out;assert(0);return status(1,NULL);
}
static CabbirdStatusV1 CABBIRD_CALL no_bool_(void *u,CabbirdGenerationHandleV1 h,int32_t *v) {(void)u;(void)h;(void)v;assert(0);return status(1,NULL);}
static CabbirdStatusV1 CABBIRD_CALL no_string_(void *u,CabbirdGenerationHandleV1 h,char *s,size_t *n) {(void)u;(void)h;(void)s;(void)n;assert(0);return status(1,NULL);}
static CabbirdStatusV1 CABBIRD_CALL no_runtime_(void *u,CabbirdIl2CppCallbackV1 cb,void *raw) {(void)u;(void)cb;(void)raw;return status(CABBIRD_STATUS_V1_UNAVAILABLE,NULL);}
static CabbirdStatusV1 CABBIRD_CALL no_handles_(void *u,const Root *handles,size_t count) {(void)u;(void)handles;assert(!count);return status(0,NULL);}
static CabbirdStatusV1 CABBIRD_CALL query_(void *raw,CabbirdStringViewV1 id,uint32_t version,const void **service) {
    Context *c=raw;assert(version==1);*service=NULL;
    if(!strcmp(id.data,CABBIRD_CORE_SERVICE_V1_ID))*service=c->core;
    else if(!strcmp(id.data,CABBIRD_UI_SERVICE_V1_ID))*service=c->ui;
    else if(!strcmp(id.data,CABBIRD_WINDOW_SERVICE_V1_ID))*service=c->windows;
    else if(!strcmp(id.data,CABBIRD_IL2CPP_SERVICE_V1_ID))*service=c->runtime;
    else if(!strcmp(id.data,CABBIRD_LOCALIZATION_SERVICE_V1_ID))*service=c->locale;
    else if(!strcmp(id.data,CABBIRD_CONFIG_SERVICE_V1_ID))*service=c->config;
    else if(!strcmp(id.data,CABBIRD_JSON_SERVICE_V1_ID))*service=c->json;
    else if(!strcmp(id.data,CABBIRD_SCHEDULER_SERVICE_V1_ID))*service=c->scheduler;
    else if(!strcmp(id.data,CABBIRD_NOTIFICATIONS_SERVICE_V1_ID))*service=c->notifications;
    assert(*service);return status(0,NULL);
}
#define SERVICE_VERSION(p) do {((uint32_t*)(p))[0]=sizeof(*(p));((uint32_t*)(p))[1]=1;} while(0)
static void dll_regression(void) {
    Context *host_context=reminder_fixture();
    CabbirdConfigServiceV1 config=*(host_context->config);config.read=no_config_;config.register_schema=schema_;
    CabbirdJsonServiceV1 json={.parse=no_parse_,.release=release_,.object_find=no_find_,.boolean_value=no_bool_,.string_value=no_string_};
    CabbirdIl2CppServiceV1 runtime={.with_runtime=no_runtime_,.release_handles=no_handles_};
    host_context->config=&config;host_context->json=&json;host_context->runtime=&runtime;
    SERVICE_VERSION(host_context->ui);SERVICE_VERSION(host_context->windows);SERVICE_VERSION(host_context->core);
    SERVICE_VERSION(host_context->locale);SERVICE_VERSION(host_context->scheduler);SERVICE_VERSION(host_context->notifications);
    SERVICE_VERSION(&config);SERVICE_VERSION(&json);SERVICE_VERSION(&runtime);
    const WCHAR *requested=_wgetenv(L"PT_TEST_DLL");
    WCHAR path[32768];assert(GetFullPathNameW(requested?requested:L"PetTrainingAssistant/out/PetTrainingAssistant/plugin.dll",COUNT(path),path,NULL));
    HMODULE dll=LoadLibraryW(path);assert(dll);
    CabbirdPluginEntryV1Fn entry=(CabbirdPluginEntryV1Fn)(uintptr_t)GetProcAddress(dll,"CabbirdPluginEntryV1");assert(entry);
    CabbirdPluginDescriptorV1 descriptor={.struct_size=sizeof(descriptor),.api_major=1};assert(OK(entry(&descriptor)));
    assert(!strcmp(descriptor.id.data,"local.pet-training-assistant")&&!strcmp(descriptor.version.data,"0.3.0+local.usability.1"));
    CabbirdHostApiV1 host={.struct_size=sizeof(host),.api_major=1,.host_context=host_context,.query_service=query_};
    void *context=NULL;assert(OK(descriptor.on_load(&host,&context))&&context);assert(OK(descriptor.on_start(context)));
    unsigned before=sounds,posted=posts;click_label="Test reminder";trace[0]=0;descriptor.on_draw(context,&ui);assert(!click_label);
    descriptor.on_update(context,0.016);assert(sounds==before+1&&scheduled_sound&&scheduled_context==context);
    windows_visible=0;trace[0]=0;unsigned drawn=overlays;descriptor.on_draw(context,&ui);
    assert(overlays>drawn&&strstr(trace,"Reminder test - no pet was caught")&&strstr(trace,"Example: Attack 4 -> 5 (+1)"));
    descriptor.on_draw(context,&ui);assert(sounds==before+1&&posts==posted);
    Sleep(6100);drawn=overlays;descriptor.on_draw(context,&ui);assert(overlays==drawn);
    descriptor.on_update(context,0.016);
    windows_visible=1;click_label="Test reminder";descriptor.on_draw(context,&ui);assert(!click_label);
    descriptor.on_update(context,0.016);drawn=overlays;descriptor.on_draw(context,&ui);assert(overlays>drawn);
    windows_visible=1;click_label="Close test";descriptor.on_draw(context,&ui);assert(!click_label);descriptor.on_update(context,0.016);
    drawn=overlays;descriptor.on_draw(context,&ui);assert(overlays==drawn);
    assert(OK(descriptor.on_stop(context,1000)));descriptor.on_unload(context);assert(FreeLibrary(dll));
    host_context->settings_revision=host_context->saved_revision;assert(OK(stop(host_context,1000)));HeapFree(GetProcessHeap(),0,host_context);
    puts("PASS shipped DLL ABI: 0.3.0+local.usability.1 lifecycle, default sound scheduled once on Worker, test labels, hidden-window overlay, close clears overlay, no fake capture notice");
}
static void timeout_regression(void) {
    Context *c=reminder_fixture();c->staging=c->model;publish(c);
    c->staging.pets[2]=c->staging.pets[0];c->staging.pets[2].guid=20;
    c->staging.pets[2].stats[0].level=2;c->staging.count=3;
    source_now=1000;publish(c);windows_visible=0;frame(c);unsigned initial=overlays;
    assert(initial>0);
    source_now=6999;publish(c);frame(c);assert(overlays>initial);initial=overlays;
    source_now=7000;frame(c);assert(overlays==initial); /* Exactly six seconds, even without another update. */
    assert(c->inbox.total==1&&c->inbox.count==1);
    source_now=8000;publish(c);frame(c);assert(overlays==initial); /* Polling never restarts the banner. */
    c->staging.pets[3]=c->staging.pets[2];c->staging.pets[3].guid=21;c->staging.count=4;
    publish(c);frame(c);assert(overlays>initial);initial=overlays;
    source_now=13999;frame(c);assert(overlays>initial);initial=overlays;
    source_now=14000;frame(c);assert(overlays==initial&&c->inbox.total==2);
    windows_visible=1;click_label="All reviewed";frame(c);alert_controls(c);
    assert(!c->inbox.total);
    click_label="Test reminder";frame(c);alert_controls(c);windows_visible=0;
    frame(c);initial=overlays;source_now=19999;frame(c);assert(overlays>initial);initial=overlays;
    source_now=20000;frame(c);assert(overlays==initial);alert_controls(c);assert(!c->inbox.demo);
    assert(OK(stop(c,1000)));HeapFree(GetProcessHeap(),0,c);source_now=1000;windows_visible=1;
    puts("PASS timeout: 5999ms visible, 6000ms hidden, unread retained, unchanged snapshots do not restart, new batch restarts, demo expires");
}
int main(void) {
    timeout_regression();posts=opened=closed=dismissals=sounds=0;
    assert(!legacy_regression_main());posts=opened=closed=dismissals=sounds=0;
    Context *c=reminder_fixture();c->staging=c->model;publish(c);assert(!posts&&!sounds);
    c->staging.pets[2]=c->staging.pets[0];PtPet *p=&c->staging.pets[2];p->guid=10;p->stats[0].level=2;
    copy(p->name,sizeof(p->name),"New capture");c->staging.count=3;publish(c);
    assert(posts==1&&sounds==1&&c->inbox.total==1);
    windows_visible=0;frame(c);assert(strstr(trace,"1 new partners - potential upgrades")&&strstr(trace,"attr1: 1 -> 2 (+1)"));
    unsigned before=overlays;frame(c);publish(c);assert(overlays>before&&posts==1&&sounds==1);
    unsigned sound_before=sounds;c->sound=0;c->staging.pets[3]=*p;c->staging.pets[3].guid=11;c->staging.count=4;publish(c);
    assert(posts==2&&sounds==sound_before&&c->inbox.total==2);
    /* Six upgrades are capped to three banner lines; the complete list stays in the inbox. */
    c->staging.pets[4]=c->staging.pets[0];p=&c->staging.pets[4];p->guid=12;
    for(unsigned i=0;i<6;i++)++p->stats[i].level;
    copy(p->name,sizeof(p->name),"\xe5\xb0\x8f\xe6\xb5\xae\xe8\x9d\xb6");c->staging.count=5;publish(c);
    for(unsigned i=0;i<3;i++) {
        viewport_w=i==0?320:i==1?1920:2560;viewport_h=i==0?280:1080;
        frame(c);assert(strstr(trace,"3 more upgrades")&&strstr(trace,"attr3:")&&!strstr(trace,"attr4:"));
    }
    char long_name[600];for(size_t i=0;i<180;i++)memcpy(long_name+3*i,"\xe8\x9d\xb6",3);long_name[540]=0;
    memcpy(c->inbox.rows[c->inbox.count-1].heading,long_name,510);/* 170 complete UTF-8 glyphs. */
    c->inbox.rows[c->inbox.count-1].heading[510]=0;frame(c);assert(strstr(trace,"..."));
    viewport_w=1920;viewport_h=1080;windows_visible=1;
    before=dismissals;click_label="All reviewed";frame(c);alert_controls(c);frame(c);
    assert(!c->inbox.total&&!c->notice.id&&dismissals==before+1&&!strstr(trace,"potential upgrades"));
    c->sound=1;click_label="Test reminder";frame(c);alert_controls(c);frame(c);
    assert(c->inbox.demo&&!c->inbox.total&&strstr(trace,"no pet was caught")&&sounds==sound_before+1);
    click_label="Close test";frame(c);alert_controls(c);frame(c);assert(!c->inbox.demo&&!strstr(trace,"no pet was caught"));
    /* Overlay methods are optional append-only API fields. */
    c->inbox.demo=1;ui.struct_size=offsetof(CabbirdUiServiceV1,overlay_viewport_size);before=overlays;frame(c);assert(overlays==before);
    ui.struct_size=sizeof(ui);assert(OK(stop(c,1000)));HeapFree(GetProcessHeap(),0,c);
    puts("PASS salient reminder: hidden/folded windows, 6-second banner, one sound per new batch, mute, three-line overflow, viewport bounds, UTF-8 truncation, acknowledgement dismisses toast, demo close, old SDK fallback");
    dll_regression();assert(registered==released);return 0;
}
