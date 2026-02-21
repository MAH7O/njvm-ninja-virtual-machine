#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <stddef.h>
#include <assert.h>

#define HALT 0
#define PUSHC 1
#define ADD 2
#define SUB 3
#define MUL 4
#define DIV 5
#define MOD 6
#define RDINT 7
#define WRINT 8
#define RDCHR 9
#define WRCHR 10
#define PUSHG 11
#define POPG 12
#define ASF 13
#define RSF 14
#define PUSHL 15
#define POPL 16
#define EQ 17
#define NE 18
#define LT 19
#define LE 20
#define GT 21
#define GE 22
#define JMP 23
#define BRF 24
#define BRT 25
#define CALL 26
#define RET 27
#define DROP 28
#define PUSHR 29
#define POPR 30
#define DUP 31

#define NEW 32
#define GETF 33
#define PUTF 34
#define NEWA 35
#define GETFA 36
#define PUTFA 37
#define GETSZ 38
#define PUSHN 39
#define REFEQ 40
#define REFNE 41

//#define STACK_SIZE 64
//#define MEM_SIZE 8192
//#define MEM_SIZE 16384
//#define MEM_SIZE 65536
//#define MEM_SIZE 1000000

#define IMMEDIATE(x) ((x) & 0x00FFFFFF)
#define SIGN_EXTEND(i) ((i) & 0x00800000 ? (i) | 0xFF000000 : (i))

#define MSB (1 << (8 * sizeof(unsigned int) - 1))
#define IS_PRIMITIVE(objRef) (((objRef)->size & MSB) == 0)
#define GET_ELEMENT_COUNT(objRef) ((objRef)->size & ~MSB)
#define GET_REFS_PTR(objRef) ((ObjRef *) (objRef)->data)

int STACK_SIZE = 64;
int MEM_SIZE = 8192;

typedef struct ObjRef{
    void * forward_pointer;
    unsigned int size; // # byte of payload
    bool brokenHeart;
    unsigned char data[1]; // payload data, size as needed!
} *ObjRef;

#include "../bigint/build/include/bigint.h"
//#include "bigint/build/include/support.h"


typedef struct {
    bool isObjRef;
    union {
        ObjRef objRef; // isObjRef = TRUE
        int number; // isObjRef = FALSE
    } u;
} StackSlot;


int sp = 0;
int fp = 0;
int pc = 0;

char *memory;
//char *memoryStart;
//char *memoryEnd;
char *memoryHalfEnd;
char *freePointer;
//char *memoryScanner;
char *targetMemoryPointer;

size_t sda_size;

size_t readdenBytes;
size_t deletedBytes;

size_t memorySize;
size_t memoryHalfSize;

//StackSlot stack[STACK_SIZE];
StackSlot *stack;
ObjRef *sda;
ObjRef rv;

void setupStack(size_t size){

    if((stack = malloc(size * 1024)) == NULL){
        perror("stack MALLOC !");
        exit(EXIT_FAILURE);
    }
}

void setupMemory(size_t size){

    memorySize = size * 1024;
    memoryHalfSize = memorySize / 2;

    if((memory = malloc(memorySize)) == NULL){
        perror("setupMemory MALLOC !\n");
        exit(EXIT_FAILURE);
    }

//    memset(memory, 0, sizeof(*memory));
    freePointer = memory;
    memoryHalfEnd = memory + memoryHalfSize;
    targetMemoryPointer = memory;
}


void switchMemory(){
    if(targetMemoryPointer == memory){
        targetMemoryPointer = memoryHalfEnd;
        freePointer = memoryHalfEnd;
        memoryHalfEnd = targetMemoryPointer + memoryHalfSize;
    }else{
        targetMemoryPointer = memory;
        freePointer = memory;
        memoryHalfEnd = targetMemoryPointer + memoryHalfSize;
    }
}

