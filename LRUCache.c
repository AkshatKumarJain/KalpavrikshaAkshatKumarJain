#include <stdio.h>
#include <stdlib.h>
#include <limits.h>

#define MAX_CAPACITY 1000
#define HASH_SIZE 2003
#define INITIAL_INPUT_SIZE 128

typedef struct Node{
    int key;
    char *data;
    struct Node *prev;
    struct Node *next;
}Node;

typedef struct HashNode{
    int key;
    Node *queueNode;
    struct HashNode *next;
}HashNode;

typedef struct LRUCache{
    int capacity;
    int size;
    Node *head;
    Node *tail;
    HashNode *hashTable[HASH_SIZE];
}LRUCache;


int isSpace(char ch);
char *readInputLine(void);
char *skipSpaces(char *input);
char *nextToken(char **input);
int parseInteger(const char *input, int *value);
int stringCompare(const char *first, const char *second);
char *copyString(const char *data);
int hashFunction(int key);
LRUCache *createCache(int capacity);
Node *searchHashMap(LRUCache *cache, int key);
int insertHashMap(LRUCache *cache, Node *node);
void removeHashMap(LRUCache *cache, int key);
Node *createNode(int key, const char *data);
void insertFront(LRUCache *cache, Node *node);
void removeNode(LRUCache *cache, Node *node);
void moveToFront(LRUCache *cache, Node *node);
void evictLRU(LRUCache *cache);
const char *get(LRUCache *cache, int key);
void put(LRUCache *cache, int key, const char *data);
void freeCache(LRUCache *cache);
void handleCreateCache(LRUCache **cache, char *input);
void handlePut(LRUCache *cache, char *input);
void handleGet(LRUCache *cache, char *input);
int executeCommand(LRUCache **cache, char *input);

// Check whitespace character
int isSpace(char ch){
    return ch == ' ' || ch == '\t' || ch == '\n' || ch == '\r' || ch == '\v' || ch == '\f';
}

// Read complete input line dynamically
char *readInputLine(void){
    size_t capacity = INITIAL_INPUT_SIZE;
    size_t length = 0;
    int ch;

    char *input = malloc(capacity*sizeof(char));

    if(input == NULL){
        fprintf(stderr,"Memory allocation failed.\n");
        return NULL;
    }

    while((ch = getchar()) != '\n' && ch != EOF){
        if(length == capacity-1){
            if(capacity > (size_t)-1/2){
                free(input);
                fprintf(stderr,"Input is too large.\n");
                return NULL;
            }

            size_t newCapacity = capacity*2;
            char *temp = realloc(input,newCapacity);

            if(temp == NULL){
                free(input);
                fprintf(stderr,"Memory allocation failed.\n");
                return NULL;
            }

            input = temp;
            capacity = newCapacity;
        }

        input[length++] = (char)ch;
    }

    if(ch == EOF && length == 0){
        free(input);
        return NULL;
    }

    if(length > 0 && input[length-1] == '\r')
        length--;

    input[length] = '\0';

    return input;
}

// Skip whitespace characters
char *skipSpaces(char *input){
    while(isSpace(*input))
        input++;

    return input;
}

// Extract next token from input
char *nextToken(char **input){
    char *start = skipSpaces(*input);
    char *end = start;

    if(*start == '\0'){
        *input = start;
        return NULL;
    }

    while(*end != '\0' && !isSpace(*end))
        end++;

    if(*end != '\0'){
        *end = '\0';
        end++;
    }

    *input = end;

    return start;
}

// Validate and convert string into integer
int parseInteger(const char *input, int *value){
    unsigned int number = 0;
    unsigned int limit, digit;
    int negative = 0;

    if(input == NULL || *input == '\0')
        return 0;

    if(*input == '-' || *input == '+'){
        if(*input == '-')
            negative = 1;

        input++;
    }

    if(*input == '\0')
        return 0;

    if(negative)
        limit = (unsigned int)(-(INT_MIN+1))+1U;
    else
        limit = INT_MAX;

    while(*input != '\0'){
        if(*input < '0' || *input > '9')
            return 0;

        digit = *input-'0';

        if(number > (limit-digit)/10)
            return 0;

        number = number*10+digit;
        input++;
    }

    if(negative){
        if(number == limit)
            *value = INT_MIN;
        else
            *value = -(int)number;
    }
    else{
        *value = (int)number;
    }

    return 1;
}

