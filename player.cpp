#include "player.h"
#include "resources_manager.h"
#include "player_state_nodes.h"
#include <cmath>

// 构造函数：初始化玩家位置、碰撞盒、冷却计时器、动画池和状态机
Player::Player()
{
    is_facing_left = false; // 玩家默认朝右
    position = { 250, 200 };
    logic_height = 120;

    // 设置攻击盒和受伤盒尺寸
    hit_box->set_size({ 150, 150 });
    hurt_box->set_size({ 40, 80 });

    // 设置碰撞层：攻击盒只打敌人，受伤盒只被敌人打
    hit_box->set_layer_src(LayerNone);
    hit_box->set_layer_dst(LayerEnemy);
    hurt_box->set_layer_src(LayerPlayer);
    hurt_box->set_layer_dst(LayerNone);

    hit_box->set_enabled(false); // 默认关闭，攻击帧才开启
    hurt_box->set_on_collide([&]() {
        decrease_hp();
    });

    // 翻滚冷却：0.75秒，到点后自动设置is_roll_cd_comp = true
    timer_roll_cd.set_wait_time(CD_ROLL);
    timer_roll_cd.set_one_shot(true);
    timer_roll_cd.set_on_timeout([&]() {
        is_roll_cd_comp = true; 
    });

    // 攻击冷却：0.5秒，到点后自动设置is_attack_cd_comp = true
    timer_attack_cd.set_wait_time(CD_ATTACK);
    timer_attack_cd.set_one_shot(true);
    timer_attack_cd.set_on_timeout([&]() {
        is_attack_cd_comp = true;
    });

    // 动画注册
    auto reg = [&](const std::string& id, const std::string& png, int frames) {
        AnimationGroup& g = animation_pool[id];

        // 获取左右方向的图片资源
        IMAGE* img_left = ResourcesManager::instance()->find_image("player_" + png + "_left");
        IMAGE* img_right = ResourcesManager::instance()->find_image("player_" + png + "_right");
        
        // 注册动画配置
        g.get_left().set_interval(0.05f);
        g.get_left().set_loop(true);   // 跑动必须循环
        g.get_left().set_anchor_mode(ModeBottomCentered);
        g.get_left().add_frame(img_left, frames);

        g.get_right().set_interval(0.05f);
        g.get_right().set_loop(true);
        g.get_right().set_anchor_mode(ModeBottomCentered);
        g.get_right().add_frame(img_right, frames);
    };

    // 注册各种动画状态
    reg("attack", "attack", 5);
    reg("dead", "dead", 6);
    reg("fall", "fall", 5);
    reg("idle", "idle", 5);
    reg("jump", "jump", 5);
    reg("roll", "roll", 7);
    reg("run", "run", 10);

    // 攻击特效：上下左右四方向，独立Animation
    animation_slash_up.set_interval(0.07f);
    animation_slash_up.set_loop(false);
    animation_slash_up.set_anchor_mode(ModeCentered);
    animation_slash_up.add_frame(ResourcesManager::instance()->find_image("player_vfx_attack_up"), 5);

    animation_slash_down.set_interval(0.07f);
    animation_slash_down.set_loop(false);
    animation_slash_down.set_anchor_mode(ModeCentered);
    animation_slash_down.add_frame(ResourcesManager::instance()->find_image("player_vfx_attack_down"), 5);

    animation_slash_left.set_interval(0.07f);
    animation_slash_left.set_loop(false);
    animation_slash_left.set_anchor_mode(ModeCentered);
    animation_slash_left.add_frame(ResourcesManager::instance()->find_image("player_vfx_attack_left"), 5);

    animation_slash_right.set_interval(0.07f);
    animation_slash_right.set_loop(false);
    animation_slash_right.set_anchor_mode(ModeCentered);
    animation_slash_right.add_frame(ResourcesManager::instance()->find_image("player_vfx_attack_right"), 5);


    // 跳跃/落地特效：独立动画，生命周期由Timer控制
    animation_jump_vfx.set_interval(0.05f);
    animation_jump_vfx.set_loop(false);
    animation_jump_vfx.set_anchor_mode(ModeBottomCentered);
    animation_jump_vfx.add_frame(ResourcesManager::instance()->find_image("player_vfx_jump"), 5);
    animation_jump_vfx.set_on_finished([&]() {
        is_jump_vfx_visible = false;
    });

    animation_land_vfx.set_interval(0.1f);
    animation_land_vfx.set_loop(false);
    animation_land_vfx.set_anchor_mode(ModeBottomCentered);
    animation_land_vfx.add_frame(ResourcesManager::instance()->find_image("player_vfx_land"), 2);
    animation_land_vfx.set_on_finished([&]() {
        is_land_vfx_visible = false;
    });

    // 状态机注册
    state_machine.register_state("attack", new PlayerAttackState());
    state_machine.register_state("dead", new PlayerDeadState());
    state_machine.register_state("fall", new PlayerFallState());
    state_machine.register_state("idle", new PlayerIdleState());
    state_machine.register_state("jump", new PlayerJumpState());
    state_machine.register_state("roll", new PlayerRollState());
    state_machine.register_state("run", new PlayerRunState());

    state_machine.set_entry("idle"); // 设置初始状态
}