ObjRef CopyObjectToFreeMem(ObjRef orig){
    size_t objSize;

    if(IS_PRIMITIVE(orig)){
        objSize = sizeof(struct ObjRef) + orig->size;
    }else{
        objSize = sizeof(struct ObjRef) + GET_ELEMENT_COUNT(orig) * sizeof(ObjRef);
    }

    if (freePointer + objSize >= memoryHalfEnd) {
        perror("Error: Out of memory AFTER Garbage Collection.\n");
        exit(EXIT_FAILURE);
    }

    ObjRef newObj = (ObjRef)freePointer;

    memcpy(newObj, orig, objSize); // sizeof(*obj) + obj->size == struct obj size + what is stored in obj->size
    orig->brokenHeart = true;
//    deletedBytes += objSize;
    orig->forward_pointer = newObj;
    freePointer += objSize;
    return newObj;
}

ObjRef relocate(ObjRef orig){
//    ObjRef copy;
//    perror("relocation started...");
    if(orig == NULL){
//        perror("relocation return NULL");
        return NULL;
    }else{
//        perror("relocation return is NOT NULL");
        if(orig->brokenHeart){
//            perror("relocation return orig->forward");
            return orig->forward_pointer;
        }else{
//            perror("relocation return CopyToFreeMem(orig)");
            ObjRef copy = CopyObjectToFreeMem(orig);
            orig->forward_pointer = copy;
            orig->brokenHeart = true;
            return copy;


        }
    }
//    return copy;
}

void reAllocateNeeded(void) {
//    if (rv != NULL) {
    rv = relocate(rv);
//   }
    bip.op1 = relocate(bip.op1);
    bip.op2 = relocate(bip.op2);
    bip.res = relocate(bip.res);
    bip.rem = relocate(bip.rem);

    for(int i = 0; i < sp; i++){
        if(stack[i].isObjRef){
            stack[i].u.objRef = relocate(stack[i].u.objRef);
        }
    }
    for(int i = 0; i < sda_size; i++){
        sda[i] = relocate(sda[i]);
    }
}

void scan(void){
    char *scan = targetMemoryPointer;
    size_t objSize;
    while(scan < freePointer){
        ObjRef objekt = (ObjRef) scan;
        if(!IS_PRIMITIVE(objekt)){
            objSize  = sizeof(struct ObjRef) + GET_ELEMENT_COUNT(objekt) * sizeof(ObjRef);
            for(int i = 0; i < GET_ELEMENT_COUNT(objekt); i++){
//                perror("relocating in scan...");
                objekt->forward_pointer = relocate(objekt->forward_pointer);
                GET_REFS_PTR(objekt)[i] = relocate(GET_REFS_PTR(objekt)[i]);
//                perror("relocating in scan COMPLETE");

            }
        }else {
            objSize  = sizeof(struct ObjRef) + objekt->size;
        }
        scan += objSize;
    }
}

//void printMemoryState(const char *stage) {
//    printf("Memory state %s GC:\n", stage);
//    printf("Free Pointer: %p\n", freePointer);
//    printf("Memory Half End: %p\n", memoryHalfEnd);
//}

void garbageCollect(void) {
//    deletedBytes = 0;
//    printf("Bevor GC\n");
//    printMemoryState("before");


//    printf("Starting garbage collection...\n");
    switchMemory();
//    printf("Memory Switched\n");
    reAllocateNeeded();
//    printf("reAllocated all\n");
    scan();
//    printf("GC Success :D\n");

//    printf("After GC\n");
//    printMemoryState("after");
}

ObjRef reserveSpaceForObject(size_t size){
    if(freePointer + size >= memoryHalfEnd){
        garbageCollect();
    }
    if(freePointer + size >= memoryHalfEnd){
        perror("Man you are sick you need help");
        exit(EXIT_FAILURE);
    }
    ObjRef obj = (ObjRef)freePointer;
    obj->brokenHeart = false;
    obj->forward_pointer = NULL;
    freePointer += size;
//    readdenBytes += size;

    return obj;
}

