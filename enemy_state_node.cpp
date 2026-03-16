#include "enemy.h"
#include "character_manager.h"
#include "enemy_state_node.h"
#include "difficulty_manager.h"
#include <string>

std::string EnemyIdleState::get_best_attack(Enemy* enemy, const Character* player, float dist) {

    // 低血量、玩家移动、跳跃、当前难度

    bool is_low_hp = enemy->get_hp() <= 3;                    // 狂暴阈值
    bool player_moving = abs(player->get_velocity().get_x()) > 100.0f;
    bool player_jumping = player->get_velocity().get_y() != 0;
    Difficulty diff = enemy->get_current_difficulty();

    if (dist < 200.0f) { // 近距离：贴脸输出
        std::vector<std::string> candidates = { "dash_on_floor", "throw_silk" };

        if (is_low_hp) { // 狂暴：移除丝线，只留冲刺
            candidates.erase(std::remove(candidates.begin(), candidates.end(), "throw_silk"), candidates.end());
        }
        // 去掉上一次攻击，避免连续同一招
        candidates.erase(std::remove(candidates.begin(), candidates.end(), last_attack), candidates.end());

        // 玩家跳跃：优先丝线
        if (player_jumping && std::find(candidates.begin(), candidates.end(), "throw_silk") != candidates.end()) {
            return "throw_silk";
        }
        // 困难模式：优先冲刺
        if (diff == Difficulty::Hard && std::find(candidates.begin(), candidates.end(), "dash_on_floor") != candidates.end()) {
            return "dash_on_floor";
        }
        // 随机选择剩余候选
        return candidates.empty() ? "dash_on_floor" : candidates[range_random(0, (int)candidates.size() - 1)];
    }
    else if (dist < 500.0f) { // 中距离
        std::vector<std::string> candidates = { "throw_sword", "jump" };

        if (player_moving) { // 玩家移动
            candidates.push_back("aim");
        }
        candidates.erase(std::remove(candidates.begin(), candidates.end(), last_attack), candidates.end());

        if (is_low_hp) { // 狂暴：移除跳跃，只留攻击
            candidates.erase(std::remove(candidates.begin(), candidates.end(), "jump"), candidates.end());
        }
        if (diff == Difficulty::Hard && std::find(candidates.begin(), candidates.end(), "throw_sword") != candidates.end()) {
            return "throw_sword";
        }
        return candidates.empty() ? "throw_sword" : candidates[range_random(0, (int)candidates.size() - 1)];
    }
    else { // 远距离：范围压制
        std::vector<std::string> candidates = { "throw_barb", "jump" };

        if (!player_moving) { // 玩家静止：增加倒刺频率
            candidates.push_back("throw_barb");
        }
        candidates.erase(std::remove(candidates.begin(), candidates.end(), last_attack), candidates.end());

        if (is_low_hp) { // 狂暴：移除跳跃，只留倒刺
            candidates.erase(std::remove(candidates.begin(), candidates.end(), "jump"), candidates.end());
        }
        if (diff == Difficulty::Hard && std::find(candidates.begin(), candidates.end(), "throw_barb") != candidates.end()) {
            return "throw_barb";
        }
        return candidates.empty() ? "throw_barb" : candidates[range_random(0, (int)candidates.size() - 1)];
    }
}

// EnemyAimState：瞄准状态（起跳前摇）
// 进入：关重力、停速度、播动画
// 计时 0.5s 后自动转 dash_in_air
// 更新：若死亡则立刻中断计时
EnemyAimState::EnemyAimState()
{
    timer.set_one_shot(true);
    timer.set_wait_time(0.5f);
    timer.set_on_timeout([&]()
        {
            Enemy* enemy = (Enemy*)CharacterManager::instance()->get_enemy();
            enemy->set_gravity_enabled(true);
            enemy->switch_state("dash_in_air");
        });
}

void EnemyAimState::on_enter()
{
    CharacterManager::instance()->get_enemy()->set_animation("aim");

    Enemy* enemy = (Enemy*)CharacterManager::instance()->get_enemy();
    enemy->set_gravity_enabled(false); // 悬空定格
    enemy->set_velocity({ 0, 0 });     // 速度清零
    timer.restart();
}

