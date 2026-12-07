#include<stdio.h>
#include<unistd.h>
#include<string.h>
#include<stdlib.h>

unsigned int timer=0;

typedef enum State{
    READY=1,
    WAITING,
    TERMINATED
}State;

typedef struct PCB{
    int pid;
    char name[101];
    State state;
    unsigned int burst_time;
    unsigned int ioStart;
    unsigned int ioDuration;
    unsigned int timeExecuted;
    unsigned int timeWaited;
}PCB;

typedef struct Node{
    int key;
    PCB *pcb;
    struct Node *next;
}Node;

typedef struct QNode{
    int pid;
    struct QNode *next;
}QNode;

typedef struct Map{
    int capacity;
    int size;
    Node **bucket;
}Map;

typedef struct ReadyQueue{
    QNode *front;
    QNode *rear;
}ReadyQueue;

typedef struct WaitingQueue{
    QNode *front;
    QNode *rear;
}WaitingQueue;

typedef struct TerminatedQueue{
    QNode *front;
    QNode *rear;
}TerminatedQueue;

int hash(Map *map,int key){
    int capacity=map->capacity;

    return key % capacity;
}

int containsKey(Map *map,int pid){
    if(map == NULL || map->size == 0) return 0;

    int indx=hash(map,pid);

    Node *curr=*(map->bucket + indx);

    while(curr){
        if(curr->key == pid) return 1;
        curr=curr->next;
    }

    return 0;
}

void put(Map *map,int key,PCB *pcb){
    if(map == NULL) return;

    int indx=hash(map,key);

    Node *curr=*(map->bucket + indx);

    Node *node=malloc(sizeof(Node));
    if(!node) return;
    node->key=key;
    node->pcb=pcb;
    node->next=NULL;

    if(curr) node->next=curr;
    
    *(map->bucket + indx)=node;

    map->size++;
}

PCB *get(Map *map,int key){
    if(map == NULL || map->size == 0) return NULL;

    int indx=hash(map,key);

    Node *curr=*(map->bucket + indx);

    while(curr){
        if(curr->key == key) return curr->pcb;
        curr=curr->next;
    }

    return NULL;
}

Map HashMap(int cap){
    Map map;
    cap = (int)(cap / 0.75) + 1;
    map.capacity=cap;
    map.size=0;
    map.bucket=calloc(cap , sizeof(Node *));

    return map;
}

PCB *createPCB(char name[],int pid,int burst_time,int ioStart,int ioDuration){
    PCB *pcb=malloc(sizeof(PCB));

    pcb->pid=pid;
    strcpy(pcb->name,name);
    pcb->burst_time=burst_time;
    pcb->ioStart=ioStart;
    pcb->ioDuration=ioDuration;
    pcb->state=READY;
    pcb->timeExecuted=pcb->timeWaited=0;

    return pcb;
}

void addToReady(ReadyQueue *rq,int pid,QNode *node){
    if(node == NULL) return;

    node->pid=pid;
    node->next=NULL;

    if(rq->front == NULL) rq->front=rq->rear=node;

    else rq->rear->next=node;

    rq->rear=node;
}

void addToWaiting(WaitingQueue *wq,int pid,QNode *node){
    if(node == NULL) return;

    node->pid=pid;
    node->next=NULL;

    if(wq->front == NULL) wq->front=wq->rear=node;

    else wq->rear->next=node;

    wq->rear=node;
}

void addToTerminated(TerminatedQueue *tq,int pid,QNode *node){
    if(node == NULL) return;

    node->pid=pid;
    node->next=NULL;

    if(tq->front == NULL) tq->front=tq->rear=node;

    else tq->rear->next=node;

    tq->rear=node;
}

void dequeueReady(ReadyQueue *rq){
    if(rq->front == NULL) return;

    rq->front=rq->front->next;
    if(rq->front == NULL) rq->rear=NULL;
}

