#pragma once

// 难度管理器，控制游戏难度相关的参数调整

// 游戏难度枚举
enum Difficulty {
    Simple = 0,  // 简单模式
    Normal = 1,  // 普通模式
    Hard = 2     // 困难模式
};

// 难度管理器类，使用单例模式
class DifficultyManager {
public:
    // 获取单例实例
    static DifficultyManager& instance();

    // 设置当前游戏难度
    void set_difficulty(Difficulty diff) {
        current_difficulty = diff;
    }

    // 获取当前难度
    Difficulty get_current_difficulty() const {
        return current_difficulty;
    }

    // 难度缩放系数接口
    float get_enemy_hp_scale() const;     // 敌人血量缩放系数
    float get_enemy_dmg_scale() const;    // 敌人伤害缩放系数
    float get_enemy_ai_interval() const;  // 敌人AI决策间隔时间
    float get_enemy_speed_scale() const;  // 敌人移动速度缩放系数

private:
    // 私有构造函数，确保单例模式
    DifficultyManager() = default;
    
    // 禁用拷贝构造和赋值操作
    DifficultyManager(const DifficultyManager&) = delete;
    DifficultyManager& operator=(const DifficultyManager&) = delete;

    // 当前游戏难度，默认为普通模式
    Difficulty current_difficulty = Difficulty::Normal;
};

