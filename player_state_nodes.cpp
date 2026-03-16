#include "player.h"
#include "character_manager.h"
#include "player_state_nodes.h"

PlayerAttackState::PlayerAttackState()
{
	timer.set_wait_time(0.3f); // 攻击判定持续 0.3 秒
	timer.set_one_shot(true);  // 只触发一次
	timer.set_on_timeout([&]()
		{
			Player* player = (Player*)CharacterManager::instance()->get_player();
			player->set_attacking(false);
		});
}

void PlayerAttackState::on_enter()
{
	CharacterManager::instance()->get_player()->set_animation("attack"); // 切动画

	Player* player = (Player*)CharacterManager::instance()->get_player();
	player->get_hit_box()->set_enabled(true); // 开启攻击判定
	player->set_attacking(true);
	update_hit_box_position();                // 根据朝向放置碰撞盒
	player->on_attack();                      // 触发冷却、音效、特效
	timer.restart();                          // 计时器清零

}

void PlayerAttackState::on_update(float delta)
{
	timer.on_update(delta);
	update_hit_box_position(); // 每帧同步碰撞盒位置，支持移动攻击

	Player* player = (Player*)CharacterManager::instance()->get_player();

	if (player->get_hp() <= 0)
		player->switch_state("dead"); // 优先级最高：死亡
	else if (!player->get_attacking()) // 计时器到点后自动置 false
	{
		// 根据当前运动状态决定回到哪个状态
		if (player->get_velocity().get_y() > 0)
			player->switch_state("fall");
		else if (player->get_move_axis() == 0)
			player->switch_state("idle");
		else if (player->is_on_floor() && player->get_move_axis() != 0)
			player->switch_state("run");
	}
}

void PlayerAttackState::on_exit()
{
	Player* player = (Player*)CharacterManager::instance()->get_player();
	player->get_hit_box()->set_enabled(false); // 保险关闭
	player->set_attacking(false);
}


void PlayerAttackState::update_hit_box_position()
{
	Player* player = (Player*)CharacterManager::instance()->get_player();
	pos pos_center = player->get_logic_center();
	CollisionBox* hit_box = player->get_hit_box();
	const pos& size_hit_box = hit_box->get_size();
	pos pos_hit_box;
	switch (player->get_attack_dir())
	{
	case Player::DirUp:
		pos_hit_box = { pos_center.get_x(), pos_center.get_y() - size_hit_box.get_y() / 2 };
		break;
	case Player::DirDown:
		pos_hit_box = { pos_center.get_x(), pos_center.get_y() + size_hit_box.get_y() / 2 };
		break;
	case Player::DirLeft:
		pos_hit_box = { pos_center.get_x() - size_hit_box.get_x() / 2, pos_center.get_y() };
		break;
	case Player::DirRight:
		pos_hit_box = { pos_center.get_x() + size_hit_box.get_x() / 2, pos_center.get_y() };
		break;
	}
	hit_box->set_position(pos_hit_box);
}


void PlayerDeadState::on_enter()
{
	CharacterManager::instance()->get_player()->set_animation("dead");

}

void PlayerDeadState::on_update(float delta)
{
	timer.on_update(delta); // 到点后自动弹框
}


void PlayerFallState::on_enter()
{
	CharacterManager::instance()->get_player()->set_animation("fall");
}

void PlayerFallState::on_update(float delta)
{
	Player* player = (Player*)CharacterManager::instance()->get_player();

	if (player->get_hp() <= 0)
		player->switch_state("dead");
	else if (player->is_on_floor())
	{
		player->switch_state("idle");
		player->on_land(); // 触发落地音效、特效
	}
	else if (player->can_attack()) // 空中可攻击
		player->switch_state("attack");
}


void PlayerIdleState::on_enter()
{
	CharacterManager::instance()->get_player()->set_animation("idle");
}

void PlayerIdleState::on_update(float delta)
{
	Player* player = (Player*)CharacterManager::instance()->get_player();

	if (player->get_hp() <= 0)
		player->switch_state("dead");
	else if (player->can_attack())
		player->switch_state("attack");
	else if (player->get_velocity().get_y() > 0)
		player->switch_state("fall");
	else if (player->can_jump())
		player->switch_state("jump");
	else if (player->can_roll())
		player->switch_state("roll");
	else if (player->is_on_floor() && player->get_move_axis() != 0)
		player->switch_state("run");
}


void PlayerJumpState::on_enter()
{
	CharacterManager::instance()->get_player()->set_animation("jump");

	Player* player = (Player*)CharacterManager::instance()->get_player();
	float hold = player->jump_hold_time;
	if (hold > 0.18f) hold = 0.18f; // 长按上限
	float ratio = 0.7f + 0.3f * (hold / 0.18f); // 最小 70 % 力度
	float speed = ratio * 780.0f * 0.6f;        // 整体下调 20 %
	player->set_velocity({ player->get_velocity().get_x(), -speed });

	player->on_jump(); // 触发音效、特效

}

void PlayerJumpState::on_update(float delta)
{
	Player* player = (Player*)CharacterManager::instance()->get_player();


	if (player->get_velocity().get_y() > 0.0f) {
		player->switch_state("fall");
		return;
	}

	if (player->get_hp() <= 0) {
		player->switch_state("dead");
		return;
	}
	if (player->can_attack())
		player->switch_state("attack");
}


PlayerRollState::PlayerRollState()
{
	timer.set_wait_time(0.35f);
	timer.set_one_shot(true);
	timer.set_on_timeout([this]()
		{
			Player* player = (Player*)CharacterManager::instance()->get_player();
			player->set_rolling(false);
		});
}

void PlayerRollState::on_enter()
{
	CharacterManager::instance()->get_player()->set_animation("roll");

	Player* player = (Player*)CharacterManager::instance()->get_player();
	player->get_hurt_box()->set_enabled(false); // 翻滚期间无敌
	player->set_rolling(true);
	int axis = player->get_move_axis();
	float speed = 800.0f;
	if (axis == 0) axis = 1;                     // 无输入默认右
	float vx = (axis < 0 ? -speed : speed);
	player->set_velocity({ vx, 0.0f });
	timer.restart();
}

void PlayerRollState::on_update(float delta)
{
	timer.on_update(delta);

	Player* player = (Player*)CharacterManager::instance()->get_player();

	if (!player->get_rolling()) {
		pos vel = player->get_velocity();
		vel.set_x(vel.get_x() * 0.85f);
		if (vel.get_x() > -10.0f && vel.get_x() < 10.0f) vel.set_x(0.0f);
		player->set_velocity(vel);

		if (player->get_move_axis() != 0)
			player->switch_state("run");
		else if (player->can_jump())
			player->switch_state("jump");
		else
			player->switch_state("idle");
	}
}

void PlayerRollState::on_exit()
{
	CharacterManager::instance()->get_player()->get_hurt_box()->set_enabled(true); // 恢复受伤
}


void PlayerRunState::on_enter()
{
	CharacterManager::instance()->get_player()->set_animation("run");

}

void PlayerRunState::on_update(float delta)
{
	Player* player = (Player*)CharacterManager::instance()->get_player();

	if (player->get_hp() <= 0)
		player->switch_state("dead");
	else if (player->get_move_axis() == 0) // 松键即停
		player->switch_state("idle");
	else if (player->can_jump())
		player->switch_state("jump");
	else if (player->can_attack())
		player->switch_state("attack");
	else if (player->can_roll())
		player->switch_state("roll");
}