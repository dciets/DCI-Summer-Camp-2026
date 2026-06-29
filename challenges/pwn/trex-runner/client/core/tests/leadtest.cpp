#include "game_core.h"
#include <cstdio>
static bool solve(uint64_t seed,int target,int lead){
  core_init(seed);
  const int32_t DF=(100+44)*256;
  for(int t=0;t<200000;t++){
    const GameState*s=core_state(); int jump=0;
    if(s->onGround&&s->speed>0){ int32_t nf=0x7fffffff;
      for(int i=0;i<s->obstacleCount;i++){int32_t f=s->obstacles[i].x-DF; if(f>=0&&f<nf)nf=f;}
      if(nf!=0x7fffffff && nf/s->speed<=lead) jump=1; }
    core_step(jump);
    if(core_state()->score>=target)return true;
    if(core_state()->gameOver)return false;
  }
  return false;
}
int main(){
  int target=1000;
  for(int lead=10;lead<=16;lead++){
    int winCount=0,N=300;
    for(uint64_t s=1;s<=(uint64_t)N;s++) if(solve(s*2654435761u+12345u,target,lead))winCount++;
    printf("lead=%d  wins %d/%d random seeds\n",lead,winCount,N);
  }
}
