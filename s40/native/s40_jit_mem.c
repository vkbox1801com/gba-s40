#include <stdint.h>
#include <stdlib.h>
#include "memmap.h"
uint32_t s40_arm_cpsr_mode(void){uint32_t c;__asm__ volatile("mrs %0, cpsr":"=r"(c));return c&0x1Fu;}
void *map_jit_block(unsigned sz){return malloc(sz?sz:1u);}
void unmap_jit_block(void *p,unsigned sz){(void)sz;if(p)free(p);}
void __clear_cache(void *beg,void *end){
 if(s40_arm_cpsr_mode()==0x10u)return;
 uintptr_t a=(uintptr_t)beg&~(uintptr_t)31u,b=(uintptr_t)end;
 for(;a<b;a+=32u){__asm__ volatile("mcr p15, 0, %0, c7, c10, 1"::"r"(a));__asm__ volatile("mcr p15, 0, %0, c7, c5, 1"::"r"(a));}
 __asm__ volatile("mcr p15, 0, %0, c7, c10, 4"::"r"(0));}
