#include "util.h"
#include "resources_manager.h"
#include <thread>
#include <future>
#include <gdiplus.h>             
#pragma comment(lib, "Gdiplus.lib")

// 单例静态成员定义：类内声明，类外定义，符合 ODR
ResourcesManager* ResourcesManager::manager = nullptr;


// 图片资源表
static const std::vector<ImageResInfo> image_info_list =
{
    {"background", _T(R"(resources\background.png)")},
    {"ui_heart", _T(R"(resources\ui_heart.png)")},
    {"player_attack_right", _T(R"(resources\player\attack.png)")},
    {"player_dead_right", _T(R"(resources\player\dead.png)")},
    {"player_fall_right", _T(R"(resources\player\fall.png)")},
    {"player_idle_right", _T(R"(resources\player\idle.png)")},
    {"player_jump_right", _T(R"(resources\player\jump.png)")},
    {"player_run_right", _T(R"(resources\player\run.png)")},
    {"player_roll_right", _T(R"(resources\player\roll.png)")},
    {"player_vfx_attack_down", _T(R"(resources\player\vfx_attack_down.png)")},
    {"player_vfx_attack_left", _T(R"(resources\player\vfx_attack_left.png)")},
    {"player_vfx_attack_right", _T(R"(resources\player\vfx_attack_right.png)")},
    {"player_vfx_attack_up", _T(R"(resources\player\vfx_attack_up.png)")},
    {"player_vfx_jump", _T(R"(resources\player\vfx_jump.png)")},
    {"player_vfx_land", _T(R"(resources\player\vfx_land.png)")},
};


static const std::vector<AtlasResInfo> atlas_info_list =
{
    {"barb_break", _T(R"(resources\enemy\barb_break\%d.png)"), 3},
    {"barb_loose", _T(R"(resources\enemy\barb_loose\%d.png)"), 5},
    {"silk", _T(R"(resources\enemy\silk\%d.png)"), 9},
    {"sword_left", _T(R"(resources\enemy\sword\%d.png)"), 3},
    {"enemy_aim_left", _T(R"(resources\enemy\aim\%d.png)"), 9},
    {"enemy_dash_in_air_left", _T(R"(resources\enemy\dash_in_air\%d.png)"), 2},
    {"enemy_dash_on_floor_left", _T(R"(resources\enemy\dash_on_floor\%d.png)"), 2},
    {"enemy_fall_left", _T(R"(resources\enemy\fall\%d.png)"), 4},
    {"enemy_idle_left", _T(R"(resources\enemy\idle\%d.png)"), 6},
    {"enemy_jump_left", _T(R"(resources\enemy\jump\%d.png)"), 8},
    {"enemy_run_left", _T(R"(resources\enemy\run\%d.png)"), 8},
    {"enemy_squat_left", _T(R"(resources\enemy\squat\%d.png)"), 10},
    {"enemy_throw_barb_left", _T(R"(resources\enemy\throw_barb\%d.png)"), 8},
    {"enemy_throw_silk_left", _T(R"(resources\enemy\throw_silk\%d.png)"), 17},
    {"enemy_throw_sword_left", _T(R"(resources\enemy\throw_sword\%d.png)"), 16},
    {"enemy_vfx_dash_in_air_left", _T(R"(resources\enemy\vfx_dash_in_air\%d.png)"), 5},
    {"enemy_vfx_dash_on_floor_left", _T(R"(resources\enemy\vfx_dash_on_floor\%d.png)"), 6},
};



ResourcesManager* ResourcesManager::instance()
{
    if (!manager) manager = new ResourcesManager(); 
    return manager;
}


