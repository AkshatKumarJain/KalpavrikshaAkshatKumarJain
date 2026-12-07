#include <stdio.h>
#include <stdlib.h>
#include <limits.h>
#include <time.h>

#define HASH_SIZE 1009
#define MAX_NAME_LENGTH 51
#define MAX_INPUT_LENGTH 256
#define MAX_TOKENS 6

typedef enum{
    READY,
    RUNNING,
    WAITING,
    TERMINATED
} ProcessState;

typedef struct PCB PCB;
typedef struct Queue Queue;
typedef struct HashNode HashNode;
typedef struct KillEvent KillEvent;
typedef struct Scheduler Scheduler;

struct PCB{
    int pid;
    char name[MAX_NAME_LENGTH];
    int burstTime;
    int remainingBurstTime;
    int executedTime;
    int ioStartTime;
    int ioDuration;
    int remainingIoTime;
    int executedIoTime;
    int ioCompleted;
    long long arrivalTime;
    long long completionTime;
    long long waitingTime;
    int killed;
    ProcessState state;
    PCB *next;
};

struct Queue{
    PCB *front;
    PCB *rear;
    int size;
};

struct HashNode{
    int pid;
    PCB *process;
    HashNode *next;
};

struct KillEvent{
    int pid;
    long long killTime;
    KillEvent *next;
};

struct Scheduler{
    Queue readyQueue;
    Queue waitingQueue;
    Queue terminatedQueue;
    HashNode *hashTable[HASH_SIZE];
    KillEvent *killEvents;
    PCB *runningProcess;
    long long clock;
    int totalProcesses;
    int completedProcesses;
};

int stringLength(const char text[]);
int stringCompare(const char first[],const char second[]);
void stringCopy(char destination[],const char source[]);
int isSpace(char ch);
int parseInteger(const char text[],int *number);
int readInput(char line[]);
int splitInput(char line[],char *tokens[]);
void delayOneSecond(void);

void initializeQueue(Queue *queue);
void enqueue(Queue *queue,PCB *process);
PCB *dequeue(Queue *queue);
int removeFromQueue(Queue *queue,PCB *process);

int hashFunction(int pid);
PCB *searchProcess(Scheduler *scheduler,int pid);
int insertProcess(Scheduler *scheduler,PCB *process);

void initializeScheduler(Scheduler *scheduler);
PCB *createProcess(char name[],int pid,int burstTime,
                   int ioStartTime,int ioDuration);
void addProcess(Scheduler *scheduler,char *tokens[]);
void addKillEvent(Scheduler *scheduler,int pid,int killTime);
void terminateProcess(Scheduler *scheduler,PCB *process,
                      long long completionTime,int killed);
void killProcess(Scheduler *scheduler,int pid);
void handleKillEvents(Scheduler *scheduler);

void scheduleProcess(Scheduler *scheduler);
void updateWaitingTime(Scheduler *scheduler);
void updateIoProcesses(Scheduler *scheduler);
void executeProcess(Scheduler *scheduler);
void handleCpuState(Scheduler *scheduler);
void runScheduler(Scheduler *scheduler);

void displayProcess(Scheduler *scheduler,int pid);
void displayResults(Scheduler *scheduler);
void displayInstructions(void);
void takeInput(Scheduler *scheduler);
void freeScheduler(Scheduler *scheduler);

int stringLength(const char text[]){
    int length=0;

    while(text[length]!='\0'){
        length++;
    }

    return length;
}

int stringCompare(const char first[],const char second[]){
    int i=0;

    while(first[i]!='\0' && second[i]!='\0'){
        if(first[i]!=second[i]){
            return first[i]-second[i];
        }
        i++;
    }

    return first[i]-second[i];
}

void stringCopy(char destination[],const char source[]){
    int i=0;

    while(source[i]!='\0'){
        destination[i]=source[i];
        i++;
    }

    destination[i]='\0';
}

int isSpace(char ch){
    return ch==' ' || ch=='\n' || ch=='\t' || ch=='\r';
}

int parseInteger(const char text[],int *number){
    int i=0,value=0,digit;

    if(text[0]=='\0'){
        return 0;
    }

    while(text[i]!='\0'){
        if(text[i]<'0' || text[i]>'9'){
            return 0;
        }

        digit=text[i]-'0';

        if(value>(INT_MAX-digit)/10){
            return 0;
        }

        value=value*10+digit;
        i++;
    }

    *number=value;

    return 1;
}

