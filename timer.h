#pragma once

#include <functional>   
#include <windows.h>    
#include <chrono>      

// 定时器类，用于处理游戏中的各种时间事件
class Timer
{
public:
    Timer() {};
    ~Timer() {};

    // 重启计时器，清零所有状态
    void restart()
    {
        using namespace std::chrono;
        pass_time = 0.0;
        shotted = false;
        start_time = steady_clock::now(); // 记录当前时间点，用于后续计算真实流逝
    }

    // 设置目标等待时间（秒）
    void set_wait_time(float val)
    {
        wait_time = val; // 目标等待时间（秒）
    }

    // 设置触发模式：true=单次触发，false=循环触发
    void set_one_shot(bool flag)
    {
        one_shot = flag; // true=单次触发，false=循环触发
    }
    
    // 设置超时回调函数
    void set_on_timeout(std::function<void()> func)
    {
        on_timeout = func;  // 保存回调，支持 lambda、bind、函数指针
    }

    // 计算真实流逝时间并触发回调
    void on_update(float)     // 内部用时钟
    {
        using namespace std::chrono;
        auto now = steady_clock::now();
        float dt = duration<float>(now - start_time).count() + pass_time; // 累计已流逝时间

        if (dt >= wait_time)
        {
            bool can_shot = (!one_shot || (one_shot && !shotted)); // 单次模式下只触发一次
            shotted = true;
            if (can_shot && on_timeout)
                on_timeout(); // 触发回调

            if (!one_shot)
            {
                // 循环模式：扣除一个周期，继续下一轮
                pass_time = 0.f;
                start_time = now;
            }
        }
    }

private:
    float pass_time = 0.f;        // 已过去时间
    float wait_time = 0.f;        // 目标等待时间
    bool shotted = false;         // 单次触发后不再触发
    bool one_shot = false;        // true=单次，false=循环
    std::function<void()> on_timeout; // 超时回调函数
    std::chrono::steady_clock::time_point start_time{}; // 基准时间点，用于计算真实流逝
};

