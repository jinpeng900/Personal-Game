#include "barb.h"
#include "collision_manager.h"
#include "resources_manager.h"
#include "character_manager.h"

Barb::Barb()
{
	// 漂浮相位差：让多个倒刺波动不同步
	diff_period = range_random(0, 3);

	// 漂浮动画：循环播放，中心锚点，帧间隔 0.15s
	animation_loose.set_interval(0.15f);
	animation_loose.set_loop(true);
	animation_loose.set_anchor_mode(ModeCentered);
	animation_loose.add_frame(ResourcesManager::instance()->find_atlas("barb_loose"));

	// 破碎动画：单次播放，到点后置 is_valid = false
	animation_break.set_interval(0.1f);
	animation_break.set_loop(false);
	animation_break.set_anchor_mode(ModeCentered);
	animation_break.add_frame(ResourcesManager::instance()->find_atlas("barb_break"));
	animation_break.set_on_finished([&]() { is_valid = false; });

	// 碰撞盒：Enemy 层攻击 Player 层
	collision_box = CollisionManager::instance()->create_collision_box();
	collision_box->set_layer_src(LayerEnemy);
	collision_box->set_layer_dst(LayerPlayer);
	collision_box->set_size({ 20, 20 });
	collision_box->set_on_collide([&]() { on_break(); }); 

	// 漂浮计时：随机 3~10 秒后进入瞄准阶段
	timer_idle.set_wait_time((float)range_random(5.f, 10.f));
	timer_idle.set_one_shot(true);
	timer_idle.set_on_timeout([&]() {
		if (stage == StageIdle) {
			stage = StageAim;
			base_position = current_position;
			timer_aim.restart(); 
		}
		});

	// 瞄准计时：0.75 秒后进入冲刺阶段
	timer_aim.set_wait_time(0.75f);
	timer_aim.set_one_shot(true);
	timer_aim.set_on_timeout([&]()
		{
			if (stage == StageAim)
			{
				stage = StageDash;
				// 朝向玩家给速度
				const pos& pos_player = CharacterManager::instance()->get_player()->get_position();
				velocity = (pos_player - current_position).normalize() * SPEED_DASH;
			}
		});
}

Barb::~Barb()
{
	CollisionManager::instance()->destroy_collision_box(collision_box);
}

void Barb::on_update(float delta)
{
	// 更新定时器
	if (stage == StageIdle)
		timer_idle.on_update(delta);
	if (stage == StageAim)
		timer_aim.on_update(delta);

	// 累计时间：用于 sine 漂浮波动
	total_delta_time += delta;

	// 状态机
	switch (stage)
	{
	case StageIdle:
		// 漂浮：垂直 sine 波动
		current_position.set_y(base_position.get_y() + sin(total_delta_time * 0.02f + diff_period) * 0.5);
		break;
	case StageAim:
		// 瞄准：水平随机抖动
		current_position.set_x(base_position.get_x() + range_random(-2 , 2));
		break;
	case StageDash:
		// 冲刺：匀速直线运动
		current_position += velocity * delta;
		if (current_position.get_y() >= CharacterManager::instance()->get_player()->get_floor_y())
			on_break(); // 落地即破碎
		if (current_position.get_y() <= 0)
			is_valid = false; // 超界即失效
		break;
	}

	// 碰撞盒同步位置
	collision_box->set_position(current_position);

	// 动画切换
	current_animation = (stage == StageBreak ? &animation_break : &animation_loose);
	current_animation->set_position(current_position);
	current_animation->on_update(delta);
}

void Barb::on_render()
{
	current_animation->on_render();
}

void Barb::on_break()
{
	if (stage == StageBreak) return;

	stage = StageBreak; // 进入破碎阶段
	collision_box->set_enabled(false); // 关闭碰撞

}