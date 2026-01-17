#include <stdio.h>
#include <time.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <unistd.h> 
#include <math.h>
#include "ku.h"

// ---------------------- 全局宏定义----------------------
#define BRONZE 100
#define SILVER 300
#define GOLD 600
#define PLATINUM 1000
#define DIAMOND 2000
// 积分系统分数阶梯

#define MAX_WORDS 5000 // 最大单词数(学习队列)
// #define MAX_LENGTH 20 // 单词最大长度
#define MODE_EtoC 1
#define MODE_CtoE 2

// ---------------------- 全局变量---------------------
int totalgrade; // 总积分
int dailygrade;
int days = 1;
int logingrade = 5;
time_t last_login;
int finish_learning = 0;
int learning_que[MAX_WORDS]; // 学习队列数组
int num_learn = 0; // 学习功能中要学的单词数(临时)
int waitingLearn=0; // 待学习单词数
int waitingReview=0; // 待复习单词数
wordsBook book_loaded;

// ---------------------- 函数部分 ----------------------
bool time_judge(time_t last_login)
{
    time_t now = time(NULL);
    struct tm *tm_now = localtime(&now);
    tm_now->tm_hour = 0;
    tm_now->tm_min = 0;
    tm_now->tm_sec = 0;
    time_t today_start = mktime(tm_now);
    return last_login >= today_start;
}

void dailyscore_disappear(void)
{
    time_t now = time(NULL);
    struct tm *tm_now = localtime(&now);
    tm_now->tm_hour = 0;
    tm_now->tm_min = 0;
    tm_now->tm_sec = 0;
    time_t today_start = mktime(tm_now); 
    time_t tomorrow_start = mktime(tm_now) + 24 * 3600;
    if (now >= today_start)
    {
        dailygrade = 0;
        printf("今日积分清零\n");
    }
}

void score_system(void)
{
    FILE *fp = fopen("totalgrade.txt", "r");
    fscanf(fp, "%d %d %lld %d", &totalgrade, &days, &last_login, &dailygrade);
    fclose(fp);
}

void add_score(int points)
{
    if (points < 0)
    {
        printf("积分不能为负数，操作失败！\n");
        return;
    }
    totalgrade += points;
    dailygrade += points;
    printf("获得%d积分,当前总积分%d,今日累计积分%d\n", points, totalgrade, dailygrade);
}

char *get_level(void)
{
    if (totalgrade >= DIAMOND)
        return "钻石";
    if (totalgrade >= PLATINUM)
        return "铂金";
    if (totalgrade >= GOLD)
        return "黄金";
    if (totalgrade >= SILVER)
        return "白银";
    return "青铜";
}

int get_next_level_needed(void)
{
    if (totalgrade < BRONZE)
        return BRONZE - totalgrade;
    if (totalgrade < SILVER)
        return SILVER - totalgrade;
    if (totalgrade < GOLD)
        return GOLD - totalgrade;
    if (totalgrade < PLATINUM)
        return PLATINUM - totalgrade;
    if (totalgrade < DIAMOND)
        return DIAMOND - totalgrade;
    return 0;
}

void seescore()
{
    system("clear");
    FILE *fp = fopen("totalgrade.txt", "r");
    if (fp != NULL)
    {
        fscanf(fp, "%d %d %lld %d", &totalgrade, &days, &last_login, &dailygrade);
        fclose(fp);
        printf("\n");
        printf("=============================================\n");
        printf("|                个人积分档案               |\n");
        printf("=============================================\n");
        printf("|  当前等级    : %-26s   |\n", get_level());
        printf("|  总积分      : %-26d |\n", totalgrade);
        printf("|  今日累计    : %-26d |\n", dailygrade);
        printf("|  累计打卡    : %-26d |\n", days);
        printf("---------------------------------------------\n");
        
        int next_needed = get_next_level_needed();
        if (next_needed > 0)
        {
            printf("|  距离下一级  : %-26d |\n", next_needed);
        }
        else
        {
            printf("|          已达最高等级，独孤求败！         |\n");
        }
        printf("=============================================\n\n");
    }
    else if(fp==NULL)
    {
        FILE *fp = fopen("totalgrade.txt", "w");
        if (fp != NULL) {
            fprintf(fp, "0 0 0 0");//积分0，天数0，上次登录时间0,每日积分0
            fclose(fp);
        }
        
        totalgrade=0;
        days=0; 
        last_login=0;//设为0，确保接下来的 time_judge 返回 false
        printf("欢迎使用本款背单词系统，已创建积分文件\n");
    }
    printf("\n按回车键返回...\n");
    getchar();
}

