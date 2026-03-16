#include "state_machine.h"

 
 // on_update：每帧驱动当前状态  首次调用时自动执行 on_enter()，保证“进入”只执行一次 之后每帧调 on_update(delta)
void StateMachine::on_update(float delta) {
    if (!current_state) return; // 空保护

    if (init_state == StateNeedInit) {
        current_state->on_enter(); // 首次进入
        init_state = StateInited;
    }
    current_state->on_update(delta); // 每帧更新
}


  // set_entry：指定初始状态
void StateMachine::set_entry(const std::string& id) {
    auto it = state_pool.find(id); // unordered_map::find O(1)
    if (it == state_pool.end()) return; // 防非法 key

    current_state = it->second;   // 切换
    init_state = StateNeedInit; // 标记需要进入
}


 // switch_to：运行时切换状态
void StateMachine::switch_to(const std::string& id) {
    auto it = state_pool.find(id);
    if (it == state_pool.end()) return; // 防非法 key

    if (current_state) current_state->on_exit(); // 旧状态退出

    current_state = it->second;
    if (current_state) current_state->on_enter(); // 新状态进入
}


 // register_state：注册状态池
void StateMachine::register_state(const std::string& id, StateNode* state_node) {
    state_pool[id] = state_node; // unordered_map[] 自动插入或覆盖
}