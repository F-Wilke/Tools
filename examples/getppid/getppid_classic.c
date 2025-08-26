#include <stdio.h>
#include <unistd.h>
#include <time.h>
#include <stdlib.h>
#include <syscall.h>

#include "LINF/sym_all.h"


void printGS(void) {
  unsigned long long kernel_gs;

  unsigned int gs_low, gs_high;
  asm volatile("rdmsr" : "=a" (gs_low), "=d" (gs_high) : "c" (0xC0000101));
  kernel_gs = (((unsigned long long)gs_high) << 32) | gs_low;
  printf("GS base addr: 0x%llx\n", kernel_gs);

  unsigned long gs;
  asm volatile("mov %%gs, %0" : "=r"(gs));
  printf("GS segment selector: 0x%lx\n", gs);
}


int bench_time(int count){
  clock_t start, end;
  double cpu_time_used;
  start = clock();
  /* Do the work. */
  int i;
  for(i=0; i<count; i++){
    // syscall(SYS_getppid);
    getppid();
  }

  end = clock();
  cpu_time_used = ((double) (end - start)) / CLOCKS_PER_SEC;
  printf("Time used: %f\n", cpu_time_used);

  return 0;
}

int bench_time_elevated(int count){
  clock_t start, end;
  double cpu_time_used;
  start = clock();
  /* Do the work. */
  int i;

  unsigned long sp;
  asm volatile("mov %%rsp, %0" : "=r"(sp));
  printf("before sym_elevate Current stack pointer: %#lx\n", sp);
  
  sym_elevate();

  asm volatile("mov %%rsp, %0" : "=r"(sp));
  printf("after sym_elevate Current stack pointer: %#lx\n", sp);


  for(i=0; i<count; i++) {
    getppid();
    printGS();
  }

  asm volatile("mov %%rsp, %0" : "=r"(sp));
  printf("before sym_lower Current stack pointer: %#lx\n", sp);
  
  sym_lower();
  asm volatile("mov %%rsp, %0" : "=r"(sp));
  printf("after sym_lower Current stack pointer: %#lx\n", sp);

  end = clock();
  cpu_time_used = ((double) (end - start)) / CLOCKS_PER_SEC;
  printf("Time used: %f\n", cpu_time_used);

  return 0;
}

typedef int (*getppid_t)(void);
int bench_time_internal(int count){
  clock_t start, end;
  double cpu_time_used;

  getppid_t getppid_elevated = sym_get_fn_address("__x64_sys_getppid");

  start = clock();
  /* Do the work. */
  int i;
  unsigned long sp;
  asm volatile("mov %%rsp, %0" : "=r"(sp));
  printf("before sym_elevate Current stack pointer: %#lx\n", sp);
  
  sym_elevate();
  
  //print stack pointer
  asm volatile("mov %%rsp, %0" : "=r"(sp));
  printf("after sym_elevate Current stack pointer: %#lx\n", sp);
  
  for(i=0; i<count; i++)
  getppid_elevated();
  
  asm volatile("mov %%rsp, %0" : "=r"(sp));
  printf("before sym_lower Current stack pointer: %#lx\n", sp);
  
  sym_lower();

  asm volatile("mov %%rsp, %0" : "=r"(sp));
  printf("after sym_lower Current stack pointer: %#lx\n", sp);

  end = clock();
  cpu_time_used = ((double) (end - start)) / CLOCKS_PER_SEC;
  printf("Time used: %f\n", cpu_time_used);

  return 0;
}

//dynLinking
// extern int __x64_sys_getppid(void);
// int bench_time_internal_dyn(int count){
//   clock_t start, end;
//   double cpu_time_used;

//   start = clock();
//   /* Do the work. */
//   int i;
//   sym_elevate();
//   for(i=0; i<count; i++)
//     __x64_sys_getppid();
//   sym_lower();

//   end = clock();
//   cpu_time_used = ((double) (end - start)) / CLOCKS_PER_SEC;
//   printf("Time used: %f\n", cpu_time_used);

//   return 0;
// }

int main(int argc, char *argv[]){
  int count = atoi(argv[1]);
  assert(count >= 1);
  assert(argc == 2);
	for (int  i=0; i <count; i++) {
    //  clock_gettime(CLOCK_MONOTONIC, &outer.start);
  }

  printf("starting getppid syscall\n");

  bench_time(count);

  // sym_lib_init();
  // sym_touch_every_page_text();

  printf("starting elevated syscall\n");
  bench_time_elevated(count);

  printf("starting shortcutted syscall\n");
  bench_time_internal(count);
  
  // printf("starting dynloaded shortcutted syscall\n");
  // bench_time_internal_dyn(count);

  return 0;
}
