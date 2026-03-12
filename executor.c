#include<stdlib.h>
#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include "s.h"

void convert_data_segment_to_ints(CPU *cpu) {
    Segment *ds = hashmap_get(cpu->memory_handler->allocated, "DS");
    if (!ds) {
        printf("Erreur : segment DS introuvable.\n");
        return;
    }

    for (int i = 0; i < ds->size; i++) {
        int addr = ds->start + i;
        char *str_val = (char *)cpu->memory_handler->memory[addr];

        if (str_val) {
            int *int_val = malloc(sizeof(int));
            *int_val = atoi(str_val);
            free(str_val); // libère l'ancien char* (important !)
            cpu->memory_handler->memory[addr] = int_val;
        }
    }

    printf("Conversion DS char* → int* terminée.\n");
}

void print_registers(CPU *cpu) {
    printf("Registres :\n");
    char *regs[] = {"AX", "BX", "CX", "DX", "IP", "ZF", "SF", "SP", "BP", "ES"};
    for (int i = 0; i < sizeof(regs)/sizeof(regs[0]); i++) {
        int *val = hashmap_get(cpu->context, regs[i]);
        if (val) printf("%s = %d\n", regs[i], *val);
    }
}

char *trim(char *str){
    while (*str == ' ' || *str == '\t' || *str == '\n' || *str == '\r') str++;

    char *end = str + strlen(str) - 1;
    while (end > str && (*end == ' ' || *end == '\t' || *end == '\n' || *end == '\r')) {
        *end = '\0';
        end--;
    }
    return str;
}
int search_and_replace(char **str, HashMap *values) {
    if (!str || !*str || !values) return 0;

    char *input = *str;
    int replaced = 0;
    // Dupliquer la chaîne pour pouvoir la modifier
    char *output = malloc(strlen(input) + 1);
    strcpy(output, input);
    // Pour chaque entrée de la table de hachage
    for (int i = 0; i < SIZE ; i++) {
        HashEntry *entry = &values->table[i];
        if (!entry->key || entry->key == TOMBSTONE) continue;

        // Convertir la valeur entière en chaîne
        char *key = entry->key;
        int *value_ptr = (int*)entry->value;
        char value_str[32];
        snprintf(value_str, sizeof(value_str), "%d", *value_ptr);

        // Chercher la clé dans la sortie
        char *found = strstr(output, key);
        while (found) {
            replaced = 1;
            
            // Calcul des nouvelles tailles
            size_t key_len = strlen(key);
            size_t val_len = strlen(value_str);
            // Calculer la longueur de la nouvelle chaîne
            size_t new_len = strlen(output) - key_len + val_len + 1;
            
            // Allocation nouvelle chaîne 
            char *new_str = malloc(new_len);
            if (!new_str) break;
            // Copie des parties
            strncpy(new_str, output, found - output); // Copier avant l'occurrence
            new_str[found - output] = '\0';
            strcat(new_str, value_str); // Ajouter la valeur
            strcat(new_str, found + key_len); // Ajouter le reste après la clé
            
            // Remplacement
            free(output);
            output = new_str;
            
            // Recherche suivante
            found = strstr(output, key);
        }
    }
    // Si remplacements, libérer et mettre à jour le pointeur d'origine
    if (replaced) {
        free(*str);
        *str = output;
    } else {
        free(output);
    }

    return replaced;
}

int resolve_constants(ParserResult *result) {
    for (int i = 0; i < result->code_count; i++) {
        Instruction *instr = result->code_instructions[i];

        // Remplacement des variables dans operand1 et operand2
        search_and_replace(&((instr->operand1)), result->memory_locations);
        search_and_replace(&(instr->operand2), result->memory_locations);

        // Remplacement des labels dans mnemonic et operand1/2
        search_and_replace(&(instr->mnemonic), result->labels);
        search_and_replace(&(instr->operand1), result->labels);
        search_and_replace(&(instr->operand2), result->labels);
    }
    return 1;
}


void allocate_code_segment(CPU *cpu, Instruction**code_instructions,int code_count){
    Segment *ds = hashmap_get(cpu->memory_handler->allocated,"DS");
    int start;
    if (ds) {
        start = ds->start + ds->size;  // pour éviter d'écraser les données
    }else{
        printf("ds n est pas alloue \n");
        start=128;
    }
    create_segment(cpu->memory_handler, "CS",start,code_count);
    for (int i =0; i < code_count; i++) {
        store(cpu->memory_handler, "CS", i, code_instructions[i]);
    }
    int* ip = hashmap_get(cpu->context, "IP");
    *ip = 0;
}