Node *getKill(Map *killMap,int key){
    if(killMap == NULL) return NULL;

    int indx=hash(killMap,key);

    Node *curr=*(killMap->bucket + indx);

    Node *prev=NULL;

    Node *head=NULL;

    while(curr){
        if(curr->key == key){
            Node *node=calloc(1,sizeof(Node));
            node->key=curr->key;
            node->pcb=curr->pcb;

            if(head == NULL){
                head = node;
            }
            else{
                prev->next = node;
            }
            prev = node;
        }

        curr=curr->next;
    }

    if(prev) prev->next=NULL;

    return head;
}

void removeFromReady(ReadyQueue *rq,TerminatedQueue *tq,int pid){
    if(rq->rear == NULL) return;

    QNode *curr=rq->front;
    QNode *prev=NULL;

    while(curr){
        if(curr->pid == pid){
            QNode *removing=curr;

            if(prev == NULL) rq->front=rq->front->next;
            else{
                prev->next=removing->next;
            }

            if(removing == rq->rear) rq->rear=prev;

            addToTerminated(tq,removing->pid,removing);
            return;
        }

        prev=curr;
        curr=curr->next;
    }

}

void removeFromWaiting(WaitingQueue *wq,TerminatedQueue *tq,int pid){
    if(wq->rear == NULL) return;

    QNode *curr=wq->front;
    QNode *prev=NULL;

    while(curr){
        if(curr->pid == pid){
            QNode *removing=curr;

            if(prev == NULL) wq->front=wq->front->next;
            else{
                prev->next=removing->next;
            }

            if(removing == wq->rear) wq->rear=prev;

            addToTerminated(tq,removing->pid,removing);
            return;
        }
        prev=curr;
        curr=curr->next;
    }
}

void incrementWaiting(WaitingQueue *wq,ReadyQueue *rq,Map *map){
    
    QNode *curr=wq->front;
    QNode *prev=NULL;

    while(curr){
        PCB *currPcb=get(map,curr->pid);

        currPcb->timeWaited++;

        if(currPcb->timeWaited == currPcb->ioDuration){
            if(prev == NULL) wq->front=wq->front->next;
            else{
                prev->next=curr->next;
            }

            if(curr == wq->rear) wq->rear=prev;

            QNode *temp=curr;
            curr=curr->next;
            currPcb->state=READY;
            addToReady(rq,temp->pid,temp);
        }
        else{
            prev=curr;
            curr=curr->next;
        }
    }
}

void CPU(Map *killMap, Map *map, WaitingQueue *wq, ReadyQueue *rq, TerminatedQueue *tq){
    while(rq->front || wq->front){
        if(containsKey(killMap, timer)){
            Node *temp = getKill(killMap, timer);
            while(temp){
                PCB *currKillPcb = temp->pcb;
                int killId = currKillPcb->pid;

                if(currKillPcb->state != TERMINATED){
                    if(currKillPcb->state == READY){
                        removeFromReady(rq, tq, killId);
                    }
                    else if(currKillPcb->state == WAITING){
                        removeFromWaiting(wq, tq, killId);
                    }

                    currKillPcb->state = TERMINATED;

                    printf("%d\t%s\t%u\t%u\tKILLED AT %u\t-\t-\n",
                           currKillPcb->pid, currKillPcb->name, currKillPcb->burst_time,
                           currKillPcb->ioDuration, timer);
                }

                Node *prev = temp;
                temp = temp->next;
                free(prev);
            }
        }

        while(rq->front){
            PCB *frontPcb = get(map, rq->front->pid);
            if(frontPcb->ioDuration > 0 && frontPcb->ioStart == 0 && frontPcb->timeWaited == 0){
                QNode *front = rq->front;
                dequeueReady(rq);

                frontPcb->state = WAITING;
                addToWaiting(wq, front->pid, front);
            }
            else{
                break;
            }
        }

        if(!rq->front && !wq->front) break;

        PCB *currPcb = NULL;
        if(rq->front){
            currPcb = get(map, rq->front->pid);
        }

        sleep(1);
        timer++;

        incrementWaiting(wq, rq, map);

        if(currPcb){
            currPcb->timeExecuted++;

            if(currPcb->timeExecuted == currPcb->burst_time){
                QNode *front = rq->front;
                dequeueReady(rq);

                currPcb->state = TERMINATED;
                unsigned int turnAroundTime = timer;
                unsigned int waitingTime = turnAroundTime - currPcb->burst_time;

                addToTerminated(tq, front->pid, front);

                if(killMap->size > 0){
                    printf("%d\t%s\t%u\t%u\tOK\t%u\t%u\n",
                           currPcb->pid, currPcb->name, currPcb->burst_time,
                           currPcb->ioDuration, turnAroundTime, waitingTime);
                }
                else{
                    printf("%d\t%s\t%u\t%u\t%u\t%u\n",
                           currPcb->pid, currPcb->name, currPcb->burst_time,
                           currPcb->ioDuration, turnAroundTime, waitingTime);
                }
            }
            else if(currPcb->ioDuration > 0 && currPcb->timeExecuted == currPcb->ioStart){
                QNode *front = rq->front;
                dequeueReady(rq);

                currPcb->state = WAITING;
                addToWaiting(wq, front->pid, front);
            }
        }
    }
}

