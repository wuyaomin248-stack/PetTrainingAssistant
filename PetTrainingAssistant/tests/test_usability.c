/* Production UI/settings regression, using the existing public-service fixture. */
#define main legacy_ui_main
#include "test_ui.c"
#undef main

static const char *toggle_label;
static const char *stored_config;
static unsigned json_live;
static int CABBIRD_CALL toggle_(void *u,CabbirdStringViewV1 s,int *value) {
    (void)u;record(s);
    if(toggle_label&&strstr(s.data,toggle_label)){*value=!*value;toggle_label=NULL;return 1;}
    return 0;
}
static CabbirdStatusV1 CABBIRD_CALL read_config_(void *u,CabbirdStringViewV1 key,uint32_t *version,CabbirdMutableByteSpanV1 data,size_t *size) {
    (void)u;assert(!strcmp(key.data,SETTINGS));*version=1;
    if(!stored_config)return status(CABBIRD_STATUS_V1_NOT_FOUND,NULL);
    size_t n=strlen(stored_config);*size=n;
    if(data.size<n)return status(CABBIRD_STATUS_V1_BUFFER_TOO_SMALL,NULL);
    memcpy(data.data,stored_config,n);return status(0,NULL);
}
/* The fixture supplies the small typed DOM that the host owns in production. */
static CabbirdStatusV1 CABBIRD_CALL parse_config_(void *u,CabbirdStringViewV1 data,CabbirdGenerationHandleV1 *doc) {
    (void)u;assert(data.size==strlen(stored_config)&&!memcmp(data.data,stored_config,data.size));
    *doc=(CabbirdGenerationHandleV1){1,1};++json_live;return status(0,NULL);
}
static CabbirdStatusV1 CABBIRD_CALL find_config_(void *u,CabbirdGenerationHandleV1 doc,CabbirdStringViewV1 key,CabbirdGenerationHandleV1 *child) {
    (void)u;assert(doc.id==1);char pattern[64];snprintf(pattern,sizeof(pattern),"\"%.*s\":",(int)key.size,key.data);
    const char *p=strstr(stored_config,pattern);if(!p)return status(CABBIRD_STATUS_V1_NOT_FOUND,NULL);
    *child=(CabbirdGenerationHandleV1){(uint64_t)(p-stored_config+strlen(pattern)+2),1};++json_live;return status(0,NULL);
}
static CabbirdStatusV1 CABBIRD_CALL config_string_(void *u,CabbirdGenerationHandleV1 child,char *out,size_t *cap) {
    (void)u;const char *p=stored_config+child.id-2;
    if(*p!='\"')return status(CABBIRD_STATUS_V1_INVALID_ARGUMENT,NULL);
    const char *end=strchr(++p,'\"');assert(end);size_t n=(size_t)(end-p)+1;
    if(*cap<n){*cap=n;return status(CABBIRD_STATUS_V1_BUFFER_TOO_SMALL,NULL);}
    memcpy(out,p,n-1);out[n-1]=0;*cap=n;return status(0,NULL);
}
static CabbirdStatusV1 CABBIRD_CALL config_bool_(void *u,CabbirdGenerationHandleV1 child,int32_t *out) {
    (void)u;const char *p=stored_config+child.id-2;
    if(!strncmp(p,"true",4)){*out=1;return status(0,NULL);}
    if(!strncmp(p,"false",5)){*out=0;return status(0,NULL);}
    return status(CABBIRD_STATUS_V1_INVALID_ARGUMENT,NULL);
}
static CabbirdStatusV1 CABBIRD_CALL release_config_(void *u,CabbirdGenerationHandleV1 h) {
    (void)u;assert(h.id&&json_live);--json_live;return status(0,NULL);
}
static Context *settings_fixture(void) {
    Context *c=fixture();
    static CabbirdConfigServiceV1 config={.read=read_config_,.write_atomic=write_};
    static CabbirdJsonServiceV1 json={.parse=parse_config_,.object_find=find_config_,.string_value=config_string_,.boolean_value=config_bool_,.release=release_config_};
    c->config=&config;c->json=&json;return c;
}
static void dispose(Context *c) {assert(OK(stop(c,1000)));HeapFree(GetProcessHeap(),0,c);}
static Context *bag_fixture(void) {
    Context *c=fixture();PtPet *p=c->model.pets;c->model.count=7;
    for(size_t i=1;i<7;i++){p[i]=p[0];p[i].guid=i;}
    p[1].stats[0].level=20;
    p[2].stats[0].level=2;p[2].stats[1].level=3;
    p[3].stats[0].level=4;p[3].stats[1].level=4;
    PtStat swap=p[3].stats[0];p[3].stats[0]=p[3].stats[1];p[3].stats[1]=swap;
    p[4].stats[0].level=99;p[4].blocked=1;
    p[5].stats[0].level=99;p[5].readable=0;
    p[6].stats[0].level=99;p[6].config=501;
    return c;
}
static void filtering(void) {
    Context *c=bag_fixture();ui.checkbox=toggle_;
    Model *before=HeapAlloc(GetProcessHeap(),0,sizeof(*before));assert(before);*before=c->model;
    frame(c);assert(c->candidate_count==3&&c->candidates[0].guid==3);
    assert(c->same_count==5&&c->usable_count==3&&c->protected_count==1&&c->unknown_count==1);
    assert(strstr(trace,"First to review")&&strstr(trace,"Same species 5 | usable 3 | protected 1 | awaiting data 1"));
    unsigned best[6];memcpy(best,c->best_levels,sizeof(best));
    click_label="###focus-1";frame(c);
    assert(!click_label&&c->focus_attr==1&&c->candidate_count==3&&c->candidates[0].guid==1);
    assert(c->candidates[0].focus_gain==19&&c->candidates[1].guid==3&&c->candidates[2].guid==2);
    assert(strstr(trace,"attr1: 3 partners | highest gain first"));
    click_label="###focus-2";c->candidate_page=99;frame(c);
    assert(!click_label&&c->focus_attr==2&&c->candidate_page==0&&c->candidate_count==2);
    assert(c->candidates[0].guid==3&&c->candidates[0].focus_gain==2&&c->candidates[1].guid==2);
    assert(!memcmp(best,c->best_levels,sizeof(best))); /* Filtering never lowers the six-column upper bounds. */
    click_label="###focus-6";frame(c);
    assert(c->focus_attr==6&&!c->candidate_count&&strstr(trace,"No partner improves this attribute"));
    click_label="All attributes";frame(c);assert(!click_label&&!c->focus_attr&&c->candidate_count==3);
    click_label="###focus-1";frame(c);click_label="###focus-1";frame(c);assert(!c->focus_attr);
    c->focus_attr=UINT32_MAX;frame(c);assert(!c->candidate_focus&&c->candidate_count==3); /* Unknown saved attribute. */
    c->focus_attr=1;ui.struct_size=offsetof(CabbirdUiServiceV1,same_line)+sizeof(ui.same_line);
    click_label="###focus-1";frame(c);assert(!c->focus_attr);ui.struct_size=sizeof(ui);
    assert(!memcmp(before,&c->model,sizeof(*before)));HeapFree(GetProcessHeap(),0,before);
    assert(save_settings(c)&&strstr(saved,"\"focusAttrId\":\"0\""));
    c->choosing=1;toggle_label="Only current species";frame(c);
    assert(!toggle_label&&c->same_species&&strstr(trace,"matches: 6")&&!strstr(trace,"###pet-6\n"));
    input_value="not present";frame(c);assert(strstr(trace,"No matching pets"));
    click_label="Clear search";frame(c);assert(!c->same_species&&!c->filter[0]&&strstr(trace,"matches: 7"));
    c->same_species=1;c->target=999;frame(c);
    assert(c->choosing&&strstr(trace,"no longer owned")&&strstr(trace,"matches: 7"));
    c->model.count=0;++c->model.revision;frame(c);assert(strstr(trace,"No owned pets"));
    dispose(c);
    puts("PASS usability: same-species picker, combined filter reset, missing-target recovery, attribute toggle/all, same-frame rank and paging, attrId matching, whole-bag bounds, exclusions, unknown preference and old SDK fallback");
}
static void preferences(void) {
    Context *c=settings_fixture();
    stored_config="{\"targetGuid\":\"18446744073709551615\",\"reminders\":true,\"filter\":\"Same name\"}";
    assert(load_settings(c)&&!json_live&&c->target==UINT64_MAX&&c->sound&&!c->same_species&&!c->focus_attr);
    c->same_species=1;c->focus_attr=2;++c->settings_revision;assert(save_settings(c));
    assert(strstr(saved,"\"sameSpeciesOnly\":true")&&strstr(saved,"\"focusAttrId\":\"2\""));
    char roundtrip[sizeof(saved)];copy(roundtrip,sizeof(roundtrip),saved);stored_config=roundtrip;
    Context *other=settings_fixture();assert(load_settings(other)&&!json_live);
    assert(other->target==UINT64_MAX&&other->same_species&&other->focus_attr==2&&other->reminders&&other->sound&&!strcmp(other->filter,"Same name"));
    const char *bad[]={"\"4294967296\"","\"-1\"","\"1x\"","\"\"","\"12345678901\"","true"};
    for(size_t i=0;i<COUNT(bad);i++) {
        char doc[400];snprintf(doc,sizeof(doc),"{\"targetGuid\":\"7\",\"reminders\":false,\"filter\":\"new\",\"sameSpeciesOnly\":false,\"focusAttrId\":%s}",bad[i]);
        stored_config=doc;assert(!load_settings(other)&&!json_live);
        assert(other->target==UINT64_MAX&&other->same_species&&other->focus_attr==2&&other->reminders&&!strcmp(other->filter,"Same name"));
    }
    stored_config="{\"targetGuid\":\"7\",\"reminders\":false,\"filter\":\"\",\"sameSpeciesOnly\":\"true\"}";
    assert(!load_settings(other)&&!json_live&&other->target==UINT64_MAX);
    stored_config="{\"targetGuid\":\"7\",\"reminders\":false,\"filter\":\"\",\"focusAttrId\":\"4294967295\"}";
    assert(load_settings(other)&&!json_live&&other->target==7&&other->focus_attr==UINT32_MAX&&!other->same_species);
    memset(other->filter,1,sizeof(other->filter)-1);other->filter[sizeof(other->filter)-1]=0;
    ++other->settings_revision;assert(save_settings(other)&&strlen(saved)<1536&&strstr(saved,"\\u0001"));
    dispose(other);dispose(c);
    puts("PASS preferences: legacy defaults, full uint64 identity, new preference save/load, 32-bit boundary, invalid optional field preserves all settings, maximum escaped filter and balanced JSON handles");
}
static void reminders_ignore_list_filter(void) {
    Context *c=bag_fixture();c->focus_attr=6;c->staging=c->model;
    unsigned before=posts;publish(c);assert(posts==before);
    c->staging.pets[7]=c->staging.pets[0];c->staging.pets[7].guid=10;
    c->staging.pets[7].stats[0].level=2;c->staging.count=8;publish(c);
    assert(posts==before+1&&c->inbox.total==1&&strstr(notice_body,"attr1: 1 -> 2 (+1)"));
    frame(c);assert(!c->candidate_count&&c->usable_count==4);publish(c);assert(posts==before+1);
    dispose(c);
    puts("PASS independent reminders: focusing an empty attribute never hides a new upgrade in another attribute, original deduplication remains");
}
int main(void) {
    filtering();preferences();reminders_ignore_list_filter();assert(registered==released);return 0;
}