void print_code_segment(CPU *cpu) {
    if(!cpu){
        printf("cpu NULL \n");
        return;
    }
    Segment*seg=hashmap_get(cpu->memory_handler->allocated,"CS");
    if(seg==NULL){
        printf("segement non trouvee \n ");
        return;
    }
    int fin=(seg->size);
    printf("Contenu du segment du code (CS) :\n");
    for (int i = 0; i < fin; i++) {
        Instruction*s=(Instruction*)load(cpu->memory_handler,"CS",i);
        if(s==NULL){
            printf("faulte avant le print s est NULL \n");
            return;
        }
        printf("memory[%d] = %s|%s|%s \n",i,s->mnemonic,s->operand1,s->operand2);
    }
}

int handle_instruction(CPU *cpu, Instruction *instr, void *src, void *dest) {
    if (!cpu || !instr) {
        printf("un pointeur NULL dans handle_instruction ");
        return -1;
    }

    char *mnemonic = instr->mnemonic;
    int *IP = hashmap_get(cpu->context,"IP");

    if (strcmp(mnemonic, "MOV") == 0) {
        *(int*)dest=*(int*)src;
        *IP=*IP+1;
    }

    else if (strcmp(mnemonic, "ADD") == 0) {
        *((int *)dest) = *((int *)dest) + *((int *)src);
        *IP=*IP+1;
    }

    else if (strcmp(mnemonic, "CMP") == 0) {
        int result = *((int *)dest) - *((int *)src);

        int *ZF = hashmap_get(cpu->context,"ZF");
        int *SF = hashmap_get(cpu->context, "SF");
        

        if (result == 0) {
            *ZF = 1;
        } else {
            *ZF = 0;
        }

        if (result < 0) {
            *SF = 1;
        } else {
            *SF = 0;
        }
        *IP=*IP+1;
    }

    else if (strcmp(mnemonic, "JMP") == 0) {
        int *IP = hashmap_get(cpu->context, "IP");
        *IP = atoi(trim(instr->operand1));
        return 1;  // saut manuel, pas besoin d'incrémenter après
    }

    else if (strcmp(mnemonic, "JZ") == 0) {
        int *ZF = hashmap_get(cpu->context, "ZF");
        if (*ZF == 1) {
            int *IP = hashmap_get(cpu->context, "IP");
            *IP = atoi(trim(instr->operand1));
            return 1;
        }
    }

    else if (strcmp(mnemonic, "JNZ") == 0) {
        int *ZF = hashmap_get(cpu->context, "ZF");
        if (*ZF == 0) {
            int *IP = hashmap_get(cpu->context, "IP");
            *IP = atoi(trim(instr->operand1));
            return 1;
        }
    }

    else if (strcmp(mnemonic, "HALT") == 0) {
        int *IP = hashmap_get(cpu->context, "IP");
        *IP = 9999;  // on force l'arrêt
        return 1;
    }
    else if (strcmp(instr->mnemonic, "PUSH") == 0) {
        int value;
        if (instr->operand1 && strlen(instr->operand1) > 0) {
            int *reg = register_addressing(cpu, instr->operand1);
            value = *reg;
        } else {
            int *ax = hashmap_get(cpu->context, "AX");
            value = *ax;
        }
        push_value(cpu, value);
    }else if (strcmp(instr->mnemonic, "POP") == 0) {
        int val;
        pop_value(cpu, &val);
        if (instr->operand1 && strlen(instr->operand1) > 0) {
            int *reg = register_addressing(cpu, instr->operand1);
            *reg = val;
        } else {
            int *ax = hashmap_get(cpu->context, "AX");
            *ax = val;
        }}
    if(strcmp(mnemonic,"ALLOC")==0){
        int succ=alloc_es_segment(cpu);
        return succ;
    }
        // FREE : libère le segment ES
    if(strcmp(mnemonic,"FREE")==0){
        int succ=free_es_segment(cpu);
        return succ;
    }
    return 0;
}


