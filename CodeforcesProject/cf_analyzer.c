#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <curl/curl.h>
#include "cJSON/cJSON.h"

#ifdef _WIN32
    #include <windows.h>
    #include <direct.h>
    #define mkdir(dir, mode) _mkdir(dir)
#else
    #include <sys/stat.h>
    #include <unistd.h>
#endif

// ========== 数据结构定义 ==========
typedef struct {
    char handle[100];
    int rating;
    int maxRating;
    char rank[50];
    char maxRank[50];
    char avatar[256];
    char country[100];
    char organization[200];
    int contribution;
} UserInfo;

typedef struct {
    long long contest_id;
    char name[256];
    time_t start_time;
    int old_rating;
    int new_rating;
    int rank;
    char date[20];
} ContestInfo;

typedef struct {
    char problem_id[20];
    int rating;
    time_t solve_time;
} SolvedProblem;

// ========== curl 回调函数 ==========
struct MemoryStruct {
    char *memory;
    size_t size;
};

static size_t WriteMemoryCallback(void *contents, size_t size, size_t nmemb, void *userp) {
    size_t realsize = size * nmemb;
    struct MemoryStruct *mem = (struct MemoryStruct *)userp;
    
    char *ptr = realloc(mem->memory, mem->size + realsize + 1);
    if(!ptr) return 0;
    
    mem->memory = ptr;
    memcpy(&(mem->memory[mem->size]), contents, realsize);
    mem->size += realsize;
    mem->memory[mem->size] = 0;
    
    return realsize;
}

// ========== HTTP 请求 ==========
char* http_get(const char* url) {
    CURL *curl;
    CURLcode res;
    struct MemoryStruct chunk = {malloc(1), 0};
    
    curl_global_init(CURL_GLOBAL_DEFAULT);
    curl = curl_easy_init();
    
    if(curl) {
        curl_easy_setopt(curl, CURLOPT_URL, url);
        curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, WriteMemoryCallback);
        curl_easy_setopt(curl, CURLOPT_WRITEDATA, (void*)&chunk);
        curl_easy_setopt(curl, CURLOPT_TIMEOUT, 30L);
        curl_easy_setopt(curl, CURLOPT_SSL_VERIFYPEER, 0L);
        curl_easy_setopt(curl, CURLOPT_SSL_VERIFYHOST, 0L);
        
        res = curl_easy_perform(curl);
        if(res != CURLE_OK) {
            free(chunk.memory);
            chunk.memory = NULL;
        }
        curl_easy_cleanup(curl);
    }
    curl_global_cleanup();
    return chunk.memory;
}

char* get_user_info(const char* handle) {
    char url[256];
    snprintf(url, sizeof(url), "https://codeforces.com/api/user.info?handles=%s", handle);
    return http_get(url);
}

char* get_user_rating(const char* handle) {
    char url[256];
    snprintf(url, sizeof(url), "https://codeforces.com/api/user.rating?handle=%s", handle);
    return http_get(url);
}

char* get_user_status(const char* handle) {
    char url[256];
    snprintf(url, sizeof(url), "https://codeforces.com/api/user.status?handle=%s&from=1&count=5000", handle);
    return http_get(url);
}

// ========== 辅助函数 ==========
const char* get_rating_color(int rating) {
    if (rating >= 3000) return "#FF0000";
    if (rating >= 2600) return "#FF0000";
    if (rating >= 2400) return "#FF0000";
    if (rating >= 2300) return "#FF8C00";
    if (rating >= 2100) return "#FF8C00";
    if (rating >= 1900) return "#AA00AA";
    if (rating >= 1600) return "#0000FF";
    if (rating >= 1400) return "#03A89E";
    if (rating >= 1200) return "#008000";
    if (rating >= 1000) return "#808080";
    return "#808080";
}

const char* get_rating_class(int rating) {
    if (rating >= 3000) return "legendary";
    if (rating >= 2600) return "red";
    if (rating >= 2400) return "red";
    if (rating >= 2300) return "orange";
    if (rating >= 2100) return "orange";
    if (rating >= 1900) return "purple";
    if (rating >= 1600) return "blue";
    if (rating >= 1400) return "cyan";
    if (rating >= 1200) return "green";
    return "gray";
}

