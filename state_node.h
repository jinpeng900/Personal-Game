#pragma once

// 状态节点基类，定义角色状态的基本接口

class StateNode
{
public:
	// 状态节点三个核心方法：
	// on_enter：进入状态时调用，播动画、设速度、开碰撞盒
	// on_update：每帧逻辑更新，计时、条件判断、状态切换
	// on_exit：退出状态时调用，关碰撞盒、清特效
	
	// 进入状态时的初始化操作
	virtual void on_enter() = 0;        
	
	// 每帧更新逻辑，delta为时间间隔（秒）
	virtual void on_update(float delta) = 0; 
	
	// 退出状态时的清理操作
	virtual void on_exit() = 0;         
};