void fatalError(char *msg) {
    printf("Fatal error: %s\n", msg);
    exit(1);
}


void * newPrimObject(int dataSize) {
    ObjRef bigObjRef;

//    bigObjRef = malloc(sizeof(unsigned int) + dataSize * sizeof(unsigned char));
    bigObjRef = reserveSpaceForObject(sizeof(*(bigObjRef)) + dataSize * sizeof(unsigned char));
//    bigObjRef = reserveSpaceForObject(dataSize);
//    bigObjRef = reserveSpaceForObject(sizeof(struct ObjRef) + dataSize);
    if (bigObjRef == NULL) {
        fatalError("newPrimObject() got no memory");
    }
    bigObjRef->size = dataSize;
    return bigObjRef;
}

void * getPrimObjectDataPointer(void * obj){
    ObjRef oo = ((ObjRef)  (obj));
    return oo->data;
}


void pushStackSlot(StackSlot x){
    stack[sp++] = x;
}
void pushBIG(int x){
    StackSlot stackObj;

    stackObj.isObjRef = true;
    bigFromInt(x);
    stackObj.u.objRef = bip.res;
    stack[sp++] = stackObj;
}
void pushNumber(int x){
    StackSlot stackObject;

    stackObject.isObjRef = false;
    stackObject.u.number = x;

    stack[sp++] = stackObject;
}
void pushRef(ObjRef x) {
    StackSlot stackObject;

    stackObject.isObjRef = true;
    stackObject.u.objRef = x;
//    if(sp < STACK_SIZE){
    stack[sp++] = stackObject;
//    }else{
//        fprintf(stderr, "pushRef: Stack overflow. \n");
//        exit(EXIT_FAILURE);
//    }

}

StackSlot popStackSlot(){
    return stack[--sp];
}
ObjRef popRef(){
    return popStackSlot().u.objRef;
}
int popNumber(){
    return popStackSlot().u.number;
}

void add(void){
    bip.op2 = popRef();
    bip.op1 = popRef();
    bigAdd();
    pushRef(bip.res);
}
void sub(void){
    bip.op2 = popRef();
    bip.op1 = popRef();
    bigSub();
    pushRef(bip.res);
}
void mul(void){
    bip.op1 = popRef();
    bip.op2 = popRef();
    bigMul();
    pushRef(bip.res);
}
void divi(void){
    bip.op2 = popRef();
    bip.op1 = popRef();
    bigDiv();
    pushRef(bip.res);
}
void mod(void){
    bip.op2 = popRef();
    bip.op1 = popRef();
    bigDiv();
    pushRef(bip.rem);
}
void rdint(void){
//    int num;
//    scanf("%d", &num);
//    pushBIG(num);

    bigRead(stdin);
    pushRef(bip.res);
}
void wrint(void){
//    printf("%d", popData());
    bip.op1 = popRef();
    bigPrint(stdout);
    //printf("%d", bigSgn());
}
void wrchr(void){
    bip.op1 = popRef();
    printf("%c", bigToInt());
}
void rdchr(void){
    char input;
    scanf("%c", &input);
    pushBIG(input);
//    bigRead(stdin);
//    pushRef(bip.res);
}

void pushg(int x){
    pushRef(sda[x]);
}
void popg(int x){
    sda[x] = popRef();
}
void asf(int n){
    pushNumber(fp);
    fp=sp;
    sp = sp+n;
}
void rsf(void){
    sp = fp;
    fp = popNumber();
}
void pushl(int x){
    pushStackSlot(stack[fp+x]);
}
void popl(int x){
    stack[fp+x] = popStackSlot();
}

