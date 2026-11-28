#include "simcore.h"
#include <limits.h>
#include <stdlib.h>
#include <string.h>

#define SAVE_MAGIC UINT32_C(0x524f4353)
#define SAVE_VERSION UINT32_C(2)
#define SAVE_BASE_SIZE 36u
#define SITE_RECORD_SIZE (16u + (8u * SIMCORE_RES_COUNT))

typedef struct {
    uint32_t id;
    uint32_t type_id;
    int32_t x;
    int32_t y;
    int64_t lots[SIMCORE_RES_COUNT];
} simcore_site_t;

struct simcore_world {
    int initialized;
    uint64_t seed;
    uint64_t rng_counter;
    int64_t tick;
    uint32_t site_count;
    simcore_site_t sites[SIMCORE_MAX_SITES];
};

static void write_u32_le(uint8_t *p,uint32_t v){p[0]=(uint8_t)v;p[1]=(uint8_t)(v>>8);p[2]=(uint8_t)(v>>16);p[3]=(uint8_t)(v>>24);}
static uint32_t read_u32_le(const uint8_t*p){return(uint32_t)p[0]|((uint32_t)p[1]<<8)|((uint32_t)p[2]<<16)|((uint32_t)p[3]<<24);}
static void write_u64_le(uint8_t*p,uint64_t v){for(unsigned i=0;i<8;i++)p[i]=(uint8_t)(v>>(i*8));}
static uint64_t read_u64_le(const uint8_t*p){uint64_t v=0;for(unsigned i=0;i<8;i++)v|=(uint64_t)p[i]<<(i*8);return v;}
static void write_i64_le(uint8_t*p,int64_t v){write_u64_le(p,(uint64_t)v);}
static int64_t read_i64_le(const uint8_t*p){uint64_t b=read_u64_le(p);if(b<=(uint64_t)INT64_MAX)return(int64_t)b;return -1-(int64_t)(UINT64_MAX-b);}
static void write_i32_le(uint8_t*p,int32_t v){write_u32_le(p,(uint32_t)v);}
static int32_t read_i32_le(const uint8_t*p){uint32_t b=read_u32_le(p);if(b<=(uint32_t)INT32_MAX)return(int32_t)b;return -1-(int32_t)(UINT32_MAX-b);}

static simcore_result_t require_world(const simcore_world_t*w){if(!w)return SIMCORE_ERR_INVALID_ARG;if(!w->initialized)return SIMCORE_ERR_NOT_INITIALIZED;return SIMCORE_OK;}
static simcore_site_t* find_site(simcore_world_t*w,uint32_t id){for(uint32_t i=0;i<w->site_count;i++)if(w->sites[i].id==id)return &w->sites[i];return NULL;}
static const simcore_site_t* find_site_const(const simcore_world_t*w,uint32_t id){for(uint32_t i=0;i<w->site_count;i++)if(w->sites[i].id==id)return &w->sites[i];return NULL;}
static int valid_resource(int64_t id){return id>=0&&id<SIMCORE_RES_COUNT;}
static size_t serialized_size(uint32_t count){return (size_t)SAVE_BASE_SIZE+(size_t)count*(size_t)SITE_RECORD_SIZE;}

