#include "util.h"
#include "character_manager.h"
#include "resources_manager.h"
#include "collision_manager.h"
#include "difficulty_manager.h"
#include "ScoreManager.h"

#include <graphics.h>

using namespace std::chrono;

// 游戏页面枚举
enum Page { PageMain, PageDifficulty, PageGame, PagePause };
static Page current_page = PageMain;
static int  diff_sel = 1;        // 难度选择索引
static int  main_sel = 0;        // 主菜单选择索引
static bool is_paused = false;   // 游戏暂停状态
static int  pause_sel = 0;       // 暂停菜单选择索引
static bool is_game_over = false; // 游戏结束状态
static int  game_over_sel = 0;   // 游戏结束菜单选择索引

// 绘制主菜单界面
static void draw_main_menu()
{
    setbkmode(TRANSPARENT);
    settextstyle(80, 0, _T("Consolas"));
    settextcolor(WHITE);
    outtextxy(getwidth() / 2 - 350, 120, _T("人机交互竞技游戏"));

    settextstyle(40, 0, _T("Consolas"));
    const TCHAR* items[2] = { _T("开始游戏"), _T("退出游戏") };
    for (int i = 0; i < 2; ++i)
    {
        settextcolor(i == main_sel ? YELLOW : WHITE);
        outtextxy(getwidth() / 2 - 100, 320 + i * 80, items[i]);
    }
}

// 绘制难度选择界面
static void draw_difficulty_page()
{
    setbkmode(TRANSPARENT);
    settextstyle(64, 0, _T("Consolas"));
    settextcolor(WHITE);
    outtextxy(getwidth() / 2 - 160, 180, _T("选择难度"));

    settextstyle(48, 0, _T("Consolas"));
    const TCHAR* diff_str[3] = { _T("简单"), _T("普通"), _T("困难") };
    for (int i = 0; i < 3; ++i)
    {
        settextcolor(i == diff_sel ? YELLOW : WHITE);
        outtextxy(getwidth() / 2 - 60 + i * 120, 350, diff_str[i]);
    }

    settextstyle(24, 0, _T("Consolas"));
    settextcolor(WHITE);
    outtextxy(getwidth() / 2 - 140, 500, _T("←→ 选择   Enter 确认   Esc 返回"));
}

// 绘制暂停菜单界面
static void draw_pause_menu()
{
    setbkmode(TRANSPARENT);
    settextstyle(48, 0, _T("Consolas"));
    settextcolor(WHITE);
    outtextxy(getwidth() / 2 - 120, 250, _T("暂停"));

    settextstyle(36, 0, _T("Consolas"));
    const TCHAR* items[2] = { _T("继续游戏"), _T("结束游戏") };
    for (int i = 0; i < 2; ++i)
    {
        settextcolor(i == pause_sel ? YELLOW : WHITE);
        outtextxy(getwidth() / 2 - 80, 350 + i * 70, items[i]);
    }
}

// 绘制游戏结束界面
static void draw_game_over_menu()
{
    setbkmode(TRANSPARENT);
    settextstyle(48, 0, _T("Consolas"));
    settextcolor(WHITE);
    outtextxy(getwidth() / 2 - 120, 200, _T("游戏结束"));

    settextstyle(32, 0, _T("Consolas"));
    TCHAR score_text[64];
    _stprintf_s(score_text, _T("当前积分: %d"), ScoreManager::instance().get_current_score());
    outtextxy(getwidth() / 2 - 100, 280, score_text);

    settextstyle(36, 0, _T("Consolas"));
    const TCHAR* items[2] = { _T("继续游戏"), _T("结束游戏") };
    for (int i = 0; i < 2; ++i)
    {
        settextcolor(i == game_over_sel ? YELLOW : WHITE);
        outtextxy(getwidth() / 2 - 80, 350 + i * 70, items[i]);
    }
}


static void draw_background()
{
    static IMAGE* img = ResourcesManager::instance()->find_image("background");
    static Rect dst =
    {
        (getwidth() - img->getwidth()) / 2,
        (getheight() - img->getheight()) / 2,
        img->getwidth(),
        img->getheight()
    };
    putimage_ex(img, &dst);
}

static void draw_remain_hp()
{
    static IMAGE* heart = ResourcesManager::instance()->find_image("ui_heart");
    Rect r;
    r.set_x(0);
    r.set_y(10);
    r.set_w(heart->getwidth());
    r.set_h(heart->getheight());
    for (int i = 0; i < CharacterManager::instance()->get_player()->get_hp(); ++i)
    {
        r.set_x(10 + i * 40);
        putimage_ex(heart, &r);
    }

    setbkmode(TRANSPARENT);
    settextstyle(24, 0, _T("Consolas"));
    settextcolor(WHITE);
    TCHAR score_text[64];
    _stprintf_s(score_text, _T("积分: %d"), ScoreManager::instance().get_current_score());
    outtextxy(getwidth() - 150, 10, score_text);
}

static void draw_enemy_hp()
{
    static IMAGE* heart = ResourcesManager::instance()->find_image("ui_heart");
    Rect r;
    r.set_x(0);
    r.set_y(60);
    r.set_w(heart->getwidth());
    r.set_h(heart->getheight());
    for (int i = 0; i < CharacterManager::instance()->get_enemy()->get_hp(); ++i)
    {
        r.set_x(10 + i * 40);
        putimage_ex(heart, &r);
    }
}

