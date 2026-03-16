#pragma once

// 角色基类，供 Player 和 Enemy 继承使用
#include "pos.h"      
#include "animation.h"    
#include "collision_box.h" 
#include "state_machine.h" 
#include <graphics.h>    

// 动画组类，存储角色左右朝向的动画
class AnimationGroup
{
private:
    Animation left;  // 朝左帧集合
    Animation right; // 朝右帧集合

public:
    // 获取和设置左右朝向的动画
    Animation& get_left() { return left; }
    
    Animation& get_right() { return right; }
};


class Character
{
public:
    Character();
    ~Character();
   
    // reset_all：整合生命恢复和位置恢复接口
    virtual void reset_all();

    // decrease_hp：统一扣血接口
    void decrease_hp();

    int get_hp() const { return hp; }

    const pos& get_position() const { return position; }

    void set_velocity(const pos& velocity) { this->velocity = velocity; }
    const pos& get_velocity() const { return velocity; }

    // 获取角色的逻辑中心点
    pos get_logic_center() const
    {
        return pos(position.get_x(), position.get_y() - logic_height / 2);
    }

    // 跳跃时开，落地时关
    void set_gravity_enabled(bool flag) { enable_gravity = flag; }

    // 攻击盒
    CollisionBox* get_hit_box() { return hit_box; }
    // 受伤盒
    CollisionBox* get_hurt_box() { return hurt_box; }

    // 是否落地
    bool is_on_floor() const { return position.get_y() >= FLOOR_Y; }
    // 地面 Y 值
    float get_floor_y() const { return FLOOR_Y; }

    // 进入无敌
    void make_invulnerable();
    
    // 生命周期：输入、更新、渲染、受伤
    virtual void on_input(const ExMessage& msg); 
    // 重力、边界、无敌、动画
    virtual void on_update(float delta);         
    // 渲染当前动画
    virtual void on_render();                   
    
    // 状态机接口register_state()，按名切换
    void switch_state(const std::string& id);
    // 切换当前动画组
    void set_animation(const std::string& id);
protected:
    // 地面 Y 坐标
    const float FLOOR_Y = 620;     
    // 重力加速度
    const float GRAVITY = 980 * 2;

protected:
    // 生命值
    int hp = 10;                    
    // 脚底位置，世界坐标
    pos position;               
    // 速度
    pos velocity;               
    // 逻辑高度，用于计算中心点
    float logic_height = 0;         
    // 朝向，决定动画左右
    bool is_facing_left = true;     
    // 重力开关，跳跃时开，落地时关
    bool enable_gravity = true;     
    // 无敌标志
    bool is_invulnerable = false;   
    // 闪烁可见性，实现"时隐时现"无敌
    bool is_blink_invisible = false;
    
    // 计时器：无敌总时长 + 闪烁动画
    // 总时长 1s
    Timer timer_invulnerable_status; 
    // 每 75ms 切换一次可见性，循环
    Timer timer_invulnerable_blink;  
    
    // 碰撞盒：攻击盒 / 受伤盒，生命周期由 CollisionManager 托管
    CollisionBox* hit_box = nullptr;
    CollisionBox* hurt_box = nullptr;

    // 状态机：运行时多态，子类register_state 扩展
    StateMachine state_machine;

    // 动画池：unordered_map 做缓存，string 做 key，O(1) 查找
    // 当前指向的动画组（左右）
    AnimationGroup* current_animation = nullptr; 
    std::unordered_map<std::string, AnimationGroup> animation_pool;
};