void eq(void){
    bip.op2 = popRef();
    bip.op1 = popRef();
    int res = bigCmp();
    pushBIG(res == 0);
}
void ne(void){
    bip.op2 = popRef();
    bip.op1 = popRef();
    int res = bigCmp();
    pushBIG(res != 0);

}
void lt(void){
    bip.op2 = popRef();
    bip.op1 = popRef();
//    int res = bigCmp();
    pushBIG(bigCmp() < 0);

}
void le(void){
    bip.op2 = popRef();
    bip.op1 = popRef();
    int res = bigCmp();
    pushBIG(res <= 0);

}
void gt(void){
    bip.op2 = popRef();
    bip.op1 = popRef();
    int res = bigCmp();
    pushBIG(res > 0);
}
void ge(void){
    bip.op2 = popRef();
    bip.op1 = popRef();
    int res = bigCmp();
    pushBIG(res >= 0);

}
void jmp(int target){
    pc = target;
}
void brf(int target) {
    bip.op1 = popRef();
    if (bigToInt() == 0)
        pc = target;
}
void brt(int target) {
    bip.op1 = popRef();
    if (bigToInt() == 1)
        pc = target;
}

void call(int target){
    pushNumber(pc);
    pc = target;
}
void ret(void){
    pc = popNumber();
}
void drop(int n){
    sp -= n;
}
void pushr(void){
    pushRef(rv);
}
void popr(void){
    rv = popRef();
}
//it might make an issue with the testing because of the Reference Stored in the stack if not keep it !!
void dup(void){
    ObjRef temp = popRef();
    pushRef(temp);
    pushRef(temp);
// stack[sp++] = stack[sp-1];
}

void new(int n){
    ObjRef obj;

    unsigned int objSize;
    objSize = sizeof(*obj) + (n * sizeof(void *));
//    if((obj = malloc(objSize)) == NULL){
//        perror("malloc");
//    }

    obj = reserveSpaceForObject(objSize);
    for (int i = 0; i < n; i++) {
        GET_REFS_PTR(obj)[i] = NULL;
        // countOfComp++;
    }
    obj->size = MSB + n;
    pushRef(obj);
}
void getf(int n){
    stack[sp-1].u.objRef = GET_REFS_PTR(stack[sp-1].u.objRef)[n];
}
void putf(int n){
    GET_REFS_PTR(stack[sp-2].u.objRef)[n] = popRef();
    drop(1);
}
void newa(void){
    bip.op1 = popRef();
    new(bigToInt());
}
void getfa(void){
    bip.op1 = popRef();
    //bigPrint(stdout);
    getf(bigToInt());
}
void putfa(void){
    ObjRef value = popRef();
    bip.op1 = popRef();
    GET_REFS_PTR(stack[sp-1].u.objRef)[bigToInt()] = value;
    sp--;
}
void getsz(void){
    sp--;
    if(IS_PRIMITIVE(stack[sp].u.objRef)){
        pushBIG(-1);
    }else{
        pushBIG(GET_ELEMENT_COUNT(stack[sp].u.objRef));
    }
}
void pushn(void){
    ObjRef obj = NULL;
    pushRef(obj);
}
void refeq(void){
    ObjRef a = popRef();
    ObjRef b = popRef();

    if(a == b){
        pushBIG(1);
    }else{
        pushBIG(0);
    }
}
void refne(void){
    ObjRef a = popRef();
    ObjRef b = popRef();

    if(a != b){
        pushBIG(1);
    }else{
        pushBIG(0);
    }
}

