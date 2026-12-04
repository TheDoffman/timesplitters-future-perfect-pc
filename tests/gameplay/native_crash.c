#include "native/crash_posix.h"
#include "pc_breadcrumbs.h"
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <dirent.h>
#include <stdio.h>
static void guest(uint32_t r[8]){for(unsigned i=0;i<8;i++)r[i]=0x12340000+i;}
__attribute__((noinline)) void tsfp_native_crash_test_site(void){
#if defined(__aarch64__) || defined(__arm64__)
    __asm__ volatile("udf #0"); /* Fault at this symbol, rather than inside libc raise. */
#else
    __asm__ volatile("ud2"); /* Fault at our symbol, rather than inside libc raise. */
#endif
}
static unsigned report_count(void){
    const char *root=getenv("TSFP_CRASH_DIR");DIR *dir=root?opendir(root):NULL;
    if(!dir)return 0;
    unsigned count=0;struct dirent *entry;
    while((entry=readdir(dir))){
        if(strncmp(entry->d_name,"crash-",6))continue;
        char path[4096];int n=snprintf(path,sizeof(path),"%s/%s/report.json",root,entry->d_name);
        if(n<0 || (size_t)n>=sizeof(path))continue;
        FILE *file=fopen(path,"rb");if(!file)continue;
        /* The helper writes this metadata last. Count complete JSON only. */
        if(!fseek(file,-2,SEEK_END) && fgetc(file)=='}' && fgetc(file)=='\n')count++;
        fclose(file);
    }
    closedir(dir);return count;
}
static void wait_reports(unsigned count){
    for(unsigned i=0;i<600;i++){if(report_count()>=count)return;usleep(10000);}
    fprintf(stderr,"Expected %u completed crash reports, found %u\n",count,report_count());abort();
}
int main(int argc,char **argv){
    int result=tsfp_native_crash_helper(argc,argv);if(result>=0)return result;
    if(argc!=2 || !tsfp_native_crash_init(guest))return 2;
    pc_capture_gameplay(4,4,0,1,2,0);pc_capture_model(0x811ee970u,15,123);pc_capture_allocation(1,0x10000,4096);pc_capture_allocation(257,0x10000,4096);
    int32_t net[16]={1,1,2,2,6,30,20,12,2,1,3,120,15,8,180,1};pc_capture_network(net);
    struct sigaction action={0};action.sa_sigaction=tsfp_native_crash_signal;action.sa_flags=SA_SIGINFO|SA_ONSTACK;sigemptyset(&action.sa_mask);sigaction(SIGABRT,&action,NULL);
    sigaction(SIGILL,&action,NULL);
    if(!strcmp(argv[1],"crash")){tsfp_native_crash_test_site();return 3;}
    if(!strcmp(argv[1],"unarmed")){usleep(1800000);return 0;}
    tsfp_native_crash_armed(1);
    if(!strcmp(argv[1],"startup")){usleep(800000);tsfp_native_crash_frame();return 0;}
    tsfp_native_crash_frame();
    if(!strcmp(argv[1],"background"))tsfp_native_crash_focus(0);
    if(!strcmp(argv[1],"modal"))tsfp_native_crash_inhibit(1);
    if(!strcmp(argv[1],"responsive")){for(int i=0;i<20;i++){tsfp_native_crash_frame();usleep(100000);}return 0;}
    if(!strcmp(argv[1],"background") || !strcmp(argv[1],"modal")){usleep(2200000);return 0;}
    wait_reports(1);
    if(!strcmp(argv[1],"twice")){tsfp_native_crash_frame();wait_reports(2);}
    if(!strcmp(argv[1],"then-crash"))tsfp_native_crash_test_site();
    return 0;
}
