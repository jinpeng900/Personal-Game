#pragma once

// 图集管理器，负责处理"一整张大图拆分成多帧"的资源管理
#include <graphics.h> 

// 图集类：帧集合管理器
// 加载：给定路径模板 + 数量，顺序加载
// 访问：通过下标随机访问任一帧
class Atlas
{
public:
    // 顺序加载 num 张图
    // 路径模板：_T("resources\\enemy\\idle\\%d.png"
    void load(LPCTSTR path_template, int num)
    {
        img_list.clear();                 // 清空旧帧
        img_list.resize(num);             // 预分配

        TCHAR path_file[256];
        for (int i = 0; i < num; i++)
        {
            _stprintf_s(path_file, path_template, i + 1); // 生成序号文件名
            loadimage(&img_list[i], path_file);          // 构造到 vector 内部
        }
    }

    // 返回帧数，用于遍历
    int get_size() const
    {
        return static_cast<int>(img_list.size()); // 显式转换，消除警告
    }
     
    // 随机访问任一帧
    IMAGE* get_image(int idx)
    {
        return &img_list[idx]; // 返回指针，避免拷贝 IMAGE
    }
    
    // 允许追加单帧
    void add_image(const IMAGE& img)
    {
        img_list.push_back(img); // 拷贝构造进 vector
    }

private:
    std::vector<IMAGE> img_list; // 存储所有图像帧的容器
};

