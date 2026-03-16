#pragma once

// 碰撞盒系统，定义游戏中的碰撞检测机制

#include "pos.h"        
#include <functional> 

// 碰撞层枚举，定义不同游戏对象的碰撞类型
enum CollisionLayer
{
    LayerNone,   // 默认层，不参与任何碰撞
    LayerPlayer, // 玩家层：只能被Enemy层攻击
    LayerEnemy,  // 敌人层：只能被Player层攻击
};

// 前向声明，CollisionManager负责创建/销毁CollisionBox
class CollisionManager;

// 碰撞盒类，定义游戏对象的可碰撞区域
class CollisionBox
{
    // 只有CollisionManager可以new/delete，保证生命周期统一管理
    friend class CollisionManager;

public:
    // 运行时开关：enabled=false时碰撞检测直接跳过
    void set_enabled(bool flag)
    {
        enabled = flag;
    }

    // 设置"自己的层"
    void set_layer_src(CollisionLayer layer)
    {
        layer_src = layer;
    }

    // 设置"目标层"
    void set_layer_dst(CollisionLayer layer)
    {
        layer_dst = layer;
    }

    // 设置碰撞回调函数，当CollisionManager检测到AABB交集时调用
    void set_on_collide(std::function<void()> on_collide)
    {
        this->on_collide = on_collide;
    }

    // 设置碰撞盒尺寸（像素），中心对称
    void set_size(const pos& size)
    {
        this->size = size;
    }

    // 获取碰撞盒尺寸（只读）
    const pos& get_size() const
    {
        return size;
    }

    // 设置中心点世界坐标；CollisionManager每帧从角色处同步此值
    void set_position(const pos& position)
    {
        this->position = position;
    }

private:
    pos size;      // 宽度和高度（像素）
    pos position;  // 中心点世界坐标
    bool enabled = true; // 开关，支持运行时启用/禁用（默认开启）

    std::function<void()> on_collide; // 碰撞回调函数
    CollisionLayer layer_src = LayerNone; // 自己的碰撞层
    CollisionLayer layer_dst = LayerNone; // 目标碰撞层（谁可以打我）

private:
    // 私有构造和析构函数，确保只能由CollisionManager创建/销毁
    CollisionBox() = default;
    ~CollisionBox() = default; 
};

