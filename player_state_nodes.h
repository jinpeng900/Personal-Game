#pragma once

// 玩家状态节点实现，定义玩家在不同状态下的行为

#include "timer.h"      // 倒计时 + 回调
#include "state_node.h" // 状态基类

// 玩家攻击状态
class PlayerAttackState : public StateNode
{
public:
    PlayerAttackState();
    ~PlayerAttackState() = default;

    void on_enter() override;
    void on_update(float delta) override;
    void on_exit() override;

private:
    Timer timer; // 攻击判定持续计时

private:
    void update_hit_box_position(); // 根据朝向放置攻击盒
};

// 玩家死亡状态
class PlayerDeadState : public StateNode
{
public:
    void on_enter() override;
    void on_update(float delta) override;
    void on_exit() override {}

private:
    Timer timer; // 2秒后自动弹框
};

// 玩家下落状态
class PlayerFallState : public StateNode
{
public:
    PlayerFallState() = default;
    ~PlayerFallState() = default;

    void on_enter() override;
    void on_update(float delta) override;
    void on_exit() override {}
};

// 玩家待机状态
class PlayerIdleState : public StateNode
{
public:
    PlayerIdleState() = default;
    ~PlayerIdleState() = default;

    void on_enter() override;
    void on_update(float delta) override;
    void on_exit() override {}
};

// 玩家跳跃状态
class PlayerJumpState : public StateNode
{
public:
    PlayerJumpState() = default;
    ~PlayerJumpState() = default;

    void on_enter() override;
    void on_update(float delta) override;
    void on_exit() override {}
};

// 玩家翻滚状态
class PlayerRollState : public StateNode
{
public:
    PlayerRollState();
    ~PlayerRollState() = default;

    void on_enter() override;
    void on_update(float delta) override;
    void on_exit() override;

private:
    Timer timer; // 翻滚硬直计时
};

// 玩家奔跑状态
class PlayerRunState : public StateNode
{
public:
    PlayerRunState() = default;
    ~PlayerRunState() = default;

    void on_enter() override;
    void on_update(float delta) override;
    void on_exit() override {}
};


