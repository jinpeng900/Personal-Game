// 角色类的实现文件，包含角色基类的所有功能实现
#include "character.h"
#include "collision_manager.h"

// 构造函数：初始化碰撞盒、无敌计时器、闪烁计时器
Character::Character()
{
    // 创建攻击盒和受伤盒
    hit_box = CollisionManager::instance()->create_collision_box();
    hurt_box = CollisionManager::instance()->create_collision_box();

    // 设置无敌状态计时器，1秒后自动取消无敌
    timer_invulnerable_status.set_wait_time(1.0f);
    timer_invulnerable_status.set_one_shot(true);
    timer_invulnerable_status.set_on_timeout([&]()
        {
            is_invulnerable = false;
        });

    // 设置闪烁动画计时器，每75毫秒切换一次可见性，循环执行
    timer_invulnerable_blink.set_wait_time(0.075f);
    timer_invulnerable_blink.set_one_shot(false);
    timer_invulnerable_blink.set_on_timeout([&]()
        {
            is_blink_invisible = !is_blink_invisible;
        });
}


// 析构函数：释放碰撞盒
Character::~Character()
{
    CollisionManager::instance()->destroy_collision_box(hit_box);
    CollisionManager::instance()->destroy_collision_box(hurt_box);
}


// decrease_hp：统一扣血接口
void Character::decrease_hp()
{
    if (is_invulnerable) return; // 无敌保护

    hp -= 1;
    if (hp > 0) // 未死亡进入无敌
        make_invulnerable();
}

// reset_all：整合生命恢复和位置恢复接口
void Character::reset_all()
{
    // 重置生命值
    hp = 10; // 重置为初始值
    is_invulnerable = false; // 取消无敌状态
    is_blink_invisible = false; // 取消闪烁状态
    
    // 重置位置
    position = { 250, 200 };
}

// 让角色进入无敌状态，启动无敌计时器
void Character::make_invulnerable()
{
    is_invulnerable = true;
    timer_invulnerable_status.restart();
}


// on_input：基类空实现
void Character::on_input(const ExMessage& msg) {}


// on_update：每帧公共逻辑
void Character::on_update(float delta)
{
    // 状态机
    state_machine.on_update(delta);

    // 死亡后清零水平速度
    if (hp <= 0) {
        velocity.set_x(0);
    }

    // 重力模拟
    if (enable_gravity) {
        velocity.set_y(velocity.get_y() + GRAVITY * delta);
    }

    // 位置积分
    position += velocity * delta;

    // 落地处理
    if (position.get_y() >= FLOOR_Y) {
        position.set_y(FLOOR_Y);
        velocity.set_y(0);
        enable_gravity = false; // 地面关闭重力，跳跃时再打开
    }
    else {
        enable_gravity = true;  // 空中开启重力
    }

    // 左右边界
    if (position.get_x() < 0) position.set_x(0);
    if (position.get_x() >= getwidth()) position.set_x((float)getwidth());

    // 碰撞盒同步：逻辑中心随角色移动
    hurt_box->set_position(get_logic_center());

    // 无敌计时：总时长 + 闪烁动画
    timer_invulnerable_status.on_update(delta);
    if (is_invulnerable) {
        timer_invulnerable_blink.on_update(delta);
    }

    // 动画更新：根据朝向选左/右帧
    Animation& animation = (is_facing_left ? current_animation->get_left() : current_animation->get_right());
    animation.on_update(delta);
    animation.set_position(position); 
}


// on_render：基类渲染
void Character::on_render()
{
    // 闪烁无敌：跳过渲染，实现"时隐时现"
    if (!current_animation || (is_invulnerable && is_blink_invisible)) return;

    (is_facing_left ? current_animation->get_left() : current_animation->get_right()).on_render();
}



// switch_state：运行时切换状态
void Character::switch_state(const std::string& id)
{
    state_machine.switch_to(id);
}


// set_animation：切换当前动画组
void Character::set_animation(const std::string& id)
{
    current_animation = &animation_pool[id];
    current_animation->get_left().reset();
    current_animation->get_right().reset();
}