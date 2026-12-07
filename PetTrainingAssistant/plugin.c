/* Read-only Cabbird SDK consumer. All game access stays inside with_runtime. */
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <errno.h>
#include "cabbird/sdk/cabbird_sdk.h"
#include "training_policy.h"

#define AZ "Lens.Gameplay.Modules.Azur"
#define PM "Azur.Gameplay.PlayerModule"
#define UI "Lens.Gameplay.UI"
#define TB "Azur.Gameplay.Table"
#define LANG "Lens.Gameplay.Modules.BigWorld.Config.LangString"
#define PET UI ".PetData"
#define PETDICT "System.Collections.Generic.Dictionary<System.UInt64," PET ">"
#define COMP "Protocal.Cs.Comprehension"
#define COMPS "System.Collections.Generic.List<" COMP ">"
#define ENUMROW TB ".TDPetLearningenum"
#define ENUMLIST "System.Collections.Generic.List<" ENUMROW ">"
#define COUNT(x) (sizeof(x)/sizeof((x)[0]))
#define OK(x) ((x).code == CABBIRD_STATUS_V1_OK)
#define CHUNK 16
#define SETTINGS "training-settings"

typedef CabbirdIl2CppObjectV1 Obj;
typedef CabbirdIl2CppClassV1 Cls;
typedef CabbirdMethodInfoV1 Method;
typedef CabbirdFieldInfoV1 Field;
typedef CabbirdIl2CppGCHandleV1 Root;
typedef struct Attr { unsigned id; char name[96]; } Attr;
typedef struct Model {
    uint64_t revision;
    int state;
    size_t count;
    Attr attrs[6];
    PtPet pets[PT_MAX_PETS];
} Model;
enum { EMPTY, READY, NO_WORLD, BIND_ERROR, INCOMPLETE, CAPACITY_ERROR };
typedef struct MethodCache {
    Cls *cls; const char *name, *ret, *p0, *p1;
    unsigned n; int stat; const Method *value;
} MethodCache;
typedef struct FieldCache { Cls *cls; const char *name, *type; Field *value; } FieldCache;
typedef struct Candidate { size_t index; unsigned dimensions, focus_gain; uint64_t gain, guid; } Candidate;
#define PAGE_SIZE 8
#define ALERT_HISTORY 16
#define REMINDER_MS 6000
typedef struct AlertRow { char heading[512], details[1800]; } AlertRow;
typedef struct Inbox { uint64_t total; ULONGLONG banner_until; size_t count; int demo; AlertRow rows[ALERT_HISTORY]; } Inbox;
enum { ALERT_ACK=1, ALERT_TEST=2, ALERT_TEST_CLOSE=4 };
typedef struct Context {
    const CabbirdCoreServiceV1 *core;
    const CabbirdUiServiceV1 *ui;
    const CabbirdWindowServiceV1 *windows;
    const CabbirdIl2CppServiceV1 *runtime;
    const CabbirdLocalizationServiceV1 *locale;
    const CabbirdConfigServiceV1 *config;
    const CabbirdJsonServiceV1 *json;
    const CabbirdSchedulerServiceV1 *scheduler;
    const CabbirdNotificationsServiceV1 *notifications;
    CabbirdGenerationHandleV1 window, alert_window, notice;
    SRWLOCK lock;
    uint64_t target, settings_revision, saved_revision;
    int reminders, sound, same_species, save_queued, started, page;
    unsigned focus_attr;
    volatile LONG alert_command;
    Inbox inbox, inbox_render;
    int alert_page;
    /* Render-only navigation and disclosure state, not user preferences. */
    int choosing, show_identity, candidate_page;
    uint64_t candidate_revision, candidate_target;
    unsigned candidate_focus;
    size_t candidate_count, usable_count, same_count, protected_count, unknown_count;
    Candidate candidates[PT_MAX_PETS];
    unsigned best_levels[6];
    char filter[192];
    volatile LONG refresh;
    Model model, render, staging;
    PtWatch watch;
    Root store, dictionary, enumerator;
    size_t expected, scanned;
    uintptr_t store_identity;
    Cls *value_type;
    MethodCache methods[128]; size_t method_count;
    FieldCache fields[64]; size_t field_count;
    ULONGLONG next;
    char last_error[256];
} Context;
typedef struct Work {
    Context *c; const CabbirdIl2CppApiV1 *a;
    Root roots[128]; size_t root_count;
    char error[256];
} Work;
static const char schema[] =
    "{\"type\":\"object\",\"additionalProperties\":false,\"required\":[\"targetGuid\",\"reminders\",\"filter\"],"
    "\"properties\":{\"targetGuid\":{\"type\":\"string\",\"pattern\":\"^[0-9]{1,20}$\"},"
    "\"reminders\":{\"type\":\"boolean\"},\"sound\":{\"type\":\"boolean\"},\"filter\":{\"type\":\"string\",\"maxLength\":191},"
    "\"sameSpeciesOnly\":{\"type\":\"boolean\"},\"focusAttrId\":{\"type\":\"string\",\"pattern\":\"^[0-9]{1,10}$\"}}}";
