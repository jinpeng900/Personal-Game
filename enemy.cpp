#include "enemy.h"
#include "character_manager.h"
#include "resources_manager.h"
#include "collision_manager.h"
#include "enemy_state_node.h"
#include "difficulty_manager.h"
#include "ScoreManager.h"

// Enemy构造函数：
// 1. 从DifficultyManager获取缩放系数
// 2. 通过ResourcesManager获取动画帧
// 3. 通过CollisionManager创建碰撞盒，生命周期托管给CollisionManager
Enemy::Enemy()
{
    DifficultyManager& diff_mgr = DifficultyManager::instance();
    float hpScale = diff_mgr.get_enemy_hp_scale();
    float spdScale = diff_mgr.get_enemy_speed_scale(); // 供状态机读取

    hp = int(10 * hpScale);
    is_facing_left = true;
    position = { 1050, 200 };
    logic_height = 150;

    // 设置碰撞盒尺寸
    hit_box->set_size({ 50, 80 });
    hurt_box->set_size({ 50, 80 });

    // 设置碰撞层
    hit_box->set_layer_src(LayerNone);
    hit_box->set_layer_dst(LayerPlayer);
    hurt_box->set_layer_src(LayerEnemy);
    hurt_box->set_layer_dst(LayerNone);

    hurt_box->set_on_collide([&]() {
        decrease_hp();
    });

    // 创建丝线碰撞盒
    collision_box_silk = CollisionManager::instance()->create_collision_box();
    collision_box_silk->set_layer_src(LayerNone);
    collision_box_silk->set_layer_dst(LayerPlayer);
    collision_box_silk->set_size({ 225, 225 });
    collision_box_silk->set_enabled(false);

    // 动画注册
    auto reg = [&](const std::string& id, const std::string& atlas, float interval, bool is_loop) {
        AnimationGroup& g = animation_pool[id];
        
        // 左朝向动画
        g.get_left().set_interval(interval);
        g.get_left().set_loop(is_loop);
        g.get_left().set_anchor_mode(ModeBottomCentered);
        g.get_left().add_frame(ResourcesManager::instance()->find_atlas("enemy_" + atlas + "_left"));
        
        // 右朝向动画
        g.get_right().set_interval(interval);
        g.get_right().set_loop(is_loop);
        g.get_right().set_anchor_mode(ModeBottomCentered);
        g.get_right().add_frame(ResourcesManager::instance()->find_atlas("enemy_" + atlas + "_right"));
    };

    // 注册所有动画
    reg("aim", "aim", 0.05f, false);
    reg("dash_in_air", "dash_in_air", 0.05f, true);
    reg("dash_on_floor", "dash_on_floor", 0.05f, true);
    reg("fall", "fall", 0.1f, true);
    reg("idle", "idle", 0.1f, true);
    reg("jump", "jump", 0.1f, false);
    reg("run", "run", 0.05f, true);
    reg("squat", "squat", 0.05f, false);
    reg("throw_barb", "throw_barb", 0.1f, false);
    reg("throw_silk", "throw_silk", 0.1f, true);
    reg("throw_sword", "throw_sword", 0.05f, false);

    // 特效动画
    {
        animation_silk.set_interval(0.1f);
        animation_silk.set_loop(false);
        animation_silk.set_anchor_mode(ModeCentered);
        animation_silk.add_frame(ResourcesManager::instance()->find_atlas("silk"));

        Animation& animation_dash_in_air_left = animation_dash_in_air_vfx.get_left();
        animation_dash_in_air_left.set_interval(0.1f);
        animation_dash_in_air_left.set_loop(false);
        animation_dash_in_air_left.set_anchor_mode(ModeCentered);
        animation_dash_in_air_left.add_frame(ResourcesManager::instance()->find_atlas("enemy_vfx_dash_in_air_left"));

        Animation& animation_dash_in_air_right = animation_dash_in_air_vfx.get_right();
        animation_dash_in_air_right.set_interval(0.1f);
        animation_dash_in_air_right.set_loop(false);
        animation_dash_in_air_right.set_anchor_mode(ModeCentered);
        animation_dash_in_air_right.add_frame(ResourcesManager::instance()->find_atlas("enemy_vfx_dash_in_air_right"));

        Animation& animation_dash_on_floor_left = animation_dash_on_floor_vfx.get_left();
        animation_dash_on_floor_left.set_interval(0.1f);
        animation_dash_on_floor_left.set_loop(false);
        animation_dash_on_floor_left.set_anchor_mode(ModeBottomCentered);
        animation_dash_on_floor_left.add_frame(ResourcesManager::instance()->find_atlas("enemy_vfx_dash_on_floor_left"));

        Animation& animation_dash_on_floor_right = animation_dash_on_floor_vfx.get_right();
        animation_dash_on_floor_right.set_interval(0.1f);
        animation_dash_on_floor_right.set_loop(false);
        animation_dash_on_floor_right.set_anchor_mode(ModeBottomCentered);
        animation_dash_on_floor_right.add_frame(ResourcesManager::instance()->find_atlas("enemy_vfx_dash_on_floor_right"));
    }


    // 状态机注册：unordered_map<string, StateNode*> 作为“状态池”

    {
        state_machine.register_state("aim", new EnemyAimState());
        state_machine.register_state("dash_in_air", new EnemyDashInAirState());
        state_machine.register_state("dash_on_floor", new EnemyDashOnFloorState());
        state_machine.register_state("dead", new EnemyDeadState());
        state_machine.register_state("fall", new EnemyFallState());
        state_machine.register_state("idle", new EnemyIdleState());
        state_machine.register_state("jump", new EnemyJumpState());

        state_machine.register_state("squat", new EnemySquatState());
        state_machine.register_state("throw_barb", new EnemyThrowBarbState());
        state_machine.register_state("throw_silk", new EnemyThrowSilkState());
        state_machine.register_state("throw_sword", new EnemyThrowSwordState());

        state_machine.set_entry("idle"); // 初始状态
    }


    // 缓存当前难度

    current_diff = diff_mgr.get_current_difficulty();
}


