#include <stdio.h>
#include <stdlib.h>
#include "s.h"
#include <string.h>
#include <ctype.h>
int verifierUnMot(const char *chaine) {
  while (*chaine != '\0' && *chaine !='\n') {
      if (!isalnum(*chaine)) {
          return 0;
      }
      chaine++;
  }
  return 1;
}

Instruction *parse_data_instruction(const char *line, HashMap*memory_locations){
    if(!line || strcmp(line, "") == 0){
      printf("la ligne est vide \n");
      return NULL;
    }
    Instruction *res=malloc(sizeof(Instruction));
    char*tmp=strdup(line);
    char*tmptmp=tmp;
    char*nomvar=malloc(sizeof(char)*100);
    char*var2=malloc(sizeof(char)*100);
    char*var3=malloc(sizeof(char)*100);
    nomvar[0]='\0';
    var2[0]='\0';
    var3[0]='\0';
    int static nb=0;
    int *nb_ptr = malloc(sizeof(int));
    *nb_ptr =nb;
    while (*tmp!=' ' && *tmp != '\0'){
            strncat(nomvar, tmp, 1);
            tmp++;
    }
    tmp++;
    while (*tmp!=' ' && *tmp != '\0'){
            strncat(var2, tmp, 1);
            tmp++;
    }
    tmp++;
    strcat(var3,tmp);
    res->mnemonic = strdup(trim(nomvar));
    res->operand1 = strdup(trim(var2));
    res->operand2 = strdup(trim(var3));
    hashmap_insert(memory_locations,res->mnemonic,nb_ptr);
    char*var33=var3;
    if(verifierUnMot(var3)){
      nb++;
    }else{
      while (*var3!=' ' && *var3!= '\0' && *var3!='\n') {
        if(*var3 == ','){
          var3++;
          nb++;
        }else{
          var3++;
        }
      }
      nb++;
    }
    free(nomvar);
    free(var2);
    free(tmptmp);
    free(var33);
    return res;
}

Instruction *parse_code_instruction(const char *line, HashMap*labels, int code_count){
    if(!line || strcmp(line, "") == 0){
      printf("la ligne est vide \n");
      return NULL;
    }
    Instruction *res=malloc(sizeof(Instruction));
    char*tmp=strdup(line);
    char*tmptmp=tmp;
    char*nomvar=malloc(sizeof(char)*100);
    char*var2=malloc(sizeof(char)*100);
    int*nb=malloc(sizeof(int));
    *nb=code_count;
    tmp=strtok(tmp,":");
    if( strcmp(tmp,line) != 0){
          hashmap_insert(labels,tmp,nb);
          tmp=strtok(NULL,":");
          tmp++;
    }
    tmp=strtok(tmp," ,");
    strcpy(nomvar,tmp);
    tmp=strtok(NULL," ,");
    strcpy(var2,tmp);
    tmp=strtok(NULL," ,");
    if(tmp){
      res->operand2 = strdup(trim(tmp));
    } else {
      res->operand2 = strdup("");
    }    
    res->mnemonic = strdup(trim(nomvar));
    if(var2){
      res->operand1 = strdup(trim(var2));
    }else{
      res->operand1 = strdup("");
    }
    free(nomvar);
    free(var2);
    free(tmptmp);
      return res;
}
/*version optimisee Instruction *parse_code_instruction(const char *line, HashMap *labels, int code_count) {
    if (!line || strcmp(line, "") == 0) {
        printf("la ligne est vide \n");
        return NULL;
    }

    Instruction *res = malloc(sizeof(Instruction));
    char *tmp = strdup(line);
    char *original = tmp;  // pour le free

    int *nb = malloc(sizeof(int));
    *nb = code_count;

    tmp = strtok(tmp, ":");
    if (strcmp(tmp, line) != 0) {
        hashmap_insert(labels, tmp, nb);
        tmp = strtok(NULL, ":");
        tmp++; // skip espace initial après ':'
    }

    tmp = strtok(tmp, " ,");
    res->mnemonic = strdup(tmp);

    tmp = strtok(NULL, " ,");
    res->operand1 = strdup(tmp);

    tmp = strtok(NULL, " ,");
    if (tmp) {
        res->operand2 = strdup(tmp);
    } else {
        res->operand2 = strdup("");
    }

    free(original);
    return res;
}
*/