static CabbirdStringViewV1 sv(const char *s) { CabbirdStringViewV1 v={s,strlen(s)}; return v; }
static CabbirdByteSpanV1 bytes(const char *s) { CabbirdByteSpanV1 b={(const uint8_t*)s,strlen(s)}; return b; }
static CabbirdStatusV1 status(unsigned code,const char *s) {
    CabbirdStatusV1 r={code,0,{NULL,0}}; if(s)r.message=sv(s); return r;
}
static void copy(char *out,size_t cap,const char *s) { snprintf(out,cap,"%s",s?s:""); }
static int fail(Work *w,const char *s) { if(!w->error[0])copy(w->error,sizeof(w->error),s); return 0; }
static int type_is(Work *w,const CabbirdIl2CppTypeV1 *t,const char *name) {
    if(!t)return 0;
    const char *s=w->a->il2cpp_type_get_name(t); if(!s)return 0;
    int yes=!strcmp(s,name); w->a->il2cpp_free((void*)s); return yes;
}
static Cls *klass(Work *w,const char *ns,const char *name) {
    size_t n=0; Cls *found=NULL;
    const CabbirdIl2CppAssemblyV1 **as=w->a->il2cpp_domain_get_assemblies(w->a->il2cpp_domain_get(),&n);
    if(!as||n>4096)return NULL;
    for(size_t i=0;i<n;i++) {
        CabbirdIl2CppImageV1 *im=w->a->il2cpp_assembly_get_image(as[i]);
        Cls *k=im?w->a->il2cpp_class_from_name(im,ns,name):NULL;
        if(k&&found&&k!=found)return NULL;
        if(k)found=k;
    }
    return found;
}
static int same_string(const char *a,const char *b) { return a==b || (a&&b&&!strcmp(a,b)); }
static const Method *method(Work *w,Cls *cls,const char *name,const char *ret,int stat,const char *p0,const char *p1) {
    Context *c=w->c; unsigned n=p0?(p1?2:1):0;
    for(size_t i=0;i<c->method_count;i++) {
        MethodCache *e=&c->methods[i];
        if(e->cls==cls&&e->stat==stat&&e->n==n&&same_string(e->name,name)&&same_string(e->ret,ret)&&
           same_string(e->p0,p0)&&same_string(e->p1,p1))return e->value;
    }
    const Method *found=NULL;
    for(Cls *k=cls;k&&!found;k=w->a->il2cpp_class_get_parent(k)) {
        const Method *m; void *it=NULL;
        while((m=w->a->il2cpp_class_get_methods(k,&it))) {
            const char *s=w->a->il2cpp_method_get_name(m); unsigned flags=0;
            if(!s||strcmp(s,name)||w->a->il2cpp_method_get_param_count(m)!=n)continue;
            if(((w->a->il2cpp_method_get_flags(m,&flags)&0x10)!=0)!=stat)continue;
            if(!type_is(w,w->a->il2cpp_method_get_return_type(m),ret))continue;
            if(p0&&!type_is(w,w->a->il2cpp_method_get_param(m,0),p0))continue;
            if(p1&&!type_is(w,w->a->il2cpp_method_get_param(m,1),p1))continue;
            if(found){fail(w,"ambiguous method signature");return NULL;}
            found=m;
        }
    }
    if(found&&c->method_count<COUNT(c->methods))
        c->methods[c->method_count++]=(MethodCache){cls,name,ret,p0,p1,n,stat,found};
    return found;
}
static Obj *root(Work *w,Obj *o) {
    if(!o)return NULL;
    if(w->root_count==COUNT(w->roots)){fail(w,"temporary GC handle capacity");return NULL;}
    Root h=w->a->il2cpp_gchandle_new(o,0);
    if(!h){fail(w,"GC handle allocation failed");return NULL;}
    w->roots[w->root_count++]=h; return w->a->il2cpp_gchandle_get_target(h);
}
static void release_to(Work *w,size_t n) { while(w->root_count>n)w->a->il2cpp_gchandle_free(w->roots[--w->root_count]); }
static void *self_of(Work *w,Obj *o) {
    return o&&w->a->il2cpp_class_is_assignable_from(w->c->value_type,w->a->il2cpp_object_get_class(o))?
        w->a->il2cpp_object_unbox(o):(void*)o;
}
static Obj *invoke(Work *w,const Method *m,void *self,void **args) {
    if(!m){fail(w,"required method signature unavailable");return NULL;}
    Obj *ex=NULL,*r=w->a->il2cpp_runtime_invoke(m,self,args,&ex);
    if(ex){char s[256];snprintf(s,sizeof(s),"managed exception in %s",w->a->il2cpp_method_get_name(m));fail(w,s);return NULL;}
    return root(w,r);
}
static Obj *get(Work *w,Obj *o,const char *name,const char *ret) {
    return o?invoke(w,method(w,w->a->il2cpp_object_get_class(o),name,ret,0,NULL,NULL),self_of(w,o),NULL):NULL;
}
static int scalar(Work *w,Obj *o,const char *type,void *out,size_t size) {
    if(!o||!type_is(w,w->a->il2cpp_class_get_type(w->a->il2cpp_object_get_class(o)),type))return fail(w,"boxed scalar type mismatch");
    void *p=w->a->il2cpp_object_unbox(o); if(!p)return fail(w,"missing scalar payload");
    memcpy(out,p,size); return 1;
}
static int i32(Work *w,Obj *o,const char *name,int *out) { return scalar(w,get(w,o,name,"System.Int32"),"System.Int32",out,4); }
static int u32(Work *w,Obj *o,const char *name,unsigned *out) { return scalar(w,get(w,o,name,"System.UInt32"),"System.UInt32",out,4); }
static int boolean(Work *w,Obj *o,const char *name,int *out) {
    unsigned char b=0; int ok=scalar(w,get(w,o,name,"System.Boolean"),"System.Boolean",&b,1); *out=b!=0; return ok;
}
static int field(Work *w,Obj *o,const char *name,const char *type,void *out) {
    if(!o)return fail(w,name);
    Context *c=w->c; Cls *cls=w->a->il2cpp_object_get_class(o); Field *f=NULL;
    for(size_t i=0;i<c->field_count;i++) {
        FieldCache *e=&c->fields[i];
        if(e->cls==cls&&!strcmp(e->name,name)&&!strcmp(e->type,type)){f=e->value;break;}
    }
    if(!f) {
        for(Cls *k=cls;k;k=w->a->il2cpp_class_get_parent(k)) {
            f=w->a->il2cpp_class_get_field_from_name(k,name); if(f)break;
        }
        if(!f||(w->a->il2cpp_field_get_flags(f)&0x10)||!type_is(w,w->a->il2cpp_field_get_type(f),type))return fail(w,name);
        if(c->field_count<COUNT(c->fields))c->fields[c->field_count++]=(FieldCache){cls,name,type,f};
    }
    w->a->il2cpp_field_get_value(o,f,out); return 1;
}
static int text(Work *w,Obj *o,char *out,size_t cap) {
    if(!o||!type_is(w,w->a->il2cpp_class_get_type(w->a->il2cpp_object_get_class(o)),"System.String"))return 0;
    int n=w->a->il2cpp_string_length(o); const WCHAR *s=(const WCHAR*)w->a->il2cpp_string_chars(o);
    if(n<0||n>4096||!s)return 0;
    while(n&&WideCharToMultiByte(CP_UTF8,WC_ERR_INVALID_CHARS,s,n,NULL,0,NULL,NULL)>=(int)cap) {
        --n; if(n&&s[n-1]>=0xd800&&s[n-1]<=0xdbff)--n;
    }
    int len=n?WideCharToMultiByte(CP_UTF8,WC_ERR_INVALID_CHARS,s,n,out,(int)cap-1,NULL,NULL):0;
    out[len]=0; return len>0;
}
static Obj *item(Work *w,Obj *list,int index,const char *type) {
    void *args[]={&index};
    return list?invoke(w,method(w,w->a->il2cpp_object_get_class(list),"get_Item",type,0,"System.Int32",NULL),list,args):NULL;
}
static int attributes(Work *w) {
    Context *c=w->c;
    if(c->staging.attrs[0].id)return 1;
    unsigned char yes=1; void *args[]={&yes};
    Obj *list=invoke(w,method(w,klass(w,TB,"TDPetLearningenumTable"),"GetAllEnum",ENUMLIST,1,"System.Boolean",NULL),NULL,args);
    int n=0; if(!i32(w,list,"get_Count",&n)||n!=6)return fail(w,"six training attribute definitions unavailable");
    Attr attrs[6]={0};
    const Method *num=method(w,klass(w,TB,"TDPetLearningenumTable"),"GetEnumNum","System.Int32",1,ENUMROW,NULL);
    for(int i=0;i<6;i++) {
        size_t mark=w->root_count; Obj *row=item(w,list,i,ENUMROW); int id=0;
        void *arg[]={self_of(w,row)};
        if(!scalar(w,invoke(w,num,NULL,arg),"System.Int32",&id,4)||id<=0)return fail(w,"training attribute identity unavailable");
        for(int j=0;j<i;j++)if(attrs[j].id==(unsigned)id)return fail(w,"duplicate training attribute identity");
        Obj *lang=get(w,row,"get_name",LANG);
        if(!text(w,get(w,lang,"get_value","System.String"),attrs[i].name,sizeof(attrs[i].name)))return fail(w,"training attribute name unavailable");
        attrs[i].id=(unsigned)id; release_to(w,mark);
    }
    memcpy(c->staging.attrs,attrs,sizeof(attrs)); return 1;
}
static int read_pet(Work *w,Obj *pet,PtPet *p) {
    Context *c=w->c; unsigned char locked=0,restricted=0; int trial=0; Obj *comps=NULL;
    if(!field(w,pet,"guid","System.UInt64",&p->guid)||!p->guid||
       !field(w,pet,"configId","System.Int32",&p->config)||p->config<=0||
       !field(w,pet,"lv","System.Int32",&p->level)||
       !field(w,pet,"special","Protocal.Cs.PetSpecialType",&p->special)||
       !field(w,pet,"isLock","System.Boolean",&locked)||
       !field(w,pet,"canNotRelease","System.Boolean",&restricted)||!boolean(w,pet,"GetIsTrial",&trial))return 0;
    /* petName only holds the nickname; the game getter resolves the displayed name. */
    text(w,get(w,pet,"GetPetName","System.String"),p->name,sizeof(p->name));
    if(!p->name[0]) {
        unsigned char quiet=0;void *args[]={&p->config,&quiet};
        Obj *row=invoke(w,method(w,klass(w,TB,"TDPetTable"),"GetData",TB ".TDPet",1,"System.Int32","System.Boolean"),NULL,args);
        Obj *lang=get(w,row,"get_name",LANG);text(w,get(w,lang,"get_value","System.String"),p->name,sizeof(p->name));
    }
    if(!p->name[0])snprintf(p->name,sizeof(p->name),"#%d",p->config);
    p->blocked=locked||restricted||trial;
    if(!field(w,pet,"comprehension",COMPS,&comps))return 0;
    root(w,comps); int n=0;
    if(!comps)return 1;
    if(!i32(w,comps,"get_Count",&n)||n<0||n>64)return fail(w,"invalid comprehension collection");
    unsigned mask=0;
    for(int i=0;i<n;i++) {
        size_t mark=w->root_count; Obj *co=item(w,comps,i,COMP); PtStat s={0};
        if(!u32(w,co,"get_attrId",&s.id)||!u32(w,co,"get_level",&s.level)||!i32(w,co,"get_value",&s.value))return 0;
        for(unsigned j=0;j<6;j++)if(c->staging.attrs[j].id==s.id) {
            if(mask&(1u<<j))return fail(w,"duplicate comprehension dimension");
            p->stats[j]=s; mask|=1u<<j;
        }
        release_to(w,mark);
    }
    p->readable=mask==63; return 1;
}
static void drop_scan(Work *w) {
    Context *c=w->c;
    if(c->enumerator) {
        Obj *en=w->a->il2cpp_gchandle_get_target(c->enumerator);
        if(en)get(w,en,"Dispose","System.Void");
    }
    Root *roots[]={&c->enumerator,&c->dictionary,&c->store};
    for(size_t i=0;i<COUNT(roots);i++)if(*roots[i]){w->a->il2cpp_gchandle_free(*roots[i]);*roots[i]=NULL;}
    c->scanned=0; c->expected=0;
}
static void tr(Context *c,const char *key,const char *fallback,const CabbirdStringViewV1 *args,size_t count,char *out,size_t cap) {
    size_t n=cap; CabbirdStatusV1 s=c->locale->translate(c->locale->user,sv(key),sv(fallback),args,count,out,&n);
    if(!OK(s))copy(out,cap,fallback);
    out[cap-1]=0;
}
static void label(Context *c,const char *key,const char *fallback) {
    char s[512]; tr(c,key,fallback,NULL,0,s,sizeof(s)); c->ui->text(c->ui->user,sv(s));
}
static void changes(Context *c,const Model *m,const PtPet *target,const PtPet *donor,char *out,size_t cap) {
    unsigned mask=pt_improvements(target,donor); out[0]=0;
    for(unsigned i=0;i<6;i++)if(mask&(1u<<i)) {
        const PtStat *other=NULL;
        for(unsigned j=0;j<6;j++)if(target->stats[i].id==donor->stats[j].id)other=&donor->stats[j];
        if(!other)continue;
        char from[32],to[32],gain[32],line[256];snprintf(from,sizeof(from),"%u",target->stats[i].level);snprintf(to,sizeof(to),"%u",other->level);
        snprintf(gain,sizeof(gain),"%u",other->level-target->stats[i].level);
        CabbirdStringViewV1 args[]={sv(m->attrs[i].name),sv(from),sv(to),sv(gain)};
        tr(c,"stat.improvement","{0}: {1} -> {2} (+{3})",args,4,line,sizeof(line));
        size_t len=strlen(out),add=strlen(line);
        if(len+add+2>=cap)break;
        if(len)strcat(out,"\n");
        strcat(out,line);
    }
}
static void CABBIRD_CALL sound_worker(void *raw,CabbirdGenerationHandleV1 task) {
    (void)task;Context *c=raw;
    /* Beep runs on Worker, never in Game or Render. It uses Windows' default audio endpoint. */
    if(!Beep(880,100)||!Beep(1175,120))c->core->log(c->core->user,2,sv("PetTrainingAssistant reminder sound failed"));
}
static void queue_sound(Context *c) {
    AcquireSRWLockShared(&c->lock);int enabled=c->sound;ReleaseSRWLockShared(&c->lock);
    if(!enabled)return;
    CabbirdGenerationHandleV1 task={0};
    if(!OK(c->scheduler->schedule(c->scheduler->user,0,sound_worker,c,&task)))
        c->core->log(c->core->user,2,sv("PetTrainingAssistant reminder sound scheduling failed"));
}
static void alert_controls(Context *c) {
    LONG command=InterlockedExchange(&c->alert_command,0);
    AcquireSRWLockExclusive(&c->lock);
    int expired_demo=c->inbox.demo&&GetTickCount64()>=c->inbox.banner_until;
    if(expired_demo)c->inbox.demo=0;
    int empty=c->inbox.total==0;ReleaseSRWLockExclusive(&c->lock);
    if(expired_demo&&empty)c->windows->set_open(c->windows->user,c->alert_window,0);
    if(command&ALERT_ACK) {
        AcquireSRWLockExclusive(&c->lock);memset(&c->inbox,0,sizeof(c->inbox));ReleaseSRWLockExclusive(&c->lock);
        c->windows->set_open(c->windows->user,c->alert_window,0);
        if(c->notice.id) {
            c->notifications->dismiss(c->notifications->user,c->notice);
            c->notice=(CabbirdGenerationHandleV1){0};
        }
    }
    if(command&ALERT_TEST_CLOSE) {
        AcquireSRWLockExclusive(&c->lock);c->inbox.demo=0;int empty=c->inbox.total==0;ReleaseSRWLockExclusive(&c->lock);
        if(empty)c->windows->set_open(c->windows->user,c->alert_window,0);
    }
    if(command&ALERT_TEST) {
        AcquireSRWLockExclusive(&c->lock);c->inbox.demo=1;c->inbox.banner_until=GetTickCount64()+REMINDER_MS;ReleaseSRWLockExclusive(&c->lock);
        c->windows->set_open(c->windows->user,c->alert_window,1);queue_sound(c);
    }
}
static void publish(Context *c) {
    uint64_t target_guid; int reminders;
    AcquireSRWLockShared(&c->lock); target_guid=c->target;reminders=c->reminders;ReleaseSRWLockShared(&c->lock);
    Model *m=&c->staging; size_t alerts[PT_MAX_PETS],alert_count=0; const PtPet *target=NULL;
    for(size_t i=0;i<m->count;i++)if(m->pets[i].guid==target_guid)target=&m->pets[i];
    if(!pt_watch_step(&c->watch,m->pets,m->count,target_guid,alerts,COUNT(alerts),&alert_count))m->state=CAPACITY_ERROR;
    else m->state=READY;
    AcquireSRWLockExclusive(&c->lock); m->revision=c->model.revision+1;c->model=*m;ReleaseSRWLockExclusive(&c->lock);
    if(reminders&&target&&alert_count&&m->state==READY) {
        /* One notice per inventory update, with all new improving pets listed. */
        char body[4096]={0},title[128];size_t shown=0;
        for(size_t i=0;i<alert_count;i++) {
            const PtPet *p=&m->pets[alerts[i]];char delta[1800],line[2100];
            changes(c,m,target,p,delta,sizeof(delta));
            char suffix[16],heading[256];snprintf(suffix,sizeof(suffix),"%06llu",(unsigned long long)(p->guid%1000000));
            CabbirdStringViewV1 args[]={sv(p->name),sv(suffix)};
            tr(c,"notice.pet","{0} | ID ending {1}",args,2,heading,sizeof(heading));
            snprintf(line,sizeof(line),"%s\n%s\n",heading,delta);
            if(strlen(body)+strlen(line)<sizeof(body)){strcat(body,line);++shown;}
            char inbox_heading[512];CabbirdStringViewV1 record[]={sv(target->name),sv(p->name),sv(suffix)};
            tr(c,"inbox.pet","For {0}: {1} | ID ending {2}",record,3,inbox_heading,sizeof(inbox_heading));
            AcquireSRWLockExclusive(&c->lock);
            if(c->inbox.count==ALERT_HISTORY) {
                memmove(c->inbox.rows,c->inbox.rows+1,(ALERT_HISTORY-1)*sizeof(AlertRow));--c->inbox.count;
            }
            AlertRow *row=&c->inbox.rows[c->inbox.count++];copy(row->heading,sizeof(row->heading),inbox_heading);copy(row->details,sizeof(row->details),delta);
            ++c->inbox.total;c->inbox.demo=0;
            ReleaseSRWLockExclusive(&c->lock);
        }
        AcquireSRWLockExclusive(&c->lock);c->inbox.banner_until=GetTickCount64()+REMINDER_MS;ReleaseSRWLockExclusive(&c->lock);
        if(shown<alert_count){char n[32],s[128];snprintf(n,sizeof(n),"%llu",(unsigned long long)(alert_count-shown));CabbirdStringViewV1 a[]={sv(n)};tr(c,"notice.more","{0} more: open candidate list",a,1,s,sizeof(s));strncat(body,s,sizeof(body)-strlen(body)-1);}
        tr(c,"notice.title","New training partner",NULL,0,title,sizeof(title));
        if(c->notice.id)c->notifications->dismiss(c->notifications->user,c->notice);
        c->notice.id=0;c->notice.generation=0;
        c->notifications->post(c->notifications->user,CABBIRD_NOTIFICATION_V1_INFO,sv(title),sv(body),REMINDER_MS,&c->notice);
        c->windows->set_open(c->windows->user,c->window,1);
        c->windows->set_open(c->windows->user,c->alert_window,1);queue_sound(c);
        char log[160];snprintf(log,sizeof(log),"PetTrainingAssistant new_improving=%llu",(unsigned long long)alert_count);c->core->log(c->core->user,1,sv(log));
    }
}
static int api_ready(const CabbirdIl2CppApiV1 *a) {
    return a&&a->struct_size>=sizeof(*a)&&a->api_version==1&&a->il2cpp_domain_get&&a->il2cpp_domain_get_assemblies&&
        a->il2cpp_assembly_get_image&&a->il2cpp_class_from_name&&a->il2cpp_class_get_parent&&a->il2cpp_class_get_type&&
        a->il2cpp_class_get_field_from_name&&a->il2cpp_class_is_assignable_from&&a->il2cpp_field_get_type&&
        a->il2cpp_field_get_value&&a->il2cpp_method_get_param&&a->il2cpp_type_get_name&&a->il2cpp_object_get_class&&
        a->il2cpp_runtime_invoke&&a->il2cpp_object_unbox&&a->il2cpp_string_length&&a->il2cpp_string_chars&&
        a->il2cpp_gchandle_new&&a->il2cpp_gchandle_get_target&&a->il2cpp_gchandle_free&&a->il2cpp_free&&
        a->il2cpp_class_get_methods&&a->il2cpp_method_get_name&&a->il2cpp_method_get_param_count&&
        a->il2cpp_field_get_flags&&a->il2cpp_method_get_return_type&&a->il2cpp_method_get_flags;
}
static CabbirdStatusV1 CABBIRD_CALL inspect(void *raw,const CabbirdIl2CppApiV1 *a) {
    Work *w=raw;Context *c=w->c;w->a=a;int state=BIND_ERROR;
    if(!api_ready(a))return status(CABBIRD_STATUS_V1_UNAVAILABLE,"incomplete IL2CPP API");
    if(!c->value_type)c->value_type=klass(w,"System","ValueType");
    if(!c->value_type)return status(CABBIRD_STATUS_V1_UNAVAILABLE,"System.ValueType unavailable");
    Cls *world=klass(w,AZ,"AzurWorld");
    Obj *mgr=invoke(w,method(w,world,"get_petMgr",PM ".PetManager",1,NULL,NULL),NULL,NULL);
    Obj *store=get(w,mgr,"get_m_PetStore",UI ".PetStore");int initialized=0;
    if(!store||!boolean(w,store,"get_IsInitialized",&initialized)||!initialized){state=NO_WORLD;goto failed;}
    if(c->store&&a->il2cpp_gchandle_get_target(c->store)!=store)drop_scan(w);
    if(c->store_identity!=(uintptr_t)store) {
        c->store_identity=(uintptr_t)store;memset(&c->watch,0,sizeof(c->watch));
    }
    if(!c->enumerator) {
        c->staging.count=0;
        if(!attributes(w))goto failed;
        Obj *dictionary=get(w,store,"GetOwnPetDic",PETDICT);int n=0;
        if(!dictionary||!i32(w,dictionary,"get_Count",&n)||n<0)goto failed;
        if(n>PT_MAX_PETS){state=CAPACITY_ERROR;goto failed;}
        Obj *en=get(w,dictionary,"System.Collections.IEnumerable.GetEnumerator","System.Collections.IEnumerator");
        if(!en)goto failed;
        c->store=a->il2cpp_gchandle_new(store,0);c->dictionary=a->il2cpp_gchandle_new(dictionary,0);c->enumerator=a->il2cpp_gchandle_new(en,0);
        if(!c->store||!c->dictionary||!c->enumerator){fail(w,"inventory GC retention failed");goto failed;}
        c->expected=(size_t)n;c->scanned=0;
    }
    release_to(w,0);
    {
        Obj *en=a->il2cpp_gchandle_get_target(c->enumerator);
        for(int i=0;i<CHUNK;i++) {
            size_t mark=w->root_count;int more=0;
            if(!boolean(w,en,"MoveNext",&more))goto failed;
            if(!more) {
                if(c->scanned!=c->expected){state=INCOMPLETE;fail(w,"inventory changed during read");goto failed;}
                drop_scan(w);if(w->error[0])goto failed;
                release_to(w,0);publish(c);c->next=GetTickCount64()+1500;
                c->last_error[0]=0;return status(0,NULL);
            }
            if(c->scanned>=c->expected||c->staging.count==PT_MAX_PETS){state=INCOMPLETE;goto failed;}
            Obj *pair=get(w,en,"System.Collections.IEnumerator.get_Current","System.Object");
            Obj *pet=get(w,pair,"get_Value",PET);PtPet p={0};
            if(!pet||!read_pet(w,pet,&p)){state=INCOMPLETE;goto failed;}
            c->staging.pets[c->staging.count++]=p;++c->scanned;release_to(w,mark);
        }
    }
    release_to(w,0);return status(0,NULL);
failed:
    drop_scan(w);release_to(w,0);c->next=GetTickCount64()+3000;
    AcquireSRWLockExclusive(&c->lock);c->model.state=state;++c->model.revision;ReleaseSRWLockExclusive(&c->lock);
    if(w->error[0]&&strcmp(c->last_error,w->error)) {
        char s[320];snprintf(s,sizeof(s),"PetTrainingAssistant: %s",w->error);c->core->log(c->core->user,2,sv(s));copy(c->last_error,sizeof(c->last_error),w->error);
    }
    return status(0,NULL);
}