//  析构函数：释放手动 new 出来的资源

Enemy::~Enemy()
{
    CollisionManager::instance()->destroy_collision_box(collision_box_silk);
}

// on_update：
// 先调父类 Character::on_update 统一处理重力、边界、无敌等公共逻辑
// 再处理敌人专有逻辑：朝向、特效、投射物、碰撞盒同步
void Enemy::on_update(float delta)
{
    // 朝向：根据水平速度实时翻转，保证动画方向正确
    if (abs(velocity.get_x()) >= 0.0001f)
        is_facing_left = (velocity.get_x() < 0);

    Character::on_update(delta); // 公共逻辑：重力、边界、无敌、状态机

    // 碰撞盒同步
    hit_box->set_position(get_logic_center());

    // 丝线碰撞盒：仅当 is_throwing_silk == true 时才开启
    if (is_throwing_silk)
    {
        collision_box_silk->set_position(get_logic_center());
        animation_silk.set_position(get_logic_center());
        animation_silk.on_update(delta);
    }

    // 冲刺特效：根据当前朝向选择左/右动画
    if (is_dashing_in_air || is_dashing_on_floor)
    {
        current_dash_animation->set_position(is_dashing_in_air ? get_logic_center() : position);
        current_dash_animation->on_update(delta);
    }

    // 投射物更新：vector 范围 for，简洁高效
    for (Barb* barb : barb_list)
        barb->on_update(delta);
    for (Sword* sword : sword_list)
        sword->on_update(delta);


    // 投射物清理

    barb_list.erase(std::remove_if(
        barb_list.begin(), barb_list.end(),
        [](Barb* barb) {
            bool can_remove = !barb->check_valid();
            if (can_remove) delete barb;   // 立即释放，避免内存泄漏
            return can_remove;
        }),
        barb_list.end());

    sword_list.erase(std::remove_if(
        sword_list.begin(), sword_list.end(),
        [](Sword* sword) {
            bool can_remove = !sword->check_valid();
            if (can_remove) delete sword;
            return can_remove;
        }),
        sword_list.end());
}


