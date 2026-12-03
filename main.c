//
//  main.c
//  SMMarble
//
//  Created by Juyeop Kim on 2023/11/05.
//

#include <time.h>
#include <string.h>
#include "smm_object.h"
#include "smm_database.h"
#include "smm_common.h"

#define BOARDFILEPATH "marbleBoardConfig.txt"
#define FOODFILEPATH "marbleFoodConfig.txt"
#define FESTFILEPATH "marbleFestivalConfig.txt"


//board configuration parameters
static int board_nr;
static int food_nr;
static int festival_nr;


//player information (kept only in main.c)
typedef struct player {
    char name[MAX_CHARNAME];
    int pos;                // index of the node where the player stays
    int credit;             // accumulated credit
    int energy;             // current energy (can be negative)
    int flag_experiment;    // 1 : doing an experiment
    int exp_threshold;      // die value needed to finish the experiment
    int graduated;          // 1 : graduated
} player_t;

static player_t players[MAX_PLAYER];
static int player_nr;


//function prototypes
static void clearInputBuffer(void);
static int  readInt(const char* prompt, int* out);
static void* getNode(int index);
static int  findLabNode(void);

int   isGraduated(void);                                    //check if any player is graduated
int   generatePlayers(int n, int initEnergy);               //generate a new player
void  printGrades(int player);                              //print grade history of the player
void  goForward(int player, int step);                      //make player go "step" steps on the board (check if player is graduated)
void  printPlayerStatus(int turn);                          //print all player status at the beginning of each turn
float calcAverageGrade(int player);                         //calculate average grade of the player
smmGrade_e takeLecture(int player, char *lectureName, int credit); //take the lecture (insert a grade of the player)
void* findGrade(int player, char *lectureName);             //find the grade from the player's grade history



//----------------------------------------------------------------------------
// input helpers
//----------------------------------------------------------------------------

//throw away everything left in the current input line
static void clearInputBuffer(void)
{
    int c;
    while ((c = getchar()) != '\n' && c != EOF)
        ;
}

//read an integer. Re-ask when the input is not a number.
//return 1 : success, 0 : input stream is closed
static int readInt(const char* prompt, int* out)
{
    while (1)
    {
        printf("%s", prompt);
        if (scanf("%d", out) == 1)
        {
            clearInputBuffer();
            return 1;
        }
        if (feof(stdin))
            return 0;
        clearInputBuffer();
        printf("  Invalid input. Please type a number.\n");
    }
}

//wait until the user presses Enter
static void waitEnter(void)
{
    int c = getchar();
    if (c != '\n' && c != EOF)
        clearInputBuffer();
}


//----------------------------------------------------------------------------
// board helpers
//----------------------------------------------------------------------------

static void* getNode(int index)
{
    return smmdb_getData(LISTNO_NODE, index);
}

//index of the laboratory node (-1 if there is none)
static int findLabNode(void)
{
    int i;
    for (i = 0; i < board_nr; i++)
    {
        if (smmObj_getObjectType(getNode(i)) == laboratory)
            return i;
    }
    return -1;
}


//----------------------------------------------------------------------------
// player / grade functions
//----------------------------------------------------------------------------

//return the index of a graduated player (-1 if nobody is graduated)
int isGraduated(void)
{
    int i;
    for (i = 0; i < player_nr; i++)
    {
        if (players[i].graduated)
            return i;
    }
    return -1;
}

//get player names and initialize the players
//return 0 : success, -1 : input failed
int generatePlayers(int n, int initEnergy)
{
    int i;
    for (i = 0; i < n; i++)
    {
        printf("Input player %i's name : ", i + 1);
        if (scanf("%199s", players[i].name) != 1)  //199 = MAX_CHARNAME - 1
            return -1;
        clearInputBuffer();
        
        players[i].pos = 0;
        players[i].credit = 0;
        players[i].energy = initEnergy;
        players[i].flag_experiment = 0;
        players[i].exp_threshold = 0;
        players[i].graduated = 0;
    }
    return 0;
}

//find the grade of the lecture in the player's grade history (NULL if not taken)
void* findGrade(int player, char *lectureName)
{
    int i;
    int len = smmdb_len(LISTNO_OFFSET_GRADE + player);
    
    for (i = 0; i < len; i++)
    {
        void* obj = smmdb_getData(LISTNO_OFFSET_GRADE + player, i);
        if (strcmp(smmObj_getObjectName(obj), lectureName) == 0)
            return obj;
    }
    return NULL;
}

