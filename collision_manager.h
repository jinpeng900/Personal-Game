#pragma once

// 碰撞管理器，负责处理所有碰撞检测
#include "collision_box.h"
#include <vector> 

class CollisionManager {
public:
    // 获取单例实例
    static CollisionManager* instance();

    // 创建碰撞盒
    CollisionBox* create_collision_box();
    
    // 移除并释放碰撞盒
    void destroy_collision_box(CollisionBox* box);
    
    // 每帧 AABB 检测
    void process_collide();

private:
    static CollisionManager* manager; 
    // 碰撞盒列表
    std::vector<CollisionBox*> collision_box_list;
};

