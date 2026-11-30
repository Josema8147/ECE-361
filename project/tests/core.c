#include "store.h"
#include "aux.h"
#include <assert.h>
#include <stdio.h>
int main(void){record_t a={{0,21.2f,60},IDLE,0},b=a;b.reading.temp=21.4f;assert(record_compare(&a,&b)==0);b.reading.temp=21.5f;assert(record_compare(&a,&b)<0);store_t *s=store_create();assert(s);assert(!store_insert(s,a));assert(!store_insert(s,a));assert(store_find(s,21.3f,NULL,NULL)==2);assert(store_count(s)==2&&store_height(s)==1);store_destroy(s);aux_t *q=aux_create();phase_t p;assert(!aux_pop(q,&p));for(int i=0;i<20;i++)assert(!aux_push(q,(phase_t){i,IDLE,PITCH}));for(int i=19;i>=0;i--){assert(aux_pop(q,&p));assert(p.tick==i);}aux_destroy(q);assert(fsm_next(PITCH,YEAST_PITCHED)==ACTIVE);assert(fsm_event(PITCH,22.1f,2)==NONE);assert(fsm_leds(ACTIVE,19.6f,0)==2);puts("Core smoke checks passed (assertions; not full assignment suite)");}