// 处理玩家输入事件
void Player::on_input(const ExMessage& msg)
{
    if (hp <= 0) return; // 死亡后忽略输入

    switch (msg.message)
    {
    case WM_KEYDOWN:
        switch (msg.vkcode)
        {
        case 0x41: // A键
        case VK_LEFT:
            is_left_key_down = true;
            break;
        case 0x44: // D键
        case VK_RIGHT:
            is_right_key_down = true;
            break;
        case 0x57: // W键
        case VK_UP:
        case VK_SPACE:
            is_jump_key_down = true;
            jump_hold_time = 0.0f; // 开始计时跳跃按键持续时间
            break;
        case 0x53: // S键
        case VK_DOWN:
            is_roll_key_down = true;
            break;
        }
        break;

    case WM_KEYUP:
        switch (msg.vkcode)
        {
        case 0x41:
        case VK_LEFT:
            is_left_key_down = false;
            break;
        case 0x44:
        case VK_RIGHT:
            is_right_key_down = false;
            break;
        case 0x57:
        case VK_UP:
        case VK_SPACE:
            is_jump_key_down = false;
            break;
        case 0x53:
        case VK_DOWN:
            is_roll_key_down = false;
            break;
        }
        break;

    case WM_LBUTTONDOWN: // 鼠标左键：攻击
        is_attack_key_down = true;
        update_attack_dir(msg.x, msg.y); // 根据鼠标位置计算攻击方向
        break;
    case WM_LBUTTONUP:
        is_attack_key_down = false;
        break;
    }
}


// 每帧更新玩家状态
void Player::on_update(float delta)
{
    // 跳跃长按计时
    if (is_jump_key_down) jump_hold_time += delta;

    // 水平速度：根据输入轴
    if (hp > 0 && !is_rolling)
        velocity.set_x(get_move_axis() * SPEED_RUN);

    // 朝向：根据水平速度翻转
    if (get_move_axis() != 0)
        is_facing_left = (get_move_axis() < 0);

    // 冷却计时
    timer_roll_cd.on_update(delta);
    timer_attack_cd.on_update(delta);

    // 特效更新
    animation_jump_vfx.on_update(delta);
    animation_land_vfx.on_update(delta);

    if (is_attacking) {
        current_slash_animation->set_position(get_logic_center());
        current_slash_animation->on_update(delta);
    }

    // 调用父类公共逻辑：重力、边界、无敌、状态机
    Character::on_update(delta);
}


 // on_render：玩家渲染/
void Player::on_render()
{
    if (is_jump_vfx_visible)
        animation_jump_vfx.on_render();
    if (is_land_vfx_visible)
        animation_land_vfx.on_render();

    Character::on_render(); // 父类渲染角色动画

    if (is_attacking)
        current_slash_animation->on_render(); // 攻击特效
}


 // on_jump：供状态机调用
void Player::on_jump()
{
    velocity.set_y(velocity.get_y() - SPEED_JUMP); // 直接给速度，无加速度
    is_jump_vfx_visible = true;
    animation_jump_vfx.set_position(position);
    animation_jump_vfx.reset(); // 从头播放
}


 // on_land：供状态机调用
void Player::on_land()
{
    is_land_vfx_visible = true;
    animation_land_vfx.set_position(position);
    animation_land_vfx.reset();
}


 // on_roll：供状态机调用
void Player::on_roll()
{
    timer_roll_cd.restart();
    is_roll_cd_comp = false;
}


 // on_attack：供状态机调用，触发攻击冷却、特效、音
void Player::on_attack()
{
    timer_attack_cd.restart();
    is_attack_cd_comp = false;

    // 根据攻击方向选择特效动画
    switch (attack_dir) {
    case DirUp:
        current_slash_animation = &animation_slash_up;
        break;
    case DirDown:
        current_slash_animation = &animation_slash_down;
        break;
    case DirLeft:
        current_slash_animation = &animation_slash_left;
        break;
    case DirRight:
        current_slash_animation = &animation_slash_right;
        break;
    }
    current_slash_animation->set_position(get_logic_center());
    current_slash_animation->reset(); // 从头播放
}


 // update_attack_dir：根据鼠标位置计算攻击方向
void Player::update_attack_dir(int x, int y)
{
    static const float PI = 3.141592654f;
    float angle = std::atan2(y - position.get_y(), x - position.get_x()); // [-PI, PI]

    if (angle >= -PI / 4 && angle < PI / 4)
        attack_dir = DirRight;
    else if (angle >= PI / 4 && angle < 3 * PI / 4)
        attack_dir = DirDown;
    else if ((angle >= 3 * PI / 4 && angle <= PI) || (angle >= -PI && angle < -3 * PI / 4))
        attack_dir = DirLeft;
    else
        attack_dir = DirUp;
}

// reset_all方法，提供重置功能
void Player::reset_all()
{
    Character::reset_all(); // 先调用父类的reset_all()方法
    
    // 重置玩家特有属性
    is_facing_left = false;
    velocity = { 0, 0 };
    enable_gravity = true;
    is_rolling = false;
    is_roll_cd_comp = true;
    is_attacking = false;
    is_attack_cd_comp = true;
    
    // 重置按键状态
    is_left_key_down = false;
    is_right_key_down = false;
    is_jump_key_down = false;
    is_roll_key_down = false;
    is_attack_key_down = false;
    
    // 重置攻击方向
    attack_dir = DirRight;
    current_slash_animation = nullptr;
    
    // 重置特效可见性
    is_jump_vfx_visible = false;
    is_land_vfx_visible = false;
    
    // 重置跳跃长按时间
    jump_hold_time = 0.0f;
}