//void printInstruction(unsigned int instruction, int progCounter){
//    int opCode = instruction >> 24;
//    int immediate = SIGN_EXTEND(IMMEDIATE(instruction));
//    switch (opCode){
//        case HALT:
//            printf("%03d:    halt\n", progCounter);
//            break;
//        case PUSHC:
//            printf("%03d:    pushc%4d\n", progCounter, immediate);
//            break;
//        case ADD:
//            printf("%03d:    add\n", progCounter);
//            break;
//        case SUB:
//            printf("%03d:    sub\n", progCounter);
//            break;
//        case MUL:
//            printf("%03d:    mul\n", progCounter);
//            break;
//        case DIV:
//            printf("%03d:    div\n", progCounter);
//            break;
//        case MOD:
//            printf("%03d:    mod\n", progCounter);
//            break;
//        case RDINT:
//            printf("%03d:    rdint\n", progCounter);
//            break;
//        case WRINT:
//            printf("%03d:    wrint\n", progCounter);
//            break;
//        case RDCHR:
//            printf("%03d:    rdchr\n", progCounter);
//            break;
//        case WRCHR:
//            printf("%03d:    wrchr\n", progCounter);
//            break;
//        case PUSHG:
//            printf("%03d:    pushg%4d\n", progCounter, immediate);
//            break;
//        case POPG:
//            printf("%03d:    popg%5d\n", progCounter, immediate);
//            break;
//        case ASF:
//            printf("%03d:    asf%4d\n", progCounter, immediate);
//            break;
//        case RSF:
//            printf("%03d:    rsf\n", progCounter);
//            break;
//        case PUSHL:
//            printf("%03d:    pushl%4d\n", progCounter, immediate);
//            break;
//        case POPL:
//            printf("%03d:    popl%5d\n", progCounter, immediate);
//            break;
//        case EQ:
//            printf("%03d:    eq\n", progCounter);
//            break;
//        case NE:
//            printf("%03d:    ne\n", progCounter);
//            break;
//        case LT:
//            printf("%03d:    lt\n", progCounter);
//            break;
//        case LE:
//            printf("%03d:    le\n", progCounter);
//            break;
//        case GT:
//            printf("%03d:    gt\n", progCounter);
//            break;
//        case GE:
//            printf("%03d:    ge\n", progCounter);
//            break;
//        case JMP:
//            printf("%03d:    jmp%5d\n", progCounter, immediate);
//            break;
//        case BRF:
//            printf("%03d:    brf%5d\n", progCounter, immediate);
//            break;
//        case BRT:
//            printf("%03d:    brt%5d\n", progCounter, immediate);
//            break;
//        case CALL:
//            printf("%03d:    call%5d\n", progCounter, immediate);
//            break;
//        case RET:
//            printf("%03d:    ret\n", progCounter);
//            break;
//        case DROP:
//            printf("%03d:    drop%5d\n", progCounter, immediate);
//            break;
//        case PUSHR:
//            printf("%03d:    pushr\n", progCounter);
//            break;
//        case POPR:
//            printf("%03d:    popr\n", progCounter);
//            break;
//        case DUP:
//            printf("%03d:    dup\n", progCounter);
//            break;
//        case NEW:
//            printf("%03d:    new%5d\n", progCounter, immediate);
//            break;
//        case GETF:
//            printf("%03d:    getf%5d\n", progCounter, immediate);
//            break;
//        case PUTF:
//            printf("%03d:    putf%5d\n", progCounter, immediate);
//            break;
//        case NEWA:
//            printf("%03d:    newa\n", progCounter);
//            break;
//        case GETFA:
//            printf("%03d:    getfa\n", progCounter);
//            break;
//        case PUTFA:
//            printf("%03d:    putfa\n", progCounter);
//            break;
//        case GETSZ:
//            printf("%03d:    getsz\n", progCounter);
//            break;
//        case PUSHN:
//            printf("%03d:    pushn\n", progCounter);
//            break;
//        case REFEQ:
//            printf("%03d:    refeq\n", progCounter);
//            break;
//        case REFNE:
//            printf("%03d:    refne\n", progCounter);
//            break;
//    }
//}

