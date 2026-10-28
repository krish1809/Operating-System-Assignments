#include <stdio.h>
#define NPROC 5
#define NRES 4
/* Resource order: T, P, S, C */
int Max[NPROC][NRES] = {
    {4,1,1,1}, {0,2,1,2}, {4,2,1,0}, {1,1,1,1}, {2,1,1,0}
};
int Alloc[NPROC][NRES] = {
    {3,0,1,1}, {0,1,0,0}, {1,1,1,0}, {1,1,0,1}, {0,0,0,0}
};
int Avail[NRES] = {1,0,2,0};
int is_safe(void) {
    int work[NRES], done[NPROC] = {0}, count = 0;
    for (int j=0;j<NRES;j++) work[j]=Avail[j];
    int progress=1;
    while(progress) {
        progress=0;
        for(int i=0;i<NPROC;i++) {
            if(done[i]) continue;
            int ok=1;
            for(int j=0;j<NRES;j++) if(Max[i][j]-Alloc[i][j]>work[j]) ok=0;
            if(ok) {
                for(int j=0;j<NRES;j++) work[j]+=Alloc[i][j];
                done[i]=1; count++; progress=1;
                printf(" %c", 'A'+i);
            }
        }
    }
    return count==NPROC;
}
int request(int who, int req[NRES]) {
    printf("Before %c request, safe sequence:", 'A'+who);
    int safe0=is_safe(); printf(" -> %s\n", safe0?"SAFE":"UNSAFE");
    for(int j=0;j<NRES;j++){Avail[j]-=req[j]; Alloc[who][j]+=req[j];}
    printf("After tentative grant, sequence:");
    int safe=is_safe(); printf(" -> %s",safe?"SAFE":"UNSAFE");
    if(safe) printf(", request GRANTED\n");
    else {
        printf(", request POSTPONED\n");
        for(int j=0;j<NRES;j++){Avail[j]+=req[j]; Alloc[who][j]-=req[j];}
    }
    return safe;
}
int main(void) {
    int req[NRES]={0,0,1,0};
    printf("Initial state sequence:"); int safe=is_safe(); printf(" -> %s\n",safe?"SAFE":"UNSAFE");
    request(1,req); /* B */
    request(4,req); /* E, after B's request has been processed */
    printf("Final Available: (%d %d %d %d)\n",Avail[0],Avail[1],Avail[2],Avail[3]);
    return 0;
}
