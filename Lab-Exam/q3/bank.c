#define _DEFAULT_SOURCE
#include <sched.h>
#include <stdio.h>
#include <sys/mman.h>
#include <sys/wait.h>
#include <unistd.h>

bool request_resources(int p, int req[]) {
/* 1. A process cannot exceed its declared maximum claim. */
for (int j = 0; j < R; j++) {
if (req[j] > need[p][j]) {
printf(" ERROR: P%d asked for more than its maximum claim\n", p);
return false;
}
}
/* 2. Insufficient currently available resources means wait. */
for (int j = 0; j < R; j++) {
if (req[j] > available[j]) {
printf(" WAIT: not enough resources available now\n");
return false;
}
}
/* 3. Tentatively allocate. */
for (int j = 0; j < R; j++) {
available[j] -= req[j];
allocation[p][j] += req[j];
need[p][j] -= req[j];
}
/* 4. Commit only if the tentative state is safe. */
int seq[P];
if (is_safe(seq)) {
printf(" GRANTED: new state is safe, sequence ");
for (int i = 0; i < P; i++)
printf("P%d%s", seq[i], i == P - 1 ? "\n" : " ");
return true;
}
/* Roll back all three data structures if unsafe. */
for (int j = 0; j < R; j++) {
available[j] += req[j];
allocation[p][j] -= req[j];
need[p][j] += req[j];
}
printf(" DENIED: granting would leave the system unsafe, P%d must wait\n", p);
return false;
}

int main(void) {
for (int i = 0; i < P; i++)
for (int j = 0; j < R; j++)
need[i][j] = max[i][j] - allocation[i][j];
int r1[R] = {1, 0, 2};
int r2[R] = {3, 3, 0};
int r3[R] = {0, 2, 0};
int r4[R] = {1, 0, 0};
printf("Request 1: P1 asks (1,0,2)\n"); request_resources(1, r1);
printf("Request 2: P4 asks (3,3,0)\n"); request_resources(4, r2);
printf("Request 3: P0 asks (0,2,0)\n"); request_resources(0, r3);
printf("Request 4: P3 asks (1,0,0)\n"); request_resources(3, r4);
printf("Final Available: %d %d %d\n",
available[0], available[1], available[2]);
return 0;
}
