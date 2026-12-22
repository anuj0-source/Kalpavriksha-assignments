#include<stdio.h>
#include<stdlib.h>
#include<string.h>
#include<limits.h>
#define LOAD_FACTOR 0.75

typedef struct QNode QNode;
typedef struct Node Node;

struct QNode{
    int key;
    char value[1000];
    QNode *prev;
    QNode *next;
};

struct Node{
    int key;
    QNode *node;
    Node *next;
};

typedef struct HashMap{
    int capacity;
    Node **bucket;
    int size;
}HashMap;

typedef struct Cache{
    int capacity;
    int size;
    QNode *head;
    QNode *tail;
}Cache;

int hash(HashMap *map, int key){
    if(map == NULL || map->capacity <= 0) return -1;

    unsigned int value = (unsigned int)key;

    return value % map->capacity;
}

QNode *containsKey(HashMap *map,int key){
    if(map == NULL) return NULL;

    int indx=hash(map,key);

    Node *curr=*(map->bucket + indx);

    while(curr){
        if(curr->key == key) return curr->node;
        
        curr=curr->next;
    }

    return NULL;
}

void removeKey(HashMap *map,int key){
    if(map == NULL) return;

    int indx=hash(map,key);

    Node *curr=*(map->bucket + indx);
    Node *prev=NULL;

    while(curr && curr->key != key){
        prev=curr;
        curr=curr->next;
    }

    if(!curr) return;

    if(prev == NULL){
        *(map->bucket + indx)=curr->next;
    }
    else{
        prev->next=curr->next;
    }

    free(curr);
    map->size--;
}

void put(HashMap *map,int key,QNode *val){
    if(map == NULL) return;

    int indx=hash(map,key);

    Node *temp=*(map->bucket + indx);

    Node *new=malloc(sizeof(Node));
    new->next=NULL;
    new->key=key;
    new->node=val;

    if(temp) new->next=temp;
    *(map->bucket + indx)=new;

    map->size++;
}

int putFirst(Cache *cache,QNode *existing){
    if(cache->head == existing) return 1;

    if(existing->prev) existing->prev->next=existing->next;

    if(existing->next) existing->next->prev=existing->prev;

    if(cache->tail == existing) cache->tail=existing->prev;

    existing->prev=NULL;
    existing->next=cache->head;
    cache->head->prev=existing;
    cache->head=existing;

    return 1;
}

int cachePut(int key,char val[],Cache *cache,HashMap *map){

    QNode *existing=containsKey(map,key);

    if(existing){
        strcpy(existing->value,val);

        return putFirst(cache,existing);
    }

    if(cache->size >= cache->capacity){
        QNode *evicting=cache->tail;
        removeKey(map,evicting->key);

        if(evicting->prev) evicting->prev->next=NULL;
        else cache->head=NULL;
        cache->tail=evicting->prev;

        free(evicting);

        cache->size--;
    }

    QNode *newQ=malloc(sizeof(QNode));

    if(!newQ) return 0;

    newQ->key=key;
    strcpy(newQ->value,val);
    newQ->next=cache->head;
    newQ->prev=NULL;

    if(cache->head) cache->head->prev=newQ;
    else cache->tail=newQ;

    cache->head=newQ;

    cache->size++;

    put(map,key,newQ);

    return 1;
}

QNode *get(HashMap *map,Cache *cache,int key){
    if(map == NULL) return NULL;

    QNode *node=containsKey(map,key);

    if(node){
        int res=putFirst(cache,node);
        if(!res) return NULL;
        return node;
    }

    return NULL;
}

Cache createCache(int capacity){
    Cache cache;
    cache.capacity=capacity;
    cache.size=0;
    cache.head=cache.tail=NULL;

    return cache;
}

HashMap Map(int capacity){
    HashMap map;
    map.size=0;
    int mapCap=(int) (capacity / LOAD_FACTOR) + 1;
    map.bucket=calloc(mapCap,sizeof(Node*));
    map.capacity=mapCap;
    
    return map;
}

