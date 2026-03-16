#include "collision_manager.h"
#include <algorithm> 
#include <graphics.h> 



CollisionManager* CollisionManager::manager = nullptr; 



CollisionManager* CollisionManager::instance() {
    if (!manager) manager = new CollisionManager();
    return manager;
}


 // 创建碰撞盒：new 出来并 push_back 进 vector，生命周期归 CollisionManager
 
CollisionBox* CollisionManager::create_collision_box() {
    auto* box = new CollisionBox(); 
    collision_box_list.push_back(box);
    return box;
}


 // 销毁碰撞盒
 
void CollisionManager::destroy_collision_box(CollisionBox* box) {
    auto it = std::find(collision_box_list.begin(), collision_box_list.end(), box);
    if (it != collision_box_list.end()) {
        collision_box_list.erase(it); // 从 vector 移除
        delete box;                   // 释放对象
    }
}


 // process_collide：每帧 AABB 交集检测
 
void CollisionManager::process_collide()
{
    const size_t n = collision_box_list.size();
    if (n == 0) return;

    static float cached_half_w[256];
    static float cached_half_h[256];
    for (size_t i = 0; i < n; ++i) {
        const auto& sz = collision_box_list[i]->size;
        cached_half_w[i] = sz.get_x() * 0.5f;
        cached_half_h[i] = sz.get_y() * 0.5f;
    }

    for (size_t i = 0; i < n; ++i) {
        auto* src = collision_box_list[i];
        if (!src->enabled || src->layer_dst == LayerNone) continue;

        // 提前计算 src 的左右上下
        const float srcL = src->position.get_x() - cached_half_w[i];
        const float srcR = src->position.get_x() + cached_half_w[i];
        const float srcT = src->position.get_y() - cached_half_h[i];
        const float srcB = src->position.get_y() + cached_half_h[i];

        for (size_t j = 0; j < n; ++j) {
            if (i == j) continue; // 自己不测自己
            auto* dst = collision_box_list[j];
            if (!dst->enabled) continue;
            if (src->layer_dst != dst->layer_src) continue; // 层不匹配

            // 提前计算 dst 的左右上下
            const float dstL = dst->position.get_x() - cached_half_w[j];
            const float dstR = dst->position.get_x() + cached_half_w[j];
            const float dstT = dst->position.get_y() - cached_half_h[j];
            const float dstB = dst->position.get_y() + cached_half_h[j];

            // AABB 交集测试
            if (srcR < dstL || srcL > dstR || srcB < dstT || srcT > dstB) continue;

            // 触发回调
            if (dst->on_collide) dst->on_collide();
        }
    }
}
