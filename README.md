# Simulateur de CPU en C

Projet universitaire — Sorbonne Université  
**Anis SAFAR & Yasmine SIDI AHMED**

---

## Description

Simulateur simplifié d'un processeur (CPU) développé en langage C.  
Le projet reproduit les mécanismes fondamentaux d'un CPU réel : gestion des registres, accès mémoire, parsing d'un fichier assembleur et exécution d'instructions.

---

## Architecture du projet

```
cpu-emulator/
├── hashmap.c / hashmap.h     # Table de hachage (gestion clé-valeur)
├── memory.c                  # Gestionnaire de mémoire (segments, allocation)
├── parser.c                  # Parser de fichier assembleur (.DATA / .CODE)
├── cpu_core.c                # Initialisation du CPU, registres, variables
├── addressing.c              # Modes d'adressage (immédiat, registre, direct, indirect)
├── executor.c                # Exécution des instructions (MOV, ADD, JMP, PUSH, POP...)
├── stack.c                   # Gestion de la pile (push / pop)
├── memory_strategy.c         # Segment ES + stratégies d'allocation (first-fit, best-fit, worst-fit)
└── test_program.asm          # Programme assembleur de test
```

---

## Fonctionnalités

- **Table de hachage** — structure clé-valeur avec gestion des collisions par sondage linéaire
- **Gestionnaire mémoire** — allocation/désallocation dynamique de segments mémoire
- **Parser assembleur** — lecture et analyse de fichiers `.asm` avec sections `.DATA` et `.CODE`
- **CPU** — registres (AX, BX, CX, DX, IP, SP, BP), segments (CS, DS, SS, ES)
- **Modes d'adressage** — immédiat, registre, mémoire directe `[n]`, registre indirect `[REG]`
- **Jeu d'instructions** — MOV, ADD, SUB, CMP, JMP, JZ, PUSH, POP
- **Pile** — push/pop avec détection de dépassement (overflow / underflow)
- **Stratégies d'allocation** — first-fit, best-fit, worst-fit pour le segment ES

---

## Compilation

```bash
gcc -o cpu hashmap.c memory.c parser.c cpu_core.c addressing.c executor.c stack.c memory_strategy.c -lm
```

---

## Utilisation

```bash
./cpu
```

Le programme charge le fichier `test_program.asm`, initialise le CPU, alloue les variables de la section `.DATA`, puis exécute les instructions de la section `.CODE` pas à pas.

- Appuyer sur **Entrée** pour avancer à l'instruction suivante
- Appuyer sur **q** pour quitter l'exécution

---

## Exemple de programme assembleur (`test_program.asm`)

```asm
.DATA
    x DW 5, 10, 15

.CODE
    MOV AX, 3
    MOV BX, [x]
    ADD AX, BX
```

---

## Compétences mises en oeuvre

- Langage C (pointeurs, allocation dynamique, structures)
- Gestion mémoire manuelle et détection de fuites (Valgrind)
- Structures de données : tables de hachage, listes chaînées, segments
- Architecture des systèmes et simulation de bas niveau
- Parsing de fichiers et traitement de chaînes de caractères

---

## Auteurs

| Nom | Université |
|-----|------------|
| Anis SAFAR | Sorbonne Université |
| Yasmine SIDI AHMED | Sorbonne Université |
