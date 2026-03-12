#include <stdio.h>
#include <stdlib.h>
#include "s.h"
#include <string.h>

// Fonction de hachage simple
unsigned long simple_hash(const char *str){
    int res=0;
    while(*str!='\0'){
      res+=(int)(*str);  // Additionner les valeurs ASCII des caractères
      str++;
    }
    return (res%SIZE);  // Retourner l'indice modulo SIZE
}

// Création de la table de hachage
HashMap *hashmap_create(){
    HashMap*res=malloc(sizeof(HashMap));
    res->size=0;
    res->table=malloc(sizeof(HashEntry)*SIZE);
    HashEntry*tab=res->table;
    for(int i=0;i<SIZE;i++){
      tab[i].key=NULL;  // Initialiser les clés et valeurs à NULL
      tab[i].value=NULL;
    }
    return res;
}

// Insérer une clé et sa valeur
int hashmap_insert(HashMap *map, const char *key, void *value){
    int indice=simple_hash(key);
    HashEntry*tab=map->table;
    if( tab[indice].key==NULL || tab[indice].value==TOMBSTONE ){
      tab[indice].key=strdup(key);  // Allouer et copier la clé
      tab[indice].value=value;  // Assigner la valeur
      map->size=map->size+1;
      return indice;
    }

    int i=indice;
    while(i<SIZE){
      if( tab[i].key==NULL || tab[i].key==TOMBSTONE ){
        tab[i].key=strdup(key);
        tab[i].value=value;
        map->size=map->size+1;
        return i;
      }
      i++;
    }

    i=0;
    while(i<indice){
      if( tab[i].key==NULL || tab[i].key==TOMBSTONE ){
        tab[i].key=strdup(key);
        tab[i].value=value;
        map->size=map->size+1;
        return i;
      }
      i++;
    }

    printf("la table est pleine\n");
    return -1;
}

// Récupérer la valeur associée à la clé
void*hashmap_get(HashMap*map,const char*key){
  unsigned long index=simple_hash(key);
  unsigned long i=index;
  while(map->table[i].key!=NULL){
    if(strcmp(map->table[i].key,key)==0){
      return map->table[i].value;
    }
    i=(i+1)% SIZE;
    if(i==index){
      printf("l'element n'est pas dans la table\n");
        return NULL;
    }
  }
  return NULL;
}

// Supprimer une clé de la table (marquer comme TOMBSTONE)
int hashmap_remove(HashMap *map, const char *key){
  int indice=simple_hash(key);
    HashEntry*tab=map->table;
    if(strcmp(tab[indice].key, key) == 0 ){
      tab[indice].value=TOMBSTONE;
      map->size=map->size-1;
      return 1;
    }

    int i=indice;
    while(i<SIZE){
      if( strcmp(tab[i].key, key) == 0){
        tab[i].value=TOMBSTONE;
        map->size=map->size-1;
        return 1;
      }
      i++;
    }

    i=0;
    while(i<indice){
      if( strcmp(tab[i].key, key) == 0 ){
        tab[i].value=TOMBSTONE;
        map->size=map->size-1;
        return 1;
      }
      i++;
    }
    printf(" on a pas trouve l element \n");
    return 0;
}

// Détruire la table de hachage
void hashmap_destroy(HashMap *map){
  HashEntry*tab=map->table;
  for(int i=0;i<SIZE;i++){
      if (tab[i].key != NULL ) {
          free(tab[i].key);  // Libérer les clés
      }
  }
  free(tab);  // Libérer la table
  free(map);  // Libérer la structure HashMap
}

// Afficher les clés et valeurs
void affichage(HashMap *map){
    if(map==NULL){
        printf("le pointeur est null");
        return;
    }
    HashEntry*tab=map->table;
    for(int i=0;i<SIZE;i++){
        if(tab[i].key && tab[i].value !=TOMBSTONE){
          int*p=tab[i].value;
          char*s=tab[i].key;
          printf("cle :%s ",s);  // Afficher la clé
          printf("valeur:%d\n",*p);  // Afficher la valeur associée
        }
    }
}

void destroy_value(HashMap *map){
  /*je vais utiliser cette fonction plutard pour liberer les nb_ptr dansle 3 eme exo */
  HashEntry*tab=map->table;
  for(int i=0;i<SIZE;i++){
      if (tab[i].key != NULL && tab[i].value != NULL && tab[i].value!=TOMBSTONE) {
          free(tab[i].value); 
      }
  }
} 
// les code est 100% ecrit par nous j ai juste ajoute des commentaires avec chatgbt MERCIII :) 


/*int main() {
  int value1 = 10;
  int value2 = 3;
  int value3 = 0;
  HashMap*res=hashmap_create();
  printf("%d\n",hashmap_insert(res,"Yasmine",&value1));
  printf("%d\n",hashmap_insert(res,"Anis",&value2));
  printf("%d\n",hashmap_insert(res,"Liao",&value3));
  printf("______\n");
  affichage(res);
  printf("______\n");
  int *p=hashmap_get(res,"Liao");
  printf("%d\n",*p);
  printf("______\n");
  hashmap_remove(res,"Liao");
  affichage(res);
  hashmap_destroy(res);
  return 0;
}*/