//take the lecture : give a random grade, save it in the grade history, add the credit
smmGrade_e takeLecture(int player, char *lectureName, int credit)
{
    smmGrade_e grade = (smmGrade_e)(rand() % smmGrade_NR);
    void* obj = smmObj_genObject(lectureName, smmObjType_grade, 0, credit, 0, grade);
    
    if (obj == NULL || smmdb_addTail(LISTNO_OFFSET_GRADE + player, obj) < 0)
    {
        printf("[ERROR] failed to save the grade of %s\n", lectureName);
        return grade;
    }
    
    players[player].credit += credit;
    return grade;
}

//credit-weighted average of the grades (4.5 scale)
float calcAverageGrade(int player)
{
    int i;
    int len = smmdb_len(LISTNO_OFFSET_GRADE + player);
    float sum = 0.0f;
    int credits = 0;
    
    for (i = 0; i < len; i++)
    {
        void* obj = smmdb_getData(LISTNO_OFFSET_GRADE + player, i);
        sum += smmObj_getGradePoint(smmObj_getObjectGrade(obj)) * smmObj_getObjectCredit(obj);
        credits += smmObj_getObjectCredit(obj);
    }
    
    if (credits == 0)
        return 0.0f;
    return sum / credits;
}

//print every lecture the player has taken
void printGrades(int player)
{
    int i;
    int len = smmdb_len(LISTNO_OFFSET_GRADE + player);
    
    printf("\n--------- grade history of %s ---------\n", players[player].name);
    if (len == 0)
        printf("  (no lecture taken yet)\n");
    
    for (i = 0; i < len; i++)
    {
        void* obj = smmdb_getData(LISTNO_OFFSET_GRADE + player, i);
        printf("  %i. %s / credit : %i / grade : %s\n", i + 1,
               smmObj_getObjectName(obj),
               smmObj_getObjectCredit(obj),
               smmObj_getGradeName(smmObj_getObjectGrade(obj)));
    }
    printf("  total credit : %i / average grade : %.2f\n", players[player].credit, calcAverageGrade(player));
    printf("---------------------------------------------\n\n");
}

//print the status of all players at the beginning of each turn
void printPlayerStatus(int turn)
{
    int i;
    
    printf("\n=============================== PLAYER STATUS ===============================\n");
    for (i = 0; i < player_nr; i++)
    {
        printf("%s %s : position %i (%s) / ",
               (i == turn) ? ">>" : "  ",
               players[i].name,
               players[i].pos,
               smmObj_getObjectName(getNode(players[i].pos)));
        
        if (players[i].flag_experiment)
            printf("EXPERIMENTING (needs die >= %i) / ", players[i].exp_threshold);
        else
            printf("not experimenting / ");
        
        printf("credit : %i / energy : %i\n", players[i].credit, players[i].energy);
    }
    printf("=============================================================================\n");
}

//move the player "step" nodes forward. Print every node on the way.
//Every time the player reaches the home node, the energy is charged.
//If the player has enough credit at that moment, the player graduates and stops there.
void goForward(int player, int step)
{
    int i;
    player_t* p = &players[player];
    
    printf("  %s moves : %s", p->name, smmObj_getObjectName(getNode(p->pos)));
    
    for (i = 0; i < step; i++)
    {
        void* node;
        
        p->pos = (p->pos + 1) % board_nr;
        node = getNode(p->pos);
        printf(" -> %s", smmObj_getObjectName(node));
        
        if (smmObj_getObjectType(node) == home)
        {
            p->energy += smmObj_getObjectEnergy(node);
            printf("(+%i energy)", smmObj_getObjectEnergy(node));
            
            if (p->credit >= GRADUATE_CREDIT)
            {
                p->graduated = 1;
                break;
            }
        }
    }
    printf("\n");
}


//----------------------------------------------------------------------------
// game flow
//----------------------------------------------------------------------------

int rolldie(int player)
{
    int c;
    
    while (1)
    {
        printf(" Press Enter to roll a die (type g + Enter to see grade): ");
        c = getchar();
        if (c == EOF)
            break;
        if (c != '\n')
            clearInputBuffer();
        
        if (c == 'g')
        {
            printGrades(player);
            continue;
        }
        break;
    }
    
    return (rand()%MAX_DIE + 1);
}