int readInput(char line[]){
    int ch,length=0,overflow=0;

    while((ch=getchar())!='\n' && ch!=EOF){
        if(length<MAX_INPUT_LENGTH-1){
            line[length++]=(char)ch;
        }
        else{
            overflow=1;
        }
    }

    line[length]='\0';

    if(ch==EOF && length==0){
        return 0;
    }

    if(overflow){
        return -1;
    }

    return 1;
}

int splitInput(char line[],char *tokens[]){
    int i=0,count=0;

    while(line[i]!='\0'){
        while(isSpace(line[i])){
            i++;
        }

        if(line[i]=='\0'){
            break;
        }

        if(count==MAX_TOKENS){
            return -1;
        }

        tokens[count++]=&line[i];

        while(line[i]!='\0' && !isSpace(line[i])){
            i++;
        }

        if(line[i]!='\0'){
            line[i]='\0';
            i++;
        }
    }

    return count;
}

void delayOneSecond(void){
    clock_t start=clock();

    if(start==(clock_t)-1){
        return;
    }

    while((double)(clock()-start)/CLOCKS_PER_SEC<1.0){
    }
}

void initializeQueue(Queue *queue){
    queue->front=NULL;
    queue->rear=NULL;
    queue->size=0;
}

void enqueue(Queue *queue,PCB *process){
    process->next=NULL;

    if(queue->rear==NULL){
        queue->front=process;
        queue->rear=process;
    }
    else{
        queue->rear->next=process;
        queue->rear=process;
    }

    queue->size++;
}

PCB *dequeue(Queue *queue){
    PCB *process;

    if(queue->front==NULL){
        return NULL;
    }

    process=queue->front;
    queue->front=process->next;

    if(queue->front==NULL){
        queue->rear=NULL;
    }

    process->next=NULL;
    queue->size--;

    return process;
}

int removeFromQueue(Queue *queue,PCB *process){
    PCB *current=queue->front;
    PCB *previous=NULL;

    while(current!=NULL){
        if(current==process){
            if(previous==NULL){
                queue->front=current->next;
            }
            else{
                previous->next=current->next;
            }

            if(queue->rear==current){
                queue->rear=previous;
            }

            current->next=NULL;
            queue->size--;

            return 1;
        }

        previous=current;
        current=current->next;
    }

    return 0;
}

int hashFunction(int pid){
    return pid%HASH_SIZE;
}

PCB *searchProcess(Scheduler *scheduler,int pid){
    int index=hashFunction(pid);
    HashNode *current=scheduler->hashTable[index];

    while(current!=NULL){
        if(current->pid==pid){
            return current->process;
        }

        current=current->next;
    }

    return NULL;
}

int insertProcess(Scheduler *scheduler,PCB *process){
    int index=hashFunction(process->pid);
    HashNode *node;

    if(searchProcess(scheduler,process->pid)!=NULL){
        return 0;
    }

    node=(HashNode *)malloc(sizeof(HashNode));

    if(node==NULL){
        return 0;
    }

    node->pid=process->pid;
    node->process=process;
    node->next=scheduler->hashTable[index];

    scheduler->hashTable[index]=node;

    return 1;
}

void initializeScheduler(Scheduler *scheduler){
    int i;

    initializeQueue(&scheduler->readyQueue);
    initializeQueue(&scheduler->waitingQueue);
    initializeQueue(&scheduler->terminatedQueue);

    for(i=0;i<HASH_SIZE;i++){
        scheduler->hashTable[i]=NULL;
    }

    scheduler->killEvents=NULL;
    scheduler->runningProcess=NULL;
    scheduler->clock=0;
    scheduler->totalProcesses=0;
    scheduler->completedProcesses=0;
}

PCB *createProcess(char name[],int pid,int burstTime,
                   int ioStartTime,int ioDuration){
    PCB *process=(PCB *)malloc(sizeof(PCB));

    if(process==NULL){
        return NULL;
    }

    process->pid=pid;
    stringCopy(process->name,name);

    process->burstTime=burstTime;
    process->remainingBurstTime=burstTime;
    process->executedTime=0;

    process->ioStartTime=ioStartTime;
    process->ioDuration=ioDuration;
    process->remainingIoTime=ioDuration;
    process->executedIoTime=0;
    process->ioCompleted=(ioDuration==0);

    process->arrivalTime=0;
    process->completionTime=-1;
    process->waitingTime=0;

    process->killed=0;
    process->state=READY;
    process->next=NULL;

    return process;
}

