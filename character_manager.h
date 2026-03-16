#pragma once

// 角色管理器，负责管理玩家和敌人角色
#include "character.h"

class CharacterManager
{
public:
	// 单例入口
	static CharacterManager* instance();

	// 获取敌人角色
	Character* get_enemy()
	{
		return enemy;
	}

	// 获取玩家角色
	Character* get_player()
	{
		return player;
	}

	// 输入处理
	void on_input(const ExMessage& msg);
	// 更新所有角色
	void on_update(float delta);
	// 渲染所有角色
	void on_render();

private:
	static CharacterManager* manager;
	// 敌人角色
	Character* enemy = nullptr;
	// 玩家角色
	Character* player = nullptr;

private:
	CharacterManager();
};