int main(){

    int process_count,kill_count;
    printf("Enter number of process: ");
    scanf("%d",&process_count);
    
    if(process_count <= 0){
        printf("Please enter a valid processes count.\n");
        return 0;
    }

    Map map=HashMap(process_count);
    ReadyQueue readyQueue={NULL};
    WaitingQueue waitingQueue={NULL};
    TerminatedQueue terminatedQueue={NULL};

    printf("\nEnter process details in the following format:\n");
    printf("<process_name> <pid> <burst_time> <io_start_time> <io_duration>\n");

    for(int i=0; i < process_count; i++){
        char name[101];
        int pid,burst_time,ioStart,ioDuration;
        int inp=scanf(" %100s %d %d %d %d",name,&pid,&burst_time,&ioStart,&ioDuration);

        if(inp < 5 || pid <= 0 || burst_time < 0 || ioStart < 0 || ioStart >= burst_time || ioDuration < 0){
            printf("Invalid input\n");
            continue;
        }

        if(containsKey(&map,pid)){
            printf("Process with pid=%d exists, please enter unique pid.\n",pid);
            continue;
        }

        PCB *pcb=createPCB(name,pid,burst_time,ioStart,ioDuration);

        put(&map,pid,pcb);
        QNode *node=malloc(sizeof(QNode));

        addToReady(&readyQueue,pid,node);
    }

    printf("Enter number of kill events: ");
    scanf("%d",&kill_count);

    if (kill_count > 0) {
        printf("Enter process termination details in the following format:\n");
        printf("KILL <PID> <kill_time>\n");
    }

    Map killMap=HashMap(kill_count);

    for(int i=0; i < kill_count; i++){
        int pid,kill_time;

        char oper[5]={'\0'};

        int inp = scanf(" %4s %d %d", oper, &pid, &kill_time);

        if(inp < 3 || strcmp(oper, "KILL") != 0 || pid <= 0 || kill_time < 0){
            printf("Invalid input.\n");
            continue;
        }

        PCB *pcb=get(&map,pid);

        if(pcb == NULL){
            printf("Process with pid=%d not found.\n",pid);
            continue;
        }

        put(&killMap,kill_time,pcb);
    }

    if(kill_count > 0) printf("\nPID\tName\tCPU\tIO\tStatus\tTurnaround\tWaiting\n\n");

    else printf("\nPID\tName\tCPU\tIO\tTurnaround\tWaiting\n\n");

    CPU(&killMap,&map,&waitingQueue,&readyQueue,&terminatedQueue);

    return 0;
}