void ResourcesManager::load()
{

    std::vector<std::future<void>> tasks;
    tasks.reserve(image_info_list.size());
    for (const auto& info : image_info_list)
        tasks.emplace_back(std::async(std::launch::async, [&]() {
        IMAGE* img = new IMAGE(); // new 出来由 unordered_map 管理生命周期
        loadimage(img, info.get_path());
        image_pool[info.get_id()] = img; // unordered_map 自动插入
            }));

    // Atlas
    for (const auto& info : atlas_info_list)
    {
        Atlas* atlas = new Atlas();
        atlas->load(info.get_path(), info.get_num_frame());
        atlas_pool[info.get_id()] = atlas; // unordered_map 自动插入
    }


    // 玩家右图→左图
    flip_image("player_attack_right", "player_attack_left", 5);
    flip_image("player_dead_right", "player_dead_left", 6);
    flip_image("player_fall_right", "player_fall_left", 5);
    flip_image("player_idle_right", "player_idle_left", 5);
    flip_image("player_jump_right", "player_jump_left", 5);
    flip_image("player_run_right", "player_run_left", 10);
    flip_image("player_roll_right", "player_roll_left", 7);

    // 敌人 Atlas 右图→左图
    flip_atlas("sword_left", "sword_right");
    flip_atlas("enemy_aim_left", "enemy_aim_right");
    flip_atlas("enemy_dash_in_air_left", "enemy_dash_in_air_right");
    flip_atlas("enemy_dash_on_floor_left", "enemy_dash_on_floor_right");
    flip_atlas("enemy_fall_left", "enemy_fall_right");
    flip_atlas("enemy_idle_left", "enemy_idle_right");
    flip_atlas("enemy_jump_left", "enemy_jump_right");
    flip_atlas("enemy_run_left", "enemy_run_right");
    flip_atlas("enemy_squat_left", "enemy_squat_right");
    flip_atlas("enemy_throw_barb_left", "enemy_throw_barb_right");
    flip_atlas("enemy_throw_silk_left", "enemy_throw_silk_right");
    flip_atlas("enemy_throw_sword_left", "enemy_throw_sword_right");
    flip_atlas("enemy_vfx_dash_in_air_left", "enemy_vfx_dash_in_air_right");
    flip_atlas("enemy_vfx_dash_on_floor_left", "enemy_vfx_dash_on_floor_right");
}


 // 查找接口：O(1) 哈希查找
Atlas* ResourcesManager::find_atlas(const std::string& id) const
{
    auto it = atlas_pool.find(id); // unordered_map::find O(1)
    return (it == atlas_pool.end()) ? nullptr : it->second;
}

IMAGE* ResourcesManager::find_image(const std::string& id) const
{
    auto it = image_pool.find(id);
    return (it == image_pool.end()) ? nullptr : it->second;
}


ResourcesManager::ResourcesManager() = default;
ResourcesManager::~ResourcesManager() = default;


void ResourcesManager::flip_image(IMAGE* src_image, IMAGE* dst_image, int num_h)
{
    int w = src_image->getwidth();
    int h = src_image->getheight();

    
    Gdiplus::Bitmap bmp(w, h, PixelFormat32bppARGB);
    Gdiplus::Rect rc(0, 0, w, h);
    Gdiplus::BitmapData data;
    bmp.LockBits(&rc, Gdiplus::ImageLockModeWrite, PixelFormat32bppARGB, &data);
    DWORD* srcBuf = GetImageBuffer(src_image);
    DWORD* dstScan = (DWORD*)data.Scan0;
    for (int y = 0; y < h; ++y)
        memcpy(dstScan + y * (data.Stride / 4), srcBuf + y * w, w * 4);
    bmp.UnlockBits(&data);

    bmp.RotateFlip(Gdiplus::RotateNoneFlipX); // 水平翻转


    Resize(dst_image, w, h);
    DWORD* dstBuf = GetImageBuffer(dst_image);
    bmp.LockBits(&rc, Gdiplus::ImageLockModeRead, PixelFormat32bppARGB, &data);
    DWORD* srcScan = (DWORD*)data.Scan0;
    for (int y = 0; y < h; ++y)
        memcpy(dstBuf + y * w, srcScan + y * (data.Stride / 4), w * 4);
    bmp.UnlockBits(&data);
}


 // 翻转封装
void ResourcesManager::flip_image(const std::string& src_id, const std::string dst_id, int num_h)
{
    IMAGE* src = image_pool[src_id];
    IMAGE* dst = new IMAGE();
    flip_image(src, dst, num_h);
    image_pool[dst_id] = dst; // 自动插入到池
}

void ResourcesManager::flip_atlas(const std::string& src_id, const std::string dst_id)
{
    Atlas* src_atlas = atlas_pool[src_id];
    Atlas* dst_atlas = new Atlas();
    for (int i = 0; i < src_atlas->get_size(); i++)
    {
        IMAGE img_flipped;
        flip_image(src_atlas->get_image(i), &img_flipped);
        dst_atlas->add_image(img_flipped); // vector 自动扩容
    }
    atlas_pool[dst_id] = dst_atlas;
}