void recodescore()
{
    FILE *fp = fopen("totalgrade.txt", "w");
    if (fp != NULL)
    {
        fprintf(fp, "%d %d %lld %d", totalgrade, days, (long long)last_login, dailygrade);
        fclose(fp);
    }
    else
    {
        printf("积分记录失败\n");
    }
}

void sign_in(void)
{
    if (time_judge(last_login))
    {
        printf("**********************************************\n");
        printf("*               今 日 已 签 到               *\n");
        printf("**********************************************\n");
        return;
    }
    dailyscore_disappear();
    add_score(logingrade);
    days++;
    printf("\n");
    printf("*********************************************\n");
    printf("*               签 到 成 功 !               *\n");
    printf("*********************************************\n");
    printf("*  累计签到: %-4d天                        *\n", days);
    printf("*  当前积分: %-4d (今日+%d)                *\n", totalgrade, logingrade);
    printf("*********************************************\n");
    last_login = time(NULL);
    recodescore();
}

// 从文件加载单词到内存
wordsBook load_words(const char* filename)
{
    wordsBook book;
    book.count = 0;
    book.capacity = 100; // 初始容量
    book.wordList = (word*)malloc(book.capacity * sizeof(word));
    strcpy(book.fileName, filename);
    
    // 设置书名
    if(strcmp(filename, "cet4.txt") == 0) strcpy(book.bookName, "四级词书");
    else strcpy(book.bookName, "六级词书");

    FILE* file = fopen(filename, "r");
    if (file == NULL) {
        system("clear");
        printf("\n\n未找到文件，请添加新词书后重新更换词书\n");
        sleep(1);
        return book;
    }

    char line[512]; // 加大缓冲区防止溢出
    while (fgets(line, sizeof(line), file)) {
        
        ensure_capacity(&book);

        time_t now=time(NULL);
        int id;
        char english[100];
        char chinese[100];
        int studied;
        float easyScore;
        int intervalDays;
        int comboAmount;
        int wrongCount;
        time_t last_review_time;
        time_t next_review_time;

        // 解析数据到 book.wordList 中
        word* w = &book.wordList[book.count];
        int result = sscanf(line, "%d %s %s %d %f %d %d %d %lld %lld",
            &id, english, chinese, &studied, &easyScore, &intervalDays, &comboAmount, &wrongCount, &last_review_time, &next_review_time);
        
        if (result != 10) continue; // 解析失败直接跳过

        // 2. 先查重 (此时 count 还没加，不会查到自己)
        int is_duplicate = 0;
        for (int i = 0; i < book.count; i++) {
            if (strcmp(book.wordList[i].spelling, english) == 0) {
                is_duplicate = 1;
                break;
            }
        }
        if (is_duplicate) continue; // 重复则跳过

        // 验证数据有效性
        if (id < 0) {
            printf("警告：编号 %d 为负数\n", id);
            continue;
        }
    
        if (studied != 0 && studied != 1) {
            printf("警告:是否学过字段应为0或1,实际为%d\n", studied);
            continue;
        }
        
    
        if (comboAmount < 0) {
            printf("警告：连续正确次数 %d 为负数\n", comboAmount);
            continue;
        }
    
        if (easyScore < 0.1f || easyScore > 10.0f) {
            printf("警告：难度系数 %.2f 超出合理范围\n", easyScore);
            continue;
        }

        if (intervalDays < 0) {
            printf("警告：间隔天数 %d 为负数\n", intervalDays);
            continue;
        }

        if (wrongCount < 0) {
            printf("警告：遗忘次数 %d 为负数\n", wrongCount);
            continue;
        }
        if (studied==0)
        {
            waitingLearn++;
        }
        if (studied==1&&next_review_time<=now)
        {
            waitingReview++;
        }

        

        w->id = id;
        strcpy(w->spelling, english);
        strcpy(w->meaning, chinese);
        w->state.istudy = studied;
        w->state.easyScore = easyScore;
        w->state.intervalDays = intervalDays;
        w->state.comboAmount = comboAmount;
        w->state.wrongCount = wrongCount;
        w->state.last_review_time = last_review_time;
        w->state.next_review_time = next_review_time;
        book.count++;
    }
    fclose(file);
    system("clear");
    printf("\n\n成功加载 %d 个单词\n", book.count);
    usleep(500000);
    return book;
}

