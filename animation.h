#pragma once

// 动画系统，负责处理帧动画的播放和渲染
#include "util.h"      
#include "timer.h"    
#include "atlas.h"    
#include "pos.h"  

// 帧数据结构，包含图像指针和源矩形区域
class Frame
{
private:
    Rect rect_src;
    IMAGE* image = nullptr;

public:
    Frame() = default;
    Frame(IMAGE* image, const Rect& rect_src)
        : image(image), rect_src(rect_src) {
    }

    // 获取源矩形区域
    const Rect& get_rect_src() const { return rect_src; }
    
    // 获取图像指针
    IMAGE* get_image() const { return image; }
};

// 锚点模式枚举，定义动画渲染时的对齐方式
enum AnchorMode
{
    ModeCentered,        // 中心对齐
    ModeBottomCentered   // 脚底中心对齐
};

// 动画类，用于管理帧序列和播放控制
class Animation
{

public:
    Animation()
    {
        timer.set_one_shot(false); // 默认循环播放动画
        timer.set_on_timeout([this]() {
            if (frame_list.empty()) return;
            advance_frame();
            });
    }

    ~Animation()
    {
        // 清理计时器回调函数，避免内存泄漏
        timer.set_on_timeout(nullptr);
    }

    // reset：重置动画状态：计时器归零并回到第一帧
    void reset()
    {
        timer.restart();
        idx_frame = 0;
    }

    // 设置动画的锚点对齐模式
    void set_anchor_mode(AnchorMode mode)
    {
        anchor_mode = mode;
    }

    // 设置动画在世界坐标系中的位置
    void set_position(const pos& position)
    {
        this->position = position;
    }

    // set_loop：设置动画播放模式：循环播放或单次播放
    // 单次播放完成后会触发 on_finished 回调函数
    void set_loop(bool is_loop)
    {
        this->is_loop = is_loop;
    }

    // 设置帧切换的时间间隔
    void set_interval(float interval)
    {
        timer.set_wait_time(interval);
    }

    // 注册动画播放结束时的回调函数
    void set_on_finished(std::function<void()> on_finished)
    {
        this->on_finished = on_finished;
    }

    // 将一张横向长图均匀拆分成指定数量的帧
    // 参数 image: 源图像指针，num_h: 要拆分的帧数
    void add_frame(IMAGE* image, int num_h)
    {
        int width = image->getwidth();
        int height = image->getheight();
        int width_frame = width / num_h;

        // 防止除不尽导致数组越界
        if (width_frame <= 0) return;

        for (int i = 0; i < num_h; i++)
        {
            Rect rect_src;
            rect_src.set_x(i * width_frame);
            rect_src.set_y(0);
            rect_src.set_w(width_frame);
            rect_src.set_h(height);

            // 使用 emplace_back 原地构造 Frame 对象，避免不必要的拷贝操作
            frame_list.emplace_back(image, rect_src);
        }
    }

    // 将图集(Atlas)中的所有图像帧按顺序添加到动画中
    void add_frame(Atlas* atlas)
    {
        int size = atlas->get_size();
        for (int i = 0; i < size; i++)
        {
            IMAGE* image = atlas->get_image(i);

            Rect rect_src;
            rect_src.set_x(0);
            rect_src.set_y(0);
            rect_src.set_w(image->getwidth());
            rect_src.set_h(image->getheight());

            frame_list.emplace_back(image, rect_src);
        }
    }

    // 更新动画状态，由计时器控制帧切换
    void on_update(float delta)
    {
        timer.on_update(delta);
    }

    // 渲染当前帧到屏幕
    // 根据锚点模式计算目标矩形位置，然后调用 putimage_ex 进行绘制
    void on_render()
    {
        const Frame& frame = frame_list[idx_frame];
        Rect rect_dst = compute_rect(frame);
        putimage_ex(frame.get_image(), &rect_dst, &frame.get_rect_src());
    }
    
private:
    // 帧切换计时器
    Timer timer;
    // 动画在世界坐标系中的位置
    pos position;
    // 控制动画是否循环播放
    bool is_loop = true;
    // 当前显示帧的索引
    size_t idx_frame = 0;
    // 存储所有动画帧的动态数组
    std::vector<Frame> frame_list;
    // 动画播放结束时的回调函数
    std::function<void()> on_finished = nullptr;
    // 动画渲染时的锚点对齐模式
    AnchorMode anchor_mode = ModeCentered;

private:
    // advance_frame：切换到下一帧
    // 循环模式：到达末尾后回到第一帧继续播放
    // 单次模式：停留在最后一帧，并触发 on_finished 回调
    void advance_frame()
    {
        idx_frame++;
        if (idx_frame >= frame_list.size())
        {
            if (is_loop)
            {
                idx_frame = 0; // 回到首帧，继续循环
            }
            else
            {
                idx_frame = frame_list.size() - 1; // 停在最后一帧
                if (on_finished) on_finished();    // 触发播放结束回调
            }
        }
    }

    // compute_rect：根据当前锚点模式计算帧在屏幕上的目标矩形区域
    // 返回的 Rect 将作为 putimage_ex 函数的目标绘制区域
    Rect compute_rect(const Frame& frame)
    {
        Rect r;
        int fw = frame.get_rect_src().get_w();
        int fh = frame.get_rect_src().get_h();

        int px = (int)position.get_x();
        int py = (int)position.get_y();

        r.set_w(fw);
        r.set_h(fh);

        if (anchor_mode == ModeCentered)
        {
            r.set_x(px - fw / 2);
            r.set_y(py - fh / 2);
        }
        else // BottomCentered
        {
            r.set_x(px - fw / 2);
            r.set_y(py - fh);        // 让图像底部贴着 position 点
        }

        return r;
    }
};

