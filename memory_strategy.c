#include<stdlib.h>
#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include "s.h"

void* segment_override_addressing(CPU* cpu, const char* operand){
    if (cpu == NULL || operand == NULL) {
        return NULL;
    }
    //on verifie la forme  [SEGMENT:REGISTRE]
    if (!matches("^\\[([A-Z]{2}):([A-Z]{2})\\]$", operand)) {
        return NULL;
    }

    char segment[3];
    char reg[3];

    // Ignorer le crochet ouvrant, lire 2 lettres, un :, puis 2 autres lettres
    // Exemple : [DS:AX] → DS et AX
    sscanf(operand, "[%2[A-Z]:%2[A-Z]]", segment, reg);
    segment[2] = '\0';
	  reg[2] = '\0';

     //on recupere  la valeur du registre
     int* reg_val = hashmap_get(cpu->context, reg);
     if (!reg_val) {
         printf("[ERROR] Register '%s' not found\n", reg);
         return NULL;
     }
     // la meme pour la valeur du segment
     Segment* seg = hashmap_get(cpu->memory_handler->allocated, segment);
     if (!seg) {
         printf("[ERROR] Segment '%s' not found\n", segment);
         return NULL;
     }
     //on verifie que l'adresse dans le registre est dans les bornes du segment
    if (*reg_val < 0 || *reg_val >= seg->size) {
        printf("[ERROR] OUT OF BOUND access in segment '%s' at offset %d\n", segment, *reg_val);
        return NULL;
    }
    return load(cpu->memory_handler, segment, *reg_val);
}


int find_free_address_strategy(MemoryHandler *handler, int size, int strategy) {
    if (handler == NULL || size <= 0) {
        return -1;
    }

    int adresse_selectionnee = -1;
    Segment *courant = handler->free_list;
    int meilleure_taille = (strategy == 1) ? __INT_MAX__ : -1;

    while (courant) {
        if (courant->size >= size) {
            switch (strategy) {
                case 0:
                    // First-fit
                    return courant->start;
                case 1:
                    // Best-fit
                    if (courant->size < meilleure_taille) {
                        meilleure_taille = courant->size;
                        adresse_selectionnee = courant->start;
                    }
                    break;
                case 2:
                    // Worst-fit
                    if (courant->size > meilleure_taille) {
                        meilleure_taille = courant->size;
                        adresse_selectionnee = courant->start;
                    }
                    break;
                default:
                    return -1;
            }
        }
        courant = courant->next;
    }

    return (adresse_selectionnee >= 0) ? adresse_selectionnee : -1;
}

// Alloue ou réinitialise le segment extra 'ES' en fonction de AX (taille) et BX (stratégie)
int alloc_es_segment(CPU *cpu) {
    if (cpu == NULL) return -1;
    // Si un ES existait, on le libère d'abord
    if (hashmap_get(cpu->memory_handler->allocated, "ES") != NULL) {
        free_es_segment(cpu);
    }

    //Récupère AX = taille, BX = stratégie, ZF et ES
    int *AX = hashmap_get(cpu->context, "AX");
    int *BX = hashmap_get(cpu->context, "BX");
    int *ZF = hashmap_get(cpu->context, "ZF");
    int *ES = hashmap_get(cpu->context, "ES");

    if (AX == NULL || BX == NULL || ZF == NULL || ES == NULL) {
        printf("[ERROR] Registres manquants\n");
        return -1;
    }

    int taille = *AX;
    int strategie = *BX;

    // Valider la demande
    if (taille <= 0 || taille > cpu->memory_handler->total_size) {
        *ZF = 1;
        fprintf(stderr, "[ERROR] Taille invalide: %d\n", taille);
        return -1;
    }

    int adresse_libre = find_free_address_strategy(cpu->memory_handler, taille, strategie);
    if (adresse_libre == -1) {
        *ZF = 1;
        printf("[ERROR] Aucun segment libre disponible\n");
        return -1;
    }

    if (create_segment(cpu->memory_handler, "ES", adresse_libre, taille) !=0) {
        *ZF = 1;
        printf("[ERROR] Échec de la création du segment ES\n");
        return -1;
    }


    // On utilise malloc pour chaque int afin que chaque case soit allouée dynamiquement.
    // Un int local ne conviendrait pas, car la valeur serait stockée dans la pile de la fonction
    // et deviendrait invalide dès la sortie de cette fonction.
    for (int offset = 0; offset < taille; offset++) {
        int *cell = malloc(sizeof(int));
        if (!cell) {
            fprintf(stderr, "[ERROR] Allocation échouée lors de l'initialisation ES\n");
            return -1;
        }
        *cell = 0;
        store(cpu->memory_handler, "ES", offset, cell);
    }

    *ES = adresse_libre;
    *ZF = 0;
    printf("[INFO] ES alloué @%d (taille %d)\n", adresse_libre, taille);
    return 0;
}

