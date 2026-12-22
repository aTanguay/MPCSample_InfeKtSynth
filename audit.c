// SPDX-License-Identifier: AGPL-3.0-only
#include "core.h"
#include <stdio.h>
#include <assert.h>
static Part p;
int main(void){
 for(int k=-1;k<256;k++){
  memset(&p,0,sizeof(p));start(&p);
  if(k<0)p.s.shx_rt[11]=0;
  if(k>0)select_sound(&p,k);
  message(&p,144,60,100);
  double sum=0,max=0,tail=0;
  for(int b=0;b<700;b++){
   if(b==480)message(&p,128,60,0);
   sy_render(&p.s,p.l,p.r,NULL,NULL);
   if(k==0&&b<192){fwrite(p.l,4,128,stdout);fwrite(p.r,4,128,stdout);}
   for(int j=0;j<128;j++){
    double l=p.l[j],r=p.r[j];assert(isfinite(l)&&isfinite(r));
    sum+=l*l+r*r;if(b>=540)tail+=l*l+r*r;
    if(fabs(l)>max)max=fabs(l);if(fabs(r)>max)max=fabs(r);
   }
   if(b==191&&k<1)fprintf(stderr,"route %d %.9f\n",k+1,sum);
  }
  if(k>=0)fprintf(stderr,"%d %g %g %g %s\n",k,max,sum,tail,titles[k]);
 }
}