// 显示所有单词学习、复习情况
void display_all_words() 
{
    if (book_loaded.count == 0) {
        printf("单词库为空...\n");
        getchar(); getchar(); 
        return;
    }

    int page = 1; 
    int total_pages = (book_loaded.count + 14) / 15; 
    int choice;

    while (1) {
        system("clear");
        
        printf("=========================================================================================\n");
        printf(" 总数: %-4d | 待学: %-4d | 待复习: %-4d | 页码: %d / %d\n", 
               book_loaded.count, waitingLearn, waitingReview, page, total_pages);
        
        // 抬头，对应列宽：ID(6) 单词(19) 熟练度(10) 状态(10) 释义(38)
        printf("-----------------------------------------------------------------------------------------\n");
        printf("| ID   | 单词              | 熟练度   | 状态     | 中文释义                             |\n");
        printf("|------|-------------------|----------|----------|--------------------------------------|\n");

        // 内容
        int start = (page - 1) * 15;
        int end = start + 15;
        if (end > book_loaded.count) end = book_loaded.count;

        for (int i = start; i < end; i++) {
            word *w = &book_loaded.wordList[i];
            
            // 状态文字生成
            char status_str[20];
            char score_str[20];
            if (w->state.istudy == 0) {
                strcpy(status_str, "未学");
                strcpy(score_str, "-");
            } else {
                if (w->state.next_review_time <= time(NULL)) strcpy(status_str, "需复习");
                else strcpy(status_str, "已学习");
                sprintf(score_str, "%.1f", w->state.easyScore); 
            }

            // 前三列:英文/数字，printf对齐
            printf("| %-4d | %-17s | %-8s ", w->id, w->spelling, score_str);

            // 第四列:状态(中文对齐,目标宽度10格(留1格空隙，算9格))
            printf("| %s", status_str);
            int len = 0;
            for(int k=0; status_str[k]; ) { // 算宽度
                if((unsigned char)status_str[k]<128) {len++; k++;} 
                else {len+=2; k++; while(status_str[k] && (status_str[k]&0xC0)==0x80) k++;}
            }
            for(int k=0; k < 9 - len; k++) printf(" "); // 补空格

            // 第五列:释义(中文对齐,目标宽度38格(留1格空隙，算37格))
            printf("| %s", w -> meaning);
            len = 0;
            for(int k=0; w -> meaning[k]; ) { // 算宽度
                if((unsigned char)w -> meaning[k]<128) {len++; k++;} 
                else {len+=2; k++; while(w -> meaning[k] && (w -> meaning[k]&0xC0)==0x80) k++;}
            }
            int padding = 37 - len;
            if(padding < 0) padding = 0;
            for(int k=0; k < padding; k++) printf(" ");

            printf("|\n");
        }
        printf("=========================================================================================\n");

        printf("\n[1]下页 [2]上页 [3]跳页 [0]退出 \n ");
        if (scanf("%d", &choice) != 1) {
            int c; while((c=getchar())!='\n'&&c!=EOF); continue;
        }
        getchar();

        if (choice == 0) break;
        if (choice == 1) { if(page < total_pages) page++; }
        if (choice == 2) { if(page > 1) page--; }
        if (choice == 3) { 
            int p; 
            printf("=========================================================================================\n");
            printf("请输入要跳转到的页数:");
            scanf("%d", &p); 
            if(p>=1 && p<=total_pages) page=p; 
            int c; while((c=getchar())!='\n'&&c!=EOF);
        }
    }
}

//学习模式菜单
void study_menu()
{
        int choice;
        int running_study_menu = 1;
        while(running_study_menu)
        {
            system("clear");
            printf("\n");
            printf("========================================\n");
            printf("|              学习模式                |\n");
            printf("========================================\n");
            printf("|                                      |\n");
            printf("|   [1] 开始学习新词                   |\n");
            printf("|   [2] 查看学习进度                   |\n");
            printf("|   [3] 返回主菜单                     |\n");
            printf("|                                      |\n");
            printf("========================================\n");
            printf(" 请选择功能 (1-3): ");

            // 如果输入不是数字，清空缓冲区并重新循环
            if (scanf("%d", &choice) != 1) {
                while(getchar() != '\n'); // 吃掉非法字符
                printf("====================================================\n");
                printf("输入不正确,请重新输入\n");
                printf("====================================================\n");
                usleep(800000);
                continue;
            }
            switch(choice)
            {
            case 1:
                printf("进入【学习新词】\n");
                learning_mode_start();
                break;

            case 2:
                printf("进入【查看进度】\n");
                display_all_words();
                printf("待学习单词数:%d\n",waitingLearn);
                printf("待复习单词数:%d\n",waitingReview);
                break;

            case 3:
                running_study_menu = 0;
                break;

            default:
                printf("无效的选择\n");
                break;
            }
        }
}

// 获取学习队列
void create_laerning_queue(word* wordList, int learning_que[])
{
    for(int i = 0; i < book_loaded.count; i++){
        if(book_loaded.wordList[i].state.istudy == 0){
            learning_que[num_learn] = i;
            num_learn++;
        }
    }
    if(num_learn == 0){
        finish_learning = 1;
    }
}