void EnemyAimState::on_update(float delta)
{
    Enemy* enemy = (Enemy*)CharacterManager::instance()->get_enemy();
    timer.on_update(delta);

    if (enemy->get_hp() <= 0)
        enemy->switch_state("dead"); // 死亡优先级最高
}

// EnemyDashInAirState：空中冲刺
// 进入：预判玩家落点，给初速度；关重力、开特效
// 更新：落地即转 idle
// 退出：恢复重力、关特效
void EnemyDashInAirState::on_enter()
{
    CharacterManager::instance()->get_enemy()->set_animation("dash_in_air");

    Enemy* enemy = (Enemy*)CharacterManager::instance()->get_enemy();
    const Character* player = CharacterManager::instance()->get_player();

    // 速度乘以难度缩放系数
    float speed_scale = DifficultyManager::instance().get_enemy_speed_scale();
    // 根据玩家水平速度延长预判时间
    float player_speed = abs(player->get_velocity().get_x());
    float predict_time = 0.35f + (player_speed / 1000.0f) * 0.15f;
    pos pred = player->get_position() + player->get_velocity() * predict_time;
    pred.set_y(player->get_floor_y()); // 强制 Y 轴落地高度
    enemy->set_velocity((pred - enemy->get_position()).normalize() * SPEED_DASH * speed_scale);

    enemy->set_dashing_in_air(true);
    enemy->set_gravity_enabled(false); // 冲刺期间忽略重力
    enemy->on_dash();                  // 触发特效
}

void EnemyDashInAirState::on_update(float delta)
{
    Enemy* enemy = (Enemy*)CharacterManager::instance()->get_enemy();

    if (enemy->get_hp() <= 0)
        enemy->switch_state("dead");
    else if (enemy->is_on_floor()) // 落地即结束
        enemy->switch_state("idle");
}

void EnemyDashInAirState::on_exit()
{
    Enemy* enemy = (Enemy*)CharacterManager::instance()->get_enemy();
    enemy->set_gravity_enabled(true); // 恢复重力
    enemy->set_dashing_in_air(false);
}

// EnemyDashOnFloorState：地面冲刺
// 进入：朝向玩家给速度，计时 0.5s 后自动结束
// 更新：到点或死亡即转 idle
EnemyDashOnFloorState::EnemyDashOnFloorState()
{
    timer.set_one_shot(true);
    timer.set_wait_time(0.5f);
    timer.set_on_timeout([&]()
        {
            Enemy* enemy = (Enemy*)CharacterManager::instance()->get_enemy();
            enemy->set_dashing_on_floor(false); // 自动结束标志
        });
}

void EnemyDashOnFloorState::on_enter()
{
    CharacterManager::instance()->get_enemy()->set_animation("dash_on_floor");

    Enemy* enemy = (Enemy*)CharacterManager::instance()->get_enemy();
    const Character* player = CharacterManager::instance()->get_player();

    float speed_scale = DifficultyManager::instance().get_enemy_speed_scale();
    bool face_player = enemy->get_position().get_x() > player->get_position().get_x();
    enemy->set_velocity({ face_player ? -SPEED_DASH * speed_scale : SPEED_DASH * speed_scale, 0 });
    enemy->set_dashing_on_floor(true);
    enemy->on_dash();
    timer.restart();
}

void EnemyDashOnFloorState::on_update(float delta)
{
    Enemy* enemy = (Enemy*)CharacterManager::instance()->get_enemy();
    timer.on_update(delta);

    if (enemy->get_hp() <= 0)
        enemy->switch_state("dead");
    else if (!enemy->get_dashing_on_floor()) // 计时器到点后自动置 false
        enemy->switch_state("idle");
}


// EnemyFallState：下落状态
// 进入：切下落动画
// 更新：落地即转 idle
void EnemyFallState::on_enter()
{
    CharacterManager::instance()->get_enemy()->set_animation("fall");
}

void EnemyFallState::on_update(float delta)
{
    Enemy* enemy = (Enemy*)CharacterManager::instance()->get_enemy();

    if (enemy->get_hp() <= 0)
        enemy->switch_state("dead");
    else if (enemy->is_on_floor())
    {
        enemy->switch_state("idle");
    }
}

