#ifndef KU_H
#define KU_H

#include <stdio.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

typedef struct{
    int istudy; //是否学习
    float easyScore; //记忆难度系数 (核心：越低表示越难，排序时越靠前),初始值通常设为 2.5，最小降至 1.3
    int intervalDays; // 当前复习间隔天数 (核心：越短表示越急，排序时越靠前),比如 1天 vs 15天，1天的必须先背
    int comboAmount; // 连续正确次数 (核心：越低表示熟练度越差)
    int wrongCount; // 遗忘次数 (核心：记录历史上“忘了”多少次，用于判断顽固词汇)
    time_t last_review_time; // 上次复习时间戳
    time_t next_review_time; // 下次复习时间戳
}learningStatus;

typedef struct{
    int id;                  // 数据库ID
    char spelling[50];       // 拼写
    char meaning[200];       // 释义
    learningStatus state;    // 学习进度数据
}word;

typedef struct{
    char bookName[50];
    char fileName[50];
    int count;              // 当前存了多少词
    int capacity;           // 当前内存能装多少词
    word* wordList;         //加载时是数组
}wordsBook;

typedef struct studyNode{
    word *theWord;          // 指向数组里的单词，不存副本
    bool isRetry;           // 是否是复习中出了错的
    struct studyNode *next; // 下一个节点
}studyNode;

typedef struct{
    wordsBook book;           // 词书数据
    int user_score;          // 用户当前积分
    int user_level;          // 用户等级
    int continuous_days;     // 连续打卡天数
}systemContext;

// ---------------------- 函数声明 ----------------------

// 积分系统函数
bool time_judge(time_t last_login);
void dailyscore_disappear(void);
void score_system(void);
void add_score(int points);
char *get_level(void);
int get_next_level_needed(void);
void seescore(void);
void sign_in(void);
void recodescore(void);

// 数据加载与文件操作函数
wordsBook load_words(const char* filename);
int ensure_capacity(wordsBook* book);
void save_book_to_file(const wordsBook* book);
void add_word(wordsBook* book, const char* spell, const char* mean);

// 学习流程函数
void display_all_words(void);
void study_menu(void);
void create_laerning_queue(word word_list[], int learning_que[]);
void learning_mode_start(void);
void learn(word* word_learning);

// 字符串处理工具函数
void nospace(char* str);
void nopunctuation(char* str);
void lower(char* str);

// 复习与考察逻辑函数
studyNode* buildReviewList(wordsBook* book, int amount);
void startReview(wordsBook* book, int mode);
int EtoC_test(studyNode* current, studyNode* head);
int CtoE_test(studyNode* current, studyNode* head);
int check_answer(char* user_answer, char* correct_answer, int mode);
int check_answer_english(char* user_answer, char* correct_answer);
int check_answer_chinese(char* user_answer, char* correct_answer);
void up_word_stats(word* w, bool correct);
int compare_priority(const void* a, const void* b);
void reTry(studyNode* head, studyNode* theWordNode);
void freeList(studyNode* head);
void free_current_book();
void lower(char* str);
void startReview(wordsBook* book,int mode);

#endif