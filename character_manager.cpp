#include "enemy.h"
#include "player.h"
#include "character_manager.h"




 // 单例静态成员定义：类外初始化，保证唯一实例
CharacterManager* CharacterManager::manager = nullptr;


CharacterManager* CharacterManager::instance()
{
	if (!manager)
		manager = new CharacterManager();

	return manager;
}


void CharacterManager::on_input(const ExMessage& msg)
{
	player->on_input(msg);
}


 //更新分发：先更新敌人，再更新玩家

void CharacterManager::on_update(float delta)
{
	enemy->on_update(delta);
	player->on_update(delta);
}


 // 渲染分发：先渲染敌人，最后渲染玩家
void CharacterManager::on_render()
{
	enemy->on_render();
	player->on_render();
}


 //构造函数：new 出具体对象，向上转型为 Character* 保存

CharacterManager::CharacterManager()
{
	enemy = new Enemy();   // 向上转型为 Character*
	player = new Player(); // 向上转型为 Character*
}

