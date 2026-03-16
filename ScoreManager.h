#pragma once

#include <fstream>   
#include <iostream>  
#include <string>
#include <map>
#include <climits>

// 玩家统计数据结构，记录每个玩家的积分情况
class PlayerStats {
private:
    int total_score = 0;    // 累计总积分
    int highest_score = 0;   // 单局最高分
    int lowest_score = 0;   // 单局最低分

public:
    // 默认构造函数
    PlayerStats() = default;
    
    // 带参数的构造函数，直接设置初始值
    PlayerStats(int total, int highest, int lowest) 
        : total_score(total), highest_score(highest), lowest_score(lowest) {}
    
    // 获取累计总积分
    int get_total_score() const { return total_score; }
    
    // 设置累计总积分
    void set_total_score(int score) { total_score = score; }
    
    // 获取单局最高分
    int get_highest_score() const { return highest_score; }
    
    // 设置单局最高分
    void set_highest_score(int score) { highest_score = score; }
    
    // 获取/设置单局最低分
    int get_lowest_score() const { return lowest_score; }
    void set_lowest_score(int score) { lowest_score = score; }
};

// 积分管理器，使用单例模式确保全局唯一
class ScoreManager {
public:
    // 获取单例实例，全局唯一入口
    static ScoreManager& instance() {
        static ScoreManager inst; // 局部静态变量，保证单例
        return inst;
    }

    // 设置玩家ID并初始化积分系统
    void set_player_id(const std::string& id) {
        current_player_id = id;
        init();
    }

    // 获取当前玩家ID
    const std::string& get_player_id() const {
        return current_player_id;
    }

    // 初始化积分系统：读取存档文件，无文件则创建初始数据
    void init() {
        if (current_player_id.empty()) {
            std::cout << "[Score System] Error: Player ID not set!" << std::endl;
            return;
        }

        // 读取玩家个人文件
        std::string player_file = current_player_id + "_data.txt";
        std::ifstream file(player_file);
        if (file.is_open()) {
            // 读取所有历史记录
            std::string line;
            int last_round = 0;
            total_score = 0;

            while (std::getline(file, line)) {
                // 格式：Round X Score: Y
                size_t round_pos = line.find("Round ");
                size_t score_pos = line.find(" Score:");
                if (round_pos != std::string::npos && score_pos != std::string::npos) {
                    int round = std::stoi(line.substr(round_pos + 6, score_pos - round_pos - 6));
                    int score = std::stoi(line.substr(score_pos + 8));

                    if (round > last_round) {
                        last_round = round;
                    }
                    total_score += score;
                }
            }

            file.close();

            // 下一局是最后一局+1
            current_round = last_round + 1;
            current_round_score = 0;

            std::cout << "[Score System] Player " << current_player_id << " initialized successfully, current round: " << current_round << ", total score: " << total_score << std::endl;
        }
        else {
            // 无文件时初始化：第1局，总积分0
            current_round = 1;
            total_score = 0;
            current_round_score = 0;
            // 不创建初始文件，只在游戏结束时保存
            std::cout << "[Score System] First time for player " << current_player_id << ", ready to start new game" << std::endl;
        }

        // 读取或创建系统总文件
        load_system_stats();
    }

    // 增加当前局积分：伤害值 * 10（1点伤害=10分）
    void add_score(int damage) {
        if (damage <= 0) return; // 无效伤害不加分
        current_round_score += damage * 10;
    }

    // 主动退出游戏时的处理逻辑：显示积分 + 保存数据 + 局数递增
    void on_active_exit() {
        // 1. 显示当前局积分（实际项目可替换为UI弹窗）
        std::cout << "\n========== Game Over ==========" << std::endl;
        std::cout << "Player: " << current_player_id << std::endl;
        std::cout << "Round " << current_round << " Score: " << current_round_score << std::endl;
        std::cout << "Total Score: " << total_score + current_round_score << std::endl;
        std::cout << "===============================\n" << std::endl;

        // 2. 更新总积分和局数（退出后局数+1，为下一局做准备）
        total_score += current_round_score;

        // 3. 保存最新数据到文件（追加模式，保留历史记录）
        save_to_file_append();

        // 4. 更新系统总统计
        update_system_stats();

        // 5. 局数递增，为下一局做准备
        current_round++;
        current_round_score = 0;
    }

    // 只读接口：外部获取数据（避免直接修改成员变量）
    int get_current_round() const { return current_round; }       // 获取当前局数
    int get_current_score() const { return current_round_score; } // 获取当前局积分
    int get_total_score() const { return total_score; }           // 获取总积分

private:
    // 私有构造/析构：禁止外部实例化（单例核心）
    ScoreManager() = default;
    ~ScoreManager() = default;

    // 禁用拷贝和赋值：防止多实例
    ScoreManager(const ScoreManager&) = delete;
    ScoreManager& operator=(const ScoreManager&) = delete;