/* Settings contain string GUIDs: JSON numbers would truncate identities >2^53. */
static int json_field(Context *c,CabbirdGenerationHandleV1 doc,const char *key,CabbirdGenerationHandleV1 *child) {
    return OK(c->json->object_find(c->json->user,doc,sv(key),child));
}
static int load_settings(Context *c) {
    size_t n=0;uint32_t version=0;CabbirdStatusV1 s=c->config->read(c->config->user,sv(SETTINGS),&version,(CabbirdMutableByteSpanV1){NULL,0},&n);
    if(s.code==CABBIRD_STATUS_V1_NOT_FOUND)return 1;
    if((!OK(s)&&s.code!=CABBIRD_STATUS_V1_BUFFER_TOO_SMALL)||version!=1||n==0||n>2048)return 0;
    char data[2048],guid[32],filter[192];size_t cap=sizeof(data);
    if(!OK(c->config->read(c->config->user,sv(SETTINGS),&version,(CabbirdMutableByteSpanV1){(uint8_t*)data,cap},&cap))||version!=1||cap>sizeof(data))return 0;
    CabbirdGenerationHandleV1 doc={0},child={0};int valid=0;int32_t reminders=0;
    if(!OK(c->json->parse(c->json->user,(CabbirdStringViewV1){data,cap},&doc)))return 0;
    size_t len=sizeof(guid);
    if(!json_field(c,doc,"targetGuid",&child))goto done;
    s=c->json->string_value(c->json->user,child,guid,&len);c->json->release(c->json->user,child);child.id=0;
    if(!OK(s)||len<2||len>sizeof(guid)||guid[len-1])goto done;
    for(size_t i=0;i<len-1;i++)if(guid[i]<'0'||guid[i]>'9')goto done;
    errno=0;char *end=NULL;uint64_t target=strtoull(guid,&end,10);if(errno==ERANGE||!end||*end)goto done;
    if(!json_field(c,doc,"reminders",&child))goto done;
    s=c->json->boolean_value(c->json->user,child,&reminders);c->json->release(c->json->user,child);child.id=0;if(!OK(s))goto done;
    len=sizeof(filter);if(!json_field(c,doc,"filter",&child))goto done;
    s=c->json->string_value(c->json->user,child,filter,&len);c->json->release(c->json->user,child);child.id=0;
    if(!OK(s)||!len||len>sizeof(filter)||filter[len-1])goto done;
    int32_t sound=1;
    if(json_field(c,doc,"sound",&child)) {
        s=c->json->boolean_value(c->json->user,child,&sound);c->json->release(c->json->user,child);child.id=0;if(!OK(s))goto done;
    }
    int32_t same_species=0;unsigned focus_attr=0;
    if(json_field(c,doc,"sameSpeciesOnly",&child)) {
        s=c->json->boolean_value(c->json->user,child,&same_species);c->json->release(c->json->user,child);child.id=0;if(!OK(s))goto done;
    }
    if(json_field(c,doc,"focusAttrId",&child)) {
        char value[12];len=sizeof(value);
        s=c->json->string_value(c->json->user,child,value,&len);c->json->release(c->json->user,child);child.id=0;
        if(!OK(s)||len<2||len>11||value[len-1])goto done;
        for(size_t i=0;i<len-1;i++)if(value[i]<'0'||value[i]>'9')goto done;
        errno=0;unsigned long long parsed=strtoull(value,&end,10);
        if(errno==ERANGE||!end||*end||parsed>UINT32_MAX)goto done;
        focus_attr=(unsigned)parsed;
    }
    c->target=target;c->reminders=reminders!=0;c->sound=sound!=0;c->same_species=same_species!=0;c->focus_attr=focus_attr;
    copy(c->filter,sizeof(c->filter),filter);valid=1;
done:
    if(child.id)c->json->release(c->json->user,child);
    c->json->release(c->json->user,doc);return valid;
}
static void quote(const char *in,char *out) {
    *out++='"';
    for(const unsigned char *s=(const unsigned char*)in;*s;s++) {
        if(*s=='"'||*s=='\\'){*out++='\\';*out++=(char)*s;}
        else if(*s<0x20){sprintf(out,"\\u%04x",*s);out+=6;}
        else *out++=(char)*s;
    }
    *out++='"';*out=0;
}
static int save_settings(Context *c) {
    char filter[192],quoted[1154],doc[1536];uint64_t target,revision;int reminders,sound,same_species;unsigned focus_attr;
    AcquireSRWLockShared(&c->lock);target=c->target;reminders=c->reminders;sound=c->sound;same_species=c->same_species;focus_attr=c->focus_attr;
    revision=c->settings_revision;copy(filter,sizeof(filter),c->filter);ReleaseSRWLockShared(&c->lock);
    if(revision==c->saved_revision)return 1;
    quote(filter,quoted);
    snprintf(doc,sizeof(doc),"{\"targetGuid\":\"%llu\",\"reminders\":%s,\"sound\":%s,\"filter\":%s,\"sameSpeciesOnly\":%s,\"focusAttrId\":\"%u\"}",
        (unsigned long long)target,reminders?"true":"false",sound?"true":"false",quoted,same_species?"true":"false",focus_attr);
    if(!OK(c->config->write_atomic(c->config->user,sv(SETTINGS),1,bytes(doc))))return 0;
    AcquireSRWLockExclusive(&c->lock);c->saved_revision=revision;ReleaseSRWLockExclusive(&c->lock);return 1;
}
static void CABBIRD_CALL save_worker(void *raw,CabbirdGenerationHandleV1 task) {
    (void)task;Context *c=raw;
    if(!save_settings(c))c->core->log(c->core->user,2,sv("PetTrainingAssistant settings write failed"));
    AcquireSRWLockExclusive(&c->lock);c->save_queued=0;ReleaseSRWLockExclusive(&c->lock);
}
static void queue_save(Context *c) {
    AcquireSRWLockExclusive(&c->lock);
    if(c->save_queued||c->settings_revision==c->saved_revision){ReleaseSRWLockExclusive(&c->lock);return;}
    c->save_queued=1;ReleaseSRWLockExclusive(&c->lock);
    CabbirdGenerationHandleV1 task={0};
    if(!OK(c->scheduler->schedule(c->scheduler->user,500,save_worker,c,&task))) {
        AcquireSRWLockExclusive(&c->lock);c->save_queued=0;ReleaseSRWLockExclusive(&c->lock);
    }
}
static void CABBIRD_CALL update(void *raw,double dt) {
    (void)dt;Context *c=raw;if(!c->started)return;
    alert_controls(c);
    int refresh=InterlockedExchange(&c->refresh,0);
    if(!refresh&&!c->enumerator&&GetTickCount64()<c->next)return;
    Work w={0};w.c=c;CabbirdStatusV1 s=c->runtime->with_runtime(c->runtime->user,inspect,&w);
    if(!OK(s)) {
        c->next=GetTickCount64()+3000;AcquireSRWLockExclusive(&c->lock);c->model.state=BIND_ERROR;++c->model.revision;ReleaseSRWLockExclusive(&c->lock);
    }
    queue_save(c);
}
static int pet_matches_filter(const PtPet *p,const char *filter,int species_only) {
    if(species_only>0&&p->config!=species_only)return 0;
    if(!filter[0])return 1;
    char id[32],species[32];snprintf(id,sizeof(id),"%llu",(unsigned long long)p->guid);snprintf(species,sizeof(species),"%d",p->config);
    return strstr(p->name,filter)||strstr(id,filter)||strstr(species,filter);
}
static void wrapped(Context *c,const char *s) {
    if(c->ui->struct_size>=offsetof(CabbirdUiServiceV1,text_wrapped)+sizeof(c->ui->text_wrapped)&&c->ui->text_wrapped)
        c->ui->text_wrapped(c->ui->user,sv(s));
    else c->ui->text(c->ui->user,sv(s));
}
static int selected_button(Context *c,const char *s,float width,int selected,int enabled) {
    if(c->ui->struct_size>=offsetof(CabbirdUiServiceV1,button_selected)+sizeof(c->ui->button_selected)&&c->ui->button_selected)
        return c->ui->button_selected(c->ui->user,sv(s),width,0,selected,enabled);
    return c->ui->button_enabled(c->ui->user,sv(s),width,0,enabled);
}
static int action(Context *c,const char *key,const char *fallback,int selected,int enabled) {
    char b[256];tr(c,key,fallback,NULL,0,b,sizeof(b));return selected_button(c,b,0,selected,enabled);
}
static void pet_title(Context *c,const PtPet *p,char *out,size_t cap) {
    char lv[24],suffix[16];snprintf(lv,sizeof(lv),"%d",p->level);snprintf(suffix,sizeof(suffix),"%06llu",(unsigned long long)(p->guid%1000000));
    CabbirdStringViewV1 args[]={sv(p->name),sv(lv),sv(suffix)};
    tr(c,"pet.summary","{0} | Lv {1} | ID ending {2}",args,3,out,cap);
}
static void pet_identity(Context *c,const PtPet *p) {
    char species[24],id[24],b[256];snprintf(species,sizeof(species),"%d",p->config);snprintf(id,sizeof(id),"%llu",(unsigned long long)p->guid);
    CabbirdStringViewV1 args[]={sv(species),sv(id)};tr(c,"pet.identity","Species ID {0} | individual ID {1}",args,2,b,sizeof(b));wrapped(c,b);
}
static int candidate_order(const void *left,const void *right) {
    const Candidate *a=left,*b=right;
    if(a->focus_gain!=b->focus_gain)return a->focus_gain>b->focus_gain?-1:1;
    if(a->dimensions!=b->dimensions)return a->dimensions>b->dimensions?-1:1;
    if(a->gain!=b->gain)return a->gain>b->gain?-1:1;
    return (a->guid>b->guid)-(a->guid<b->guid);
}
/* Rebuild only for a new complete snapshot, target or attribute filter.
 * Best levels and exclusion counts always describe the whole same-species bag. */