// EnemyIdleState：中枢状态
// 构造：读取难度对应 AI 间隔
// 进入：首次且困难模式→开局攻击
// 更新：计时器到点后调用 get_best_attack() 动态选招
EnemyIdleState::EnemyIdleState()
{
    float ai_interval = DifficultyManager::instance().get_enemy_ai_interval();
    timer.set_one_shot(true);
    timer.set_wait_time(ai_interval * range_random(90, 110) * 0.01);
    timer.set_on_timeout([this]()
        {
            Enemy* enemy = (Enemy*)CharacterManager::instance()->get_enemy();
            const Character* player = CharacterManager::instance()->get_player();
            float dist = abs(enemy->get_position().get_x() - player->get_position().get_x());
            bool is_low_hp = enemy->get_hp() <= 3;

            // 策略函数返回下一状态名
            std::string best_attack = get_best_attack(enemy, player, dist);

            enemy->switch_state(best_attack.c_str());
            last_attack = best_attack; // 记录，避免下次重复

            // 低血量狂暴
            float next_interval = DifficultyManager::instance().get_enemy_ai_interval() * range_random(90, 110) * 0.01f;
            timer.set_wait_time(is_low_hp ? next_interval * 0.5f : next_interval);
            timer.restart();
        });
}

void EnemyIdleState::on_enter()
{
    CharacterManager::instance()->get_enemy()->set_animation("idle");

    Enemy* enemy = (Enemy*)CharacterManager::instance()->get_enemy();
    const Character* player = CharacterManager::instance()->get_player();
    enemy->set_velocity({ 0, 0 }); // 待机时停速度

    // 计时器：低血量加速攻击
    bool is_low_hp = enemy->get_hp() <= 3;
    float base_wait = is_low_hp ? 0.1f : (enemy->get_hp() > 5 ? 0.25f : 0.15f);
    float jitter = base_wait * range_random(90, 110) * 0.01f;
    timer.set_wait_time(jitter);
    timer.restart();


    if (enemy->get_current_difficulty() == Difficulty::Hard && is_first_enter)
    {
        is_first_enter = false;
        enemy->switch_state("throw_barb");
        last_attack = "throw_barb";
    }
}

void EnemyIdleState::on_update(float delta)
{
    Enemy* enemy = (Enemy*)CharacterManager::instance()->get_enemy();

    // 非困难模式 / 已触发开局攻击
    if (enemy->get_current_difficulty() != Difficulty::Hard || !is_first_enter)
    {
        timer.on_update(delta);
    }

    if (enemy->get_hp() <= 0)
        enemy->switch_state("dead");
    else if (enemy->get_velocity().get_y() > 0)
        enemy->switch_state("fall");
}

void EnemyIdleState::on_exit()
{
    Enemy* enemy = (Enemy*)CharacterManager::instance()->get_enemy();
    // 退出时自动朝向玩家，保证下次攻击方向正确
    enemy->set_facing_left(enemy->get_position().get_x() > CharacterManager::instance()->get_player()->get_position().get_x());
}
// EnemyJumpState：跳跃状态
// 进入：根据玩家位置给水平速度，垂直速度乘以难度缩放
// 更新：一旦开始下落即转 fall
void EnemyJumpState::on_enter()
{
    CharacterManager::instance()->get_enemy()->set_animation("jump");

    Enemy* enemy = (Enemy*)CharacterManager::instance()->get_enemy();
    const Character* player = CharacterManager::instance()->get_player();

    float speed_scale = DifficultyManager::instance().get_enemy_speed_scale();
    // 水平速度：跳向玩家
    float horizontal_speed = (player->get_position().get_x() > enemy->get_position().get_x()) ? 300.0f : -300.0f;
    enemy->set_velocity({ horizontal_speed * speed_scale, -SPEED_JUMP * speed_scale });
}