void addProcess(Scheduler *scheduler,char *tokens[]){
    int pid,burstTime,ioStartTime,ioDuration;
    PCB *process;

    if(stringLength(tokens[0])>=MAX_NAME_LENGTH){
        printf("Process name is too long.\n");
        return;
    }

    if(!parseInteger(tokens[1],&pid) ||
       !parseInteger(tokens[2],&burstTime) ||
       !parseInteger(tokens[3],&ioStartTime) ||
       !parseInteger(tokens[4],&ioDuration)){
        printf("Invalid process details.\n");
        return;
    }

    if(pid<=0 || burstTime<=0){
        printf("PID and burst time must be positive.\n");
        return;
    }

    if(ioDuration==0 && ioStartTime!=0){
        printf("Invalid I/O details.\n");
        return;
    }

    if(ioDuration>0 &&
       (ioStartTime<=0 || ioStartTime>=burstTime)){
        printf("Invalid I/O start time.\n");
        return;
    }

    if(searchProcess(scheduler,pid)!=NULL){
        printf("PID already exists.\n");
        return;
    }

    process=createProcess(tokens[0],pid,burstTime,
                          ioStartTime,ioDuration);

    if(process==NULL){
        printf("Memory allocation failed.\n");
        return;
    }

    if(!insertProcess(scheduler,process)){
        free(process);
        printf("Unable to insert process into HashMap.\n");
        return;
    }

    enqueue(&scheduler->readyQueue,process);

    scheduler->totalProcesses++;

    printf("Process %s (%d) added successfully.\n",
           process->name,process->pid);
}

void addKillEvent(Scheduler *scheduler,int pid,int killTime){
    KillEvent *event;
    KillEvent *current;

    event=(KillEvent *)malloc(sizeof(KillEvent));

    if(event==NULL){
        printf("Memory allocation failed.\n");
        return;
    }

    event->pid=pid;
    event->killTime=killTime;
    event->next=NULL;

    if(scheduler->killEvents==NULL ||
       killTime<scheduler->killEvents->killTime){
        event->next=scheduler->killEvents;
        scheduler->killEvents=event;
    }
    else{
        current=scheduler->killEvents;

        while(current->next!=NULL &&
              current->next->killTime<=killTime){
            current=current->next;
        }

        event->next=current->next;
        current->next=event;
    }

    printf("Kill event scheduled for PID %d at time %d.\n",
           pid,killTime);
}

void terminateProcess(Scheduler *scheduler,PCB *process,
                      long long completionTime,int killed){
    if(process->state==TERMINATED){
        return;
    }

    if(process->state==READY){
        removeFromQueue(&scheduler->readyQueue,process);
    }
    else if(process->state==WAITING){
        removeFromQueue(&scheduler->waitingQueue,process);
    }
    else if(process->state==RUNNING){
        scheduler->runningProcess=NULL;
    }

    process->state=TERMINATED;
    process->completionTime=completionTime;
    process->killed=killed;

    enqueue(&scheduler->terminatedQueue,process);

    scheduler->completedProcesses++;

    if(killed){
        printf("[Time %lld] Process %s (%d) killed.\n",
               completionTime,process->name,process->pid);
    }
    else{
        printf("[Time %lld] Process %s (%d) terminated.\n",
               completionTime,process->name,process->pid);
    }
}

void killProcess(Scheduler *scheduler,int pid){
    PCB *process=searchProcess(scheduler,pid);

    if(process==NULL){
        printf("[Time %lld] PID %d does not exist.\n",
               scheduler->clock,pid);
        return;
    }

    if(process->state==TERMINATED){
        printf("[Time %lld] PID %d is already terminated.\n",
               scheduler->clock,pid);
        return;
    }

    terminateProcess(scheduler,process,scheduler->clock,1);
}

void handleKillEvents(Scheduler *scheduler){
    KillEvent *event;

    while(scheduler->killEvents!=NULL &&
          scheduler->killEvents->killTime<=scheduler->clock){
        event=scheduler->killEvents;

        scheduler->killEvents=event->next;

        killProcess(scheduler,event->pid);

        free(event);
    }
}