//action code when a player stays at a node
void actionNode(int player)
{
    player_t* p = &players[player];
    void* node = getNode(p->pos);
    int type = smmObj_getObjectType(node);
    
    switch(type)
    {
        case lecture:
        {
            char* lectureName = smmObj_getObjectName(node);
            int credit = smmObj_getObjectCredit(node);
            int needEnergy = smmObj_getObjectEnergy(node);
            
            printf("  [Lecture] %s (credit : %i, energy needed : %i)\n", lectureName, credit, needEnergy);
            
            if (findGrade(player, lectureName) != NULL)
            {
                printf("  You already took this lecture.\n");
            }
            else if (p->energy < needEnergy)
            {
                printf("  Not enough energy (you have %i). You cannot take this lecture.\n", p->energy);
            }
            else
            {
                int choice;
                
                //1 : take, 0 : drop (also drop when the input stream is closed)
                while (1)
                {
                    if (!readInt("  Take this lecture? (1 : take, 0 : drop) : ", &choice))
                    {
                        choice = 0;
                        break;
                    }
                    if (choice == 0 || choice == 1)
                        break;
                }
                
                if (choice == 1)
                {
                    smmGrade_e grade;
                    
                    p->energy -= needEnergy;
                    grade = takeLecture(player, lectureName, credit);
                    printf("  %s took %s. Grade : %s  (credit : %i, energy : %i)\n",
                           p->name, lectureName, smmObj_getGradeName(grade), p->credit, p->energy);
                }
                else
                {
                    printf("  %s dropped %s.\n", p->name, lectureName);
                }
            }
            break;
        }
        
        case restaurant:
        {
            p->energy += smmObj_getObjectEnergy(node);
            printf("  [Restaurant] %s : +%i energy (energy : %i)\n",
                   smmObj_getObjectName(node), smmObj_getObjectEnergy(node), p->energy);
            break;
        }
        
        case laboratory:
        {
            if (p->flag_experiment)
            {
                int die;
                
                printf("  [Laboratory] %s is doing an experiment (success if die >= %i)\n",
                       p->name, p->exp_threshold);
                
                die = rolldie(player);
                p->energy -= smmObj_getObjectEnergy(node);
                printf("  Die : %i / experiment cost : -%i energy (energy : %i)\n",
                       die, smmObj_getObjectEnergy(node), p->energy);
                
                if (die >= p->exp_threshold)
                {
                    p->flag_experiment = 0;
                    printf("  Experiment succeeded! %s finished the experiment.\n", p->name);
                }
                else
                {
                    printf("  Experiment failed... %s stays in the laboratory.\n", p->name);
                }
            }
            else
            {
                printf("  [Laboratory] %s is not doing an experiment. Nothing happens.\n", p->name);
            }
            break;
        }
        
        case home:
        {
            //energy is already charged in goForward() when the player reaches home
            printf("  [Home] Sweet home.\n");
            break;
        }
        
        case experiment:
        {
            int lab = findLabNode();
            
            if (lab < 0)
            {
                printf("  [Experiment] There is no laboratory on the board. Nothing happens.\n");
            }
            else
            {
                p->flag_experiment = 1;
                p->exp_threshold = rand() % MAX_DIE + 1;
                p->pos = lab;
                printf("  [Experiment] %s goes to the %s. Experiment starts! (success if die >= %i)\n",
                       p->name, smmObj_getObjectName(getNode(lab)), p->exp_threshold);
            }
            break;
        }
        
        case foodChance:
        {
            if (food_nr <= 0)
            {
                printf("  [Food chance] There is no food card.\n");
            }
            else
            {
                void* card = smmdb_getData(LISTNO_FOODCARD, rand() % food_nr);
                p->energy += smmObj_getObjectEnergy(card);
                printf("  [Food chance] Food card : %s (%+i energy) -> energy : %i\n",
                       smmObj_getObjectName(card), smmObj_getObjectEnergy(card), p->energy);
            }
            break;
        }
        
        case festival:
        {
            if (festival_nr <= 0)
            {
                printf("  [Festival] There is no festival card.\n");
            }
            else
            {
                void* card = smmdb_getData(LISTNO_FESTCARD, rand() % festival_nr);
                printf("  [Festival] Mission : %s\n", smmObj_getObjectName(card));
                printf("  Do the mission and press Enter...");
                waitEnter();
            }
            break;
        }
        
        default:
            break;
    }
}



