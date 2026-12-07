#include <assert.h>
#include <string.h>
#include "../training_policy.h"
static void pet(PtPet *p, uint64_t id, int config, unsigned level) {
    memset(p, 0, sizeof(*p)); p->guid=id; p->config=config; p->readable=1;
    for (unsigned i=0;i<6;i++) { p->stats[i].id=100+i; p->stats[i].level=level; p->stats[i].value=(int)level*10; }
}
int main(void) {
    PtPet target={0}, donor={0}, batch[4]; PtWatch watch={0}; size_t alerts[4], n=0;
    pet(&target,1,500,2); pet(&donor,2,500,3);
    assert(pt_improvements(&target,&donor)==63);
    assert(pt_improvements(&target,&target)==0);
    donor.config=501; assert(pt_improvements(&target,&donor)==0); donor.config=500;
    donor.blocked=1; assert(pt_improvements(&target,&donor)==0); donor.blocked=0;
    donor.readable=0; assert(pt_improvements(&target,&donor)==0); donor.readable=1;
    donor.stats[5].level=2; assert(pt_improvements(&target,&donor)==31);
    batch[0]=target; batch[1]=donor;
    assert(pt_watch_step(&watch,batch,2,1,alerts,4,&n) && n==0); /* initial roster is baseline */
    pet(&batch[2],3,500,4);
    assert(pt_watch_step(&watch,batch,3,1,alerts,4,&n) && n==1 && batch[alerts[0]].guid==3);
    assert(pt_watch_step(&watch,batch,3,1,alerts,4,&n) && n==0); /* same ID never alerts twice */
    pet(&batch[3],4,500,5);batch[3].readable=0;
    assert(pt_watch_step(&watch,batch,4,1,alerts,4,&n) && n==0); /* defer unknown data */
    batch[3].readable=1;
    assert(pt_watch_step(&watch,batch,4,1,alerts,4,&n) && n==1 && batch[alerts[0]].guid==4);
    assert(pt_watch_step(&watch,batch,PT_MAX_PETS+1,1,alerts,4,&n)==0);
    return 0;
}
