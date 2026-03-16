#pragma once

// 敌人状态节点实现，定义敌人在不同状态下的行为

#include "timer.h"           
#include "state_node.h"       
#include "difficulty_manager.h" 

// 敌人瞄准状态
class EnemyAimState : public StateNode
{
public:
	EnemyAimState();
	~EnemyAimState() {};

	void on_enter() override;
	void on_update(float delta) override;
	void on_exit() override {}

private:
	Timer timer; // 瞄准持续时间计时器
};


// 敌人空中冲刺状态
class EnemyDashInAirState : public StateNode
{
public:
	EnemyDashInAirState() = default;
	~EnemyDashInAirState() = default;

	void on_enter() override;
	void on_update(float delta) override;
	void on_exit() override;

private:
	const float SPEED_DASH = 1500.0f; // 空中冲刺速度
};


// 敌人地面冲刺状态
class EnemyDashOnFloorState : public StateNode
{
public:
	EnemyDashOnFloorState();
	~EnemyDashOnFloorState() = default;

	void on_enter() override;
	void on_update(float delta) override;
	void on_exit() override {}

private:
	const float SPEED_DASH = 1000.0f; // 地面冲刺速度
	Timer timer; // 计时结束后自动结束冲刺，回到idle状态
};


// 敌人死亡状态
class EnemyDeadState : public StateNode
{
public:
    void on_enter() override {}
    void on_update(float delta) override {}
    void on_exit() override {}
};


// 敌人下落状态
class EnemyFallState : public StateNode
{
public:
	EnemyFallState() = default;
	~EnemyFallState() = default;

	void on_enter() override;
	void on_update(float delta) override;
	void on_exit() override {}
};


 //  EnemyIdleState： Idle 是“中枢状态”
class EnemyIdleState : public StateNode
{
public:
	EnemyIdleState();
	~EnemyIdleState() = default;

	void on_enter() override;
	void on_update(float delta) override;
	void on_exit() override;

private:
	Timer timer;
	bool is_first_enter = true; // 标记是否首次进入
	std::string last_attack;  
	std::string get_best_attack(Enemy* enemy, const Character* player, float dist);
};


// 敌人跳跃状态
class EnemyJumpState : public StateNode
{
public:
	EnemyJumpState() = default;
	~EnemyJumpState() = default;

	void on_enter() override;
	void on_update(float delta) override;
	void on_exit() override {}

private:
	const float SPEED_JUMP = 1000.0f; // 跳跃速度
};




// 敌人下蹲状态
class EnemySquatState : public StateNode
{
public:
	EnemySquatState();
	~EnemySquatState() = default;

	void on_enter() override;
	void on_update(float delta) override;
	void on_exit() override {}

private:
	Timer timer; // 下蹲持续时间计时器
};


// 敌人扔倒刺状态
class EnemyThrowBarbState : public StateNode
{
public:
	EnemyThrowBarbState();
	~EnemyThrowBarbState() = default;

	void on_enter() override;
	void on_update(float delta) override;
	void on_exit() override {}

private:
	Timer timer; // 扔倒刺动作计时器
};


// 敌人丝线攻击状态
class EnemyThrowSilkState : public StateNode
{
public:
	EnemyThrowSilkState();
	~EnemyThrowSilkState() = default;

	void on_enter() override;
	void on_update(float delta) override;
	void on_exit() override {}

public:
	Timer timer; // 供外部查询剩余时间
};


// 敌人扔剑状态
class EnemyThrowSwordState : public StateNode
{
public:
	EnemyThrowSwordState();
	~EnemyThrowSwordState() = default;

	void on_enter() override;
	void on_update(float delta) override;
	void on_exit() override {}

private:
	Timer timer_throw; // 阶段1：扔剑动作计时
	Timer timer_switch; // 阶段2：切换状态计时
};