static void game_loop()
{
    const nanoseconds frameDur(1000000000 / 144);
    steady_clock::time_point lastTick = steady_clock::now();

    ExMessage msg;
    bool  quit = false;
    is_game_over = false;
    game_over_sel = 0;

    BeginBatchDraw();
    while (!quit)
    {
        while (peekmessage(&msg))
        {
            if (msg.message == WM_KEYDOWN && msg.vkcode == VK_ESCAPE && !is_game_over)
            {
                is_paused = !is_paused;
                pause_sel = 0;
            }
            else if (!is_paused && !is_game_over)
            {
                CharacterManager::instance()->on_input(msg);
            }
            else if (is_paused)
            {
                if (msg.vkcode == VK_UP && pause_sel > 0) --pause_sel;
                else if (msg.vkcode == VK_DOWN && pause_sel < 1) ++pause_sel;
                else if (msg.vkcode == VK_RETURN)
                {
                    if (pause_sel == 0) is_paused = false;
                    else
                    {
                        ScoreManager::instance().on_active_exit();
                        exit(0);
                    }
                }
            }
            else if (is_game_over)
            {
                if (msg.vkcode == VK_UP && game_over_sel > 0) --game_over_sel;
                else if (msg.vkcode == VK_DOWN && game_over_sel < 1) ++game_over_sel;
                else if (msg.vkcode == VK_RETURN)
                {
                    if (game_over_sel == 0)
                    {
                        is_game_over = false;
                        CharacterManager::instance()->get_player()->reset_all();
                        CharacterManager::instance()->get_player()->switch_state("idle");
                        CharacterManager::instance()->get_enemy()->reset_all();
                        CharacterManager::instance()->get_enemy()->switch_state("idle");
                    }
                    else
                    {
                        ScoreManager::instance().on_active_exit();
                        exit(0);
                    }
                }
            }
        }

        steady_clock::time_point frameStart = steady_clock::now();
        duration<float> dt = duration<float>(frameStart - lastTick);

        if (!is_paused && !is_game_over)
        {
            CharacterManager::instance()->on_update(float(dt.count()));
            CollisionManager::instance()->process_collide();
            if (CharacterManager::instance()->get_player()->get_hp() <= 0 ||
                CharacterManager::instance()->get_enemy()->get_hp() <= 0)
            {
                is_game_over = true;
                game_over_sel = 0;
            }
        }

        setbkcolor(BLACK);
        cleardevice();
        draw_background();
        CharacterManager::instance()->on_render();
        draw_remain_hp();
        draw_enemy_hp();
        if (is_paused) draw_pause_menu();
        if (is_game_over) draw_game_over_menu();
        FlushBatchDraw();

        lastTick = frameStart;
    }
    EndBatchDraw();
    current_page = PageMain;
}

static void difficulty_page_loop()
{
    ExMessage msg;
    while (current_page == PageDifficulty)
    {
        while (peekmessage(&msg))
        {
            if (msg.message == WM_KEYDOWN)
            {
                if (msg.vkcode == VK_LEFT || msg.vkcode == VK_RIGHT)
                    diff_sel = (diff_sel + 1) % 3;
                if (msg.vkcode == VK_RETURN)
                {
                    DifficultyManager::instance().set_difficulty(static_cast<Difficulty>(diff_sel));
                    current_page = PageGame;
                    return;
                }
                if (msg.vkcode == VK_ESCAPE)
                {
                    current_page = PageMain;
                    return;
                }
            }
        }
        cleardevice();
        draw_background();
        draw_difficulty_page();
        FlushBatchDraw();
    }
}

static void main_menu_loop()
{
    ExMessage msg;
    BeginBatchDraw();
    while (current_page == PageMain)
    {
        while (peekmessage(&msg))
        {
            if (msg.message == WM_KEYDOWN)
            {
                if (msg.vkcode == VK_UP || msg.vkcode == VK_DOWN)
                    main_sel = (main_sel + 1) % 2;
                if (msg.vkcode == VK_RETURN && main_sel == 0)
                    current_page = PageDifficulty;
                if (msg.vkcode == VK_RETURN && main_sel == 1)
                    exit(0);
            }
        }
        draw_background();
        draw_main_menu();
        FlushBatchDraw();
    }
    EndBatchDraw();
}

int main(int argc, char** argv)
{
    srand(static_cast<unsigned>(time(nullptr)));
    HWND hwnd = initgraph(1280, 720);
    SetWindowText(hwnd, _T("人机交互竞技游戏"));

    ResourcesManager::instance()->load();

    // 输入玩家ID
    std::string player_id;
    std::cout << "Enter your player ID: ";
    std::getline(std::cin, player_id);
    ScoreManager::instance().set_player_id(player_id);

    while (true)
    {
        switch (current_page)
        {
        case PageMain:       main_menu_loop();      break;
        case PageDifficulty: difficulty_page_loop(); break;
        case PageGame:       game_loop();           break;
        }
    }
    return 0;
}