void Enemy::on_render()
{
    for (Barb* barb : barb_list)
        barb->on_render();
    for (Sword* sword : sword_list)
        sword->on_render();

    Character::on_render(); // 渲染角色本身

    if (is_throwing_silk)
        animation_silk.on_render();

    if (is_dashing_in_air || is_dashing_on_floor)
        current_dash_animation->on_render();
}

// throw_barbs：生成倒刺群
// 数量随机 [3,6]
// new 出的 Barb* 直接 push_back 进 vector，生命周期由 vector 管理
void Enemy::throw_barbs()
{
    int num_new_barb = range_random(3, 6);
    if (barb_list.size() >= 10) num_new_barb = 1;
    int width_grid = getwidth() / num_new_barb;

    for (int i = 0; i < num_new_barb; i++)
    {
        Barb* new_barb = new Barb();
        int rand_x = range_random(width_grid * i, width_grid * (i + 1));
        int rand_y = range_random(250, 500);
        new_barb->set_position({ (float)rand_x, (float)rand_y });
        barb_list.push_back(new_barb); // vector 自动扩容
    }
}


//  throw_sword：生成单把剑
void Enemy::throw_sword()
{
    const pos& pos_player = CharacterManager::instance()->get_player()->get_position();
    Sword* new_sword = new Sword(get_logic_center(), is_facing_left);
    sword_list.push_back(new_sword);
}


// on_dash：特效切换

void Enemy::on_dash()
{
    if (is_dashing_in_air)
        current_dash_animation = velocity.get_x() < 0 ? &animation_dash_in_air_vfx.get_left() : &animation_dash_in_air_vfx.get_right();
    else
        current_dash_animation = velocity.get_x() < 0 ? &animation_dash_on_floor_vfx.get_left() : &animation_dash_on_floor_vfx.get_right();

    current_dash_animation->reset();
}


//  on_throw_silk：丝线特效

void Enemy::on_throw_silk()
{
    animation_silk.reset();
}

// 重写decrease_hp方法：在敌人受到伤害时添加积分
void Enemy::decrease_hp()
{
    if (is_invulnerable) return; // 无敌保护

    hp -= 1;
    if (hp > 0) // 未死亡进入无敌
        make_invulnerable();
    
    // 敌人受到1点伤害，玩家获得10分
    ScoreManager::instance().add_score(1);
}

// reset_all方法：根据难度重置HP和位置
void Enemy::reset_all()
{
    // 重置生命值
    DifficultyManager& diff_mgr = DifficultyManager::instance();
    float hpScale = diff_mgr.get_enemy_hp_scale();
    hp = int(10 * hpScale); // 根据难度重置HP
    is_invulnerable = false; // 取消无敌状态
    is_blink_invisible = false; // 取消闪烁状态
    
    // 重置位置
    position = { 1050, 200 }; // 设置敌人初始位置
    velocity = { 0, 0 }; // 重置速度
    enable_gravity = true; // 开启重力
    
    // 重置Enemy特有的状态
    is_facing_left = true; // 敌人默认朝左
    is_throwing_silk = false;
    is_dashing_in_air = false;
    is_dashing_on_floor = false;
    
    // 清空投射物列表
    for (Barb* barb : barb_list) {
        delete barb;
    }
    barb_list.clear();
    
    for (Sword* sword : sword_list) {
        delete sword;
    }
    sword_list.clear();
    
    // 重置丝线碰撞盒
    if (collision_box_silk) {
        collision_box_silk->set_enabled(false);
    }
}