// Compare two strings
int stringCompare(const char *first, const char *second){
    int i = 0;

    while(first[i] != '\0' && second[i] != '\0'){
        if(first[i] != second[i])
            return 0;
        i++;
    }

    return first[i] == second[i];
}

// Create a dynamically allocated copy of a string
char *copyString(const char *data){
    size_t length = 0, i;

    while(data[length] != '\0')
        length++;

    char *copy = malloc((length+1)*sizeof(char));

    if(copy == NULL)
        return NULL;

    for(i=0; i<=length; i++)
        copy[i] = data[i];

    return copy;
}

// Generate hash index
int hashFunction(int key){
    return (unsigned int)key%HASH_SIZE;
}

// Initialize cache
LRUCache *createCache(int capacity){
    int i;

    if(capacity<1 || capacity>MAX_CAPACITY)
        return NULL;

    LRUCache *cache = malloc(sizeof(LRUCache));

    if(cache == NULL)
        return NULL;

    cache->capacity = capacity;
    cache->size = 0;
    cache->head = NULL;
    cache->tail = NULL;

    for(i=0; i<HASH_SIZE; i++)
        cache->hashTable[i] = NULL;

    return cache;
}

// Search for a key in HashMap
Node *searchHashMap(LRUCache *cache, int key){
    int index = hashFunction(key);

    HashNode *current = cache->hashTable[index];

    while(current != NULL){
        if(current->key == key)
            return current->queueNode;

        current = current->next;
    }

    return NULL;
}

// Insert a key and queue node into HashMap
int insertHashMap(LRUCache *cache, Node *node){
    int index = hashFunction(node->key);

    HashNode *entry = malloc(sizeof(HashNode));

    if(entry == NULL)
        return 0;

    entry->key = node->key;
    entry->queueNode = node;
    entry->next = cache->hashTable[index];

    cache->hashTable[index] = entry;

    return 1;
}

// Remove a key from HashMap
void removeHashMap(LRUCache *cache, int key){
    int index = hashFunction(key);

    HashNode *current = cache->hashTable[index];
    HashNode *previous = NULL;

    while(current != NULL){
        if(current->key == key){
            if(previous == NULL)
                cache->hashTable[index] = current->next;
            else
                previous->next = current->next;

            free(current);
            return;
        }

        previous = current;
        current = current->next;
    }
}

// Create a queue node
Node *createNode(int key, const char *data){
    Node *node = malloc(sizeof(Node));

    if(node == NULL)
        return NULL;

    node->data = copyString(data);

    if(node->data == NULL){
        free(node);
        return NULL;
    }

    node->key = key;
    node->prev = NULL;
    node->next = NULL;

    return node;
}

// Insert node at the front of queue
void insertFront(LRUCache *cache, Node *node){
    node->prev = NULL;
    node->next = cache->head;

    if(cache->head != NULL)
        cache->head->prev = node;
    else
        cache->tail = node;

    cache->head = node;
}

// Detach node from queue without freeing it
void removeNode(LRUCache *cache, Node *node){
    if(node->prev != NULL)
        node->prev->next = node->next;
    else
        cache->head = node->next;

    if(node->next != NULL)
        node->next->prev = node->prev;
    else
        cache->tail = node->prev;

    node->prev = NULL;
    node->next = NULL;
}

// Move existing node to the front
void moveToFront(LRUCache *cache, Node *node){
    if(cache->head == node)
        return;

    removeNode(cache,node);
    insertFront(cache,node);
}

// Remove least recently used node
void evictLRU(LRUCache *cache){
    if(cache->tail == NULL)
        return;

    Node *node = cache->tail;

    removeHashMap(cache,node->key);
    removeNode(cache,node);

    free(node->data);
    free(node);

    cache->size--;
}