void scheduleProcess(Scheduler *scheduler){
    PCB *process;

    if(scheduler->runningProcess!=NULL){
        return;
    }

    process=dequeue(&scheduler->readyQueue);

    if(process==NULL){
        return;
    }

    process->state=RUNNING;
    scheduler->runningProcess=process;

    printf("[Time %lld] Process %s (%d) assigned to CPU.\n",
           scheduler->clock,process->name,process->pid);
}

void updateWaitingTime(Scheduler *scheduler){
    PCB *current=scheduler->readyQueue.front;

    while(current!=NULL){
        current->waitingTime++;
        current=current->next;
    }
}

void updateIoProcesses(Scheduler *scheduler){
    PCB *current=scheduler->waitingQueue.front;
    PCB *previous=NULL;
    PCB *nextProcess;

    while(current!=NULL){
        nextProcess=current->next;

        current->remainingIoTime--;
        current->executedIoTime++;

        if(current->remainingIoTime==0){
            if(previous==NULL){
                scheduler->waitingQueue.front=nextProcess;
            }
            else{
                previous->next=nextProcess;
            }

            if(scheduler->waitingQueue.rear==current){
                scheduler->waitingQueue.rear=previous;
            }

            scheduler->waitingQueue.size--;

            current->ioCompleted=1;
            current->state=READY;

            enqueue(&scheduler->readyQueue,current);

            printf("[Time %lld] Process %s (%d) completed I/O.\n",
                   scheduler->clock+1,current->name,current->pid);
        }
        else{
            previous=current;
        }

        current=nextProcess;
    }
}

void executeProcess(Scheduler *scheduler){
    PCB *process=scheduler->runningProcess;

    if(process==NULL){
        printf("[Time %lld-%lld] CPU IDLE\n",
               scheduler->clock,scheduler->clock+1);
        return;
    }

    process->remainingBurstTime--;
    process->executedTime++;

    printf("[Time %lld-%lld] CPU: %s (%d) | Remaining Burst: %d\n",
           scheduler->clock,scheduler->clock+1,
           process->name,process->pid,
           process->remainingBurstTime);
}

void handleCpuState(Scheduler *scheduler){
    PCB *process=scheduler->runningProcess;

    if(process==NULL){
        return;
    }

    if(process->remainingBurstTime==0){
        terminateProcess(scheduler,process,
                         scheduler->clock+1,0);
    }
    else if(!process->ioCompleted &&
            process->executedTime==process->ioStartTime){
        process->state=WAITING;
        process->remainingIoTime=process->ioDuration;

        scheduler->runningProcess=NULL;

        enqueue(&scheduler->waitingQueue,process);

        printf("[Time %lld] Process %s (%d) started I/O for %d units.\n",
               scheduler->clock+1,process->name,
               process->pid,process->ioDuration);
    }
}

void runScheduler(Scheduler *scheduler){
    printf("\n============================================================\n");
    printf("                 EXECUTION TIMELINE\n");
    printf("============================================================\n");

    while(scheduler->completedProcesses<scheduler->totalProcesses){
        handleKillEvents(scheduler);

        if(scheduler->completedProcesses==scheduler->totalProcesses){
            break;
        }

        scheduleProcess(scheduler);

        updateWaitingTime(scheduler);

        executeProcess(scheduler);

        delayOneSecond();

        updateIoProcesses(scheduler);

        handleCpuState(scheduler);

        scheduler->clock++;
    }

    printf("\nSimulation completed at time %lld.\n",
           scheduler->clock);
}

void displayProcess(Scheduler *scheduler,int pid){
    PCB *process=searchProcess(scheduler,pid);

    if(process==NULL){
        printf("Process not found.\n");
        return;
    }

    printf("\nPID: %d\n",process->pid);
    printf("Process Name: %s\n",process->name);
    printf("Total Burst Time: %d\n",process->burstTime);
    printf("Remaining Burst Time: %d\n",process->remainingBurstTime);
    printf("Executed CPU Time: %d\n",process->executedTime);
    printf("I/O Start Time: %d\n",process->ioStartTime);
    printf("I/O Duration: %d\n",process->ioDuration);
    printf("Remaining I/O Time: %d\n",process->remainingIoTime);
    printf("Waiting Time: %lld\n",process->waitingTime);

    printf("State: ");

    switch(process->state){
        case READY:
            printf("READY\n");
            break;

        case RUNNING:
            printf("RUNNING\n");
            break;

        case WAITING:
            printf("WAITING\n");
            break;

        case TERMINATED:
            printf("TERMINATED\n");
            break;
    }
}