//Libere toute la mémoire allouée pour le segment ES et Supprime le segment de la table des segments alloués.
int free_es_segment(CPU *cpu) {
    if (cpu == NULL) return -1;

    // Récupérer l'adresse du registre ES
    int *es_reg = hashmap_get(cpu->context, "ES");
    if (es_reg == NULL || *es_reg == -1) {
        printf("[ERROR] Aucun segment ES alloué ou déjà libéré\n");
        return -1;
    }

    // Récupérer le segment ES dans la mémoire
    Segment *es_segment = hashmap_get(cpu->memory_handler->allocated, "ES");
    if (es_segment == NULL) {
        printf("[ERROR] Segment ES non trouvé dans la mémoire\n");
        return -1;
    }

    // Réinitialise chaque case à NULL sans libérer car géré ailleurs
    for (int i = 0; i < es_segment->size; i++) {
        void *address = load(cpu->memory_handler, "ES", i);
        if (address) {
            store(cpu->memory_handler, "ES", i, NULL);
    }
}


    // Supprimer le segment ES de la mémoire
    if (remove_segment(cpu->memory_handler, "ES") == 0) {
        *es_reg = -1; // Réinitialiser le registre ES
        return 0;
    } else {
        printf("[ERROR] Impossible de supprimer le segment ES\n");
        return -1;
    }
}


/*int main() {
    printf("=== Initialisation CPU ===\n");
    CPU *cpu = cpu_init(256); // Crée une mémoire de 256 cases

    // Configurer la taille du segment à allouer et la stratégie (best-fit)
    int *AX = hashmap_get(cpu->context, "AX");
    int *BX = hashmap_get(cpu->context, "BX");
    *AX = 20;
    *BX = 1;  // Best-fit

    printf("\n=== Allocation du segment ES ===\n");
    if (alloc_es_segment(cpu) == 0) {
        printf("[SUCCESS] Segment ES alloué\n");
    } else {
        printf("[FAILURE] Échec d'allocation du segment ES\n");
    }

    // Tester un accès à une adresse [ES:AX] (offset 0)
    printf("\n=== Test d'accès mémoire avec [ES:AX] ===\n");
    *AX = 0; // Offset dans ES
    int *val = (int *)segment_override_addressing(cpu, "[ES:AX]");
    if (val) {
        printf("[ACCESS] Valeur à [ES:AX] = %d\n", *val);
        *val = 42;
        printf("[MODIF] Valeur changée à 42\n");
    } else {
        printf("[ERROR] Accès échoué\n");
    }

    // Relire pour vérifier
    *AX = 0;
    val = (int *)segment_override_addressing(cpu, "[ES:AX]");
    if (val) {
        printf("[VERIFY] Valeur actuelle à [ES:AX] = %d\n", *val);
    }

    // Libération du segment ES
    printf("\n=== Libération du segment ES ===\n");
    if (free_es_segment(cpu) == 0) {
        printf("[SUCCESS] Segment ES libéré\n");
    } else {
        printf("[FAILURE] Échec de libération du segment ES\n");
    }
    cpu_destroy(cpu);
    // Nettoyage (optionnel)
    // À faire : libérer la mémoire du CPU et de son context
    return 0;
  }*/