void executeInstruction(unsigned int instruction){
    int opCode = instruction >> 24;
    int immediate = SIGN_EXTEND(IMMEDIATE(instruction));
    switch (opCode){
        case HALT:
            break;
        case PUSHC:
            pushBIG(immediate);
            break;
        case ADD:
            add();
            break;
        case SUB:
            sub();
            break;
        case MUL:
            mul();
            break;
        case DIV:
            divi();
            break;
        case MOD:
            mod();
            break;
        case RDINT:
            rdint();
            break;
        case WRINT:
            wrint();
            break;
        case RDCHR:
            rdchr();
            break;
        case WRCHR:
            wrchr();
            break;
        case PUSHG:
            pushg(immediate);
            break;
        case POPG:
            popg(immediate);
            break;
        case ASF:
            asf(immediate);
            break;
        case RSF:
            rsf();
            break;
        case PUSHL:
            pushl(immediate);
            break;
        case POPL:
            popl(immediate);
            break;
        case EQ:
            eq();
            break;
        case NE:
            ne();
            break;
        case LT:
            lt();
            break;
        case LE:
            le();
            break;
        case GT:
            gt();
            break;
        case GE:
            ge();
            break;
        case JMP:
            jmp(immediate);
            break;
        case BRF:
            brf(immediate);
            break;
        case BRT:
            brt(immediate);
            break;
        case CALL:
            call(immediate);
            break;
        case RET:
            ret();
            break;
        case DROP:
            drop(immediate);
            break;
        case PUSHR:
            pushr();
            break;
        case POPR:
            popr();
            break;
        case DUP:
            dup();
            break;
        case NEW:
            new(immediate);
            break;
        case GETF:
            getf(immediate);
            break;
        case PUTF:
            putf(immediate);
            break;
        case NEWA:
            newa();
            break;
        case GETFA:
            getfa();
            break;
        case PUTFA:
            putfa();
            break;
        case GETSZ:
            getsz();
            break;
        case PUSHN:
            pushn();
            break;
        case REFEQ:
            refeq();
            break;
        case REFNE:
            refne();
            break;
    }
}

int main(int argc, char *argv[]){
    if(argc < 2 || argc > 6){
        return 1;
    }

    for(int i = 1; i < argc; i++){
        if(strcmp(argv[i], "--stack") == 0){
            if(argv[i+1] != NULL){
                STACK_SIZE = atoi(argv[i+1]);
            }
        }
        if(strcmp(argv[i], "--heap") == 0){
            if(argv[i+1] != NULL){
                MEM_SIZE = atoi(argv[i+1]);
            }
        }
    }
//    if(argc == 2) {
    setupMemory(MEM_SIZE);
    setupStack(STACK_SIZE);
    FILE *fp = NULL;

    if ((fp = fopen(argv[1], "r")) == NULL) {
        perror("ERROR - fopen");
        return 1;
    }

    //check data INFO
    char* formatIdentifire[5];
    int version;
    int instrSize;
//        int sdaSize;

    fread(&formatIdentifire, sizeof(unsigned int), 1, fp);
    fread(&version, sizeof(unsigned int), 1, fp);
    fread(&instrSize, sizeof(unsigned int), 1, fp);
    fread(&sda_size, sizeof(unsigned int), 1, fp);

    //printf("format: %s, version: %d, instrSize: %d, sdaSize: %d\n", formatIdentifire, version, instrSize, sdaSize);



    if(sda_size > 0){
        sda = malloc(sda_size * sizeof(ObjRef));
    }

    unsigned int order[instrSize];

    fread(&order, sizeof(unsigned int), instrSize, fp);
    if(fclose(fp) != 0){
        perror("ERROR (fclose)");
    }

    printf("Ninja Virtual Machine started\n");


    int instruction = order[pc];
    int opCode = instruction >> 24;
//        for(int i = 0; i < instrSize; i++){
//            printInstruction(order[i], i);
//            opCode = order[i] >> 24;
//        }
    while (opCode != HALT){
        instruction = order[pc];
        pc++;
//            printInstruction(instruction, pc);
        executeInstruction(instruction);
        opCode = instruction >> 24;
    }

//    }else{
//        printf("Error: no code file specified\n");
//    }
//    printf("STACK: %d; MEMORY: %d", STACK_SIZE, MEM_SIZE);
    printf("Ninja Virtual Machine stopped\n");
    free(memory);
    free(sda);
    free(stack);
    return 0;
}