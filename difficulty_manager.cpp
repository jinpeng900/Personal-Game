#include "difficulty_manager.h"


DifficultyManager& DifficultyManager::instance() {
    static DifficultyManager unique_instance;   
    return unique_instance;                     
}


float DifficultyManager::get_enemy_hp_scale() const {
    
    switch (current_difficulty) {
    case Simple:  return 0.7f;  // 70 % 基础血量
    case Normal:  return 1.0f;  // 100% 基础血量
    case Hard:    return 1.5f;  // 150% 基础血量
    default:                  return 1.0f;  // 防御性返回
    }
}

float DifficultyManager::get_enemy_dmg_scale() const {
    switch (current_difficulty) {
    case Simple:  return 0.5f;  // 50 % 基础伤害
    case Normal:  return 1.0f;  // 100% 基础伤害
    case Hard:    return 1.3f;  // 130% 基础伤害
    default:                  return 1.0f;
    }
}

float DifficultyManager::get_enemy_ai_interval() const {
    switch (current_difficulty) {
    case Simple:  return 0.35f; // 每 0.35 s 决策一次（迟钝）
    case Normal:  return 0.25f; // 每 0.25 s 决策一次（正常）
    case Hard:    return 0.08f; // 每 0.08 s 决策一次（疯狂）
    default:                  return 0.25f;
    }
}

float DifficultyManager::get_enemy_speed_scale() const {
    switch (current_difficulty) {
    case Simple:  return 0.8f;  // 80 % 基础速度
    case Normal:  return 1.0f;  // 100% 基础速度
    case Hard:    return 1.2f;  // 120% 基础速度
    default:                  return 1.0f;
    }
}