static void prepare_candidates(Context *c,const Model *m,const PtPet *target,unsigned focus_attr) {
    if(c->candidate_revision==m->revision&&c->candidate_target==target->guid&&c->candidate_focus==focus_attr)return;
    c->candidate_revision=m->revision;
    if(c->candidate_target!=target->guid||c->candidate_focus!=focus_attr)c->candidate_page=0;
    c->candidate_target=target->guid;c->candidate_focus=focus_attr;c->candidate_count=0;
    c->same_count=c->usable_count=c->protected_count=c->unknown_count=0;
    for(unsigned j=0;j<6;j++)c->best_levels[j]=target->stats[j].level;
    for(size_t i=0;i<m->count;i++) {
        const PtPet *p=&m->pets[i];
        if(p->guid==target->guid||p->config!=target->config)continue;
        ++c->same_count;
        if(p->blocked){++c->protected_count;continue;}
        if(!p->readable){++c->unknown_count;continue;}
        unsigned mask=pt_improvements(target,p);if(!mask)continue;
        Candidate entry={.index=i,.guid=p->guid};++c->usable_count;
        for(unsigned j=0;j<6;j++)if(mask&(1u<<j)) {
            ++entry.dimensions;
            for(unsigned k=0;k<6;k++)if(target->stats[j].id==p->stats[k].id) {
                unsigned gain=p->stats[k].level-target->stats[j].level;
                entry.gain+=gain;
                if(target->stats[j].id==focus_attr)entry.focus_gain=gain;
                if(p->stats[k].level>c->best_levels[j])c->best_levels[j]=p->stats[k].level;
            }
        }
        if(!focus_attr||entry.focus_gain)c->candidates[c->candidate_count++]=entry;
    }
    qsort(c->candidates,c->candidate_count,sizeof(c->candidates[0]),candidate_order);
}
static void pager(Context *c,int *page,size_t count,const char *id) {
    if(count<=PAGE_SIZE){*page=0;return;}
    size_t pages=(count+PAGE_SIZE-1)/PAGE_SIZE;char b[256],s[128],current[24],total[24];
    if(*page>=(int)pages)*page=(int)pages-1;
    snprintf(current,sizeof(current),"%d",*page+1);snprintf(total,sizeof(total),"%llu",(unsigned long long)pages);
    tr(c,"pets.previous","Previous",NULL,0,s,sizeof(s));snprintf(b,sizeof(b),"%s###%s-prev",s,id);
    int previous=c->ui->button_enabled(c->ui->user,sv(b),0,0,*page>0);
    c->ui->same_line(c->ui->user,0,-1);
    CabbirdStringViewV1 args[]={sv(current),sv(total)};tr(c,"pets.page","Page {0} / {1}",args,2,s,sizeof(s));c->ui->text(c->ui->user,sv(s));
    c->ui->same_line(c->ui->user,0,-1);
    tr(c,"pets.next","Next",NULL,0,s,sizeof(s));snprintf(b,sizeof(b),"%s###%s-next",s,id);
    int next=c->ui->button_enabled(c->ui->user,sv(b),0,0,(size_t)(*page+1)<pages);
    if(previous)--*page;
    if(next)++*page;
}
static void draw_alert(Context *c) {
    Inbox *in=&c->inbox_render;
    if(TryAcquireSRWLockShared(&c->lock)) {
        if(in->total!=c->inbox.total)c->alert_page=0;
        *in=c->inbox;ReleaseSRWLockShared(&c->lock);
    }
    if(!in->total&&!in->demo)return;
    int32_t visible=0;if(!OK(c->windows->begin(c->windows->user,c->alert_window,0,&visible)))return;
    if(visible) {
        if(in->demo) {
            label(c,"notice.test.title","Reminder test - no pet was caught");
            label(c,"notice.test.body","Example: Attack 4 -> 5 (+1)");
            if(action(c,"notice.test.close","Close test",0,1))InterlockedOr(&c->alert_command,ALERT_TEST_CLOSE);
            c->ui->separator(c->ui->user);
        }
        if(in->total) {
            char count[24],b[256];snprintf(count,sizeof(count),"%llu",(unsigned long long)in->total);
            CabbirdStringViewV1 args[]={sv(count)};tr(c,"inbox.count","{0} new partners not yet reviewed this session",args,1,b,sizeof(b));wrapped(c,b);
            if(action(c,"inbox.ack","All reviewed",0,1))InterlockedOr(&c->alert_command,ALERT_ACK);
            if(in->total>in->count)label(c,"inbox.recent","Showing the latest 16 entries");
            pager(c,&c->alert_page,in->count,"alerts");
            size_t first=(size_t)c->alert_page*PAGE_SIZE,end=first+PAGE_SIZE;if(end>in->count)end=in->count;
            for(size_t i=first;i<end;i++) {
                const AlertRow *row=&in->rows[in->count-i-1];wrapped(c,row->heading);wrapped(c,row->details);c->ui->separator(c->ui->user);
            }
        }
    }
    c->windows->end(c->windows->user,c->alert_window);
}
/* Foreground primitives remain visible when the host folds all plugin windows. */
static void banner_line(Context *c,const char *text,float x,float *y,float width,float size,uint32_t color) {
    const CabbirdUiServiceV1 *ui=c->ui;char original[600],shown[604];copy(original,sizeof(original),text);copy(shown,sizeof(shown),original);
    float measured=0,height=0;ui->overlay_measure_text(ui->user,sv(shown),size,&measured,&height);
    size_t n=strlen(original);
    while(n&&measured>width) {
        --n;while(n&&((unsigned char)original[n]&0xc0)==0x80)--n;
        original[n]=0;snprintf(shown,sizeof(shown),"%s...",original);
        ui->overlay_measure_text(ui->user,sv(shown),size,&measured,&height);
    }
    ui->overlay_text(ui->user,x,*y,sv(shown),color,size);*y+=size+6;
}
static void draw_banner(Context *c) {
    const Inbox *in=&c->inbox_render;const CabbirdUiServiceV1 *ui=c->ui;
    if((!in->total&&!in->demo)||GetTickCount64()>=in->banner_until||ui->struct_size<offsetof(CabbirdUiServiceV1,overlay_text)+sizeof(ui->overlay_text)||
       !ui->overlay_viewport_size||!ui->overlay_rect_filled||!ui->overlay_measure_text||!ui->overlay_text)return;
    float vw=0,vh=0;ui->overlay_viewport_size(ui->user,&vw,&vh);if(vw<320||vh<280)return;
    int demo=!in->total;char heading[512],details[1800],title[256],hint[256],more[256];unsigned lines=0;
    if(demo) {
        tr(c,"notice.test.title","Reminder test - no pet was caught",NULL,0,title,sizeof(title));
        tr(c,"notice.test.body","Example: Attack 4 -> 5 (+1)",NULL,0,details,sizeof(details));heading[0]=0;
        tr(c,"banner.test.hint","Closes automatically after 6 seconds",NULL,0,hint,sizeof(hint));
    } else {
        char count[24];snprintf(count,sizeof(count),"%llu",(unsigned long long)in->total);CabbirdStringViewV1 args[]={sv(count)};
        tr(c,"banner.title","{0} new partners - potential upgrades",args,1,title,sizeof(title));
        const AlertRow *row=&in->rows[in->count-1];copy(heading,sizeof(heading),row->heading);copy(details,sizeof(details),row->details);
        tr(c,"banner.hint","Closes after 6 seconds; details remain in the training assistant",NULL,0,hint,sizeof(hint));
    }
    for(const char *p=details;*p;p++)if(p==details||p[-1]=='\n')++lines;
    unsigned shown=lines>3?3:lines;more[0]=0;
    if(lines>shown) {
        char count[24];snprintf(count,sizeof(count),"%u",lines-shown);CabbirdStringViewV1 args[]={sv(count)};
        tr(c,"banner.more","{0} more upgrades in the reminder list",args,1,more,sizeof(more));
    }
    float width=vw<592?vw-32:560,height=20+30+(heading[0]?26:0)+shown*28+(more[0]?24:0)+24;
    float x=(vw-width)*0.5f,y=vh-height>100?84:16;
    uint32_t accent=demo?CABBIRD_RGBA_V1(92,206,255,255):CABBIRD_RGBA_V1(255,215,82,255);
    ui->overlay_rect_filled(ui->user,x,y,width,height,CABBIRD_RGBA_V1(18,24,36,248),12);
    ui->overlay_rect_filled(ui->user,x,y,5,height,accent,2);
    x+=20;y+=12;float text_width=width-40;
    banner_line(c,title,x,&y,text_width,24,accent);
    if(heading[0])banner_line(c,heading,x,&y,text_width,20,CABBIRD_RGBA_V1(255,255,255,255));
    const char *next=details;
    for(unsigned i=0;i<shown;i++) {
        const char *end=strchr(next,'\n');size_t n=end?(size_t)(end-next):strlen(next);char line[600];
        if(n>=sizeof(line))n=sizeof(line)-1;
        memcpy(line,next,n);line[n]=0;
        banner_line(c,line,x,&y,text_width,22,CABBIRD_RGBA_V1(107,244,158,255));next=end?end+1:next+n;
    }
    if(more[0])banner_line(c,more,x,&y,text_width,18,CABBIRD_RGBA_V1(218,228,240,255));
    banner_line(c,hint,x,&y,text_width,18,CABBIRD_RGBA_V1(218,228,240,255));
}
static const PtPet *choose_pet(Context *c,const Model *m,const PtPet *target) {
    const CabbirdUiServiceV1 *ui=c->ui;char filter[192],b[1600];int same_species;
    uint64_t target_guid=target?target->guid:0;
    AcquireSRWLockShared(&c->lock);copy(filter,sizeof(filter),c->filter);same_species=c->same_species;ReleaseSRWLockShared(&c->lock);
    label(c,"settings.filter","Search name or ID");
    if(ui->struct_size>=offsetof(CabbirdUiServiceV1,set_next_item_width)+sizeof(ui->set_next_item_width)&&ui->set_next_item_width)
        ui->set_next_item_width(ui->user,-1);
    int changed=ui->input_text(ui->user,sv("##pet-filter"),filter,sizeof(filter),0);
    if(target) {
        tr(c,"pets.same","Only current species",NULL,0,b,sizeof(b));
        if(ui->checkbox(ui->user,sv(b),&same_species))changed=1;
    }
    if((filter[0]||same_species)&&action(c,"pets.clear","Clear search / filters",0,1)){filter[0]=0;same_species=0;changed=1;}
    if(changed) {
        AcquireSRWLockExclusive(&c->lock);copy(c->filter,sizeof(c->filter),filter);c->same_species=same_species;++c->settings_revision;ReleaseSRWLockExclusive(&c->lock);
        c->page=0;queue_save(c);
    }
    /* A missing target must never leave the picker trapped in its old species. */
    int species_only=same_species&&target?target->config:0;
    size_t matched=0;
    for(size_t i=0;i<m->count;i++)if(pet_matches_filter(&m->pets[i],filter,species_only))++matched;
    char count[24],found[24];snprintf(count,sizeof(count),"%llu",(unsigned long long)m->count);snprintf(found,sizeof(found),"%llu",(unsigned long long)matched);
    CabbirdStringViewV1 args[]={sv(count),sv(found)};tr(c,"pets.count","Owned: {0} | matches: {1}",args,2,b,sizeof(b));wrapped(c,b);
    if(!matched) {
        if(m->count)label(c,"pets.empty","No matching pets; clear the search to see all");
        else label(c,"pets.inventory.empty","No owned pets");
        return NULL;
    }
    size_t pages=(matched+PAGE_SIZE-1)/PAGE_SIZE;if(c->page>=(int)pages)c->page=(int)pages-1;
    pager(c,&c->page,matched,"inventory");
    size_t skipped=0,listed=0;
    for(size_t i=0;i<m->count&&listed<PAGE_SIZE;i++) {
        const PtPet *p=&m->pets[i];if(!pet_matches_filter(p,filter,species_only))continue;
        if(skipped++<(size_t)c->page*PAGE_SIZE)continue;
        char title[256],preview[1024]={0},selection[128];pet_title(c,p,title,sizeof(title));
        if(p->readable)for(unsigned j=0;j<6;j++) {
            size_t n=strlen(preview);snprintf(preview+n,sizeof(preview)-n,"%s%s %u",j==3?"\n":j?" | ":"",m->attrs[j].name,p->stats[j].level);
        } else tr(c,"error.attributes","Potential data is incomplete",NULL,0,preview,sizeof(preview));
        if(p->guid==target_guid)tr(c,"pet.selected","Current training pet",NULL,0,selection,sizeof(selection));
        else tr(c,"pet.select","Train this pet",NULL,0,selection,sizeof(selection));
        snprintf(b,sizeof(b),"%s | %s\n%s###pet-%llu",selection,title,preview,(unsigned long long)p->guid);
        if(selected_button(c,b,-1,p->guid==target_guid,1)) {
            if(p->guid!=target_guid) {
                AcquireSRWLockExclusive(&c->lock);c->target=p->guid;++c->settings_revision;ReleaseSRWLockExclusive(&c->lock);
                queue_save(c);InterlockedExchange(&c->refresh,1);
            }
            c->choosing=0;c->show_identity=0;return p;
        }
        ++listed;
    }
    return NULL;
}
static void stats_table(Context *c,const Model *m,const PtPet *target,unsigned *focus_attr) {
    const CabbirdUiServiceV1 *ui=c->ui;
    if(!ui->begin_table(ui->user,sv("baseline-stats"),c->show_identity?4:3,CABBIRD_UI_TABLE_V1_SIZING_STRETCH_PROP,0,0))return;
    ui->table_next_row(ui->user);ui->table_next_column(ui->user);label(c,"stat.attribute","Attribute");
    ui->table_next_column(ui->user);label(c,"stat.current","Current potential");
    if(c->show_identity){ui->table_next_column(ui->user);label(c,"stat.value","Potential value");}
    ui->table_next_column(ui->user);label(c,"stat.best","Best usable partner");
    for(unsigned i=0;i<6;i++) {
        char n[160];ui->table_next_row(ui->user);ui->table_next_column(ui->user);
        snprintf(n,sizeof(n),"%s###focus-%u",m->attrs[i].name,target->stats[i].id);
        if(selected_button(c,n,-1,*focus_attr==target->stats[i].id,1))
            *focus_attr=*focus_attr==target->stats[i].id?0:target->stats[i].id;
        ui->table_next_column(ui->user);snprintf(n,sizeof(n),"%u",target->stats[i].level);ui->text(ui->user,sv(n));
        if(c->show_identity){ui->table_next_column(ui->user);snprintf(n,sizeof(n),"%d",target->stats[i].value);ui->text(ui->user,sv(n));}
        ui->table_next_column(ui->user);
        if(c->best_levels[i]>target->stats[i].level) {
            char best[24],gain[24];snprintf(best,sizeof(best),"%u",c->best_levels[i]);snprintf(gain,sizeof(gain),"%u",c->best_levels[i]-target->stats[i].level);
            CabbirdStringViewV1 args[]={sv(best),sv(gain)};tr(c,"stat.best.gain","{0} (+{1})",args,2,n,sizeof(n));ui->text(ui->user,sv(n));
        } else label(c,"stat.no.gain","--");
    }
    ui->end_table(ui->user);
}
static void overview(Context *c,const Model *m,const PtPet *target) {
    const CabbirdUiServiceV1 *ui=c->ui;char b[2048],title[256];pet_title(c,target,title,sizeof(title));
    CabbirdStringViewV1 args[]={sv(title)};tr(c,"target.title","Training: {0}",args,1,b,sizeof(b));wrapped(c,b);
    if(c->show_identity)pet_identity(c,target);
    if(!target->readable){label(c,"error.attributes","Potential data is incomplete");return;}
    unsigned focus_attr;
    AcquireSRWLockShared(&c->lock);focus_attr=c->focus_attr;ReleaseSRWLockShared(&c->lock);
    /* Unknown IDs from another game version fall back to all attributes. */
    int valid_focus=focus_attr==0;
    for(unsigned i=0;i<6;i++)if(target->stats[i].id==focus_attr)valid_focus=1;
    if(!valid_focus)focus_attr=0;
    unsigned before=focus_attr;
    prepare_candidates(c,m,target,focus_attr);
    label(c,"candidates.filter.hint","Click an attribute to filter partners; click it again to show all");
    stats_table(c,m,target,&focus_attr);
    if(focus_attr&&action(c,"candidates.all","All attributes",0,1))focus_attr=0;
    if(before!=focus_attr) {
        AcquireSRWLockExclusive(&c->lock);c->focus_attr=focus_attr;++c->settings_revision;ReleaseSRWLockExclusive(&c->lock);
        queue_save(c);prepare_candidates(c,m,target,focus_attr);
    }
    ui->separator(ui->user);
    char same[24],usable[24],protected[24],unknown[24];
    snprintf(same,sizeof(same),"%llu",(unsigned long long)c->same_count);snprintf(usable,sizeof(usable),"%llu",(unsigned long long)c->usable_count);
    snprintf(protected,sizeof(protected),"%llu",(unsigned long long)c->protected_count);snprintf(unknown,sizeof(unknown),"%llu",(unsigned long long)c->unknown_count);
    CabbirdStringViewV1 summary[]={sv(same),sv(usable),sv(protected),sv(unknown)};
    tr(c,"candidates.summary","Same species {0} | usable {1} | protected {2} | awaiting data {3}",summary,4,b,sizeof(b));wrapped(c,b);
    if(c->protected_count||c->unknown_count)label(c,"candidates.excluded","Locked, non-releasable and trial pets are protected; incomplete data waits for the next refresh");
    char count[24];snprintf(count,sizeof(count),"%llu",(unsigned long long)c->candidate_count);
    if(focus_attr) {
        const char *name="";for(unsigned i=0;i<6;i++)if(target->stats[i].id==focus_attr)name=m->attrs[i].name;
        CabbirdStringViewV1 ca[]={sv(name),sv(count)};
        tr(c,"candidates.focus","{0}: {1} partners | highest gain first",ca,2,b,sizeof(b));wrapped(c,b);
        label(c,"candidates.filter.notice","This filter affects the list only; reminders still cover every attribute");
    } else {
        CabbirdStringViewV1 ca[]={sv(count)};tr(c,"candidates.title","Usable partners: {0} | most improved attributes first",ca,1,b,sizeof(b));wrapped(c,b);
    }
    if(!c->candidate_count) {
        if(focus_attr)label(c,"candidates.focus.empty","No partner improves this attribute; use All attributes to see other upgrades");
        else if(!c->same_count)label(c,"candidates.species.empty","No other pet of this species yet; new matching pets are compared automatically");
        else label(c,"candidates.empty","No usable partner yet; new matching pets are compared automatically");
        return;
    }
    pager(c,&c->candidate_page,c->candidate_count,"partners");
    size_t pages=(c->candidate_count+PAGE_SIZE-1)/PAGE_SIZE;if(c->candidate_page>=(int)pages)c->candidate_page=(int)pages-1;
    size_t first=(size_t)c->candidate_page*PAGE_SIZE,end=first+PAGE_SIZE;if(end>c->candidate_count)end=c->candidate_count;
    /* Inventory name search must never hide usable partners of a renamed training pet. */
    for(size_t i=first;i<end;i++) {
        const Candidate *entry=&c->candidates[i];const PtPet *p=&m->pets[entry->index];
        char rank[24],dimensions[24],delta[1800];snprintf(rank,sizeof(rank),"%llu",(unsigned long long)(i+1));snprintf(dimensions,sizeof(dimensions),"%u",entry->dimensions);
        pet_title(c,p,title,sizeof(title));CabbirdStringViewV1 row[]={sv(rank),sv(title),sv(dimensions)};
        if(i==0)label(c,"candidates.recommended","First to review");
        tr(c,"candidates.pet","#{0} {1} | improves {2} attributes",row,3,b,sizeof(b));wrapped(c,b);
        if(c->show_identity)pet_identity(c,p);
        changes(c,m,target,p,delta,sizeof(delta));wrapped(c,delta);ui->separator(ui->user);
    }
}
static void CABBIRD_CALL draw(void *raw,const CabbirdUiServiceV1 *ui) {
    Context *c=raw;if(!c->started)return;
    draw_alert(c);draw_banner(c);
    int32_t visible=0;if(!OK(c->windows->begin(c->windows->user,c->window,0,&visible)))return;
    if(visible) {
        if(TryAcquireSRWLockShared(&c->lock)){if(c->model.revision!=c->render.revision)c->render=c->model;ReleaseSRWLockShared(&c->lock);}
        Model *m=&c->render;uint64_t target_guid,unread;int reminders,sound,demo;char b[256];
        AcquireSRWLockShared(&c->lock);target_guid=c->target;reminders=c->reminders;sound=c->sound;unread=c->inbox.total;demo=c->inbox.demo;ReleaseSRWLockShared(&c->lock);
        const PtPet *target=NULL;
        for(size_t i=0;i<m->count;i++)if(m->pets[i].guid==target_guid){target=&m->pets[i];break;}
        if(m->state==READY&&!target)c->choosing=1;
        if(action(c,"nav.overview","Training overview",!c->choosing,target!=NULL))c->choosing=0;
        ui->same_line(ui->user,0,-1);
        if(action(c,"nav.pets","Choose pet",c->choosing,1))c->choosing=1;
        ui->same_line(ui->user,0,-1);
        if(action(c,"action.refresh","Refresh pets",0,1))InterlockedExchange(&c->refresh,1);
        if(!c->choosing&&target) {
            ui->same_line(ui->user,0,-1);
            if(action(c,"target.details","Pet details",c->show_identity,1))c->show_identity=!c->show_identity;
        }
        tr(c,"settings.reminders","Notify better partners",NULL,0,b,sizeof(b));
        if(ui->checkbox(ui->user,sv(b),&reminders)){AcquireSRWLockExclusive(&c->lock);c->reminders=reminders;++c->settings_revision;ReleaseSRWLockExclusive(&c->lock);queue_save(c);}
        ui->same_line(ui->user,0,-1);tr(c,"settings.sound","Sound",NULL,0,b,sizeof(b));
        if(ui->checkbox(ui->user,sv(b),&sound)){AcquireSRWLockExclusive(&c->lock);c->sound=sound;++c->settings_revision;ReleaseSRWLockExclusive(&c->lock);queue_save(c);}
        ui->same_line(ui->user,0,-1);
        if(demo) {
            if(action(c,"notice.test.close","Close test",0,1))InterlockedOr(&c->alert_command,ALERT_TEST_CLOSE);
        } else if(action(c,"notice.test","Test reminder",0,1))InterlockedOr(&c->alert_command,ALERT_TEST);
        if(unread) {
            char count[24];snprintf(count,sizeof(count),"%llu",(unsigned long long)unread);CabbirdStringViewV1 args[]={sv(count)};
            tr(c,"inbox.open","Review new partners ({0})",args,1,b,sizeof(b));
            if(selected_button(c,b,0,1,1))c->windows->set_open(c->windows->user,c->alert_window,1);
            ui->same_line(ui->user,0,-1);
            if(action(c,"inbox.ack","All reviewed",0,1))InterlockedOr(&c->alert_command,ALERT_ACK);
        }
        ui->separator(ui->user);
        if(m->state!=READY) {
            if(m->state==BIND_ERROR)label(c,"error.binding","Pet data binding failed: see diagnostics");
            else if(m->state==NO_WORLD)label(c,"error.world","Enter the game, then refresh");
            else if(m->state==INCOMPLETE)label(c,"error.incomplete","Pet data changed during read: refresh again");
            else if(m->state==CAPACITY_ERROR)label(c,"error.capacity","Inventory tracking limit reached: reload this plugin");
            else label(c,"pets.loading","Reading owned pets...");
            c->windows->end(c->windows->user,c->window);return;
        }
        if(c->choosing) {
            if(target_guid&&!target)label(c,"target.missing","Selected pet is no longer owned; choose another");
            const PtPet *chosen=choose_pet(c,m,target);if(chosen)target=chosen;
        }
        if(!c->choosing&&target)overview(c,m,target);
    }
    c->windows->end(c->windows->user,c->window);
}
static const void *query(const CabbirdHostApiV1 *h,const char *id,size_t size) {
    const void *p=NULL;if(!OK(h->query_service(h->host_context,sv(id),1,&p))||!p)return NULL;
    const uint32_t *prefix=p;return prefix[0]>=size&&prefix[1]>=1?p:NULL;
}
static CabbirdStatusV1 CABBIRD_CALL load(const CabbirdHostApiV1 *h,void **out) {
    if(!h||h->struct_size<sizeof(*h)||h->api_major!=1||!h->query_service||!out)return status(1,"invalid host API");
    *out=NULL;Context *c=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(Context));if(!c)return status(5,"allocation failed");
    InitializeSRWLock(&c->lock);c->reminders=1;c->sound=1;
    c->core=query(h,CABBIRD_CORE_SERVICE_V1_ID,sizeof(*c->core));c->ui=query(h,CABBIRD_UI_SERVICE_V1_ID,offsetof(CabbirdUiServiceV1,same_line)+sizeof(c->ui->same_line));
    c->windows=query(h,CABBIRD_WINDOW_SERVICE_V1_ID,sizeof(*c->windows));c->runtime=query(h,CABBIRD_IL2CPP_SERVICE_V1_ID,sizeof(*c->runtime));
    c->locale=query(h,CABBIRD_LOCALIZATION_SERVICE_V1_ID,sizeof(*c->locale));c->config=query(h,CABBIRD_CONFIG_SERVICE_V1_ID,sizeof(*c->config));
    c->json=query(h,CABBIRD_JSON_SERVICE_V1_ID,sizeof(*c->json));c->scheduler=query(h,CABBIRD_SCHEDULER_SERVICE_V1_ID,sizeof(*c->scheduler));
    c->notifications=query(h,CABBIRD_NOTIFICATIONS_SERVICE_V1_ID,sizeof(*c->notifications));
    if(!c->core||!c->core->log||!c->ui||!c->ui->button||!c->ui->checkbox||!c->ui->text||!c->ui->separator||
       !c->ui->begin_table||!c->ui->table_next_row||!c->ui->table_next_column||!c->ui->end_table||
       !c->ui->input_text||!c->ui->button_enabled||!c->ui->same_line||!c->windows||!c->windows->register_window||
       !c->windows->release_window||!c->windows->set_open||!c->windows->begin||!c->windows->end||!c->runtime||!c->runtime->with_runtime||!c->runtime->release_handles||
       !c->locale||!c->locale->translate||!c->config||!c->config->register_schema||!c->config->read||!c->config->write_atomic||
       !c->json||!c->json->parse||!c->json->object_find||!c->json->boolean_value||!c->json->string_value||!c->json->release||
       !c->scheduler||!c->scheduler->schedule||!c->notifications||!c->notifications->post||!c->notifications->dismiss) {
        HeapFree(GetProcessHeap(),0,c);return status(2,"required public services unavailable");
    }
    CabbirdGenerationHandleV1 registration={0};CabbirdStatusV1 s=c->config->register_schema(c->config->user,sv(SETTINGS),1,bytes(schema),&registration);
    if(!OK(s)){HeapFree(GetProcessHeap(),0,c);return s;}
    if(!load_settings(c))c->core->log(c->core->user,2,sv("PetTrainingAssistant saved settings invalid; defaults retained"));
    *out=c;return status(0,NULL);
}
static CabbirdStatusV1 CABBIRD_CALL start(void *raw) {
    Context *c=raw;char title[128];tr(c,"window.title","Pet Training Assistant",NULL,0,title,sizeof(title));
    /* A new layout ID skips the old 680x720 saved size; later resizes still persist. */
    CabbirdWindowSpecV1 spec={0};spec.struct_size=sizeof(spec);spec.id=sv("pet-training-assistant-compact");spec.title=sv(title);
    spec.initial_width=440;spec.initial_height=460;spec.minimum_width=360;spec.minimum_height=280;spec.maximum_width=8192;spec.maximum_height=8192;spec.default_open=1;
    CabbirdStatusV1 s=c->windows->register_window(c->windows->user,&spec,&c->window);if(!OK(s))return s;
    tr(c,"inbox.title","New training partners",NULL,0,title,sizeof(title));spec.id=sv("pet-training-alerts");spec.title=sv(title);
    spec.initial_width=400;spec.initial_height=300;spec.default_open=0;
    s=c->windows->register_window(c->windows->user,&spec,&c->alert_window);
    if(!OK(s)){c->windows->release_window(c->windows->user,c->window);c->window=(CabbirdGenerationHandleV1){0};return s;}
    c->started=1;return s;
}
static CabbirdStatusV1 CABBIRD_CALL stop(void *raw,uint32_t deadline) {
    (void)deadline;Context *c=raw;c->started=0;
    Root handles[3];size_t n=0;if(c->enumerator)handles[n++]=c->enumerator;if(c->dictionary)handles[n++]=c->dictionary;if(c->store)handles[n++]=c->store;
    if(n){CabbirdStatusV1 s=c->runtime->release_handles(c->runtime->user,handles,n);if(!OK(s))return s;}
    c->enumerator=NULL;c->dictionary=NULL;c->store=NULL;
    if(!save_settings(c))return status(5,"pending settings write failed");
    if(c->notice.id){c->notifications->dismiss(c->notifications->user,c->notice);c->notice.id=0;}
    if(c->alert_window.id){CabbirdStatusV1 s=c->windows->release_window(c->windows->user,c->alert_window);if(!OK(s)&&s.code!=CABBIRD_STATUS_V1_NOT_FOUND)return s;c->alert_window.id=0;}
    if(c->window.id){CabbirdStatusV1 s=c->windows->release_window(c->windows->user,c->window);if(!OK(s)&&s.code!=CABBIRD_STATUS_V1_NOT_FOUND)return s;c->window.id=0;}
    return status(0,NULL);
}
static void CABBIRD_CALL unload(void *raw) { if(raw)HeapFree(GetProcessHeap(),0,raw); }
CABBIRD_SDK_EXPORT CabbirdStatusV1 CABBIRD_CALL CabbirdPluginEntryV1(CabbirdPluginDescriptorV1 *d) {
    if(!d||d->struct_size<sizeof(*d)||d->api_major!=1)return status(1,"invalid descriptor");
    d->api_minor=0;d->id=sv("local.pet-training-assistant");d->name=sv("Pet Training Assistant");d->author=sv("Local");d->version=sv("0.3.0+local.usability.1");
    d->on_load=load;d->on_start=start;d->on_stop=stop;d->on_unload=unload;d->on_update=update;d->on_draw=draw;return status(0,NULL);
}