int main(int argc, const char * argv[]) {
    
    FILE* fp;
    char name[MAX_CHARNAME];
    int type;
    int credit;
    int energy;
    int turn;
    int winner;
    
    board_nr = 0;
    food_nr = 0;
    festival_nr = 0;
    
    srand(time(NULL));
    
    
    //1. import parameters ---------------------------------------------------------------------------------
    //1-1. boardConfig 
    if ((fp = fopen(BOARDFILEPATH,"r")) == NULL)
    {
        printf("[ERROR] failed to open %s. This file should be in the same directory of SMMarble.exe.\n", BOARDFILEPATH);
        getchar();
        return -1;
    }
    
    printf("Reading board component......\n");
    while (fscanf(fp, "%199s %d %d %d", name, &type, &credit, &energy) == 4) //read a node parameter set
    {
        void* obj;
        
        if (type < 0 || type >= smmNode_NR)
        {
            printf("[ERROR] wrong node type (%i) at node %i of %s\n", type, board_nr, BOARDFILEPATH);
            fclose(fp);
            return -1;
        }
        
        //store the parameter set
        obj = smmObj_genObject(name, smmObjType_board, type, credit, energy, (smmGrade_e)0);
        if (obj == NULL || smmdb_addTail(LISTNO_NODE, obj) < 0)
        {
            printf("[ERROR] failed to store node %i\n", board_nr);
            fclose(fp);
            return -1;
        }
        
        printf("node %2i : %s (%s, credit %i, energy %i)\n", board_nr, name,
               smmObj_getNodeName((smmNode_e)type), credit, energy);
        board_nr++;
    }
    fclose(fp);
    printf("Total number of board nodes : %i\n", board_nr);
    
    //the first node must be the home node
    if (board_nr <= 0 || smmObj_getObjectType(getNode(0)) != home)
    {
        printf("[ERROR] the first node of %s must be a home node.\n", BOARDFILEPATH);
        return -1;
    }
    
    
    
    //2. food card config 
    if ((fp = fopen(FOODFILEPATH,"r")) == NULL)
    {
        printf("[ERROR] failed to open %s. This file should be in the same directory of SMMarble.exe.\n", FOODFILEPATH);
        return -1;
    }
    
    printf("\n\nReading food card component......\n");
    while (fscanf(fp, "%199s %d", name, &energy) == 2) //read a food parameter set
    {
        //store the parameter set
        void* obj = smmObj_genObject(name, smmObjType_food, 0, 0, energy, (smmGrade_e)0);
        if (obj == NULL || smmdb_addTail(LISTNO_FOODCARD, obj) < 0)
        {
            printf("[ERROR] failed to store food card %i\n", food_nr);
            fclose(fp);
            return -1;
        }
        
        printf("food card %2i : %s (%+i energy)\n", food_nr, name, energy);
        food_nr++;
    }
    fclose(fp);
    printf("Total number of food cards : %i\n", food_nr);
    
    
    
    //3. festival card config 
    if ((fp = fopen(FESTFILEPATH,"r")) == NULL)
    {
        printf("[ERROR] failed to open %s. This file should be in the same directory of SMMarble.exe.\n", FESTFILEPATH);
        return -1;
    }
    
    printf("\n\nReading festival card component......\n");
    while (fscanf(fp, "%199s", name) == 1) //read a festival card string
    {
        //store the parameter set
        void* obj = smmObj_genObject(name, smmObjType_festival, 0, 0, 0, (smmGrade_e)0);
        if (obj == NULL || smmdb_addTail(LISTNO_FESTCARD, obj) < 0)
        {
            printf("[ERROR] failed to store festival card %i\n", festival_nr);
            fclose(fp);
            return -1;
        }
        
        printf("festival card %2i : %s\n", festival_nr, name);
        festival_nr++;
    }
    fclose(fp);
    printf("Total number of festival cards : %i\n", festival_nr);
    
    
    
    //2. Player configuration ---------------------------------------------------------------------------------
    printf("\n\n================ SMMarble : Sookmyung Marble ================\n");
    do
    {
        //input player number to player_nr
        if (!readInt("Input player number (1 ~ 10) : ", &player_nr))
            return -1;
    }
    while (player_nr < 1 || player_nr > MAX_PLAYER);
    
    //every player starts with the energy of the home node
    if (generatePlayers(player_nr, smmObj_getObjectEnergy(getNode(0))) < 0)
        return -1;
    
    
    //3. SM Marble game starts ---------------------------------------------------------------------------------
    turn = 0;
    while (isGraduated() < 0) //is anybody graduated?
    {
        int die_result;
        
        if (feof(stdin))
        {
            printf("\n[Input closed] The game is stopped.\n");
            return 0;
        }
        
        //4-1. initial printing
        printPlayerStatus(turn);
        printf("\n[%s's turn]\n", players[turn].name);
        
        //4-2. die rolling (if not in experiment)
        if (!players[turn].flag_experiment)
        {
            die_result = rolldie(turn);
            printf("  %s rolled %i\n", players[turn].name, die_result);
            
            //4-3. go forward
            goForward(turn, die_result);
            
            //graduated : the game ends immediately
            if (players[turn].graduated)
                break;
        }

        //4-4. take action at the destination node of the board
        actionNode(turn);
        
        //4-5. next turn
        turn = (turn + 1) % player_nr;
    }
    
    //game over ---------------------------------------------------------------------------------------------
    winner = isGraduated();
    printf("\n*************************** GAME OVER ***************************\n");
    printf("  Congratulations! %s graduated with %i credits!\n", players[winner].name, players[winner].credit);
    printf("*****************************************************************\n");
    printGrades(winner);
    
    return 0;
}
