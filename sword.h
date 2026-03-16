#pragma once


#include "animation.h"    
#include "collision_box.h" 
#include "pos.h"

// 飞剑类，玩家和敌人的主要攻击武器
class Sword
{
public:
    // 构造函数：传入初始位置和朝向，立即生成飞剑
    Sword(const pos& position, bool move_left);
    ~Sword();

    // 生命周期管理：每帧更新和渲染
    void on_update(float delta);
    void on_render();

    // 有效性查询：用于清理无效对象
    bool check_valid() const
    {
        return is_valid;
    }

private:
    const float SPEED_MOVE = 1250.0f; // 飞剑水平移动速度

    // 飞剑属性
    pos position;      // 世界坐标位置
    pos velocity;      // 速度向量
    Animation animation;   // 帧动画组件
    bool is_valid = true;  // 有效性标志
    CollisionBox* collision_box = nullptr; // 碰撞盒，生命周期由Sword管理
};

