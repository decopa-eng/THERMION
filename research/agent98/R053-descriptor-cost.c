#define _POSIX_C_SOURCE 200809L
#include <sys/socket.h>
#include <sys/select.h>
#include <poll.h>
#include <fcntl.h>
#include <unistd.h>
#include <time.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <assert.h>

// Original host-only UNIX socketpair experiment, no target or network access.
static uint64_t now(void){struct timespec t;assert(clock_gettime(CLOCK_THREAD_CPUTIME_ID,&t)==0);return (uint64_t)t.tv_sec*1000000000ull+t.tv_nsec;}
int main(void){
 const int niter=20000;
 const int ns[]={1,4,16,32};
 const int bases[]={64,512,960};
 printf("count,base,maxfd,ready,repeat,method,iterations,cpu_ns,observed\n");
 for(unsigned ni=0;ni<sizeof(ns)/sizeof(*ns);ni++)for(unsigned bi=0;bi<sizeof(bases)/sizeof(*bases);bi++){
  int n=ns[ni],base=bases[bi],fds[32],peer[32];
  fd_set master;FD_ZERO(&master);struct pollfd p[32];int maxfd=-1;
  for(int i=0;i<n;i++){int sv[2];assert(socketpair(AF_UNIX,SOCK_STREAM,0,sv)==0);fds[i]=fcntl(sv[0],F_DUPFD,base+i);assert(fds[i]>=base+i && fds[i]<FD_SETSIZE);close(sv[0]);peer[i]=sv[1];FD_SET(fds[i],&master);p[i]=(struct pollfd){fds[i],POLLIN,0};if(fds[i]>maxfd)maxfd=fds[i];}
  for(int ready=0;ready<=1;ready++){if(ready)assert(write(peer[n-1],"x",1)==1);
   for(int rep=0;rep<5;rep++)for(int step=0;step<2;step++){
    int method=(rep+step)%2;uint64_t start=now();unsigned long observed=0;
    for(int j=0;j<niter;j++){
      int r;if(method==0){fd_set s=master;struct timeval tv={0,0};r=select(maxfd+1,&s,NULL,NULL,&tv);assert(r==ready);if(ready)assert(FD_ISSET(fds[n-1],&s));}
      else{r=poll(p,(nfds_t)n,0);assert(r==ready);if(ready)assert(p[n-1].revents==POLLIN);}
      observed+=(unsigned)r;
    }
    uint64_t elapsed=now()-start;
    printf("%d,%d,%d,%d,%d,%s,%d,%llu,%lu\n",n,base,maxfd,ready,rep,method?"poll":"select",niter,(unsigned long long)elapsed,observed);
   }
   if(ready){char c;assert(read(fds[n-1],&c,1)==1 && c=='x');}
  }
  for(int i=0;i<n;i++){close(fds[i]);close(peer[i]);}
 }
 return 0;
}
