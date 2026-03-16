#pragma once

// 工具函数和基础数据结构定义

#include <graphics.h> 
#include <chrono>   
#include <random>     

// 链接图像处理库
#pragma comment(lib, "MSIMG32.LIB") 

// 矩形类，用于表示游戏中的矩形区域
class Rect
{
private:
    int x, y; // 左上角坐标
    int w, h; // 宽度和高度

public:
    Rect() = default;
    Rect(int x, int y, int w, int h) : x(x), y(y), w(w), h(h) {}
    
    // 获取和设置x坐标
    int get_x() const { return x; }
    void set_x(int val) { x = val; }
    
    // 获取和设置y坐标
    int get_y() const { return y; }
    void set_y(int val) { y = val; }
    
    // 获取和设置宽度
    int get_w() const { return w; }
    void set_w(int val) { w = val; }
    
    // 获取和设置高度
    int get_h() const { return h; }
    void set_h(int val) { h = val; }
};

// 增强版贴图函数，支持透明度混合
inline void putimage_ex(IMAGE* img, const Rect* rect_dst, const Rect* rect_src = nullptr)
{
    static BLENDFUNCTION blend_func = { AC_SRC_OVER, 0, 255, AC_SRC_ALPHA };
    AlphaBlend(GetImageHDC(GetWorkingImage()),
        rect_dst->get_x(), rect_dst->get_y(), rect_dst->get_w(), rect_dst->get_h(),
        GetImageHDC(img),
        rect_src ? rect_src->get_x() : 0,
        rect_src ? rect_src->get_y() : 0,
        rect_src ? rect_src->get_w() : img->getwidth(),
        rect_src ? rect_src->get_h() : img->getheight(),
        blend_func);
}

// 生成[min_num, max_num]闭区间内的随机整数
inline int range_random(int min_num, int max_num)
{
    static thread_local std::mt19937 rng{
        static_cast<unsigned>(
            std::chrono::steady_clock::now().time_since_epoch().count()
        )
    };
    std::uniform_int_distribution<int> dist(min_num, max_num);
    return dist(rng); // 返回闭区间[min, max]内的随机数
}