// 学习功能主函数(传入学习单词并开始学习)
void learning_mode_start()
{
    num_learn = 0;
    create_laerning_queue(book_loaded.wordList, learning_que);

    if(finish_learning == 1){
        printf("已经学完了所有单词,快去考察一下吧！\n");
        printf("===============================\n");
        usleep(800000);
        return;
    }

    int continue_study = 1;
    for(int index = 0; index < num_learn && continue_study == 1; index ++){
        learn(&(book_loaded.wordList[learning_que[index]]));
        int running_continue_study = 1;
        while(running_continue_study)
            {
                printf("\n");
                printf("----------------------------------\n");
                printf(" [1] 继续学习下一个   [2] 休息一下\n");
                printf("----------------------------------\n");
                printf("你的选择: ");
                if (scanf("%d", &continue_study) != 1) {
                    while(getchar() != '\n');
                    system("clear");
                    printf("====================================================\n");
                    printf("输入不正确,请重新输入\n");
                    printf("====================================================\n");
                    usleep(800000);
                    continue;
                }
                switch (continue_study)
                {
                case 1:
                    running_continue_study = 0;
                    break;
                
                case 2:
                    continue_study = 0;
                    running_continue_study = 0;
                    break;

                default:
                    printf("无效选择，请重新输入\n");
                    usleep(800000);
                    break;
                }
            }
        }
    save_book_to_file(&book_loaded);
    printf("已完成学习,返回学习模式菜单！\n");
    printf("===============================\n");
    usleep(800000);
}

// 学习单个单词
void learn(word* word_learning)
{
    time_t now=time(NULL);
    system("clear");
    printf("\n\n");
    printf("============================================================\n");
    printf("|  ID      : %-45d |\n", word_learning->id);
    printf("------------------------------------------------------------\n");
    printf("|  单词    : %-45s |\n", word_learning->spelling);
    printf("------------------------------------------------------------\n");
    printf("|  中文    : %-52s |\n", word_learning->meaning);
    printf("============================================================\n");
    word_learning->state.istudy = 1;
    word_learning->state.easyScore=2.5;
    word_learning->state.comboAmount=0;
    word_learning->state.intervalDays=1;
    word_learning->state.wrongCount=0;
    word_learning->state.last_review_time=now;
    word_learning->state.next_review_time=now;
    waitingLearn--;
    waitingReview++;
}

//工具函数
void nospace(char* str)
{ 
    if (str == NULL) return;  // 无返回值，直接返回
    
    char* src = str;
    char* dst = str;
    
    while (*src) {
        if (!isspace((unsigned char)*src)) {
            *dst = *src;
            dst++;
        }
        src++;
    }
    *dst = '\0';
   
}

void nopunctuation(char* str)
{ 
    if (str == NULL) return;
    
    char* src = str;
    char* dst = str;
    
    while (*src) {
        // 保留：字母、数字、汉字（ASCII > 127）
        if (isalnum((unsigned char)*src)||(unsigned char)*src>127) {
            *dst=*src;
            dst++;
        } 
         src++;
        }
        *dst='\0';
    }

void lower(char* str)
{
    if (str == NULL) return;
    
    for (int i = 0; str[i] != '\0'; i++) {
        str[i] = tolower((unsigned char)str[i]);
    }
}

//英译中考察
int EtoC_test(studyNode* current,studyNode* head)
{
    system("clear");
    word* w=current->theWord;
    if(w==NULL) return 0;

    char answer[100];
    printf("\n\n"); 
    printf("======================== 英 译 中 ==========================\n");
    printf("|  ID      : %-45d |\n", w->id);
    printf("------------------------------------------------------------\n");
    printf("|  英文    : %-45s |\n", w->spelling);
    printf("============================================================\n");
    printf("请输入中文释义(输入0退出): \n");
    
    if (fgets(answer, sizeof(answer), stdin) != NULL) {
        // 去除 fgets 读进来的换行符 \n
        int len = strlen(answer);
        if (len > 0 && answer[len - 1] == '\n') {
            answer[len - 1] = '\0';
        }
    }

    if (strcmp(answer, "0") == 0) {
        return 1; // 返回1,表明退出
    }

    bool correct=check_answer(answer,w->meaning,MODE_EtoC);

    if(correct){
        printf("============================================================\n");
        printf("| 回答正确！                                               |\n");
        printf("============================================================\n");
        if (current ->isRetry==false)
        {
            up_word_stats(w,true);
            waitingReview--;
        }else if (current ->isRetry==true)
        {
            up_word_stats(w,false);
            waitingReview--;
        }
        
    }else{
        printf("============================================================\n");
        printf("|  回答错误                                                |\n");
        printf("------------------------------------------------------------\n");
        printf("|  正确翻译: %-50s |\n", w->meaning);
        printf("============================================================\n");
        reTry(head,current);
    }
    printf("按回车继续..."); 
    getchar();
    return 0;
}