void displayResults(Scheduler *scheduler){
    PCB *process;
    long long turnaroundTime;

    printf("\n============================================================================================\n");
    printf("                                PROCESS SCHEDULING RESULTS\n");
    printf("============================================================================================\n");

    printf("%-8s %-15s %-8s %-8s %-8s %-12s %-10s %-10s\n",
           "PID","Name","CPU","I/O","UsedCPU",
           "Turnaround","Waiting","Status");

    printf("--------------------------------------------------------------------------------------------\n");

    while(scheduler->terminatedQueue.front!=NULL){
        process=dequeue(&scheduler->terminatedQueue);

        turnaroundTime=process->completionTime-process->arrivalTime;

        printf("%-8d %-15s %-8d %-8d %-8d %-12lld %-10lld ",
               process->pid,
               process->name,
               process->burstTime,
               process->ioDuration,
               process->executedTime,
               turnaroundTime,
               process->waitingTime);

        if(process->killed){
            printf("KILLED at %lld\n",process->completionTime);
        }
        else{
            printf("OK\n");
        }
    }

    printf("============================================================================================\n");
}

void displayInstructions(void){
    printf("============================================================\n");
    printf("             FCFS PROCESS SCHEDULING SIMULATOR\n");
    printf("============================================================\n");

    printf("Enter process details in the following format:\n");
    printf("<name> <pid> <burst_time> <io_start_time> <io_duration>\n");

    printf("\nAvailable Commands:\n");
    printf("KILL <pid> <kill_time> : Schedule process termination\n");
    printf("INSPECT <pid>         : Display process details\n");
    printf("START                 : Start simulation\n");

    printf("============================================================\n");
}

void takeInput(Scheduler *scheduler){
    char line[MAX_INPUT_LENGTH];
    char *tokens[MAX_TOKENS];
    int status,count,pid,killTime;

    displayInstructions();

    while(1){
        printf("\n> ");

        status=readInput(line);

        if(status==0){
            break;
        }

        if(status==-1){
            printf("Input is too long.\n");
            continue;
        }

        count=splitInput(line,tokens);

        if(count==0){
            continue;
        }

        if(count==-1){
            printf("Too many arguments.\n");
            continue;
        }

        if(stringCompare(tokens[0],"START")==0 ||
           stringCompare(tokens[0],"start")==0){
            if(count!=1){
                printf("Invalid START command.\n");
                continue;
            }

            if(scheduler->totalProcesses==0){
                printf("Add at least one process.\n");
                continue;
            }

            break;
        }
        else if(stringCompare(tokens[0],"KILL")==0 ||
                stringCompare(tokens[0],"kill")==0){
            if(count!=3 ||
               !parseInteger(tokens[1],&pid) ||
               !parseInteger(tokens[2],&killTime) ||
               pid<=0){
                printf("Invalid KILL command.\n");
                continue;
            }

            addKillEvent(scheduler,pid,killTime);
        }
        else if(stringCompare(tokens[0],"INSPECT")==0 ||
                stringCompare(tokens[0],"inspect")==0){
            if(count!=2 ||
               !parseInteger(tokens[1],&pid) ||
               pid<=0){
                printf("Invalid INSPECT command.\n");
                continue;
            }

            displayProcess(scheduler,pid);
        }
        else if(count==5){
            addProcess(scheduler,tokens);
        }
        else{
            printf("Invalid input format.\n");
        }
    }
}

void freeScheduler(Scheduler *scheduler){
    int i;
    HashNode *current,*nextNode;
    KillEvent *event;

    for(i=0;i<HASH_SIZE;i++){
        current=scheduler->hashTable[i];

        while(current!=NULL){
            nextNode=current->next;

            free(current->process);
            free(current);

            current=nextNode;
        }

        scheduler->hashTable[i]=NULL;
    }

    while(scheduler->killEvents!=NULL){
        event=scheduler->killEvents;
        scheduler->killEvents=event->next;

        free(event);
    }

    initializeQueue(&scheduler->readyQueue);
    initializeQueue(&scheduler->waitingQueue);
    initializeQueue(&scheduler->terminatedQueue);

    scheduler->runningProcess=NULL;
}

int main(){
    Scheduler scheduler;

    initializeScheduler(&scheduler);

    takeInput(&scheduler);

    if(scheduler.totalProcesses>0){
        runScheduler(&scheduler);
        displayResults(&scheduler);
    }

    freeScheduler(&scheduler);

    return 0;
}