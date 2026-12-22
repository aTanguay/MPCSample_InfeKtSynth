// SPDX-License-Identifier: AGPL-3.0-only
#include "synth.h"
#include "bank.h"
#include <string.h>
#include <math.h>
#ifndef HYB_SHIMMER
#error Shimmer required
#endif
typedef struct {
 sy_synth s;
 unsigned char data[280];
 float l[128],r[128];
 double tempo;
 int user;
} Part;
static void shimmer(Part*p){
 unsigned char sh[8];memcpy(sh,p->data+256,8);
 sh[6]=(sh[6]&1)|(((p->data[276]^5)&15)<<1);
 hyb_rv_shim(&p->s,sh);
 memcpy(p->s.shx_rt,p->data+264,12);
}
static void apply(Part*p){
 sy_synth*s=&p->s;
 sy_all_off(s);sy_load_patch(s,p->data);
 s->patch[7]=127;s->pv[7]=127;
 shimmer(p);sy_set_max_voices(s,p->data[278]);
}
static void select_sound(Part*p,int id){
 p->user=0;memcpy(p->data,factory[id],277);p->data[277]=id;apply(p);
}
static void start(Part*p){
 sy_synth*s=&p->s;
 sy_init(s,44100.f);
 s->opt=0;s->clip_in_render=0;s->channel=-1;
 s->uni_max=12;s->uni_mono=12;s->uni_auto=0;s->uni_steal=1;
 s->osc_clean=0;s->flt_sm=0;s->xclk_ul=1;
 hyb_rv_set_full(s,0);
 p->data[278]=8;p->data[279]=100;select_sound(p,0);
}
static void change(Part*p,int i,int v){
 if((unsigned)i>=N||v<mins[i]||v>maxs[i])return;
 int j=indices[i];
 if(j==277){select_sound(p,v);return;}
 if(p->data[j]==v)return;
 p->data[j]=v;
 if(j<256)sy_set_param(&p->s,j,v);
 else if(j<264)shimmer(p);
 else if(j==278)sy_set_max_voices(&p->s,v);
}
static void message(Part*p,int st,int a,int b){
 if(st<128||st>=240||a<0||a>127||b<0||b>127)return;
 if((st&240)==176){
  if(a==64)b=b>=64?127:0;
  // Keep page-A edits in sync, reserving bank select, part level and opaque bytes.
  if(a<120&&a!=1&&a!=64){
   int i=0;while(i<N&&indices[i]!=a)i++;
   if(i==N)return;
   if(b>maxs[i])b=maxs[i];
   p->data[a]=b;
  }
 }
 sy_midi(&p->s,st,a,b);
}
static float trim(float x){
 if(!isfinite(x))return 0;
 float m=fabsf(x);if(m<=.85f)return x;
 float d=m-.85f;return copysignf(.85f+.149f*(d/(.149f+d)),x);
}
static void audio(Part*p){
 if(p->tempo>=20&&p->tempo<=400){
  p->s.xclk_on=1;p->s.xclk_frames=0;
  p->s.xclk_per=p->s.xclk_arp=p->s.xclk_pw=44100*60/(24*p->tempo);
 }
 sy_render(&p->s,p->l,p->r,0,0);
 float g=p->data[279]*.01f;
 for(int i=0;i<128;i++){p->l[i]=trim(g*p->l[i]);p->r[i]=trim(g*p->r[i]);}
}