//中译英考察
int CtoE_test(studyNode* current, studyNode* head)
{
    system("clear");
    word* w = current->theWord;
    if(w == NULL) return 0;
    char answer[100];
    printf("\n\n"); 
    printf("======================== 中 译 英 ==========================\n");
    printf("|  ID      : %-45d |\n", w->id);
    printf("------------------------------------------------------------\n");
    printf("|  中文    : %-50s |\n", w->meaning);
    printf("============================================================\n");
    printf("请输入英文单词(输入0退出): \n");

    
    if (fgets(answer, sizeof(answer), stdin) != NULL) {
        int len = strlen(answer);
        if (len > 0 && answer[len - 1] == '\n') {
            answer[len - 1] = '\0'; // 去掉回车
        }
    }
    
    if (strcmp(answer, "0") == 0) {
        return 1; // 返回1,表明退出
    }

    bool correct=check_answer(answer,w->spelling,MODE_CtoE);

    if(correct){
        if (current->isRetry==false)
        {
            up_word_stats(w,true);
            waitingReview--;
        }else if (current ->isRetry==true)
        {
            up_word_stats(w,false);
            waitingReview--;
        }
        printf("============================================================\n");
        printf("|  回答正确！                                              |\n");
        printf("============================================================\n");
    }else{
        printf("============================================================\n");
        printf("|  回答错误                                                |\n");
        printf("============================================================\n");
        printf("|  正确拼写: %-45s |\n", w->spelling);
        printf("============================================================\n");
        reTry(head, current);
    }

    printf("按回车继续..."); 
    getchar();

    return 0;
}

//检查答案函数
int check_answer(char* user_answer, char* correct_answer, int mode)
{
    char processed_user[100];
    char processed_correct[100];

     // 基本安全检查
    if(user_answer == NULL||correct_answer==NULL||strlen(user_answer)==0||strlen(correct_answer)==0)
    {
        return 0;
    }
    if(mode!=MODE_CtoE&&mode!=MODE_EtoC)
    {
        printf("错误：无效的考察模式%d\n",mode);
        return 0;
    }

    // 复制原始答案
    strncpy(processed_user,user_answer,sizeof(processed_user));
    strncpy(processed_correct,correct_answer,sizeof(processed_correct));

    // 去除首尾空格
    nospace(processed_user);            // 工具函数
    nospace(processed_correct);
    
    if (strlen(processed_user) == 0) 
    {
        return 0;
    }

    // 根据不同考察模式判断
    if(mode==MODE_CtoE){
       return check_answer_english(processed_user,processed_correct);
    }
    else if(mode==MODE_EtoC){
    return check_answer_chinese(processed_user,processed_correct);
    } 
    return 0;   
    } 

//英文答案检查
int check_answer_english(char* user_answer, char* correct_answer)
{
    char user_lower[100],correct_lower[100];

    // 复制并转小写，去除所有空格
    strcpy(user_lower,user_answer);
    strcpy(correct_lower,correct_answer);

    lower(user_lower);
    lower(correct_lower);   // 工具函数

    nospace(user_lower);
    nospace(correct_lower);  // 工具函数

    // 比较并返回
    if((strcmp(user_lower,correct_lower))==0){
        return 1;
    }
    return 0;
}

//中文答案检查
int check_answer_chinese(char* user_answer, char* correct_answer)
{
    char user_clean[100],correct_clean[100];

    //复制并去除空格，标点符号
    strcpy(user_clean,user_answer);
    strcpy(correct_clean,correct_answer);

    nospace(user_clean);
    nospace(correct_clean);

    nopunctuation(user_clean);   // 工具函数
    nopunctuation(correct_clean);

    //如果完全相等，认为正确
    if(strcmp(correct_clean,user_clean)==0)
    {
        return 1;
    }
    //如果包含且包含度大于0.6，认为正确
    if(strstr(correct_clean,user_clean)!=NULL)
    {
        int user_len=strlen(user_clean);
        int correct_len=strlen(correct_clean);
        if(correct_len>0&&(float)user_len/correct_len>=0.6)
        {
            return 1;
        }
    }
    return 0;
}

