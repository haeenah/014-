//
//  smm_node.c
//  SMMarble
//
//  Created by Juyeop Kim on 2023/11/05.
//

#include "smm_common.h"
#include "smm_object.h"
#include <string.h>

#define MAX_NODETYPE    7
#define MAX_GRADE       9


//one structure is used for every kind of object
//(board node / food card / festival card / grade history)
//Unused members are just left as 0.
typedef struct smmObject {
    char name[MAX_CHARNAME];    // node name, food name, festival string, lecture name
    smmObjType_e objType;       // what kind of object this is
    int type;                   // node type (smmNode_e) -- board node only
    int credit;                 // credit of the lecture -- lecture node / grade history
    int energy;                 // energy to consume (node) or to charge (node, food card)
    smmGrade_e grade;           // grade -- grade history only
} smmObject_t;


//strings (only visible in this file)
static char* smmNodeName[MAX_NODETYPE] = {
    "lecture",
    "restaurant",
    "laboratory",
    "home",
    "experiment",
    "food chance",
    "festival"
};

static char* smmGradeName[MAX_GRADE] = {
    "A+", "A0", "A-",
    "B+", "B0", "B-",
    "C+", "C0", "C-"
};

static float smmGradePoint[MAX_GRADE] = {
    4.5f, 4.0f, 3.7f,
    3.5f, 3.0f, 2.7f,
    2.5f, 2.0f, 1.7f
};


//object generation
void* smmObj_genObject(char* name, smmObjType_e objType, int type, int credit, int energy, smmGrade_e grade)
{
    smmObject_t* obj = (smmObject_t*)malloc(sizeof(smmObject_t));
    
    if (obj == NULL)
        return NULL;
    
    strncpy(obj->name, name, MAX_CHARNAME - 1);
    obj->name[MAX_CHARNAME - 1] = '\0';
    obj->objType = objType;
    obj->type = type;
    obj->credit = credit;
    obj->energy = energy;
    obj->grade = grade;
    
    return (void*)obj;
}


//member retrieving
char* smmObj_getObjectName(void* obj)
{
    return ((smmObject_t*)obj)->name;
}

smmObjType_e smmObj_getObjectObjType(void* obj)
{
    return ((smmObject_t*)obj)->objType;
}

int smmObj_getObjectType(void* obj)
{
    return ((smmObject_t*)obj)->type;
}

int smmObj_getObjectCredit(void* obj)
{
    return ((smmObject_t*)obj)->credit;
}

int smmObj_getObjectEnergy(void* obj)
{
    return ((smmObject_t*)obj)->energy;
}

smmGrade_e smmObj_getObjectGrade(void* obj)
{
    return ((smmObject_t*)obj)->grade;
}


//element to string
char* smmObj_getNodeName(smmNode_e type)
{
    if (type < 0 || type >= MAX_NODETYPE)
        return "unknown";
    return smmNodeName[type];
}

char* smmObj_getGradeName(smmGrade_e grade)
{
    if (grade < 0 || grade >= MAX_GRADE)
        return "unknown";
    return smmGradeName[grade];
}

float smmObj_getGradePoint(smmGrade_e grade)
{
    if (grade < 0 || grade >= MAX_GRADE)
        return 0.0f;
    return smmGradePoint[grade];
}