static size_t serialize_world(const simcore_world_t*w,uint8_t*out){
 size_t p=0;write_u32_le(out+p,SAVE_MAGIC);p+=4;write_u32_le(out+p,SAVE_VERSION);p+=4;
 write_u64_le(out+p,w->seed);p+=8;write_i64_le(out+p,w->tick);p+=8;write_u64_le(out+p,w->rng_counter);p+=8;
 write_u32_le(out+p,w->site_count);p+=4;
 for(uint32_t i=0;i<w->site_count;i++){
  const simcore_site_t*s=&w->sites[i];write_u32_le(out+p,s->id);p+=4;write_u32_le(out+p,s->type_id);p+=4;
  write_i32_le(out+p,s->x);p+=4;write_i32_le(out+p,s->y);p+=4;
  for(int r=0;r<SIMCORE_RES_COUNT;r++){write_i64_le(out+p,s->lots[r]);p+=8;}
 }
 return p;
}
static void world_compute_hash(const simcore_world_t*w,uint8_t out[32]){
 uint8_t bytes[SAVE_BASE_SIZE+SIMCORE_MAX_SITES*SITE_RECORD_SIZE];size_t n=serialize_world(w,bytes);simcore_sha256(bytes,n,out);
}
static simcore_result_t create_site(simcore_world_t*w,uint32_t id,uint32_t type,int32_t x,int32_t y){
 if(id==0||type>=SIMCORE_SITE_TYPE_COUNT)return SIMCORE_ERR_INVALID_ARG;
 if(find_site(w,id))return SIMCORE_ERR_SITE_EXISTS;
 if(w->site_count>=SIMCORE_MAX_SITES)return SIMCORE_ERR_SITE_LIMIT;
 uint32_t pos=0;while(pos<w->site_count&&w->sites[pos].id<id)pos++;
 if(pos<w->site_count)memmove(&w->sites[pos+1],&w->sites[pos],(size_t)(w->site_count-pos)*sizeof(simcore_site_t));
 simcore_site_t*s=&w->sites[pos];memset(s,0,sizeof(*s));s->id=id;s->type_id=type;s->x=x;s->y=y;w->site_count++;return SIMCORE_OK;
}
static simcore_result_t add_lot(simcore_world_t*w,uint32_t site_id,int64_t resource,int64_t amount){
 if(!valid_resource(resource)||amount<=0)return SIMCORE_ERR_INVALID_ARG;
 simcore_site_t*s=find_site(w,site_id);if(!s)return SIMCORE_ERR_SITE_NOT_FOUND;
 int r=(int)resource;if(s->lots[r]>INT64_MAX-amount)return SIMCORE_ERR_OVERFLOW;s->lots[r]+=amount;return SIMCORE_OK;
}
static simcore_result_t consume_lot(simcore_world_t*w,uint32_t site_id,int64_t resource,int64_t amount){
 if(!valid_resource(resource)||amount<=0)return SIMCORE_ERR_INVALID_ARG;
 simcore_site_t*s=find_site(w,site_id);if(!s)return SIMCORE_ERR_SITE_NOT_FOUND;
 int r=(int)resource;if(s->lots[r]<amount)return SIMCORE_ERR_INSUFFICIENT_RESOURCE;s->lots[r]-=amount;return SIMCORE_OK;
}
static simcore_result_t transfer_lot(simcore_world_t*w,uint32_t from_id,uint32_t to_id,int64_t resource,int64_t amount){
 if(!valid_resource(resource)||amount<=0||from_id==to_id)return SIMCORE_ERR_INVALID_ARG;
 simcore_site_t*from=find_site(w,from_id);simcore_site_t*to=find_site(w,to_id);
 if(!from||!to)return SIMCORE_ERR_SITE_NOT_FOUND;
 int r=(int)resource;if(from->lots[r]<amount)return SIMCORE_ERR_INSUFFICIENT_RESOURCE;
 if(to->lots[r]>INT64_MAX-amount)return SIMCORE_ERR_OVERFLOW;
 from->lots[r]-=amount;to->lots[r]+=amount;return SIMCORE_OK;
}

simcore_result_t simcore_create(simcore_world_t**out){if(!out)return SIMCORE_ERR_INVALID_ARG;*out=NULL;simcore_world_t*w=(simcore_world_t*)calloc(1,sizeof(*w));if(!w)return SIMCORE_ERR_OUT_OF_MEMORY;*out=w;return SIMCORE_OK;}
simcore_result_t simcore_destroy(simcore_world_t*w){free(w);return SIMCORE_OK;}
simcore_result_t simcore_init(simcore_world_t*w,const simcore_config_t*c){if(!w||!c)return SIMCORE_ERR_INVALID_ARG;if(w->initialized)return SIMCORE_ERR_ALREADY_INITIALIZED;if(c->tick_length<=0)return SIMCORE_ERR_INVALID_ARG;w->seed=c->seed;w->rng_counter=0;w->tick=0;w->site_count=0;memset(w->sites,0,sizeof(w->sites));w->initialized=1;return SIMCORE_OK;}

