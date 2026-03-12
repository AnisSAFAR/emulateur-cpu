
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <regex.h>
#include "s.h"

int matches(const char *pattern, const char *string) {
    regex_t regex;
    int result = regcomp(&regex, pattern, REG_EXTENDED);
    if (result) {
        fprintf(stderr, "Regex compilation failed for pattern: %s\n", pattern);
        return 0;
    }
    result = regexec(&regex, string, 0, NULL, 0);
    regfree(&regex);
    return result == 0;
}

void *immediate_addressing(CPU *cpu, const char *operand) {
    if (!cpu || !operand) return NULL;
    
    // Verifier si loperande correspond e un nombre (adressage immédiat)
    if (!matches("^[0-9]+$", operand)) {
        return NULL;  // Ce n'est pas un adressage 
    }
    
    // Verifier si la constante existe deja dans le pool
    void *value = hashmap_get(cpu->constant_pool, operand);
    if (value) {
        return value;  // Retourner la valeur existante
    }
    
    int *new_value = (int *)malloc(sizeof(int));
    if (!new_value) return NULL;
    
    
    *new_value = atoi(operand);
    
    // Ajouter la valeur au pool de constantes
    hashmap_insert(cpu->constant_pool, operand, new_value);
    
    return new_value;
}

void *register_addressing(CPU *cpu, const char *operand) {
    if (!cpu || !operand) return NULL;
    
    // Verifier si l operande correspond a un registre
    if (!matches("^(AX|BX|CX|DX)$", operand)) {
        return NULL;  // Ce nest pas le bon  un adressage
    }
    
    // Recuperer la valeur du registre
    return hashmap_get(cpu->context, operand);
}

void *memory_direct_addressing(CPU *cpu, const char *operand) {
    if (!cpu || !operand) return NULL;
    
    // Verifier si loprand correspond a une adresse memoire directe [n]
    if (!matches("^\\[[0-9]+\\]$", operand)) {
        return NULL;  // Ce n'est pas un adressage direct 
    }
    
    // supprimer les crochets
    char address_str[32];
    strncpy(address_str, operand + 1, strlen(operand) - 2);
    address_str[strlen(operand) - 2] = '\0';
    // Convertir ladresse en entier
    int address = atoi(address_str);
    
    // acceder à la valeur dans DS
    return load(cpu->memory_handler,"DS", address);
}

void *register_indirect_addressing(CPU *cpu, const char *operand) {
    if (!cpu || !operand) return NULL;
    
    // Verifier si l'opérande correspond a un registre entre crochets [REG]
    if (!matches("^\\[(AX|BX|CX|DX)\\]$", operand)) {
        return NULL;  //  pas un adressage indirect par registre
    }
    
    //supprimer les crochets
    char reg_name[3];
    strncpy(reg_name, operand + 1, strlen(operand) - 2);
    reg_name[strlen(operand) - 2] = '\0';
    
    //  la valeur du registre
    int *reg_value = (int *)hashmap_get(cpu->context, reg_name);
    if (!reg_value) return NULL;
    
    // Utiliser cette valeur comme adresse dans DS
    return load(cpu->memory_handler, "DS", *reg_value);
}

void *resolve_addressing(CPU *cpu, const char *operand) {
    if (!cpu || !operand) return NULL;
    
    void *result;
    
    result = immediate_addressing(cpu, operand);
    if (result) return result;
    
    result = register_addressing(cpu, operand);
    if (result) return result;
    
    result = memory_direct_addressing(cpu, operand);
    if (result) return result;
    
    result = register_indirect_addressing(cpu, operand);
    if (result) return result;
    
    // Aucun mode d adressage ne correspond
    fprintf(stderr, "Mode d'adressage non reconnu pour l'opérande: %s\n", operand);
    return NULL;
}

void handle_MOV(CPU *cpu, void *src, void *dest) {
    if (!cpu || !src || !dest) return;
    
    // Copier la valeur de la source vers la destination
    *(int *)dest = *(int *)src;
}

CPU *setup_test_environment() {
    CPU *cpu = cpu_init(1024);
    if (!cpu) {
        printf("Erreur : CPU initialization failed\n");
        return NULL;
    }

    int *ax = (int *) hashmap_get(cpu->context, "AX");
    int *bx = (int *) hashmap_get(cpu->context, "BX");
    int *cx = (int *) hashmap_get(cpu->context, "CX");
    int *dx = (int *) hashmap_get(cpu->context, "DX");

    *ax = 3;
    *bx = 1;
    *cx = 33;
    *dx = 0;
    create_segment(cpu->memory_handler,"DS",0, 100);
    // Initialiser le segment de données avec des valeurs de test
    for (int i = 0; i < 10; i++) {
        int *value = (int *) malloc(sizeof(int));
            *value = i * 10 + 5; // Valeurs 5, 15, 25, ...
            store(cpu->memory_handler,"DS", i, value);
        }
    printf("Test environment initialized.\n");
    return cpu;
}


/*int main() {
    CPU *cpu = setup_test_environment();
    if (!cpu) {
        return 1;
    }

    // Test 1: Adressage immédiat (par exemple, l'adresse 42)
    int immediate_value = 42;
    void *immediate_dest = malloc(sizeof(int));
    handle_MOV(cpu, &immediate_value, immediate_dest);
    printf("Immediate value copied: %d\n", *(int*)immediate_dest);

    // Test 2: Adressage par registre (par exemple, AX)
    int *ax = (int *) hashmap_get(cpu->context, "AX");
    int *ax_dest = malloc(sizeof(int));
    handle_MOV(cpu, ax, ax_dest);
    printf("AX value copied: %d\n", *ax_dest);

    // Test 3: Adressage direct (par exemple, [0] dans le segment de données)

    int *data_value = (int *) memory_direct_addressing(cpu, "[0]");
    int *data_dest = malloc(sizeof(int));
    handle_MOV(cpu, data_value, data_dest);
    printf("Direct memory value copied: %d\n", *data_dest);

    // Test 4: Adressage indirect par registre (par exemple, [BX] dans le segment de données)
    int *source= (int *) register_indirect_addressing(cpu, "[BX]");
    int *destination = malloc(sizeof(int));
    handle_MOV(cpu, source, destination);
    printf("Indirect memory value copied: %d\n", *destination);
    // Libération des ressources
    cpu_destroy(cpu);
    free(immediate_dest);
    free(ax_dest);
    free(data_dest);
    free(destination);
    return 0;
}*/