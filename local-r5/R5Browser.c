#include <stdio.h>
#include <string.h>
#ifndef TEST
#include <windows.h>
#endif
typedef struct {const char *id,*group;} Preset;
static const Preset all[]={
#include "catalog.h"
};
static const Preset demo[]={{"raytrace_purpleballs","raytrace"},{"tex_tunnel_greybricks","tex_tunnel"},{"metamorph_scheme37","metamorph"}};
static const Preset *list=all;
static int count=sizeof(all)/sizeof(*all);
static int movePreset(int idx,int direction){
    int step=direction>0?1:-1, next=idx;
    for(int j=0;j<count;j++){
        next=(next+count+step)%count;
        if(direction==step || strcmp(list[next].group,list[idx].group))return next;
    }
    return idx;
}
static int findId(const char *id){
    for(int i=0;i<count;i++)if(!strcmp(list[i].id,id))return i;
    return -1;
}
#ifndef TEST
static int down(int key){return (GetAsyncKeyState(key)&0x8000)!=0;}
static int action(void){
    if(down('Q')||down(VK_ESCAPE))return 9;
    if(down('N')||down(VK_RIGHT))return 1;
    if(down('B')||down(VK_LEFT))return -1;
    if(down('M')||down(VK_DOWN))return 2;
    if(down('V')||down(VK_UP))return -2;
    return 0;
}
static int show(int idx,int seconds){
    char cmd[512];
    snprintf(cmd,sizeof cmd,"R5.exe -nonet -nosettings -noupdater -scene \"%s\" -renderlist \"%s\"",list[idx].id,list[idx].id);
    STARTUPINFOA si={0}; si.cb=sizeof si;
    PROCESS_INFORMATION pi={0};
    printf("[R5Browser] %d/%d  %s\n",idx+1,count,list[idx].id);
    if(!CreateProcessA(".\\R5.exe",cmd,NULL,NULL,FALSE,0,NULL,NULL,&si,&pi)){
        printf("R5.exe launch failed (%lu). Run in local-r5.\n",GetLastError());return 0;
    }
    CloseHandle(pi.hThread);
    int change=0,armed=0,found=0;
    DWORD start=GetTickCount();
    while(WaitForSingleObject(pi.hProcess,10)==WAIT_TIMEOUT){
        HWND w=GetForegroundWindow();
        DWORD pid=0;
        if(w)GetWindowThreadProcessId(w,&pid);
        if(pid!=pi.dwProcessId){armed=0;continue;}
        if(!found){
            printf("[R5Browser] R5 focused. N/B preset, M/V group, Q quit\n");
            found=1;start=GetTickCount();
        }
        int key=action();
        if(!key)armed=1;
        if(!armed)continue;
        if(!key && seconds && GetTickCount()-start>=(DWORD)seconds*1000)key=1;
        if(!key)continue;
        change=key==9?0:key;
        printf("[R5Browser] %s\n",change?"Switching":"Closing");
        PostMessageA(w,WM_CLOSE,0,0);
        if(WaitForSingleObject(pi.hProcess,3000)==WAIT_TIMEOUT){
            printf("R5 did not close. Press Q in R5 to complete the request.\n");
            WaitForSingleObject(pi.hProcess,INFINITE);
        }
        break;
    }
    CloseHandle(pi.hProcess);
    return change;
}
int main(int argc,char **argv){
    setvbuf(stdout,NULL,_IONBF,0);
    int seconds=0;
    const char *id="raytrace_purpleballs";
    for(int a=1;a<argc;a++){
        if(!strcmp(argv[a],"--demo")){list=demo;count=3;}
        else if(!strcmp(argv[a],"--auto"))seconds=12;
        else if(!strcmp(argv[a],"--list")){
            for(int i=0;i<count;i++)puts(list[i].id);
            return 0;
        }else id=argv[a];
    }
    int idx=findId(id);
    if(idx<0){puts("Unknown preset. Use --list");return 2;}
    for(;;){
        int direction=show(idx,seconds);
        if(!direction)return 0;
        idx=movePreset(idx,direction);
    }
}
#else
#include <assert.h>
int main(void){
    assert(count==5003);
    for(int i=0;i<count;i++){
        assert(movePreset(movePreset(i,1),-1)==i);
        assert(strcmp(list[i].group,list[movePreset(i,2)].group));
        assert(strcmp(list[i].group,list[movePreset(i,-2)].group));
    }
    for(int i=0;i<3;i++)assert(findId(demo[i].id)>=0);
    list=demo;count=3;
    assert(movePreset(0,1)==1&&movePreset(0,-1)==2&&movePreset(2,1)==0);
    puts("OK");
}
#endif
