#include<stdlib.h>
#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include "s.h"

CPU *cpu_init(int memory_size){
    CPU*res=malloc(sizeof(CPU));
    res->context=hashmap_create();
    res->constant_pool=hashmap_create();
    int*DX=malloc(sizeof(int));
    int*CX=malloc(sizeof(int));
    int*BX=malloc(sizeof(int));
    int*AX=malloc(sizeof(int));
    *DX=0;*AX=0;*BX=0;*CX=0;
    hashmap_insert(res->context,"AX",AX);
    hashmap_insert(res->context,"BX",BX);
    hashmap_insert(res->context,"CX",CX);
    hashmap_insert(res->context,"DX",DX);
    res->memory_handler=memory_init(memory_size);
    int *IP = malloc(sizeof(int));
    int *ZF = malloc(sizeof(int));
    int *SF = malloc(sizeof(int));
    int *ES = malloc(sizeof(int));
    *IP = 0; *ZF = 0; *SF = 0;*ES=-1;
    hashmap_insert(res->context, "IP", IP);
    hashmap_insert(res->context, "ZF", ZF);
    hashmap_insert(res->context, "SF", SF);
    hashmap_insert(res->context, "ES", ES);
    create_segment(res->memory_handler,"SS",memory_size-STACK_SIZE-1,STACK_SIZE);
    int *SP = malloc(sizeof(int));
    int *BP = malloc(sizeof(int));
    *SP=memory_size-1;*BP=memory_size-1;
    hashmap_insert(res->context, "SP", SP);
    hashmap_insert(res->context, "BP", BP);
    return res;
}
void cpu_destroy(CPU *cpu){
    destroy_value(cpu->context);
    hashmap_destroy(cpu->context);
    destroy_value(cpu->constant_pool);
    hashmap_destroy(cpu->constant_pool);
    destroy_mem(cpu->memory_handler);
    free(cpu);
}

void* store(MemoryHandler *handler, const char *segment_name,int pos, void *data){
    Segment*seg=hashmap_get(handler->allocated,segment_name);
    if(!seg){
        printf("le segment n est pas alloue \n");
        return NULL;
    }
    if(seg->size < pos){
        printf("la Taille du segments est depassee \n");
        return NULL;
    }
    int i = pos+(seg->start);
    handler->memory[i]=data;
    return handler->memory[i];
}

void* load(MemoryHandler *handler, const char *segment_name,int pos){
    Segment *seg=hashmap_get(handler->allocated,segment_name);
    if(!seg){
        printf("le segment n'est pas alloue \n");
        return NULL;
    }
    if(pos+(seg->start) > handler->total_size){
        printf("out of rang ))\n");
    }
return (handler->memory[pos+(seg->start)]);
}

int count_values(char *str) {
    // compte le nombre de "nombres" dans une chaines str
    int count = 0;
    char *p = str;
    while (*p) {
        if (*p >= '0' && *p <= '9') {
            count++; // on a trouve un nombre
            while (*p && *p != ',') p++; // sauter jusqu'a la prochaine virgule
        } else {
            p++; // avancer
        }
    }
    return count;
}

char* recuperer_element(const char* chaine, int position) {
    //fonction qui decoupe la chaine dans le cas d une liste de int comme data
    // Copie de la chaîne originale pour ne pas la modifier
    char* copie = strdup(chaine);
    if (copie == NULL) return NULL;

    char* token;
    int index = 0;
    char* resultat = NULL;

    token = strtok(copie, ",");
    while (token != NULL) {
        if (index == position) {
            resultat = strdup(token); // On copie l'élément pour le retourner
            break;
        }
        token = strtok(NULL, ",");
        index++;
    }

    free(copie); // Libère la copie de la chaîne d'origine
    return resultat; // À libérer après usage
}
void allocate_variables(CPU *cpu, Instruction** data_instructions,int data_count){
    int  taille=0;
    HashMap*val_taille=hashmap_create();// une hashmap chaque vlleure et sa taille
    for (int i = 0; i < data_count; i++) {
        char *valeurs = data_instructions[i]->operand2;
        int *count=malloc(sizeof(int));
        *count=count_values(valeurs);
        taille += *count;
        hashmap_insert(val_taille,data_instructions[i]->mnemonic,count);
    }
    create_segment(cpu->memory_handler,"DS",0,taille);
    int pos=0;
    for(int j=0;j<data_count;j++){
        taille=*(int*)hashmap_get(val_taille,data_instructions[j]->mnemonic);
        if(taille==1){
            store(cpu->memory_handler,"DS",pos,strdup(data_instructions[j]->operand2));
            pos=pos+taille;
        }
        else{
            for(int i=0;i<taille;i++){
                char*s=data_instructions[j]->operand2;
                char*ress=recuperer_element(s,i);
                store(cpu->memory_handler,"DS",pos,ress);
                pos=pos+1;
        }
        }
    }
    destroy_value(val_taille);
    hashmap_destroy(val_taille);
}


void print_data_segment(CPU *cpu) {
    if(!cpu){
        printf("cpu NULL \n");
        return;
    }
    Segment*seg=hashmap_get(cpu->memory_handler->allocated,"DS");
    if(!seg){
        printf("segement non trouvee \n ");
        return;
    }
    int fin=(seg->start)+(seg->size);
    printf("Contenu du segment de donnees (DS) :\n");
    for (int i = seg->start; i < fin; i++) {
        int*s=(int*)load(cpu->memory_handler,"DS",i);
        if(!s){
            printf("les int*s y une erreur \n");
            return;
        }
        printf("memory[%d] = %d\n",i,*s);
    }
}
/*int main(){
CPU* cpu=cpu_init(100);
ParserResult*var=parse("testo.txt");
allocate_variables(cpu,var->data_instructions,var->data_count);
convert_data_segment_to_ints(cpu);
print_data_segment(cpu);
cpu_destroy(cpu);
free_parser_result(var);
return 0;
}*/
