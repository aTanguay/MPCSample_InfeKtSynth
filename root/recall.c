// SPDX-License-Identifier: AGPL-3.0-only
#define main upstream_checks
#include "mpc/tools/host_test.c"
#undef main
#include "bank.h"
#include <assert.h>
int main(void){
 AEffect *a=VSTPluginMain(host),*b=VSTPluginMain(host);
 assert(a&&b&&a->np==256&&a->npar==N);
 for(int p=0;p<256;p++){
  a->d(a,2,0,p,NULL,0);
  assert(a->d(a,3,0,0,NULL,0)==p);
  for(int i=0;i<N-3;i++)assert(lroundf(a->getP(a,i)*maxs[i])==factory[p][indices[i]]);
  a->setP(a,0,.35f);a->setP(a,15,.4f);
  void *s=NULL;int n=a->d(a,23,0,0,&s,0);assert(s&&n>10);
  assert(b->d(b,24,0,n,s,0)==1);
  for(int i=0;i<N;i++)assert(a->getP(a,i)==b->getP(b,i));
  assert(b->d(b,3,0,0,NULL,0)==p);
  run(b,2);
 }
 a->d(a,1,0,0,NULL,0);b->d(b,1,0,0,NULL,0);
 puts("Verified program select, all mapped values and edited state recall for 256 programs");
}