int get_problem_rating_level(int rating) {
    if (rating >= 3000) return 3000;
    if (rating >= 2800) return 2800;
    if (rating >= 2600) return 2600;
    if (rating >= 2400) return 2400;
    if (rating >= 2200) return 2200;
    if (rating >= 2000) return 2000;
    if (rating >= 1800) return 1800;
    if (rating >= 1600) return 1600;
    if (rating >= 1400) return 1400;
    if (rating >= 1200) return 1200;
    if (rating >= 1000) return 1000;
    return 800;
}

// ========== 解析用户信息 ==========
UserInfo* parse_user_info(const char* json_str) {
    cJSON *json = cJSON_Parse(json_str);
    if (!json) return NULL;
    
    cJSON *status = cJSON_GetObjectItem(json, "status");
    if (status && strcmp(status->valuestring, "OK") == 0) {
        cJSON *result = cJSON_GetObjectItem(json, "result");
        cJSON *user = cJSON_GetArrayItem(result, 0);
        
        UserInfo *info = (UserInfo*)malloc(sizeof(UserInfo));
        memset(info, 0, sizeof(UserInfo));
        
        cJSON *handle = cJSON_GetObjectItem(user, "handle");
        cJSON *rating = cJSON_GetObjectItem(user, "rating");
        cJSON *maxRating = cJSON_GetObjectItem(user, "maxRating");
        cJSON *rank = cJSON_GetObjectItem(user, "rank");
        cJSON *maxRank = cJSON_GetObjectItem(user, "maxRank");
        cJSON *avatar = cJSON_GetObjectItem(user, "avatar");
        cJSON *country = cJSON_GetObjectItem(user, "country");
        cJSON *organization = cJSON_GetObjectItem(user, "organization");
        cJSON *contribution = cJSON_GetObjectItem(user, "contribution");
        
        strcpy(info->handle, handle ? handle->valuestring : "Unknown");
        info->rating = rating ? rating->valueint : 0;
        info->maxRating = maxRating ? maxRating->valueint : 0;
        strcpy(info->rank, rank ? rank->valuestring : "N/A");
        strcpy(info->maxRank, maxRank ? maxRank->valuestring : "N/A");
        strcpy(info->avatar, avatar ? avatar->valuestring : "");
        strcpy(info->country, country ? country->valuestring : "");
        strcpy(info->organization, organization ? organization->valuestring : "");
        info->contribution = contribution ? contribution->valueint : 0;
        
        cJSON_Delete(json);
        return info;
    }
    
    cJSON_Delete(json);
    return NULL;
}

// ========== 解析比赛历史 ==========
ContestInfo* parse_contests(const char* json_str, int* count) {
    cJSON *json = cJSON_Parse(json_str);
    if (!json) return NULL;
    
    cJSON *status = cJSON_GetObjectItem(json, "status");
    if (!status || strcmp(status->valuestring, "OK") != 0) {
        cJSON_Delete(json);
        return NULL;
    }
    
    cJSON *result = cJSON_GetObjectItem(json, "result");
    if (!result) {
        cJSON_Delete(json);
        return NULL;
    }
    
    *count = cJSON_GetArraySize(result);
    ContestInfo *contests = malloc(sizeof(ContestInfo) * (*count));
    memset(contests, 0, sizeof(ContestInfo) * (*count));
    
    for (int i = 0; i < *count; i++) {
        cJSON *contest = cJSON_GetArrayItem(result, i);
        
        cJSON *id = cJSON_GetObjectItem(contest, "contestId");
        cJSON *name = cJSON_GetObjectItem(contest, "contestName");
        cJSON *time = cJSON_GetObjectItem(contest, "ratingUpdateTimeSeconds");
        cJSON *oldRating = cJSON_GetObjectItem(contest, "oldRating");
        cJSON *newRating = cJSON_GetObjectItem(contest, "newRating");
        cJSON *rank = cJSON_GetObjectItem(contest, "rank");
        
        contests[i].contest_id = id ? id->valueint : 0;
        strcpy(contests[i].name, name ? name->valuestring : "Unknown");
        contests[i].start_time = time ? time->valueint : 0;
        contests[i].old_rating = oldRating ? oldRating->valueint : 0;
        contests[i].new_rating = newRating ? newRating->valueint : 0;
        contests[i].rank = rank ? rank->valueint : 0;
        
        struct tm *tm_info = localtime(&contests[i].start_time);
        strftime(contests[i].date, sizeof(contests[i].date), "%Y-%m-%d", tm_info);
    }
    
    cJSON_Delete(json);
    return contests;
}

