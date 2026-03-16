#pragma once

// 敌人类，继承自Character基类
#include "barb.h"             
#include "sword.h"             
#include "character.h"         
#include "difficulty_manager.h"

class Enemy : public Character
{
public:
	// 构造函数：初始化敌人属性
    Enemy();
    
    // 析构函数：清理资源
    ~Enemy();

    // decrease_hp：扣血接口，在敌人受到伤害时添加积分
    virtual void decrease_hp();

    // reset_all：根据难度重置HP和位置
    void reset_all() override;

    // 添加剑到列表
    inline void push_sword(Sword* s) { sword_list.push_back(s); }

    // 更新敌人状态
    void on_update(float delta) override;
    
    // 渲染敌人
    void on_render() override;

    // 朝向设置和获取
    void set_facing_left(bool flag) { is_facing_left = flag; }
    bool get_facing_left() const { return is_facing_left; }

    // 空中冲刺状态
    void set_dashing_in_air(bool flag) { is_dashing_in_air = flag; }
    bool get_dashing_in_air() const { return is_dashing_in_air; }
    // 地面冲刺状态
    void set_dashing_on_floor(bool flag) { is_dashing_on_floor = flag; }
    bool get_dashing_on_floor() const { return is_dashing_on_floor; }

    // 丝线攻击：开启/关闭碰撞盒、表现动画、重力开关
    void set_throwing_silk(bool flag) {
        is_throwing_silk = flag;
        collision_box_silk->set_enabled(flag);
    }
    bool get_throwing_silk() const { return is_throwing_silk; }

    // 负责 new 投射物并塞进 vector
    void throw_barbs();
    void throw_sword();

    // 特效触发
    void on_dash();
    void on_throw_silk();

    // 供状态机查询当前难度
    Difficulty get_current_difficulty() const { return current_diff; }

private:
    // 缓存难度
    Difficulty current_diff = DifficultyManager::instance().get_current_difficulty();

    // 状态标志
    bool is_throwing_silk = false;
    bool is_dashing_in_air = false;
    bool is_dashing_on_floor = false;

    // 表现层：动画/特效
    Animation animation_silk;
    AnimationGroup animation_dash_in_air_vfx;
    AnimationGroup animation_dash_on_floor_vfx;
    Animation* current_dash_animation = nullptr;

    // 投射物列表
    std::vector<Barb*> barb_list;
    std::vector<Sword*> sword_list;
    // 丝线碰撞盒，交由 CollisionManager 销毁
    CollisionBox* collision_box_silk = nullptr;
};

