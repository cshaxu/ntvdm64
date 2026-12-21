#include <windows.h>
#include <stdio.h>
static BOOL fake_times(HANDLE p,LPFILETIME created,LPFILETIME e,LPFILETIME k,LPFILETIME u)
{(void)p;(void)e;(void)k;(void)u;created->dwLowDateTime=77;created->dwHighDateTime=88;return FALSE;}
static DWORD fake_pid(HANDLE p){(void)p;return 0;}
#define GetProcessTimes fake_times
#define GetProcessId fake_pid
#include "lib-win32/process-observation/observation.c"
#define CHECK(x) do{if(!(x)){fprintf(stderr,"observation failure check line %d\n",__LINE__);return 1;}++checks;}while(0)
int main(void)
{
    int checks=0;
    CHECK(!win32_process_observation_created((HANDLE)1) && !GetProcessId((HANDLE)1));
    printf("PASS process observation failure checks=%d\n",checks);return 0;
}