void freeEverything(HashMap map){
    int cap=map.capacity;

    for(int i=0; i < cap; i++){
        Node *curr=*(map.bucket + i);

        while(curr){
            Node *temp=curr;
            curr=curr->next;

            free(temp->node);
            free(temp);
        }
    }

    free(map.bucket);
}

int main(void){

    Cache cache;
    HashMap map;
    int isInitialized=0;

    while(1){
        char input[2000]={'\0'};

        if(fgets(input, sizeof(input) - 1, stdin) == NULL) break;
        input[strcspn(input,"\n")]='\0';

        int indx=0;

        while(input[indx] == ' ') indx++;

        char oper[100]={'\0'};
        int j=0;

        while(j < 99 && input[indx] != ' ' && input[indx] != '\0') oper[j++]=input[indx++];
        while(input[indx] == ' ') indx++;

        if(strcmp(oper,"createCache") == 0){
            if(input[indx] == '\0'){
                printf("Please enter the capacity to initialize the cache.\n");
                continue;
            }

            int cap=0;

            while(input[indx] >= 48 && input[indx] <= 57){
                cap=cap * 10 + input[indx++] - 48;

                if(cap > 1000) break;
            }

            if(cap <= 0 || cap > 1000){
                printf("Cache capacity can only be in range 1 to 1000 (Inclusive).\n");
                continue;
            }

            if(isInitialized){
                printf("Cache is already initialized, can't initialize again.\n");
                continue;
            }

            cache=createCache(cap);
            map=Map(cap);

            isInitialized=1;
        }
        else if(strcmp(oper,"put") == 0){
            if(input[indx] == '\0'){
                printf("Please enter Key and Value to put into the cache.\n");
                continue;
            }

            int key=0;
            int error=0;

            if(input[indx] < 48 || input[indx] > 57){
                printf("Please enter key to put into the cache.\n");
                continue;
            }

            while(input[indx] >= 48 && input[indx] <= 57){
                if((long long) key * 10 + input[indx] - 48 > INT_MAX){
                    error=1;
                    break;
                }
                key=key * 10 + input[indx] - 48;

                indx++;
            }

            if(error){
                printf("Please enter a valid key.\n");
                continue;
            }

            while(input[indx] == ' ') indx++;
            if(input[indx] == '\0'){
                printf("Please enter Value to put into the cache.\n");
                continue;
            }

            char value[1000]={'\0'};
            j=0;

            while(j < 999 && input[indx] != ' ' && input[indx] != '\0'){
                value[j++]=input[indx++];
            }

            if(j == 999 && input[indx] != '\0' && input[indx] != ' '){
                printf("Please enter a valid Value.\n");
                continue;
            }

            while(input[indx] == ' ') indx++;

            if(input[indx] != '\0'){
                printf("Please enter a valid command.\n");
                continue;
            }

            if(!isInitialized){
                printf("Initialize the cache first.\n");
                continue;
            }

            cachePut(key,value,&cache,&map);

        }
        else if(strcmp(oper,"get") == 0){
            if(input[indx] == '\0'){
                printf("Please enter Key to get the value from the cache.\n");
                continue;
            }

            int key=0;
            int error=0;

            while(input[indx] >= 48 && input[indx] <= 57){
                if((long long) key * 10 + input[indx] - 48 > INT_MAX){
                    error=1;
                    break;
                }
                key=key * 10 + input[indx] - 48;

                indx++;
            }

            if(error){
                printf("Please enter a valid key.\n");
                continue;
            }

            while(input[indx] == ' ') indx++;

            if(input[indx] != '\0'){
                printf("Please enter a valid command.\n");
                continue;
            }

            if(!isInitialized){
                printf("Initialize the cache first to get any value.\n");
                continue;
            }

            QNode *node=get(&map,&cache,key);
            if(node) printf("%s\n",node->value);
            else printf("NULL\n");
        }
        else if(strcmp(oper,"exit") == 0){
            if(input[indx] != '\0'){
                printf("Please enter a valid command.\n");
                continue;
            }
            

            if(isInitialized) freeEverything(map);
            return 0;
        }
        else{
            printf("Please enter a valid command.\n");
        }

    }
}