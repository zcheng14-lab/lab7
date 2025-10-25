// --- 1. 包含头文件 (仅限允许的库) ---
#include <stdio.h>    // 允许的：用于 printf, fgets, sscanf
#include <stdlib.h>   // 允许的：用于 calloc, realloc, free, exit, llabs
#include <stdbool.h>  // 允许的：用于 true, false
#include "ex7q1.h"    // 允许的：任务必需

// --- 2. 定义数据结构 (Structs) ---

//城市结构体
typedef struct {
    int x, y, w, h;
    int total_districts;
    int occupied_districts;
} City;

//玩家结构体
typedef struct {
    City* cities;     
    int num_cities; 
    int capacity;   
} Player;

//单元格结构体 (网格)
typedef struct {
    int owner;       // 0=空地, 1=P1, 2=P2
    int salesperson; // 0=没有, 1=P1, 2=P2
} Cell;


// --- 3. 定义静态全局变量 ---

static Player players[2]; 
static Cell** game_grid = NULL; 
static int grid_min_x, grid_min_y, grid_width, grid_height; 

// 追踪系统
static bool is_tracking[2];     
static int tracked_x[2];        
static int tracked_y[2];        


// --- 4. 声明辅助函数 (函数原型) ---
void setup_game();
void run_game();
void cleanup_memory();
void add_city(int player_index, int x, int y, int w, int h);


// --- 5. 主函数 (main) ---

int main() {
    
    players[0].cities = NULL;
    players[0].num_cities = 0;
    players[0].capacity = 0;
    
    players[1].cities = NULL;
    players[1].num_cities = 0;
    players[1].capacity = 0;

    is_tracking[0] = false;
    is_tracking[1] = false;

    setup_game();
    run_game();
    cleanup_memory();

    return 0; 
}


// --- 6. 辅助函数的实现 ---

//给一个玩家添加新城市 (使用动态内存)realloc 在 stdlib.h 中is ok
void add_city(int player_index, int x, int y, int w, int h) {
    Player* p = &players[player_index]; 

    if (p->num_cities == p->capacity) {
        int new_capacity = (p->capacity == 0) ? 10 : p->capacity * 2;

        /*
         * realloc (来自 stdlib.h，is ok)
         * 1. 作用: 重新分配内存，用来扩大或缩小已分配的内存。
         * 2. 参数: (旧指针, 新的总大小)
         * 3. 行为: 分配新内存，拷贝旧数据，释放旧内存，返回新指针。
         */
        City* new_cities_ptr = realloc(p->cities, new_capacity * sizeof(City));

        if (new_cities_ptr == NULL) {
            printf("Error: Memory allocation (realloc) failed!\n");
            cleanup_memory(); 
            exit(1); // exit 在 stdlib.h 中，是允许的
        }
        
        p->cities = new_cities_ptr;
        p->capacity = new_capacity;
    }

    int city_index = p->num_cities;
    p->cities[city_index].x = x;
    p->cities[city_index].y = y;
    p->cities[city_index].w = w;
    p->cities[city_index].h = h;
    p->cities[city_index].total_districts = w * h;
    p->cities[city_index].occupied_districts = 0; 
    
    p->num_cities++;
}

