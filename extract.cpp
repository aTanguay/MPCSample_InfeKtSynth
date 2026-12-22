// SPDX-License-Identifier: AGPL-3.0-only
#include "patch/factory_bank.h"
#include "plugin/param_meta.h"
#include <cstdio>
int main(){
 infekt::FactoryBank bank;
 if(!bank.loadEmbedded())return 1;
 for(int b=0;b<2;b++)for(auto &p:bank.bank(b).slots){
  for(auto x:p.bytes)printf("%d ",x);
  for(auto x:p.shim)printf("%d ",x);
  for(auto x:p.routes)printf("%d ",x);
  printf("%d\n",p.wGlide);
 }
 for(auto &m:infekt::kPatchMeta){
  printf("%d",m.uiMax);
  for(int i=0;i<m.enumCount;i++)printf("|%s",m.enumNames[i]);
  puts("");
 }
}
