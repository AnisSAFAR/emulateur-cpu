#include<stdlib.h>
#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include "s.h"
int push_value(CPU *cpu, int value){
    if (!cpu) return -1;

    int *sp = hashmap_get(cpu->context, "SP");
    Segment *seg = hashmap_get(cpu->memory_handler->allocated, "SS");

    if (!sp || !seg){
        printf("SP ou SS non allouee (push value)\n");
        return -1;
    }

    if (*sp <= seg->start){
        return -1; // Stack overflow
        printf("Stack overflow\n");
    }

    (*sp)--;

    int *data = malloc(sizeof(int));
    *data = value;
    store(cpu->memory_handler, "SS",*sp - seg->start, data);
    return 0;
}

int pop_value(CPU *cpu, int *dest){
    if (!cpu || !dest) return -1;

    int *sp = hashmap_get(cpu->context, "SP");
    Segment *seg = hashmap_get(cpu->memory_handler->allocated, "SS");
    if (!sp || !seg){
        printf("SP ou SS non allouee \n");
        return -1;
    }

    if (*sp >= seg->start+STACK_SIZE){
        printf("Stack underflow\n");
        return -1; 
    }
    int *val = load(cpu->memory_handler, "SS", *sp - seg->start);
    if (!val) return -1;

    *dest = *val;
    //free(val); 
    (*sp)++;

    return 0;
}

/*int main() {
    CPU *cpu = cpu_init(1024);

    int *sp = hashmap_get(cpu->context, "SP");
    printf("SP initial = %d\n", *sp);

    printf("\n--- PUSH 42 ---\n");
    push_value(cpu, 42);
    printf("SP = %d\n", *sp);

    printf("\n--- PUSH 99 ---\n");
    push_value(cpu, 99);
    printf("SP = %d\n", *sp);

    int x;
    printf("\n--- POP -> x ---\n");
    if (pop_value(cpu, &x) == 0) {
        printf("x = %d\n", x);
        printf("SP = %d\n", *sp);
    }

    int y;
    printf("\n--- POP -> y ---\n");
    if (pop_value(cpu, &y) == 0) {
        printf("y = %d\n", y);
        printf("SP = %d\n", *sp);
    }

    printf("\n--- POP vide (should underflow) ---\n");
    int z;
    if (pop_value(cpu, &z) != 0) {
        printf("Stack underflow détecté\n");
    }
    cpu_destroy(cpu);
    return 0;
}*/