int execute_instruction(CPU *cpu, Instruction *instr) {
    if (cpu == NULL || instr == NULL) {
        printf("Erreur : CPU ou instruction NULL\n");
        return -1;
    }
    printf("affichaage(execute_instruction) Instruction %s %s %s\n",
        instr->mnemonic ? instr->mnemonic : "NULL",
        instr->operand1 ? instr->operand1 : "NULL",
        instr->operand2 ? instr->operand2 : "NULL");
 
    

    void *dest = resolve_addressing(cpu, instr->operand1);
    void *src = resolve_addressing(cpu, instr->operand2);
    if (src == NULL && instr->operand2 != NULL && strlen(instr->operand2) > 0) {
        printf("Erreur : operand2 non resolu\n");
        return -1;
    }

    if (dest == NULL && instr->operand1 != NULL && strlen(instr->operand1) > 0) {
        printf("Erreur : operand1 non resolu\n");
        return -1;
    }

    int result = handle_instruction(cpu, instr, src, dest);
    return result;
}

Instruction* fetch_next_instruction(CPU *cpu) {
    if (cpu == NULL) {
        printf("Erreur : CPU NULL\n");
        return NULL;
    }

    int *IP = hashmap_get(cpu->context, "IP");
    if (IP == NULL) {
        printf("Erreur : registre IP introuvable\n");
        return NULL;
    }

    Segment *CS = hashmap_get(cpu->memory_handler->allocated, "CS");
    if (CS == NULL) {
        printf("Erreur : segment CS introuvable\n");
        return NULL;
    }

    Instruction *instr = load(cpu->memory_handler, "CS", *IP);
    return instr;
}


int run_program(CPU *cpu) {
    printf("=== DÉBUT DE L'EXÉCUTION ===\n\n");
    
    print_data_segment(cpu);
    printf("\nRegistres initiaux :\n");
    print_registers(cpu);

    while (1) {
        int *ip_ptr = (int *) hashmap_get(cpu->context, "IP");
        if (!ip_ptr) {
            printf("Erreur : registre IP introuvable.\n");
            break;
        }
        int ip = *ip_ptr;

        Instruction *instr = fetch_next_instruction(cpu);
        if (!instr) {
            printf("\nFin du programme (aucune instruction trouvée).\n");
            break;
        }

        printf("\nInstruction %d : %s %s %s\n",
               ip,
               instr->mnemonic,
               instr->operand1 ? instr->operand1 : "",
               instr->operand2 ? instr->operand2 : "");

        int res = execute_instruction(cpu, instr);
        if (res == -1) {
            printf("Erreur pendant l'exécution. Arrêt du programme.\n");
            break;
        }

        // Affiche les registres après exécution
        printf("Registres après exécution :\n");
        print_registers(cpu);

        // Attente utilisateur
        printf("Entrée pour continuer, 'q' pour quitter > ");
        char c = getchar();
        if (c == 'q' || c == 'Q') break;
        while (c != '\n') c = getchar(); // vider le buffer
    }

    printf("\n=== FIN DE L'EXÉCUTION ===\n\n");
    print_data_segment(cpu);
    print_registers(cpu);
    return 0;
}
void cpu_destroy2(CPU *cpu){
    destroy_value(cpu->context);
    hashmap_destroy(cpu->context);
    destroy_value(cpu->constant_pool);
    hashmap_destroy(cpu->constant_pool);
    //destroy_mem(cpu->memory_handler);
    destroy_value(cpu->memory_handler->allocated);
    hashmap_destroy(cpu->memory_handler->allocated);
    Segment*l=cpu->memory_handler->free_list;
    while (l) {
        Segment*var=l->next;
        free(l);
        l=var;
    }
    void **tab=cpu->memory_handler->memory;
    free(tab);
    free(cpu->memory_handler);
    free(cpu);
}

/*int main(){
ParserResult*res=parse("testo.txt");
printf("strcmp()=%d \n ",strcmp())
printf("application de la fonction \n");
resolve_constants(res);
afficher_parser_result(res);
free_parser_result(res);
return 1; 
}*/
int main() {
    ParserResult *res = parse("testo.txt");
    resolve_constants(res);
    CPU *cpu = cpu_init(2000);
    allocate_variables(cpu, res->data_instructions, res->data_count);
    allocate_code_segment(cpu, res->code_instructions, res->code_count);
    convert_data_segment_to_ints(cpu);
    run_program(cpu);
    cpu_destroy2(cpu);
    free_parser_result(res);
    return 0;
}