// ========== 生成单个用户的HTML页面 ==========
void generate_user_html(const char* handle, UserInfo* user, ContestInfo* contests, int contest_count, 
                        char** solved_problems, int* solved_ratings, int solved_count) {
    char filename[256];
    snprintf(filename, sizeof(filename), "output/users/%s.html", handle);
    
    FILE *fp = fopen(filename, "w");
    if (!fp) return;
    
    const char* rating_color = get_rating_color(user->rating);
    
    fprintf(fp, "<!DOCTYPE html>\n");
    fprintf(fp, "<html>\n<head>\n");
    fprintf(fp, "<meta charset=\"UTF-8\">\n");
    fprintf(fp, "<title>%s - Codeforces Analysis</title>\n", handle);
    fprintf(fp, "<script src=\"https://cdn.jsdelivr.net/npm/echarts@5.4.3/dist/echarts.min.js\"></script>\n");
    fprintf(fp, "<style>\n");
    fprintf(fp, "body { font-family: Arial, sans-serif; margin: 20px; background: #f5f5f5; }\n");
    fprintf(fp, ".container { max-width: 1200px; margin: 0 auto; background: white; padding: 20px; border-radius: 10px; }\n");
    fprintf(fp, ".user-card { text-align: center; padding: 20px; background: linear-gradient(135deg, #667eea 0%%, #764ba2 100%%); border-radius: 10px; color: white; }\n");
    fprintf(fp, ".user-card img { border-radius: 50%%; width: 100px; height: 100px; border: 3px solid white; }\n");
    fprintf(fp, ".handle { font-size: 32px; font-weight: bold; }\n");
    fprintf(fp, ".rating { font-size: 24px; color: %s; }\n", rating_color);
    fprintf(fp, ".stats { display: grid; grid-template-columns: repeat(auto-fit, minmax(200px, 1fr)); gap: 15px; margin: 20px 0; }\n");
    fprintf(fp, ".stat-card { background: #f0f0f0; padding: 15px; border-radius: 8px; text-align: center; }\n");
    fprintf(fp, ".stat-value { font-size: 28px; font-weight: bold; color: #333; }\n");
    fprintf(fp, ".stat-label { color: #666; margin-top: 5px; }\n");
    fprintf(fp, "table { width: 100%%; border-collapse: collapse; margin-top: 20px; }\n");
    fprintf(fp, "th, td { padding: 12px; text-align: left; border-bottom: 1px solid #ddd; }\n");
    fprintf(fp, "th { background: #667eea; color: white; }\n");
    fprintf(fp, "tr:hover { background: #f5f5f5; }\n");
    fprintf(fp, ".legendary { color: #FF0000; text-shadow: 0 0 2px #000; }\n");
    fprintf(fp, ".red { color: #FF0000; }\n");
    fprintf(fp, ".orange { color: #FF8C00; }\n");
    fprintf(fp, ".purple { color: #AA00AA; }\n");
    fprintf(fp, ".blue { color: #0000FF; }\n");
    fprintf(fp, ".cyan { color: #03A89E; }\n");
    fprintf(fp, ".green { color: #008000; }\n");
    fprintf(fp, ".gray { color: #808080; }\n");
    fprintf(fp, "#chart { width: 100%%; height: 400px; margin-top: 30px; }\n");
    fprintf(fp, "</style>\n");
    fprintf(fp, "</head>\n<body>\n");
    fprintf(fp, "<div class=\"container\">\n");
    
    // 用户信息卡片
    fprintf(fp, "<div class=\"user-card\">\n");
    fprintf(fp, "<img src=\"%s\" alt=\"avatar\">\n", user->avatar);
    fprintf(fp, "<div class=\"handle\">%s</div>\n", handle);
    fprintf(fp, "<div class=\"rating\">Rating: %d (%s)</div>\n", user->rating, user->rank);
    fprintf(fp, "<div>Max Rating: %d (%s)</div>\n", user->maxRating, user->maxRank);
    fprintf(fp, "<div>Country: %s | Organization: %s</div>\n", user->country, user->organization);
    fprintf(fp, "</div>\n");
    
    // 统计卡片
    int contests_180d = 0, max_rating_180d = 0;
    time_t now = time(NULL);
    for (int i = 0; i < contest_count; i++) {
        int days_ago = (now - contests[i].start_time) / (60 * 60 * 24);
        if (days_ago <= 180) {
            contests_180d++;
            if (contests[i].new_rating > max_rating_180d)
                max_rating_180d = contests[i].new_rating;
        }
    }
    
    fprintf(fp, "<div class=\"stats\">\n");
    fprintf(fp, "<div class=\"stat-card\"><div class=\"stat-value\">%d</div><div class=\"stat-label\">Total Contests</div></div>\n", contest_count);
    fprintf(fp, "<div class=\"stat-card\"><div class=\"stat-value\">%d</div><div class=\"stat-label\">Contests (180d)</div></div>\n", contests_180d);
    fprintf(fp, "<div class=\"stat-card\"><div class=\"stat-value\">%d</div><div class=\"stat-label\">Max Rating (180d)</div></div>\n", max_rating_180d);
    fprintf(fp, "<div class=\"stat-card\"><div class=\"stat-value\">%d</div><div class=\"stat-label\">Problems Solved</div></div>\n", solved_count);
    fprintf(fp, "</div>\n");
    
    // 比赛历史表格
    fprintf(fp, "<h2>Contest History</h2>\n");
    fprintf(fp, "<table>\n");
    fprintf(fp, "<tr><th>#</th><th>Contest Name</th><th>Date</th><th>Rank</th><th>Rating Change</th></tr>\n");
    
    int show_count = (contest_count < 50) ? contest_count : 50;
    for (int idx = 0; idx < show_count; idx++) {
        int i = contest_count - 1 - idx;
        ContestInfo *c = &contests[i];
        
        fprintf(fp, "<tr>\n");
        fprintf(fp, "<td>%d</td>\n", idx + 1);
        fprintf(fp, "<td>%s</td>\n", c->name);
        fprintf(fp, "<td>%s</td>\n", c->date);
        fprintf(fp, "<td>%d</td>\n", c->rank);
        fprintf(fp, "<td class=\"%s\">%d → %d</td>\n", 
                get_rating_class(c->new_rating), c->old_rating, c->new_rating);
        fprintf(fp, "</tr>\n");
    }
    fprintf(fp, "</table>\n");
    
    // ECharts 直方图
    fprintf(fp, "<h2>Problem Rating Distribution</h2>\n");
    fprintf(fp, "<div id=\"chart\"></div>\n");
    fprintf(fp, "<script>\n");
    fprintf(fp, "var chart = echarts.init(document.getElementById('chart'));\n");
    
    int rating_levels[] = {800, 1000, 1200, 1400, 1600, 1800, 2000, 2200, 2400, 2600, 2800, 3000};
    int level_counts[12] = {0};
    for (int i = 0; i < solved_count; i++) {
        int level = get_problem_rating_level(solved_ratings[i]);
        for (int j = 0; j < 12; j++) {
            if (rating_levels[j] == level) {
                level_counts[j]++;
                break;
            }
        }
    }
    
    fprintf(fp, "var option = {\n");
    fprintf(fp, "title: { text: 'Problems Solved by Difficulty' },\n");
    fprintf(fp, "tooltip: { trigger: 'axis', axisPointer: { type: 'shadow' } },\n");
    fprintf(fp, "xAxis: { type: 'category', data: [");
    for (int i = 0; i < 12; i++) {
        fprintf(fp, "'%d'", rating_levels[i]);
        if (i < 11) fprintf(fp, ", ");
    }
    fprintf(fp, "] },\n");
    fprintf(fp, "yAxis: { type: 'value', name: 'Number of Problems' },\n");
    fprintf(fp, "series: [{ name: 'Problems', type: 'bar', data: [");
    for (int i = 0; i < 12; i++) {
        fprintf(fp, "%d", level_counts[i]);
        if (i < 11) fprintf(fp, ", ");
    }
    fprintf(fp, "], itemStyle: { borderRadius: [5,5,0,0], color: '#667eea' } }]\n");
    fprintf(fp, "};\n");
    fprintf(fp, "chart.setOption(option);\n");
    fprintf(fp, "</script>\n");
    
    fprintf(fp, "<p><a href=\"../index.html\">← Back to User List</a></p>\n");
    fprintf(fp, "</div>\n</body>\n</html>\n");
    
    fclose(fp);
    printf("  Generated: %s\n", filename);
}

