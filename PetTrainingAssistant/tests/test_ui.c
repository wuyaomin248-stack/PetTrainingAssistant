#include <assert.h>
#include "../plugin.c"

static char trace[65536],saved[2048],notice_body[4096],notice_title[128];
static uint64_t click_guid;
static const char *click_label,*input_value;
static unsigned posts,opened,accent_calls,registered,released,closed;
static int table_columns;
static CabbirdStatusV1 CABBIRD_CALL register_(void *u,const CabbirdWindowSpecV1 *spec,CabbirdGenerationHandleV1 *h) {
    (void)u;assert(spec->struct_size==sizeof(*spec));
    if(!strcmp(spec->id.data,"pet-training-assistant-compact")) {
        assert(spec->default_open&&spec->initial_width<=460&&spec->initial_height<=480);
        assert(spec->initial_width*spec->initial_height<0.5f*680*720);
        assert(spec->minimum_width<=360&&spec->minimum_height<=280);
        assert(spec->maximum_width>spec->initial_width&&spec->maximum_height>spec->initial_height);
        assert(!(spec->flags&CABBIRD_WINDOW_V1_NO_SAVED_SETTINGS));
    } else {assert(!strcmp(spec->id.data,"pet-training-alerts"));assert(!spec->default_open);}
    *h=(CabbirdGenerationHandleV1){++registered,1};return status(0,NULL);
}
static CabbirdStatusV1 CABBIRD_CALL release_(void *u,CabbirdGenerationHandleV1 h) {(void)u;assert(h.id);++released;return status(0,NULL);}
static void record(CabbirdStringViewV1 s) {
    size_t n=strlen(trace);assert(n+s.size+2<sizeof(trace));
    memcpy(trace+n,s.data,s.size);trace[n+s.size]='\n';trace[n+s.size+1]=0;
}
static CabbirdStatusV1 CABBIRD_CALL translate_(void *u,CabbirdStringViewV1 key,CabbirdStringViewV1 fallback,const CabbirdStringViewV1 *args,size_t count,char *out,size_t *cap) {
    (void)u;(void)key;size_t n=0;
    for(size_t i=0;i<fallback.size;i++) {
        if(i+2<fallback.size&&fallback.data[i]=='{'&&fallback.data[i+2]=='}') {
            size_t j=(size_t)(fallback.data[i+1]-'0');assert(j<count);
            assert(n+args[j].size<*cap);memcpy(out+n,args[j].data,args[j].size);n+=args[j].size;i+=2;
        } else {assert(n+1<*cap);out[n++]=fallback.data[i];}
    }
    out[n]=0;*cap=n+1;return status(0,NULL);
}
static CabbirdStatusV1 CABBIRD_CALL begin_(void *u,CabbirdGenerationHandleV1 h,uint32_t f,int32_t *visible) {(void)u;(void)h;(void)f;*visible=1;return status(0,NULL);}
static CabbirdStatusV1 CABBIRD_CALL end_(void *u,CabbirdGenerationHandleV1 h) {(void)u;(void)h;return status(0,NULL);}
static CabbirdStatusV1 CABBIRD_CALL open_(void *u,CabbirdGenerationHandleV1 h,int32_t value) {(void)u;assert(h.id);if(value)++opened;else ++closed;return status(0,NULL);}
static void CABBIRD_CALL text_(void *u,CabbirdStringViewV1 s) {(void)u;record(s);}
static void CABBIRD_CALL nothing_(void *u) {(void)u;}
static void CABBIRD_CALL line_(void *u,float x,float y) {(void)u;(void)x;(void)y;record(sv("[same-line]"));}
static int CABBIRD_CALL button_(void *u,CabbirdStringViewV1 s,float x,float y) {
    (void)u;(void)x;(void)y;record(s);char key[64];snprintf(key,sizeof(key),"###pet-%llu",(unsigned long long)click_guid);
    if(click_guid&&strstr(s.data,key)){click_guid=0;return 1;}
    if(click_label&&strstr(s.data,click_label)){click_label=NULL;return 1;}
    return 0;
}
static int CABBIRD_CALL enabled_(void *u,CabbirdStringViewV1 s,float x,float y,int enabled) {
    if(enabled)return button_(u,s,x,y);
    record(s);return 0;
}
static int CABBIRD_CALL accent_(void *u,CabbirdStringViewV1 s,float x,float y,int selected,int enabled) {
    if(selected)++accent_calls;
    return enabled_(u,s,x,y,enabled);
}
static int CABBIRD_CALL check_(void *u,CabbirdStringViewV1 s,int *value) {(void)u;(void)s;(void)value;return 0;}
static int CABBIRD_CALL input_(void *u,CabbirdStringViewV1 s,char *b,size_t cap,uint32_t f) {
    (void)u;(void)f;record(s);if(input_value){copy(b,cap,input_value);input_value=NULL;return 1;}return 0;
}
static int CABBIRD_CALL table_(void *u,CabbirdStringViewV1 s,int32_t n,uint32_t f,float x,float y) {(void)u;(void)f;(void)x;(void)y;table_columns=n;record(s);return 1;}
static int CABBIRD_CALL column_(void *u) {(void)u;return 1;}
static CabbirdStatusV1 CABBIRD_CALL schedule_(void *u,uint32_t ms,CabbirdTaskCallbackV1 cb,void *raw,CabbirdGenerationHandleV1 *h) {(void)u;(void)ms;(void)cb;(void)raw;*h=(CabbirdGenerationHandleV1){1,1};return status(0,NULL);}
static CabbirdStatusV1 CABBIRD_CALL write_(void *u,CabbirdStringViewV1 key,uint32_t version,CabbirdByteSpanV1 data) {(void)u;(void)key;assert(version==1&&data.size<sizeof(saved));memcpy(saved,data.data,data.size);saved[data.size]=0;return status(0,NULL);}
static CabbirdStatusV1 CABBIRD_CALL post_(void *u,CabbirdNotificationSeverityV1 severity,CabbirdStringViewV1 title,CabbirdStringViewV1 body,uint32_t ms,CabbirdGenerationHandleV1 *handle) {
    (void)u;assert(severity==CABBIRD_NOTIFICATION_V1_INFO&&ms==6000);assert(body.size<sizeof(notice_body)&&title.size<sizeof(notice_title));
    memcpy(notice_body,body.data,body.size);notice_body[body.size]=0;memcpy(notice_title,title.data,title.size);notice_title[title.size]=0;
    *handle=(CabbirdGenerationHandleV1){1,1};++posts;return status(0,NULL);
}
static CabbirdStatusV1 CABBIRD_CALL dismiss_(void *u,CabbirdGenerationHandleV1 h) {(void)u;(void)h;return status(0,NULL);}
static void CABBIRD_CALL log_(void *u,uint32_t level,CabbirdStringViewV1 s) {(void)u;(void)level;(void)s;}
static CabbirdUiServiceV1 ui={.struct_size=sizeof(ui),.text=text_,.text_wrapped=text_,.button=button_,.checkbox=check_,.separator=nothing_,.begin_table=table_,.table_next_row=nothing_,.table_next_column=column_,.end_table=nothing_,.input_text=input_,.button_enabled=enabled_,.same_line=line_,.button_selected=accent_};
static Context *fixture(void) {
    static CabbirdWindowServiceV1 windows={.register_window=register_,.release_window=release_,.begin=begin_,.end=end_,.set_open=open_};
    static CabbirdLocalizationServiceV1 locale={.translate=translate_};
    static CabbirdSchedulerServiceV1 scheduler={.schedule=schedule_};
    static CabbirdConfigServiceV1 config={.write_atomic=write_};
    static CabbirdNotificationsServiceV1 notifications={.post=post_,.dismiss=dismiss_};
    static CabbirdCoreServiceV1 core={.log=log_};
    Context *c=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*c));assert(c);InitializeSRWLock(&c->lock);
    c->ui=&ui;c->windows=&windows;c->locale=&locale;c->scheduler=&scheduler;c->config=&config;c->notifications=&notifications;c->core=&core;c->started=1;c->reminders=1;
    c->model.state=READY;c->model.revision=1;c->model.count=2;
    for(unsigned i=0;i<6;i++) {c->model.attrs[i].id=i+1;snprintf(c->model.attrs[i].name,96,"attr%u",i+1);}
    for(size_t i=0;i<2;i++) {PtPet *p=&c->model.pets[i];p->guid=UINT64_MAX-i;p->config=500;p->level=20;p->readable=1;copy(p->name,sizeof(p->name),"Same name");for(unsigned j=0;j<6;j++)p->stats[j]=(PtStat){j+1,(unsigned)i+j+1,100};}
    c->target=UINT64_MAX;assert(OK(start(c)));return c;
}
static void frame(Context *c) {trace[0]=0;draw(c,c->ui);}
int main(void) {
    Context *c=fixture();copy(c->filter,sizeof(c->filter),"Renamed target");
    c->model.state=EMPTY;c->model.count=0;frame(c);assert(!c->choosing); /* Startup has no inventory until the first complete read. */
    c->model.state=READY;c->model.count=2;++c->model.revision;frame(c);
    assert(!c->choosing&&strstr(trace,"Training: Same name"));
    assert(!strstr(trace,"###pet-")&&!strstr(trace,"18446744073709551615"));
    assert(table_columns==3&&strstr(trace,"attr1: 1 -> 2 (+1)")&&strstr(trace,"improves 6 attributes")); /* Picker search never suppresses usable companions. */
    assert(accent_calls&&strstr(trace,"ID ending 551615"));
    assert(strstr(trace,"Choose pet\n[same-line]\nRefresh pets"));
    assert(strstr(trace,"Pet details")<strstr(trace,"Training: Same name"));
    click_label="Pet details";frame(c);assert(c->show_identity&&table_columns==4&&strstr(trace,"18446744073709551615"));
    click_label="Choose pet";input_value="not present";frame(c);assert(c->choosing&&strstr(trace,"No matching pets"));
    click_label="Clear search";frame(c);assert(!c->filter[0]&&strstr(trace,"###pet-18446744073709551614"));
    assert(strstr(trace,"attr1 1")&&strstr(trace,"attr6 6")&&strstr(trace,"attr3 3\nattr4 4"));
    click_guid=UINT64_MAX-1;frame(c);assert(c->target==UINT64_MAX-1&&!c->choosing&&!c->show_identity);
    assert(strstr(trace,"Training: Same name | Lv 20 | ID ending 551614"));assert(save_settings(c));
    assert(strstr(saved,"\"targetGuid\":\"18446744073709551614\""));
    uint64_t revision=c->settings_revision;c->choosing=1;click_guid=c->target;frame(c);assert(!c->choosing&&c->settings_revision==revision);
    c->choosing=1;c->page=9;frame(c);assert(c->page==0);
    ui.struct_size=offsetof(CabbirdUiServiceV1,same_line)+sizeof(ui.same_line);click_guid=UINT64_MAX;frame(c);assert(!c->choosing&&c->target==UINT64_MAX); /* Optional accent/wrapping API remains optional. */
    ui.struct_size=sizeof(ui);
    c->model.count=0;++c->model.revision;frame(c);assert(c->choosing&&strstr(trace,"No owned pets"));
    assert(OK(stop(c,1000)));HeapFree(GetProcessHeap(),0,c);
    puts("PASS UI: overview default, hidden full IDs, six-dimension preview, details, search/clear, full uint64 save, same-frame switch, optional SDK fallback, empty inventory");

    c=fixture();c->model.count=6;PtPet *pets=c->model.pets;
    for(size_t i=1;i<6;i++){pets[i]=pets[0];pets[i].guid=i;}
    pets[1].stats[0].level=20; /* One large improvement loses to two smaller improvements. */
    pets[2].stats[0].level=2;pets[2].stats[1].level=3;
    pets[3].stats[0].level=4;pets[3].stats[1].level=4; /* Same dimension count, higher gain sorts first. */
    PtStat swap=pets[3].stats[0];pets[3].stats[0]=pets[3].stats[1];pets[3].stats[1]=swap; /* attrId, not array index. */
    pets[4].stats[5].level=99;pets[4].blocked=1;
    pets[5].stats[5].level=99;pets[5].config=501;
    frame(c);assert(c->candidate_count==3);
    assert(c->candidates[0].guid==3&&c->candidates[1].guid==2&&c->candidates[2].guid==1);
    assert(c->best_levels[0]==20&&c->best_levels[1]==4&&c->best_levels[5]==6);
    assert(strstr(trace,"attr1: 1 -> 4 (+3)"));
    pets[3].readable=0;++c->model.revision;frame(c);assert(c->candidate_count==2&&c->candidates[0].guid==2);
    c->model.count=18;
    for(size_t i=1;i<18;i++){pets[i]=pets[0];pets[i].guid=i;pets[i].stats[0].level=2;}
    ++c->model.revision;c->candidate_page=2;frame(c);assert(c->candidate_count==17&&strstr(trace,"#17 ")&&!strstr(trace,"#16 "));
    c->choosing=1;c->page=2;copy(c->filter,sizeof(c->filter),"");frame(c);assert(strstr(trace,"###pet-16")&&strstr(trace,"###pet-17")&&!strstr(trace,"###pet-15\n"));
    assert(OK(stop(c,1000)));HeapFree(GetProcessHeap(),0,c);
    puts("PASS ranking: dimension count, gain tie-break, attrId matching, locked/type/unknown exclusions, snapshot refresh and complete pagination");

    c=fixture();c->staging=c->model;publish(c);assert(posts==0);
    c->staging.pets[2]=c->staging.pets[0];c->staging.pets[2].guid=10;c->staging.pets[2].stats[0].level=2;copy(c->staging.pets[2].name,160,"New capture");c->staging.count=3;
    publish(c);assert(posts==1&&opened==2&&strstr(notice_body,"New capture | ID ending 000010")&&strstr(notice_body,"attr1: 1 -> 2 (+1)")&&strstr(notice_title,"New training partner"));
    publish(c);assert(posts==1);c->reminders=0;c->staging.pets[3]=c->staging.pets[2];c->staging.pets[3].guid=11;c->staging.count=4;publish(c);assert(posts==1);
    frame(c);assert(strstr(trace,"For Same name: New capture | ID ending 000010")&&strstr(trace,"Review new partners (1)"));
    click_label="All reviewed";frame(c);alert_controls(c);assert(!c->inbox.total&&!c->inbox.count&&closed==1);
    frame(c);assert(!strstr(trace,"Review new partners (")&&!strstr(trace,"For Same name:"));
    assert(OK(stop(c,1000)));HeapFree(GetProcessHeap(),0,c);
    assert(registered==released);
    puts("PASS compact: <50% original area, native saved resizing, toolbar rows, 3+3 stat previews, registered alert lifecycle");
    puts("PASS notices: any single dimension, readable body, 6-second notification, opens window, deduplication and reminders off");
    return 0;
}