//处理游戏设置阶段，读取城市，计算网格边界 (不使用 INT_MAX)，并分配和初始化网格。
void setup_game() {
    char line[100]; 
    int x, y, w, h;
    
    // --- 边界初始化---
    //保证 P1 至少会放一个城市。
    //用一个标志flag来捕获第一个城市，并用它来初始化边界。
    int min_x = 0, min_y = 0, max_x = 0, max_y = 0;
    bool is_first_city = true; // 标记是否为我们读到的第一个城市

    // --- 玩家 1 (索引 0) 设置 ---
    printf("P1:\n");
    while (true) {
        fgets(line, sizeof(line), stdin);
        
        // 尝试解析城市
        if (sscanf(line, "(%d, %d), %d, %d", &x, &y, &w, &h) == 4) {
            add_city(0, x, y, w, h);
            
            // --- 更新网格边界---
            if (is_first_city) {
                // 这是第一个城市，用它的数据初始化边界
                min_x = x;
                min_y = y;
                max_x = x + w; // 右边界
                max_y = y + h; // 上边界
                is_first_city = false; // 关闭标志
            } else {
                // 这不是第一个城市，和现有边界比较
                if (x < min_x) min_x = x;
                if (y < min_y) min_y = y;
                if (x + w > max_x) max_x = x + w;
                if (y + h > max_y) max_y = y + h;
            }
        } else {
            // --- 'done' 处理 ---
            break; // P1 输入完毕
        }
    }

    // --- 玩家 2 (索引 1) 设置 ---
    // P2 至少也会放一个城市，所以 is_first_city 此时百分百是 false
    printf("P2:\n");
    while (true) {
        fgets(line, sizeof(line), stdin);
        if (sscanf(line, "(%d, %d), %d, %d", &x, &y, &w, &h) == 4) {
            add_city(1, x, y, w, h);
            
            // P2 的城市也需要更新边界
            if (x < min_x) min_x = x;
            if (y < min_y) min_y = y;
            if (x + w > max_x) max_x = x + w;
            if (y + h > max_y) max_y = y + h;

        } else {
            // --- 'done' 处理 ---
            // sscanf 失败，一定是 'done'
            break; // P2 输入完毕
        }
    }
    
    // --- 计算并打印网格边界 ---
    grid_min_x = min_x;
    grid_min_y = min_y;
    grid_width = max_x - min_x;  
    grid_height = max_y - min_y; 
    printf("(%d, %d), %d, %d\n", grid_min_x, grid_min_y, grid_width, grid_height);

    // --- 分配二维网格内存 ---
    
    //calloc (stdlib.h)1. 作用: 分配内存并 "清零"。2. 参数: (数量, 每个单元的大小)3. 行为: 分配 (数量 * 大小) 字节，并把它们全部设为 0。
    
    // 步骤 A: 分配 "行" 数组
    game_grid = calloc(grid_height, sizeof(Cell*));
    if (game_grid == NULL) { exit(1); } 

    // 步骤 B: 为每一行分配 "列" 数组
    for (int i = 0; i < grid_height; i++) {
        game_grid[i] = calloc(grid_width, sizeof(Cell));
        if (game_grid[i] == NULL) { exit(1); } 
    }

    // --- "绘制" 城市到网格上 ---
    // (因为 calloc 把所有格子都设为 0 了，所以 .owner 默认是 0 (空地))
    for (int p_idx = 0; p_idx < 2; p_idx++) {
        for (int c_idx = 0; c_idx < players[p_idx].num_cities; c_idx++) {
            City* c = &players[p_idx].cities[c_idx];
            for (int dy = 0; dy < c->h; dy++) {
                for (int dx = 0; dx < c->w; dx++) {
                    int grid_x = (c->x + dx) - grid_min_x;
                    int grid_y = (c->y + dy) - grid_min_y;
                    
                    // 标记这个格子的主人 (1 或 2)
                    game_grid[grid_y][grid_x].owner = p_idx + 1; 
                }
            }
        }
    }
}

