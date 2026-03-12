#include <stdio.h>
#include <stdlib.h>
#include "s.h"
#include <string.h>

MemoryHandler *memory_init(int size){
    MemoryHandler*res=malloc(sizeof(MemoryHandler));
    res->total_size=size;
    Segment*l=malloc(sizeof(Segment));
    l->start=0;
    l->size=size;
    l->next=NULL;
    res->free_list=l;
    res->allocated=hashmap_create();
    void**memory=malloc(sizeof(void*)*size);
        for(int i=0;i<size;i++){
            memory[i]=NULL;
        }
    res->memory=memory;
    return res;
}

Segment* find_free_segment(MemoryHandler* handler, int start, int size, Segment** prev){
    Segment*l=handler->free_list;
    Segment*p=l;
    *prev=NULL;
    if(!l){
        printf("la list est vide\n");
        return NULL;
    }
    if(p->start <= start && p->start + p->size >= start+size){
        return p;
    }
    while(p->next){
        if(p->next->start <= start && p->next->start + p->next->size >= start+size){
            *prev=p;
            return p->next;
        }
        p=p->next;
    }
    return NULL;
}

int create_segment(MemoryHandler *handler, const char *name,int start, int size){
    Segment*prev;
    Segment*seg=find_free_segment(handler,start,size,&prev);
    if(!seg){
        printf("l allocation a echoue\n");
        return 1;
    }
    Segment *nv_segment = malloc(sizeof(Segment));
    nv_segment->start = start;
    nv_segment->size = size;
    nv_segment->next = NULL;
    hashmap_insert(handler->allocated,name,nv_segment);
    Segment *seg1=NULL;
    Segment *seg2=NULL;

    if (start > seg->start) {  // Il y a un espace libre avant seg
        seg1 = malloc(sizeof(Segment));
        seg1->start = seg->start;
        seg1->size = start - seg->start;
    }
    if (start + size < seg->start + seg->size) {  // Il y a un espace libre après
        seg2 = malloc(sizeof(Segment));
        seg2->start = start + size;
        seg2->size = (seg->start + seg->size) - (start + size);
    }
    if(!prev){
        handler->free_list = seg1 ? seg1 : seg2;
    } else {
        prev->next = seg1 ? seg1 : seg2;
    }
    if (seg1) {
        seg1->next = seg2;
    }
    if (seg2) {
        seg2->next = seg->next;
    }
    free(seg);
    return 0;
}


int remove_segment(MemoryHandler *handler, const char *name){
    Segment *tmp=hashmap_get(handler->allocated, name);
    if (!tmp) {
        printf("Le segment '%s' n'existe pas.\n", name);
        return 1;
    }
    Segment*nv_seg=malloc(sizeof(Segment));
    nv_seg->start=tmp->start;
    nv_seg->size=tmp->size;
    hashmap_remove(handler->allocated,name);
    free(tmp);
    Segment *prev = NULL, *current = handler->free_list;
    while (current && current->start < nv_seg->start) {
        prev = current;
        current = current->next;
    }
    nv_seg->next = current;
    if (prev) {
        prev->next = nv_seg;
    } else {
        handler->free_list = nv_seg;
    }
    if (prev && prev->start + prev->size == nv_seg->start) {
        prev->size =prev->size+nv_seg->size;
        prev->next = nv_seg->next;
        free(nv_seg);
        nv_seg = prev;
    }

    if (current && nv_seg->start + nv_seg->size == current->start) {
        nv_seg->size=nv_seg->size+current->size;
        nv_seg->next = current->next;
        free(current);
    }
    return 0;
}

void destroy_mem(MemoryHandler*m){
    destroy_value(m->allocated);
    hashmap_destroy(m->allocated);
    Segment*l=m->free_list;
    while (l) {
      Segment*var=l->next;
      free(l);
      l=var;
    }
    void **tab=m->memory;
    for(int i=0;i<m->total_size;i++){
      free(tab[i]);
    }
    free(tab);
    free(m);
  }

/*int main(){
    MemoryHandler*res=memory_init(10284);
    printf(" %d\n",res->free_list->size);
    create_segment(res,"si",200,100);
    printf(" %d\n",res->free_list->size);
    printf(" %d\n",res->free_list->next->size);
    create_segment(res,"sisi",100,50);
    remove_segment(res,"si");
    remove_segment(res,"sisi");
    printf(" %d\n",res->free_list->size);
    destroy_mem(res);
    return 1;
}*/