// ========== 生成主页 ==========
void generate_index_html(char users[][100], UserInfo** user_infos, int* contest_counts, int user_count) {
    FILE *fp = fopen("output/index.html", "w");
    if (!fp) return;
    
    fprintf(fp, "<!DOCTYPE html>\n");
    fprintf(fp, "<html>\n<head>\n");
    fprintf(fp, "<meta charset=\"UTF-8\">\n");
    fprintf(fp, "<title>Codeforces User Analysis</title>\n");
    fprintf(fp, "<style>\n");
    fprintf(fp, "body { font-family: Arial, sans-serif; margin: 20px; background: #f5f5f5; }\n");
    fprintf(fp, ".container { max-width: 1000px; margin: 0 auto; background: white; padding: 20px; border-radius: 10px; }\n");
    fprintf(fp, "h1 { text-align: center; color: #333; }\n");
    fprintf(fp, "table { width: 100%%; border-collapse: collapse; margin-top: 20px; }\n");
    fprintf(fp, "th, td { padding: 12px; text-align: left; border-bottom: 1px solid #ddd; }\n");
    fprintf(fp, "th { background: #667eea; color: white; }\n");
    fprintf(fp, "tr:hover { background: #f5f5f5; }\n");
    fprintf(fp, "a { text-decoration: none; font-weight: bold; }\n");
    fprintf(fp, ".legendary { color: #FF0000; }\n");
    fprintf(fp, ".red { color: #FF0000; }\n");
    fprintf(fp, ".orange { color: #FF8C00; }\n");
    fprintf(fp, ".purple { color: #AA00AA; }\n");
    fprintf(fp, ".blue { color: #0000FF; }\n");
    fprintf(fp, ".cyan { color: #03A89E; }\n");
    fprintf(fp, ".green { color: #008000; }\n");
    fprintf(fp, ".gray { color: #808080; }\n");
    fprintf(fp, "</style>\n");
    fprintf(fp, "</head>\n<body>\n");
    fprintf(fp, "<div class=\"container\">\n");
    fprintf(fp, "<h1>📊 Codeforces User Analysis</h1>\n");
    fprintf(fp, "<table>\n");
    fprintf(fp, "<tr><th>User</th><th>Rating</th><th>Rank</th><th>Max Rating</th><th>Total Contests</th></tr>\n");
    
    for (int i = 0; i < user_count; i++) {
        UserInfo *u = user_infos[i];
        if (!u) continue;
        
        const char* color_class = get_rating_class(u->rating);
        
        fprintf(fp, "<tr>\n");
        fprintf(fp, "<td><a href=\"users/%s.html\" class=\"%s\">%s</a></td>\n", 
                users[i], color_class, users[i]);
        fprintf(fp, "<td class=\"%s\">%d</td>\n", color_class, u->rating);
        fprintf(fp, "<td>%s</td>\n", u->rank);
        fprintf(fp, "<td class=\"%s\">%d</td>\n", get_rating_class(u->maxRating), u->maxRating);
        fprintf(fp, "<td>%d</td>\n", contest_counts[i]);
        fprintf(fp, "</tr>\n");
    }
    
    fprintf(fp, "</table>\n");
    fprintf(fp, "<p style=\"margin-top: 20px; text-align: center; color: #666;\">Generated by Codeforces Analyzer</p>\n");
    fprintf(fp, "</div>\n</body>\n</html>\n");
    
    fclose(fp);
    printf("Generated: output/index.html\n");
}

