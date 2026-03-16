#pragma once

// 状态机，管理角色的各种状态
#include "state_node.h"
#include <string>
#include <unordered_map> 

class StateMachine {
public:
    // 每帧驱动
    void on_update(float delta);
    // 设初始状态
    void set_entry(const std::string& id);
    // 运行时切换
    void switch_to(const std::string& id);
    // 注册池
    void register_state(const std::string& id, StateNode* state_node);

private:
    // 初始化阶段枚举
    enum InitState { StateNeedInit, StateInited };
    InitState init_state = StateNeedInit;

    // 当前状态
    StateNode* current_state = nullptr; 
    // 状态池
    std::unordered_map<std::string, StateNode*> state_pool;
};

