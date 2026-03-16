#include "sword.h"
#include "resources_manager.h"
#include "collision_manager.h"



 // 构造函数：根据传入方向决定速度符号，立即生成飞剑
Sword::Sword(const pos& position, bool move_left)
{
	animation.set_interval(0.1f);
	animation.set_loop(true);
	animation.set_anchor_mode(ModeCentered);
	animation.add_frame(ResourcesManager::instance()->find_atlas(
		move_left ? "sword_left" : "sword_right"));

	collision_box = CollisionManager::instance()->create_collision_box();
	collision_box->set_layer_src(LayerNone);
	collision_box->set_layer_dst(LayerPlayer);
	collision_box->set_size({ 195, 10 });

	this->position = position;
	this->velocity = { move_left ? -SPEED_MOVE : SPEED_MOVE, 0 }; // 水平直线速度
}


Sword::~Sword()
{
	CollisionManager::instance()->destroy_collision_box(collision_box);
}

// on_update：每帧更新位置、动画、碰撞盒
// 匀速直线运动：position += velocity * delta
// 动画同步位置
// 越界检测
void Sword::on_update(float delta)
{
	position += velocity * delta; // 匀速直线
	animation.set_position(position);
	collision_box->set_position(position);

	animation.on_update(delta); // 推进帧动画

	// 越界即失效，供外部 erase-remove 清理
	if (position.get_x() <= -200 || position.get_x() >= getwidth() + 200)
		is_valid = false;
}


 // on_render：渲染当前动画
void Sword::on_render()
{
	animation.on_render();
}