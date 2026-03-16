#pragma once

// 玩家角色类，继承自Character基类
#include "character.h" 

class Player : public Character
{
public:
	// 攻击方向枚举
	enum AttackDir
	{
		DirUp, DirDown, DirLeft, DirRight
	};

public:
	// 构造函数：初始化玩家属性
	Player();

	// 处理输入事件
	void on_input(const ExMessage& msg) override;
	
	// 更新玩家状态
	void on_update(float delta) override;
	
	// 渲染玩家
	void on_render() override;

	// 状态标志：供外部（状态机）查询，支持"能否跳/滚/攻击"
	void set_rolling(bool flag)
	{
		is_rolling = flag;
	}

	bool get_rolling() const
	{
		return is_rolling;
	}

	// 冷却结束 + 未翻滚中 + 按键按下
	bool can_roll() const
	{
		return is_roll_cd_comp && !is_rolling && is_roll_key_down;
	}

	void set_attacking(bool flag)
	{
		is_attacking = flag;
	}

	bool get_attacking() const
	{
		return is_attacking;
	}

	// 冷却结束 + 未攻击中 + 按键按下
	bool can_attack() const
	{
		return is_attack_cd_comp && !is_attacking && is_attack_key_down;
	}

	// 地面 + 按键按下
	bool can_jump() const
	{
		return is_on_floor() && is_jump_key_down;
	}

	int get_move_axis() const
	{
		return is_right_key_down - is_left_key_down;
	}

	AttackDir get_attack_dir() const
	{
		return attack_dir;
	}


	// 事件回调：供状态机调用
	void on_jump();
	void on_land();
	void on_roll();
	void on_attack();

	// 重写reset_all方法，提供更完整的重置功能
	void reset_all() override;

private:
	// 翻滚冷却时间
	const float CD_ROLL = 0.75f;
	// 攻击冷却时间
	const float CD_ATTACK = 0.5f;
	// 跑步速度
	const float SPEED_RUN = 300.0f;
	// 跳跃速度
	const float SPEED_JUMP = 780.0f;
	// 翻滚速度
	const float SPEED_ROLL = 800.0f;

	// 翻滚相关
	Timer timer_roll_cd;
	bool is_rolling = false;
	bool is_roll_cd_comp = true; // 冷却完成标志

	// 攻击相关
	Timer timer_attack_cd;
	bool is_attacking = false;
	bool is_attack_cd_comp = true; // 冷却完成标志

	// 按键状态
	bool is_left_key_down = false;
	bool is_right_key_down = false;
	bool is_jump_key_down = false;
	bool is_roll_key_down = false;
	bool is_attack_key_down = false;

	// 攻击特效动画
	Animation animation_slash_up;
	Animation animation_slash_down;
	Animation animation_slash_left;
	Animation animation_slash_right;
	AttackDir attack_dir = DirRight; // 默认朝右
	Animation* current_slash_animation = nullptr; // 当前指向的特效动画

	// 跳跃特效
	bool is_jump_vfx_visible = false;
	Animation animation_jump_vfx;

	// 落地特效
	bool is_land_vfx_visible = false;
	Animation animation_land_vfx;

	// 跳跃长按计时
	float jump_hold_time = 0.0f;

	// 友元：状态机可直接访问 jump_hold_time
	friend class PlayerJumpState;

	// 更新攻击方向
	void update_attack_dir(int x, int y);
};