// Return data associated with key
const char *get(LRUCache *cache, int key){
    if(cache == NULL)
        return NULL;

    Node *node = searchHashMap(cache,key);

    if(node == NULL)
        return NULL;

    moveToFront(cache,node);

    return node->data;
}

// Insert or update a key-value pair
void put(LRUCache *cache, int key, const char *data){
    if(cache == NULL)
        return;

    Node *node = searchHashMap(cache,key);

    if(node != NULL){
        char *newData = copyString(data);

        if(newData == NULL){
            fprintf(stderr,"Memory allocation failed.\n");
            return;
        }

        free(node->data);
        node->data = newData;

        moveToFront(cache,node);
        return;
    }

    node = createNode(key,data);

    if(node == NULL){
        fprintf(stderr,"Memory allocation failed.\n");
        return;
    }

    if(!insertHashMap(cache,node)){
        free(node->data);
        free(node);
        fprintf(stderr,"Memory allocation failed.\n");
        return;
    }

    insertFront(cache,node);
    cache->size++;

    if(cache->size > cache->capacity)
        evictLRU(cache);
}

// Release all allocated memory
void freeCache(LRUCache *cache){
    if(cache == NULL)
        return;

    while(cache->tail != NULL)
        evictLRU(cache);

    free(cache);
}

// Handle createCache command
void handleCreateCache(LRUCache **cache, char *input){
    int capacity;
    char *argument = nextToken(&input);

    if(!parseInteger(argument,&capacity) || *skipSpaces(input) != '\0'){
        fprintf(stderr,"Invalid capacity input.\n");
        return;
    }

    if(capacity<1 || capacity>MAX_CAPACITY){
        fprintf(stderr,"Capacity must be between 1 and %d.\n",MAX_CAPACITY);
        return;
    }

    LRUCache *newCache = createCache(capacity);

    if(newCache == NULL){
        fprintf(stderr,"Cache creation failed.\n");
        return;
    }

    freeCache(*cache);
    *cache = newCache;
}

// Handle put command
void handlePut(LRUCache *cache, char *input){
    int key;
    char *argument = nextToken(&input);
    char *data = skipSpaces(input);

    if(!parseInteger(argument,&key)){
        fprintf(stderr,"Invalid key.\n");
        return;
    }

    if(*data == '\0'){
        fprintf(stderr,"Data cannot be empty.\n");
        return;
    }

    if(cache == NULL){
        fprintf(stderr,"Create the cache first.\n");
        return;
    }

    put(cache,key,data);
}

// Handle get command
void handleGet(LRUCache *cache, char *input){
    int key;
    char *argument = nextToken(&input);
    const char *result;

    if(!parseInteger(argument,&key) || *skipSpaces(input) != '\0'){
        fprintf(stderr,"Invalid key input.\n");
        return;
    }

    if(cache == NULL){
        fprintf(stderr,"Create the cache first.\n");
        return;
    }

    result = get(cache,key);

    if(result != NULL)
        printf("%s\n",result);
    else
        printf("NULL\n");
}

// Identify and execute command
int executeCommand(LRUCache **cache, char *input){
    char *command = nextToken(&input);

    if(command == NULL)
        return 1;

    if(stringCompare(command,"createCache"))
        handleCreateCache(cache,input);
    else if(stringCompare(command,"put"))
        handlePut(*cache,input);
    else if(stringCompare(command,"get"))
        handleGet(*cache,input);
    else if(stringCompare(command,"exit")){
        if(*skipSpaces(input) != '\0')
            fprintf(stderr,"Invalid exit command.\n");
        else
            return 0;
    }
    else
        fprintf(stderr,"Invalid command.\n");

    return 1;
}

int main(){
    LRUCache *cache = NULL;
    char *line;
    int running = 1;

    while(running && (line = readInputLine()) != NULL){
        running = executeCommand(&cache,line);
        free(line);
    }

    freeCache(cache);

    return 0;
}