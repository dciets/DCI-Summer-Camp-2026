// Compute winning jumpTicks for a seed via the lead=10 strategy; print JSON array.
#include "game_core.h"
#include <cstdio>
#include <cstdlib>
#include <vector>
int main(int argc,char**argv){
  if(argc<3){fprintf(stderr,"usage: solve_seed <seed> <target>\n");return 2;}
  unsigned long long seed=strtoull(argv[1],0,10); int target=atoi(argv[2]);
  core_init(seed); const int32_t DF=(100+44)*256; std::vector<unsigned> js;
  for(int t=0;t<200000;t++){const GameState*s=core_state();int jump=0;
    if(s->onGround&&s->speed>0){int32_t nf=0x7fffffff;
      for(int i=0;i<s->obstacleCount;i++){int32_t f=s->obstacles[i].x-DF;if(f>=0&&f<nf)nf=f;}
      if(nf!=0x7fffffff&&nf/s->speed<=10)jump=1;}
    if(jump)js.push_back(t); core_step(jump);
    if(core_state()->score>=target){putchar('[');for(size_t i=0;i<js.size();i++)printf("%s%u",i?",":"",js[i]);printf("]\n");return 0;}
    if(core_state()->gameOver){fprintf(stderr,"LOST at tick %d\n",t);return 1;}}
  return 1;}