// ========== 主函数 ==========
int main() {
    // 创建输出目录
    mkdir("output", 0755);
    mkdir("output/users", 0755);
    
    // 读取用户列表
    FILE *user_file = fopen("users.txt", "r");
    if (!user_file) {
        printf("Error: users.txt not found!\n");
        printf("Creating sample users.txt...\n");
        user_file = fopen("users.txt", "w");
        fprintf(user_file, "tourist\n");
        fclose(user_file);
        user_file = fopen("users.txt", "r");
        if (!user_file) {
            printf("Failed to create users.txt\n");
            return 1;
        }
    }
    
    char users[100][100];
    int user_count = 0;
    while (fgets(users[user_count], sizeof(users[0]), user_file) && user_count < 100) {
        users[user_count][strcspn(users[user_count], "\n")] = 0;
        if (strlen(users[user_count]) > 0) user_count++;
    }
    fclose(user_file);
    
    printf("=== Codeforces Multi-User Analyzer ===\n");
    printf("Found %d users to analyze\n\n", user_count);
    
    UserInfo* user_infos[100] = {NULL};
    ContestInfo* all_contests[100] = {NULL};
    int contest_counts[100] = {0};
    
    // 分析每个用户
    for (int u = 0; u < user_count; u++) {
        printf("\n[%d/%d] Analyzing: %s\n", u + 1, user_count, users[u]);
        
        // 获取用户信息
        char *info_json = get_user_info(users[u]);
        if (info_json) {
            user_infos[u] = parse_user_info(info_json);
            if (user_infos[u]) {
                printf("  Rating: %d\n", user_infos[u]->rating);
            }
            free(info_json);
        }
        
        // 获取比赛历史
        char *rating_json = get_user_rating(users[u]);
        if (rating_json) {
            all_contests[u] = parse_contests(rating_json, &contest_counts[u]);
            printf("  Contests: %d\n", contest_counts[u]);
            free(rating_json);
        }
        
        // 获取提交记录并统计题目
        char *status_json = get_user_status(users[u]);
        char *solved_problems[5000];
        int solved_ratings[5000];
        int solved_count = 0;
        
        if (status_json) {
            cJSON *json = cJSON_Parse(status_json);
            if (json) {
                cJSON *status = cJSON_GetObjectItem(json, "status");
                if (status && strcmp(status->valuestring, "OK") == 0) {
                    cJSON *result = cJSON_GetObjectItem(json, "result");
                    if (result) {
                        for (int i = 0; i < cJSON_GetArraySize(result) && solved_count < 5000; i++) {
                            cJSON *sub = cJSON_GetArrayItem(result, i);
                            cJSON *verdict = cJSON_GetObjectItem(sub, "verdict");
                            if (!verdict || strcmp(verdict->valuestring, "OK") != 0) continue;
                            
                            cJSON *problem = cJSON_GetObjectItem(sub, "problem");
                            if (!problem) continue;
                            
                            cJSON *contest_id = cJSON_GetObjectItem(sub, "contestId");
                            cJSON *index = cJSON_GetObjectItem(problem, "index");
                            cJSON *rating = cJSON_GetObjectItem(problem, "rating");
                            
                            if (!contest_id || !index) continue;
                            
                            char problem_id[20];
                            snprintf(problem_id, sizeof(problem_id), "%d%s", contest_id->valueint, index->valuestring);
                            
                            // 去重
                            int duplicate = 0;
                            for (int j = 0; j < solved_count; j++) {
                                if (strcmp(solved_problems[j], problem_id) == 0) {
                                    duplicate = 1;
                                    break;
                                }
                            }
                            if (!duplicate) {
                                solved_problems[solved_count] = strdup(problem_id);
                                solved_ratings[solved_count] = rating ? rating->valueint : 0;
                                solved_count++;
                            }
                        }
                    }
                }
                cJSON_Delete(json);
            }
            free(status_json);
        }
        
        printf("  Solved problems: %d\n", solved_count);
        
        // 生成用户HTML
        if (user_infos[u] && all_contests[u]) {
            generate_user_html(users[u], user_infos[u], all_contests[u], contest_counts[u],
                              solved_problems, solved_ratings, solved_count);
        } else {
            printf("  Warning: Missing user info or contest data\n");
        }
        
        // 释放题目内存
        for (int i = 0; i < solved_count; i++) free(solved_problems[i]);
        
        // 添加延迟避免API限流
        #ifdef _WIN32
            Sleep(1000);
        #else
            sleep(1);
        #endif
    }
    
    // 生成主页
    generate_index_html(users, user_infos, contest_counts, user_count);
    
    // 释放所有用户和比赛数据
    for (int u = 0; u < user_count; u++) {
        if (user_infos[u]) free(user_infos[u]);
        if (all_contests[u]) free(all_contests[u]);
    }
    
    printf("\n=== Done ===\n");
    printf("Open output/index.html in your browser\n");
    
    return 0;
}