simcore_result_t simcore_dispatch(simcore_world_t*w,const simcore_command_t_payload*c){
 if(!w||!c)return SIMCORE_ERR_INVALID_ARG;
 if(c->cmd==SIMCORE_CMD_INIT_WORLD){if(w->initialized)return SIMCORE_ERR_ALREADY_INITIALIZED;w->seed=(uint64_t)c->arg1;w->rng_counter=0;w->tick=0;w->site_count=0;memset(w->sites,0,sizeof(w->sites));w->initialized=1;return SIMCORE_OK;}
 simcore_result_t ready=require_world(w);if(ready!=SIMCORE_OK)return ready;
 switch(c->cmd){
 case SIMCORE_CMD_CREATE_SITE:
  if(c->arg1<=0||c->arg1>UINT32_MAX||c->arg2<0||c->arg2>=SIMCORE_SITE_TYPE_COUNT||c->arg3<INT32_MIN||c->arg3>INT32_MAX||c->arg4<INT32_MIN||c->arg4>INT32_MAX)return SIMCORE_ERR_INVALID_ARG;
  return create_site(w,(uint32_t)c->arg1,(uint32_t)c->arg2,(int32_t)c->arg3,(int32_t)c->arg4);
 case SIMCORE_CMD_ADD_LOT:
  if(c->arg1<=0||c->arg1>UINT32_MAX)return SIMCORE_ERR_INVALID_ARG;
  return add_lot(w,(uint32_t)c->arg1,c->arg2,c->arg3);
 case SIMCORE_CMD_CONSUME_LOT:
  if(c->arg1<=0||c->arg1>UINT32_MAX)return SIMCORE_ERR_INVALID_ARG;
  return consume_lot(w,(uint32_t)c->arg1,c->arg2,c->arg3);
 case SIMCORE_CMD_TRANSFER_LOT:
  if(c->arg1<=0||c->arg1>UINT32_MAX||c->arg2<=0||c->arg2>UINT32_MAX)return SIMCORE_ERR_INVALID_ARG;
  return transfer_lot(w,(uint32_t)c->arg1,(uint32_t)c->arg2,c->arg3,c->arg4);
 case SIMCORE_CMD_TICK:{
  if(c->arg1<1||c->arg1>INT32_MAX)return SIMCORE_ERR_INVALID_ARG;int64_t n=c->arg1;
  if(w->tick>INT64_MAX-n||w->rng_counter>UINT64_MAX-(uint64_t)n)return SIMCORE_ERR_OVERFLOW;
  w->tick+=n;w->rng_counter+=(uint64_t)n;return SIMCORE_OK;
 }
 case SIMCORE_CMD_SET_SEED:w->seed=(uint64_t)c->arg1;w->rng_counter=0;return SIMCORE_OK;
 default:return SIMCORE_ERR_INVALID_ARG;
 }
}
simcore_result_t simcore_tick(simcore_world_t*w,int32_t n){simcore_command_t_payload c={SIMCORE_CMD_TICK,n,0,0,0};return simcore_dispatch(w,&c);}
simcore_result_t simcore_get_tick(const simcore_world_t*w,int64_t*out){if(!out)return SIMCORE_ERR_INVALID_ARG;simcore_result_t r=require_world(w);if(r!=SIMCORE_OK)return r;*out=w->tick;return SIMCORE_OK;}
simcore_result_t simcore_get_site_resource(const simcore_world_t*w,uint32_t id,simcore_resource_t res,int64_t*out){if(!out||(int)res<0||(int)res>=SIMCORE_RES_COUNT)return SIMCORE_ERR_INVALID_ARG;simcore_result_t r=require_world(w);if(r!=SIMCORE_OK)return r;const simcore_site_t*s=find_site_const(w,id);if(!s)return SIMCORE_ERR_SITE_NOT_FOUND;*out=s->lots[(int)res];return SIMCORE_OK;}
simcore_result_t simcore_get_resource(const simcore_world_t*w,simcore_resource_t res,int64_t*out){if(!out||(int)res<0||(int)res>=SIMCORE_RES_COUNT)return SIMCORE_ERR_INVALID_ARG;simcore_result_t r=require_world(w);if(r!=SIMCORE_OK)return r;int64_t total=0;for(uint32_t i=0;i<w->site_count;i++){int64_t n=w->sites[i].lots[(int)res];if(total>INT64_MAX-n)return SIMCORE_ERR_OVERFLOW;total+=n;}*out=total;return SIMCORE_OK;}
simcore_result_t simcore_get_site_info(const simcore_world_t*w,uint32_t id,uint32_t*out_type,int32_t*out_x,int32_t*out_y){if(!out_type||!out_x||!out_y)return SIMCORE_ERR_INVALID_ARG;simcore_result_t r=require_world(w);if(r!=SIMCORE_OK)return r;const simcore_site_t*s=find_site_const(w,id);if(!s)return SIMCORE_ERR_SITE_NOT_FOUND;*out_type=s->type_id;*out_x=s->x;*out_y=s->y;return SIMCORE_OK;}
simcore_result_t simcore_get_site_count(const simcore_world_t*w,uint32_t*out){if(!out)return SIMCORE_ERR_INVALID_ARG;simcore_result_t r=require_world(w);if(r!=SIMCORE_OK)return r;*out=w->site_count;return SIMCORE_OK;}
simcore_result_t simcore_get_hash(const simcore_world_t*w,uint8_t out[32]){if(!out)return SIMCORE_ERR_INVALID_ARG;simcore_result_t r=require_world(w);if(r!=SIMCORE_OK)return r;world_compute_hash(w,out);return SIMCORE_OK;}
simcore_result_t simcore_save_size(const simcore_world_t*w,size_t*out){if(!out)return SIMCORE_ERR_INVALID_ARG;simcore_result_t r=require_world(w);if(r!=SIMCORE_OK)return r;*out=serialized_size(w->site_count);return SIMCORE_OK;}
simcore_result_t simcore_save(const simcore_world_t*w,uint8_t*b,size_t n){if(!b)return SIMCORE_ERR_INVALID_ARG;simcore_result_t r=require_world(w);if(r!=SIMCORE_OK)return r;size_t needed=serialized_size(w->site_count);if(n<needed)return SIMCORE_ERR_INVALID_ARG;serialize_world(w,b);return SIMCORE_OK;}
simcore_result_t simcore_load(simcore_world_t*w,const uint8_t*b,size_t n){
 if(!w||!b)return SIMCORE_ERR_INVALID_ARG;if(n<SAVE_BASE_SIZE||read_u32_le(b)!=SAVE_MAGIC||read_u32_le(b+4)!=SAVE_VERSION)return SIMCORE_ERR_SAVE_CORRUPT;
 uint64_t seed=read_u64_le(b+8);int64_t tick=read_i64_le(b+16);uint64_t counter=read_u64_le(b+24);uint32_t count=read_u32_le(b+32);
 if(count>SIMCORE_MAX_SITES||n!=serialized_size(count)||tick<0)return SIMCORE_ERR_SAVE_CORRUPT;
 simcore_site_t sites[SIMCORE_MAX_SITES];memset(sites,0,sizeof(sites));size_t p=SAVE_BASE_SIZE;
 for(uint32_t i=0;i<count;i++){
  sites[i].id=read_u32_le(b+p);p+=4;sites[i].type_id=read_u32_le(b+p);p+=4;sites[i].x=read_i32_le(b+p);p+=4;sites[i].y=read_i32_le(b+p);p+=4;
  if(sites[i].id==0||sites[i].type_id>=SIMCORE_SITE_TYPE_COUNT||(i>0&&sites[i-1].id>=sites[i].id))return SIMCORE_ERR_SAVE_CORRUPT;
  for(int r=0;r<SIMCORE_RES_COUNT;r++){sites[i].lots[r]=read_i64_le(b+p);p+=8;if(sites[i].lots[r]<0)return SIMCORE_ERR_SAVE_CORRUPT;}
 }
 w->seed=seed;w->tick=tick;w->rng_counter=counter;w->site_count=count;memcpy(w->sites,sites,(size_t)count*sizeof(simcore_site_t));w->initialized=1;return SIMCORE_OK;
}