//更新单词统计ss
void up_word_stats(word* w, bool correct)
{
    if(!w)return;

    time_t now=time(NULL);
    w->state.istudy=true;

    if(correct){
        w->state.comboAmount++;
        w->state.easyScore+=0.1;
        if(w->state.easyScore>5.0) {
            w->state.easyScore=5.0;    //上限5防止爆炸
        }
        //正确情况下的复习间隔天数变化
        if (w->state.comboAmount == 1) {
            w->state.intervalDays = 1; // 第1次对：间隔1天
        } 
        else if (w->state.comboAmount == 2) {
            w->state.intervalDays = 6; // 第2次对：间隔6天 
        } 
        else {
            // 第3次及以上：旧间隔 * 难度系数
            // 强转为 float 计算后再转回 int
            w->state.intervalDays = (int)ceil(w->state.intervalDays * w->state.easyScore);
        }
    }

    else {
        w->state.comboAmount=0;
        w->state.wrongCount++;
        w->state.easyScore-=0.2;
        if(w->state.easyScore<1.3) {
            w->state.easyScore=1.3;
        }
        //错误情况下复习间隔天数改为1
        w->state.intervalDays=1;
    }
    w->state.last_review_time = now;
    w->state.next_review_time = now + ((long long)w->state.intervalDays * 24 * 3600);
       
}

int ensure_capacity(wordsBook* book)
{
    if (book->count>=book->capacity) {
        word* newList=(word*)realloc(book->wordList,(book->count+50)*sizeof(word));
        if (newList==NULL) {
            printf("内存不足");
            return 0;
        }
        book->wordList=newList;
        book->capacity=book->count+50;
        return 1;
    }
    return 1;
}

void save_book_to_file(const wordsBook* book)
{
    FILE* fp=fopen(book->fileName,"w");
    if (fp==NULL)
    {
        printf("文件无法打开和保存");
        return;
    }
    for (int i = 0; i < book->count; i++)
    {
        word* w=&book->wordList[i];
        fprintf(fp,"%d %s %s %d %.2f %d %d %d %lld %lld\n",           
            w->id,
            w->spelling,
            w->meaning,
            w->state.istudy,      
            w->state.easyScore,
            w->state.intervalDays,
            w->state.comboAmount,
            w->state.wrongCount,
            (long long)w->state.last_review_time,
            (long long)w->state.next_review_time
            );
    }
    fclose(fp);
    printf("保存成功,共%d个单词\n",book->count);
}

void add_word(wordsBook* book, const char* spell, const char* mean)
{
    if(ensure_capacity(book)){
        for (int i = 0; i < book->count; i++)
        {
            if (strcmp(book->wordList[i].meaning,mean)==0&&strcmp(book->wordList[i].spelling,spell)==0)
            {
                printf("单词已存在！");
                return;
            } 
        }
        book->wordList[book->count].id=book->count+1;
        strcpy(book->wordList[book->count].spelling,spell);
        strcpy(book->wordList[book->count].meaning,mean);
        book->wordList[book->count].state.istudy=0;   //初始未学习
        book->wordList[book->count].state.easyScore=2.5;
        book->wordList[book->count].state.intervalDays=0;
        book->wordList[book->count].state.comboAmount=0;
        book->wordList[book->count].state.wrongCount=0;
        book->wordList[book->count].state.last_review_time=0;
        book->wordList[book->count].state.next_review_time=0;
        book->count++;
    }
}

int compare_priority(const void* a, const void* b)
{
    word* word1=*(word**)a;
    word* word2=*(word**)b;
    //第一优先级 intervalDays
    if (word1->state.intervalDays!=word2->state.intervalDays)
    {
        return word1->state.intervalDays-word2->state.intervalDays;
    }
    //第二优先级 next_review_time
    if (word1->state.next_review_time!=word2->state.next_review_time)
    {
        return (word1->state.next_review_time<word2->state.next_review_time)?-1:1;
    }
    //第三优先级 wrongCount
    if (word1->state.wrongCount!=word2->state.wrongCount)
    {
        return word2->state.wrongCount-word1->state.wrongCount;
    }
    return 0;
}

studyNode* buildReviewList(wordsBook* book, int amount)
{
    time_t now=time(NULL);
    int number=0;
    word** review = (word**)malloc(book->count * sizeof(word*));//待复习数组
    if (review == NULL){
        return NULL; 
    }
    for (int i = 0; i < book->count; i++)
    {
        if (book->wordList[i].state.istudy==1&&book->wordList[i].state.next_review_time<=now)
        {
            review[number]=&book->wordList[i];
            number++;
        }
    }
    if (number==0)
    {
        free(review);
        return NULL;
    }
    qsort(review,number,sizeof(word*),compare_priority);    //先用的自带的快排
    studyNode* head=(studyNode*)malloc(sizeof(studyNode));
    head->theWord=review[0];
    head->isRetry=false;
    head->next=NULL;
    studyNode* last=head;
    for (int i = 1; i < amount&&i<number; i++)
    {   
        studyNode* newNode=(studyNode*)malloc(sizeof(studyNode));
        last->next=newNode;
        newNode->theWord=review[i];
        newNode->isRetry=false;
        newNode->next=NULL;
        last=newNode;
    }
    free(review);
    return head;
}

