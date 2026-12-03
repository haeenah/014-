//
//  smm_object.h
//  SMMarble object
//
//  Created by Juyeop Kim on 2023/11/05.
//

#ifndef smm_object_h
#define smm_object_h

/* object type : what kind of data an object holds */
typedef enum smmObjType {
    smmObjType_board = 0,   // board node
    smmObjType_food,        // food card
    smmObjType_festival,    // festival card
    smmObjType_grade        // grade history (a lecture taken by a player)
} smmObjType_e;

/* node type (same numbers as the 2nd column of marbleBoardConfig.txt) */
typedef enum smmNode {
    lecture = 0,
    restaurant,
    laboratory,
    home,
    experiment,
    foodChance,
    festival,
    smmNode_NR              // number of node types (not a real type)
} smmNode_e;

/* grade */
typedef enum smmGrade {
    smmGrade_Ap = 0,        // A+
    smmGrade_A0,
    smmGrade_Am,            // A-
    smmGrade_Bp,
    smmGrade_B0,
    smmGrade_Bm,
    smmGrade_Cp,
    smmGrade_C0,
    smmGrade_Cm,
    smmGrade_NR             // number of grades (not a real grade)
} smmGrade_e;


//object generation
//  node        : (name, smmObjType_board,    nodeType, credit, energy, 0)
//  food card   : (name, smmObjType_food,     0,        0,      energy, 0)
//  festival    : (name, smmObjType_festival, 0,        0,      0,      0)
//  grade       : (lectureName, smmObjType_grade, 0, credit, 0, grade)
void* smmObj_genObject(char* name, smmObjType_e objType, int type, int credit, int energy, smmGrade_e grade);

//member retrieving
char*        smmObj_getObjectName(void* obj);
smmObjType_e smmObj_getObjectObjType(void* obj);
int          smmObj_getObjectType(void* obj);
int          smmObj_getObjectCredit(void* obj);
int          smmObj_getObjectEnergy(void* obj);
smmGrade_e   smmObj_getObjectGrade(void* obj);

//element to string / value
char*  smmObj_getNodeName(smmNode_e type);
char*  smmObj_getGradeName(smmGrade_e grade);
float  smmObj_getGradePoint(smmGrade_e grade);  // 4.5 scale (A+ = 4.5 ... C- = 1.7)

#endif /* smm_object_h */