void EnemyJumpState::on_update(float delta)
{
    Enemy* enemy = (Enemy*)CharacterManager::instance()->get_enemy();
    const Character* player = CharacterManager::instance()->get_player();

    if (enemy->get_hp() <= 0)
        enemy->switch_state("dead");
    else if (enemy->get_velocity().get_y() > 0) // 开始下落
    {
        int rand_num = range_random(0, 100);
        bool player_moving = abs(player->get_velocity().get_x()) > 100.0f;

        // 低血量 vs 高血量两套概率表，实现“残血更疯狂”
        if (enemy->get_hp() > 5)
        {
            if (player_moving) {
                if (rand_num <= 60) enemy->switch_state("aim");
                else if (rand_num <= 90) enemy->switch_state("fall");
                else enemy->switch_state("throw_silk");
            }
            else {
                if (rand_num <= 50) enemy->switch_state("aim");
                else if (rand_num <= 80) enemy->switch_state("fall");
                else enemy->switch_state("throw_silk");
            }
        }
        else
        {
            if (player_moving) {
                if (rand_num <= 60) enemy->switch_state("throw_silk"); // 优先远程压制
                else if (rand_num <= 90) enemy->switch_state("fall");
                else enemy->switch_state("aim");
            }
            else {
                if (rand_num <= 50) enemy->switch_state("throw_silk");
                else if (rand_num <= 80) enemy->switch_state("fall");
                else enemy->switch_state("aim");
            }
        }
    }
}


// EnemySquatState：下蹲蓄力
// 进入：自动朝向玩家，播下蹲动画
// 计时 0.5s 后自动转 dash_on_floor
EnemySquatState::EnemySquatState()
{
    timer.set_one_shot(true);
    timer.set_wait_time(0.5f);
    timer.set_on_timeout([&]()
        {
            Enemy* enemy = (Enemy*)CharacterManager::instance()->get_enemy();
            enemy->switch_state("dash_on_floor");
        });
}

void EnemySquatState::on_enter()
{
    CharacterManager::instance()->get_enemy()->set_animation("squat");

    Enemy* enemy = (Enemy*)CharacterManager::instance()->get_enemy();
    // 下蹲时自动朝向玩家，保证冲刺方向正确
    enemy->set_facing_left(enemy->get_position().get_x() > CharacterManager::instance()->get_player()->get_position().get_x());
    timer.restart();
}

void EnemySquatState::on_update(float delta)
{
    Enemy* enemy = (Enemy*)CharacterManager::instance()->get_enemy();
    timer.on_update(delta);

    if (enemy->get_hp() <= 0)
        enemy->switch_state("dead");
}

// EnemyThrowBarbState：扔倒刺
// 进入：朝向玩家，播动画，计时 0.8s
// 到点：调用 enemy->throw_barbs() 生成 vector<Barb*>
// 立即转回 idle
EnemyThrowBarbState::EnemyThrowBarbState()
{
    timer.set_one_shot(true);
    timer.set_wait_time(0.8f);
    timer.set_on_timeout([&]()
        {
            Enemy* enemy = (Enemy*)CharacterManager::instance()->get_enemy();
            enemy->throw_barbs();     // 生成倒刺群，塞进 vector
            enemy->switch_state("idle");
        });
}

void EnemyThrowBarbState::on_enter()
{
    CharacterManager::instance()->get_enemy()->set_animation("throw_barb");
    Enemy* enemy = (Enemy*)CharacterManager::instance()->get_enemy();
    enemy->set_facing_left(enemy->get_position().get_x() > CharacterManager::instance()->get_player()->get_position().get_x());
    timer.restart();
}

void EnemyThrowBarbState::on_update(float delta)
{
    Enemy* enemy = (Enemy*)CharacterManager::instance()->get_enemy();
    timer.on_update(delta);

    if (enemy->get_hp() <= 0)
        enemy->switch_state("dead");
}

// EnemyThrowSilkState：丝线攻击
// 进入：关重力、开碰撞盒、零速度、播动画
// 计时 0.9s 后恢复重力，根据空中/地面选择下一状态
EnemyThrowSilkState::EnemyThrowSilkState()
{
    timer.set_one_shot(true);
    timer.set_wait_time(0.9f);
    timer.set_on_timeout([&]()
        {
            Enemy* enemy = (Enemy*)CharacterManager::instance()->get_enemy();
            enemy->set_gravity_enabled(true);
            enemy->set_throwing_silk(false);
            // 空中且高血量：25 % 概率继续空中冲刺
            if (!enemy->is_on_floor() && enemy->get_hp() > 5 && range_random(0, 100) <= 25)
                enemy->switch_state("aim");
            else if (!enemy->is_on_floor())
                enemy->switch_state("fall");
            else
                enemy->switch_state("idle");
        });
}