void reTry(studyNode* head, studyNode* theWordNode)
{
    studyNode* last=head;
    studyNode* retryWord=(studyNode*)malloc(sizeof(studyNode));
    while (last->next!=NULL)
    {
        last=last->next;
    }
    last->next=retryWord;
    retryWord->theWord=theWordNode->theWord;
    retryWord->isRetry=true;
    retryWord->next=NULL;
}

void freeList(studyNode* head)
{
    studyNode* theNode;
    while (head!=NULL)
    {
        theNode=head;
        head=head->next;
        free(theNode);
    }
}

void free_current_book() {
    if (book_loaded.wordList != NULL) {
        free(book_loaded.wordList);   // 释放堆内存
        book_loaded.wordList = NULL;  // 指针置空，防止野指针
    }
    book_loaded.count = 0;            // 计数归零
    waitingLearn = 0;
    waitingReview = 0;
}

void startReview(wordsBook* book,int mode){
    if (book->count==0)
    {
        printf("单词本为空，请先添加单词！\n");
        return;
    }

    if (waitingReview == 0) {
        system("clear");
        printf("\n\n恭喜!当前没有需要复习的单词\n");
        sleep(1);
        system("clear");
        return;
    }

    system("clear");
    printf("\n\n");
    

    int amount = 0;
        while (1) {
            printf("========================================\n");
            printf("|      当前共有 %d 个单词需要复习      |\n", waitingReview);
            printf("========================================\n");
            printf(" 请输入本次计划复习的单词数量: ");
            
            // 1. 检查是否输入了字符
            if (scanf("%d", &amount) != 1) {
                while (getchar() != '\n'); // 清空输入缓冲区
                system("clear");
                printf("\n========================================\n");
                printf("|      输入错误,请输入有效的数字!      |\n");
                continue; // 重新循环
            }
            
            // 2. 检查数字是否合理（必须大于0）
            if (amount <= 0) {
                system("clear");
                printf("\n========================================\n");
                printf("|     复习数量必须大于0,请重新输入     |\n");
                continue;
            }

            // 3. (可选优化) 如果输入的数量超过了待复习总数
            if (amount > waitingReview) {
                system("clear");
                printf("\n========================================\n");
                printf("|超过待复习总数(%d),将复习全部单词|\n", waitingReview);
                amount = waitingReview;
            }
            
            getchar(); // 输入正确后，吃掉最后的回车符
            break;     // 跳出循环，继续执行
        }

    studyNode* head=buildReviewList(book,amount);
    if (head==NULL)
    {
        system("clear");
        printf("\n\n恭喜！当前没有需要复习的单词\n");
        sleep(1);
        system("clear");
        return;
    }
    printf("=============== 复习开始 ===============\n");
    sleep(1);

    studyNode* current=head;
    int isQuit = 0;
    if (mode==0)
    {
        while (current!=NULL){
            if (EtoC_test(current, head) == 1) {
                isQuit = 1; // 标记为退出状态
                break;       // 立刻跳出循环
            }            
            current=current->next;
        }
         
    }else if (mode==1)
    {
        while (current!=NULL){
            if (CtoE_test(current, head) == 1) {
                isQuit = 1;
                break;
            }
            current=current->next;
        }
    }

    if (isQuit) {
        system("clear");
        printf("\n已停止复习,正在保存进度...\n");
        sleep(1);
        system("clear");
    } else {
        add_score(30); // 只有坚持到底才加分
        recodescore();
        printf("\n============ 本次考察结束 ============\n");
    }
    printf("剩余待复习单词数:%d\n",waitingReview);
    save_book_to_file(book);
    freeList(head);
    sleep(3);
}