//处理主游戏循环
void run_game() {
    int current_player = 1; 
    char line[100];
    int x, y; 

    while (true) { 
        printf("P%d:\n", current_player);
        fgets(line, sizeof(line), stdin);

        // 1. 检查 'f' (forfeit)
        // 任务保证输入要么是 'f' 要么是 '(<int>, <int>)'
        if (line[0] == 'f') {
            printf("G\n"); 
            printf("P%d wins\n", (current_player == 1) ? 2 : 1); 
            break; 
        }

        // 2. 解析坐标 '(<int>, <int>)'
        sscanf(line, "(%d, %d)", &x, &y);
        // (不需要检查 sscanf 的返回值，因为任务保证了格式)

        // 3. 分析玩家的移动
        int opponent_player = (current_player == 1) ? 2 : 1;
        int player_index = current_player - 1;     
        int opponent_index = opponent_player - 1;  
        
        bool switch_player = true; 

        // 场景: Fail 3 (Out of Bounds)
        if (x < grid_min_x || x >= (grid_min_x + grid_width) ||
            y < grid_min_y || y >= (grid_min_y + grid_height)) {
            printf("F\n");
        } else {
            // 坐标在网格内
            int grid_x = x - grid_min_x;
            int grid_y = y - grid_min_y;
            Cell* target_cell = &game_grid[grid_y][grid_x]; 

            // 场景: Fail 1 (Own City)
            if (target_cell->owner == current_player) {
                printf("F\n");
            }
            // 场景: Fail 2 (Salesperson Already There)
            else if (target_cell->salesperson != 0) {
                printf("F\n");
            }
            // 场景: Hit / Monopolized / Total Monopolization (Opponent City)
            else if (target_cell->owner == opponent_player) {
                target_cell->salesperson = current_player;
                is_tracking[player_index] = false; // 停止追踪
                switch_player = false; // 获得额外回合

                bool city_just_monopolized = false; 
                bool all_cities_monopolized = true; 

                // 遍历对手所有城市，更新占领状态
                for (int i = 0; i < players[opponent_index].num_cities; i++) {
                    City* c = &players[opponent_index].cities[i];
                    
                    if (x >= c->x && x < (c->x + c->w) &&
                        y >= c->y && y < (c->y + c->h)) {
                        c->occupied_districts++;
                        if (c->occupied_districts == c->total_districts) {
                            city_just_monopolized = true;
                        }
                    }
                    
                    if (c->occupied_districts < c->total_districts) {
                        all_cities_monopolized = false; 
                    }
                }

                // 场景: Total Monopolization (G)
                if (city_just_monopolized && all_cities_monopolized) {
                    printf("G\n");
                    printf("P%d wins\n", current_player);
                    break; // 游戏结束
                }
                // 场景: Monopolized (M)
                else if (city_just_monopolized) {
                    printf("M\n");
                }
                // 场景: Hit (H)
                else {
                    printf("H\n");
                }
            }
            // 场景: Report (Empty Cell)
            else { 
                target_cell->salesperson = current_player;
                int n = 0, e = 0, s = 0, w = 0;
                // 调用报告函数
                salesperson_report(current_player, x, y, &n, &e, &s, &w);
                printf("R (%d, %d, %d, %d)\n", n, e, s, w);
            }
        }

        // 4. 切换玩家
        if (switch_player) {
            current_player = opponent_player;
        }
    }
}

//释放所有动态分配的内存free
void cleanup_memory() {
    
    //free来自stdlib.h。1. 作用: 释放 (归还) 之前用 malloc/calloc/realloc 分配的内存。2. 行为: 必须成对出现，防止内存泄漏。

    // 1. 释放两个玩家的城市数组
    free(players[0].cities);
    players[0].cities = NULL; 

    free(players[1].cities);
    players[1].cities = NULL;

    // 2. 释放二维网格
    if (game_grid != NULL) {
        // 必须先 "逐行" 释放
        for (int i = 0; i < grid_height; i++) {
            free(game_grid[i]); 
            game_grid[i] = NULL;
        }
        // 最后释放 "行" 数组
        free(game_grid);
        game_grid = NULL;
    }
}


// --- 7. 必须实现的 `salesperson_report` 函数 ---
//llabs 在 stdlib.h