ParserResult *parse(const char *filename){
    ParserResult*res=calloc(1,sizeof(ParserResult));
    res->labels=hashmap_create();
    res->memory_locations=hashmap_create();
    Instruction**tab=calloc(150,sizeof(Instruction*));
    Instruction**tab2=calloc(150,sizeof(Instruction*));
    res->data_instructions=tab;
    res->code_instructions=tab2;
    res->data_count=0;
    res->code_count=0;
    FILE *f=fopen(filename,"r");
    char ligne[256];
    int code=0;
    fgets(ligne,256,f);
    if(strncmp(".DATA", ligne, 5) != 0) {
      printf("le format du ficher est deg \n");
      return NULL;
    }
    while(fgets(ligne,sizeof(ligne),f)){
        if(strncmp(".CODE",ligne,5)==0){
          code=1;
          continue;
        }
        if(code==1){
          Instruction *inst = parse_code_instruction(ligne, res->labels, res->code_count);
          if (inst) {
              tab2[res->code_count] = inst;
              res->code_count++;
          }else{
            printf("ereur pointeur null du code\n");
          }
          continue;
        }else{
          Instruction*inst=parse_data_instruction(ligne,res->memory_locations);
          if (inst) {
            tab[res->data_count] = inst;
            res->data_count++;
        }else{
          printf("ereur pointeur null du data\n");
        }
        }
    }
    fclose(f);
    return res;
}
void afficher_parser_result(ParserResult *res) {
  // Affichage des labels
  printf("Labels:\n");
  affichage(res->labels);

  // Affichage des memory locations
  printf("Memory Locations:\n");
  affichage(res->memory_locations);

  // Affichage des compteurs de données et de code
  printf("data: %d\ncode: %d\n", res->data_count, res->code_count);

  // Affichage des instructions .DATA
  printf("Affichage des instructions .DATA \n \n");
  Instruction **tab = res->data_instructions;
  for (int i = 0; i < res->data_count; i++) {
      printf("mnemonic: %s  ", tab[i]->mnemonic);
      printf("operand1: %s  ", tab[i]->operand1);
      printf("operand2: %s\n", tab[i]->operand2);
  }
  printf("Affichage des instructions .CODE\n \n");
  // Affichage des instructions .CODE
  Instruction **tab2 = res->code_instructions;
  for (int i = 0; i < res->code_count; i++) {
      printf("mnemonic: %s  ", tab2[i]->mnemonic);
      printf("operand1: %s  ", tab2[i]->operand1);
      printf("operand2: %s\n", tab2[i]->operand2);
  }
}


void free_parser_result(ParserResult *res){
    destroy_value(res->labels);
    destroy_value(res->memory_locations);
    hashmap_destroy(res->labels);
    hashmap_destroy(res->memory_locations);
    Instruction**tab=res->code_instructions;
    Instruction**tab2=res->data_instructions;
    for(int i=0;i<res->code_count;i++){
        free(tab[i]->mnemonic);
        free(tab[i]->operand1);
        free(tab[i]->operand2);
        free(tab[i]);
    }
    free(tab);
    for(int i=0;i<res->data_count;i++){
        free(tab2[i]->mnemonic);
        free(tab2[i]->operand1);
        free(tab2[i]->operand2);
        free(tab2[i]);
    }
    free(tab2);
    free(res);
} 


/*int main(){
  ParserResult *res=parse("testo.txt");
  afficher_parser_result(res);
  free_parser_result(res);
  return 0;
}*/