// 主函数
int main()
{
    system("clear");
    // 初始化积分系统
    score_system();
    sign_in();
    sleep(2);
    system("clear");
    int running_choose_book = 1;
    int book_choice;
    while(running_choose_book) {
        printf("---------------------------------------------\n");
        printf("   请选择您要被背的词书(1:四级,2:六级)\n");
        printf("---------------------------------------------\n");
        printf("您的选择: ");
        if (scanf("%d", &book_choice) != 1) {
            while(getchar() != '\n');
            printf("\n输入错误,请输入数字 1 或 2!\n"); // 错误提示
            usleep(800000);      // 暂停 0.8 秒让用户看清提示
            system("clear");   // 清屏
            continue;
        }
        
        switch (book_choice)
        {
        case 1:
            book_loaded = load_words("cet4.txt");
            running_choose_book = 0;
            break;
    
        case 2:
            book_loaded = load_words("cet6.txt");
            running_choose_book = 0;
            break;
    
        default:
            system("clear");
            printf("---------------------------------------------\n");
            printf("无效的输入，请重新输入\n");
            printf("---------------------------------------------\n");
            usleep(800000);
            system("clear");
            break;
        }
    }
    int running_main_menu = 1;
    int test_choice;
    while (running_main_menu)
    {
        system("clear");
        printf("\n");
        printf("====================================================\n");
        printf("|                  要 背 单 词                     |\n");
        printf("====================================================\n");
        printf("|    待学新词: %-4d          待复习: %-4d          |\n", waitingLearn, waitingReview);
        printf("----------------------------------------------------\n");
        printf("|                                                  |\n");
        printf("|    [1] 进入学习模式                              |\n");
        printf("|    [2] 进入考察模式                              |\n");
        printf("|    [3] 退出程序                                  |\n");
        printf("|    [4] 查看积分                                  |\n");
        printf("|    [5] 更换词书                                  |\n");
        printf("|                                                  |\n");
        printf("====================================================\n");
        printf(" 请输入你的选择 (1-5): ");
        int choice;
        if (scanf("%d", &choice) != 1) {
        while(getchar() != '\n');
        printf("====================================================\n");
        printf("输入不正确,请重新输入\n");
        printf("====================================================\n");
        usleep(800000);
        continue;
        }
        getchar();
        switch (choice)
        {
        case 1:
            study_menu();
            break;

        case 2:
            {
                system("clear");
                int running2 = 1;
                while (running2)
                {
                    system("clear");
                    printf("\n");
                    printf("====================================================\n");
                    printf("|                    考察模式                      |\n");
                    printf("====================================================\n");
                    printf("|  待复习单词数: %-34d|\n", waitingReview);
                    printf("----------------------------------------------------\n");
                    printf("|                                                  |\n");
                    printf("|   [1] 英译中 (English -> Chinese)                |\n");
                    printf("|   [2] 中译英 (Chinese -> English)                |\n");
                    printf("|   [3] 返回主菜单                                 |\n");
                    printf("|                                                  |\n");
                    printf("====================================================\n");
                    printf(" 请输入你的选择 (1-3): ");
                    if (scanf("%d", &test_choice) != 1) {
                        while(getchar() != '\n');
                        printf("====================================================\n");
                        printf("输入不正确,请重新输入\n");
                        printf("====================================================\n");
                        usleep(800000);
                        continue;
                    }
                    getchar();
                    switch (test_choice)
                    {
                    case 1:
                        startReview(&book_loaded,0);
                        /* 进入看英文选中文模式 */
                        break;
                    case 2:
                        startReview(&book_loaded,1);
                        /* 进入看中文选英文模式 */
                        break;
                    case 3:
                        running2 = 0;
                        break;
                    default:
                        system("clear");
                        printf("====================================================\n");
                        printf("输入不正确,请重新输入\n");
                        printf("====================================================\n");
                        usleep(800000);
                        system("clear");
                        break;
                    }
                }
            }
            break;

        case 3:
            system("clear");
            printf("\n\n确定要退出程序吗?按3确定,其余键取消\n");
            int back;
            scanf("%d", &back);
            if(back == 3) {
                running_main_menu = 0;
                system("clear");

                printf("\n\n期 待 下 次 相 遇!\n");
            } else {
                system("clear");
                printf("\n\n取消退出\n");
            }
            sleep(1);
            recodescore();
            free_current_book();
            
            break;

        case 4:
            seescore();
            break;

        case 5:
            running_choose_book = 1;
            while(running_choose_book) {
                system("clear");
                printf("---------------------------------------------\n");
                printf("   请选择您要被背的词书(1:四级,2:六级)\n");
                printf("---------------------------------------------\n");
                printf("您的选择: ");
                if (scanf("%d", &book_choice) != 1) {
                    while(getchar() != '\n');
                    printf("\n输入错误,请输入数字 1 或 2!\n"); // 错误提示
                    usleep(800000);      // 暂停 0.8 秒让用户看清提示
                    system("clear");   // 清屏
                    continue;
                }
                switch (book_choice)
                {
                case 1:
                    free_current_book();
                    book_loaded = load_words("cet4.txt");
                    running_choose_book = 0;
                    break;
    
                case 2:
                    free_current_book();
                    book_loaded = load_words("cet6.txt");
                    running_choose_book = 0;
                    break;
    
                default:
                    system("clear");
                    printf("---------------------------------------------\n");
                    printf("无效的输入，请重新输入\n");
                    printf("---------------------------------------------\n");
                    usleep(800000);
                    system("clear");
                }
            }
            break;

        default:
            printf("====================================================\n");
            printf("无效的输入,请重新输入\n");
            printf("====================================================\n");
            usleep(800000);
            break;
        }
    }
    return 0;
}