void EnemyThrowSilkState::on_enter()
{
    CharacterManager::instance()->get_enemy()->set_animation("throw_silk");

    Enemy* enemy = (Enemy*)CharacterManager::instance()->get_enemy();
    enemy->set_facing_left(enemy->get_position().get_x() > CharacterManager::instance()->get_player()->get_position().get_x());
    enemy->set_gravity_enabled(false); // 悬空
    enemy->set_throwing_silk(true);    // 开启碰撞盒
    enemy->set_velocity({ 0, 0 });     // 速度清零
    enemy->on_throw_silk();            // 触发特效
    timer.restart();
}

void EnemyThrowSilkState::on_update(float delta)
{
    Enemy* enemy = (Enemy*)CharacterManager::instance()->get_enemy();
    timer.on_update(delta);

    if (enemy->get_hp() <= 0)
        enemy->switch_state("dead");
}

// EnemyThrowSwordState：扔剑
// 构造：双计时器
//   timer_throw：0.65s 时实例化 Sword 并 push 进 vector
//   timer_switch：1.0s 时切换下一状态
// 进入：预判玩家位置
// 更新：到点后按概率表选择下一状态
EnemyThrowSwordState::EnemyThrowSwordState()
{
    timer_throw.set_wait_time(0.65f);
    timer_throw.set_one_shot(true);
    timer_throw.set_on_timeout([&]()
        {
            Enemy* enemy = (Enemy*)CharacterManager::instance()->get_enemy();
            enemy->throw_sword(); // 生成 Sword 并 push 进 vector
        });

    timer_switch.set_wait_time(1.0f);
    timer_switch.set_one_shot(true);
    timer_switch.set_on_timeout([&]()
        {
            Enemy* enemy = (Enemy*)CharacterManager::instance()->get_enemy();
            int rand_num = range_random(0, 100);
            if (enemy->get_hp() > 5)
            {
                if (rand_num <= 50) enemy->switch_state("squat");
                else if (rand_num <= 80) enemy->switch_state("jump");
                else enemy->switch_state("idle");
            }
            else
            {
                if (rand_num <= 50) enemy->switch_state("jump");
                else if (rand_num <= 80) enemy->switch_state("throw_silk");
                else enemy->switch_state("idle");
            }
        });
}

void EnemyThrowSwordState::on_enter()
{
    Enemy* enemy = (Enemy*)CharacterManager::instance()->get_enemy();
    const Character* player = CharacterManager::instance()->get_player();


    float dx = std::abs(enemy->get_position().get_x() - player->get_position().get_x());
    bool is_hard_first_attack = (enemy->get_current_difficulty() == Difficulty::Hard)
        && (enemy->get_hp() == int(10 * DifficultyManager::instance().get_enemy_hp_scale())); // 满血即开局

    if (dx < 200.0f && !is_hard_first_attack) // 贴脸且非开局
    {
        enemy->switch_state("squat");
        return;
    }

    // 据玩家水平速度动态延长预判时间
    float player_speed = abs(player->get_velocity().get_x());
    float predict_time = 0.15f + (player_speed / 1000.0f) * 0.2f; // 0.15~0.35 s
    pos pred = player->get_position() + player->get_velocity() * predict_time;
    pred.set_y(player->get_floor_y()); // 强制落地高度
    float dist = pred.get_x() - enemy->get_position().get_x();
    // 距离过近时速度降为零，避免剑穿过玩家
    float ratio = (std::abs(dist) < 300.0f) ? 0.0f : (std::abs(dist) - 300.0f) / 400.0f;
    float speed = 800.0f + ratio * 300.0f;
    bool move_left = dist < 0.0f;

    // new Sword 并 push 进 enemy 的 vector<Sword*>
    enemy->push_sword(new Sword(enemy->get_logic_center(), move_left));
    CharacterManager::instance()->get_enemy()->set_animation("throw_sword");
    timer_throw.restart();
    timer_switch.restart();
}

void EnemyThrowSwordState::on_update(float delta)
{
    Enemy* enemy = (Enemy*)CharacterManager::instance()->get_enemy();
    timer_throw.on_update(delta);
    timer_switch.on_update(delta);

    if (enemy->get_hp() <= 0)
        enemy->switch_state("dead");
}