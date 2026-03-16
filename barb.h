#pragma once


// 倒刺投射物类，支持漂浮、瞄准、冲刺、破碎四个行为阶段

#include "animation.h"    
#include "collision_box.h" 

// 倒刺的行为状态枚举
enum Stage
{
    StageIdle,   // 漂浮待机状态
    StageAim,    // 瞄准玩家状态
    StageDash,   // 冲刺攻击状态
    StageBreak   // 破碎消失状态
};
class Barb
{
public:
    Barb();
    ~Barb(); 

    // 每帧更新和渲染方法
    void on_update(float delta);
    void on_render();

    // 设置倒刺的位置
    void set_position(const pos& position)
    {
        this->base_position = position;
        this->current_position = position;
    }

    // 检查倒刺是否仍然有效
    bool check_valid() const
    {
        return is_valid;
    }

private:
    const float SPEED_DASH = 1500.0f; // 冲刺时的速度

private:
    Timer timer_idle;  // 漂浮计时
    Timer timer_aim;   // 瞄准计时
    int diff_period = 0; // 漂浮相位差
    bool is_valid = true; // 有效性标志，用于外部清理
    float total_delta_time = 0; // 累计时间，用于 sin 漂浮

    pos velocity;      // 冲刺速度向量
    pos base_position; // 初始漂浮中心
    pos current_position; // 实时位置

    Animation animation_loose; // 漂浮动画
    Animation animation_break; // 破碎动画
    Animation* current_animation = nullptr; // 当前指向的动画

    Stage stage = StageIdle; // 初始阶段
    CollisionBox* collision_box = nullptr; // 碰撞盒

private:
    // 倒刺破碎时的回调函数
    void on_break();
};

