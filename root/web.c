// SPDX-License-Identifier: AGPL-3.0-only
#include "core.h"
static Part part;
static float stereo[256];
#define API __attribute__((visibility("default")))
API void init(void){start(&part);}
API void param(int i,int x){change(&part,i,x);}
API void note(int cmd,int a,int b){message(&part,cmd,a,b);}
API float*process(void){
 audio(&part);
 memcpy(stereo,part.l,512);memcpy(stereo+128,part.r,512);return stereo;
}