//计算推销员报告
//player 当前玩家 (1 或 2)
//x, y 推销员的坐标
//n, e, s, w 指向报告结果的指针
void salesperson_report(int player, int x, int y, int *n, int *e, int *s, int *w) {
    
    *n = 0; *e = 0; *s = 0; *w = 0;

    int player_index = player - 1;
    int opponent_index = (player == 1) ? 1 : 0;
    int target_x, target_y; 

    // 2. 检查是否已经在追踪
    if (is_tracking[player_index]) {
        target_x = tracked_x[player_index];
        target_y = tracked_y[player_index];
    } else {
        // 3. 如果没有追踪，寻找一个新目标
        
        // 使用 'long long' (长长整型) 来防止坐标相减时溢出。
        // int 范围是 [-2^31, 2^31-1]，两个 int 相减可能超出 int 范围。
        long long best_dist = -1; 
        int best_priority = -1;   
        int best_dx_offset = -1;  
        int best_x = -1, best_y = -1; 

        // 遍历对手的所有城市
        for (int i = 0; i < players[opponent_index].num_cities; i++) {
            City* c = &players[opponent_index].cities[i];
            
            // 遍历该城市的每一个区
            for (int dy = 0; dy < c->h; dy++) {
                for (int dx = 0; dx < c->w; dx++) {
                    int district_x = c->x + dx;
                    int district_y = c->y + dy;

                    // 检查这个区是否 "可用" (没有被推销员占领)
                    int grid_x = district_x - grid_min_x;
                    int grid_y = district_y - grid_min_y;
                    if (game_grid[grid_y][grid_x].salesperson == 0) {
                        
                        // --- A. 计算距离和偏移 ---
                        long long dist_x_diff = (long long)district_x - x;
                        long long dist_y_diff = (long long)district_y - y;
                        
                        // llabs (long long 绝对值) 在 stdlib.h 中，是允许的
                        long long dist = llabs(dist_x_diff) + llabs(dist_y_diff); 
                        int dx_offset = (int)llabs(dist_x_diff); 

                        // --- B. 确定方向优先级 (8 最高, 1 最低) ---
                        int priority = 0;
                        if (dist_x_diff == 0 && dist_y_diff > 0) priority = 8; // N
                        else if (dist_y_diff == 0 && dist_x_diff > 0) priority = 7; // E
                        else if (dist_x_diff == 0 && dist_y_diff < 0) priority = 6; // S
                        else if (dist_y_diff == 0 && dist_x_diff < 0) priority = 5; // W
                        else if (dist_x_diff < 0 && dist_y_diff < 0) priority = 4; // SW
                        else if (dist_x_diff > 0 && dist_y_diff < 0) priority = 3; // SE
                        else if (dist_x_diff < 0 && dist_y_diff > 0) priority = 2; // NW
                        else if (dist_x_diff > 0 && dist_y_diff > 0) priority = 1; // NE

                        // --- C. 比较规则，看这个区是否 "更好" ---
                        bool is_better = false; 

                        if (best_dist == -1 || dist < best_dist) {
                            // 规则 1: 发现一个更近的
                            is_better = true;
                        } else if (dist == best_dist) {
                            // 规则 2: 距离一样，比较优先级
                            if (priority > best_priority) {
                                is_better = true;
                            } else if (priority == best_priority) {
                                // 规则 3: 距离和优先级都一样 (对角线)
                                // 比较水平偏移量
                                if (dx_offset < best_dx_offset) {
                                    is_better = true;
                                }
                            }
                        }

                        // --- D. 如果 "更好"，更新最佳纪录 ---
                        if (is_better) {
                            best_dist = dist;
                            best_priority = priority;
                            best_dx_offset = dx_offset;
                            best_x = district_x;
                            best_y = district_y;
                        }
                    } // end if (区可用)
                } // end for (dx)
            } // end for (dy)
        } // end for (城市)
        
        // 4. 找到了最佳目标，开始追踪
        target_x = best_x;
        target_y = best_y;
        is_tracking[player_index] = true;
        tracked_x[player_index] = target_x;
        tracked_y[player_index] = target_y;
    } // end if (是否在追踪)

    // 5. 根据最终的目标坐标设置报告
    if (target_y > y) *n = 1; // 北
    if (target_x > x) *e = 1; // 东
    if (target_y < y) *s = 1; // 南
    if (target_x < x) *w = 1; // 西
}