    // 追加保存当前局积分到玩家个人文件（保留所有历史记录）
    void save_to_file_append() {
        std::string player_file = current_player_id + "_data.txt";
        std::ofstream file(player_file, std::ios::app); // 追加模式
        if (file.is_open()) {
            // 确保每条记录都在新行，使用英文格式
            file << "Round " << current_round << " Score: " << current_round_score << "\n";
            file.close();
            std::cout << "[Score System] Player " << current_player_id << " Round " << current_round << " score saved successfully" << std::endl;
        }
        else {
            std::cerr << "[Score System] Failed to open player file for writing" << std::endl;
        }
    }

    // 加载系统总统计数据
    void load_system_stats() {
        std::ifstream file("system_stats.txt");
        if (file.is_open()) {
            system_stats.clear();
            std::string line;
            
            while (std::getline(file, line)) {
                // 格式：Player ID has total score of X with highest Y and lowest Z
                // 跳过所有用户的总体统计行（以"The total score of all players"开头）
                if (line.find("The total score of all players") != std::string::npos) {
                    continue;
                }
                
                size_t id_pos = line.find("Player ");
                size_t total_pos = line.find(" has total score of ");
                size_t high_pos = line.find(" with highest ");
                size_t low_pos = line.find(" and lowest ");
                
                if (id_pos != std::string::npos && total_pos != std::string::npos && 
                    high_pos != std::string::npos && low_pos != std::string::npos) {
                    std::string id = line.substr(id_pos + 7, total_pos - id_pos - 7);
                    int total = std::stoi(line.substr(total_pos + 19, high_pos - total_pos - 19));
                    int highest = std::stoi(line.substr(high_pos + 14, low_pos - high_pos - 14));
                    int lowest = std::stoi(line.substr(low_pos + 11));
                    
                    system_stats[id] = {total, highest, lowest};
                }
            }
            
            file.close();
            std::cout << "[Score System] System statistics loaded successfully" << std::endl;
        }
        else {
            std::cout << "[Score System] No system statistics file found, will create new one" << std::endl;
        }
    }

    // 更新系统总统计数据
    void update_system_stats() {
        // 获取或创建当前玩家的统计数据
        if (system_stats.find(current_player_id) == system_stats.end()) {
            system_stats[current_player_id] = {0, 0, 0};
        }
        
        // 更新总积分
        system_stats[current_player_id].set_total_score(system_stats[current_player_id].get_total_score() + current_round_score);
        
        // 更新最高分
        if (current_round_score > system_stats[current_player_id].get_highest_score()) {
            system_stats[current_player_id].set_highest_score(current_round_score);
        }
        
        // 更新最低分（如果是第一次或者更低）
        if (system_stats[current_player_id].get_lowest_score() == 0 || 
            current_round_score < system_stats[current_player_id].get_lowest_score()) {
            system_stats[current_player_id].set_lowest_score(current_round_score);
        }
        
        // 保存到系统总文件
        save_system_stats();
    }

    // 保存系统总统计数据到文件
    void save_system_stats() {
        std::ofstream file("system_stats.txt");
        if (file.is_open()) {
            // 保存每个玩家的详细统计
            for (const auto& pair : system_stats) {
                const std::string& id = pair.first;
                const auto& stats = pair.second;
                file << "Player " << id << " has total score of " << stats.get_total_score() 
                     << " with highest " << stats.get_highest_score() << " and lowest " << stats.get_lowest_score() << "\n";
            }
            
            // 计算并保存所有用户的总体统计
            if (!system_stats.empty()) {
                int total_all_players = 0;
                int highest_all_players = 0;
                int lowest_all_players = INT_MAX;
                
                for (const auto& pair : system_stats) {
                    const auto& stats = pair.second;
                    total_all_players += stats.get_total_score();
                    
                    if (stats.get_highest_score() > highest_all_players) {
                        highest_all_players = stats.get_highest_score();
                    }
                    
                    if (stats.get_lowest_score() < lowest_all_players && stats.get_lowest_score() > 0) {
                        lowest_all_players = stats.get_lowest_score();
                    }
                }
                
                // 如果没有找到有效的最低分（所有玩家最低分都是0），则设为0
                if (lowest_all_players == INT_MAX) {
                    lowest_all_players = 0;
                }
                
                file << "\nThe total score of all players is " << total_all_players 
                     << " with highest " << highest_all_players << " and lowest " << lowest_all_players << "\n";
            }
            
            file.close();
            std::cout << "[Score System] System statistics saved successfully" << std::endl;
        }
        else {
            std::cerr << "[Score System] Failed to open system statistics file for writing" << std::endl;
        }
    }

    // 成员变量（仅内部修改）
    std::string current_player_id = "";  // 当前玩家ID
    int current_round = 1;               // 当前局数（未开始的下一局）
    int current_round_score = 0;         // 当前局的实时积分
    int total_score = 0;                 // 所有局的累计总积分
    
    // 系统总统计数据（所有玩家）
    std::map<std::string, PlayerStats> system_stats;
};

