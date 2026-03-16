#pragma once

// 资源管理器，负责加载和管理游戏中的所有资源

#include "atlas.h"        
#include <string>         
#include <graphics.h>     
#include <unordered_map>  

// 图片资源信息类
class ImageResInfo
{
private:
    std::string id;   // 资源ID，用作unordered_map的key
    LPCTSTR path;     // 图片路径

public:
    ImageResInfo() = default;
    ImageResInfo(const std::string& id, LPCTSTR path) : id(id), path(path) {}
    
    // 获取资源ID
    const std::string& get_id() const { return id; }
    
    // 获取图片路径
    LPCTSTR get_path() const { return path; }
};

// 图集资源信息类
class AtlasResInfo
{
private:
    std::string id;     // 资源ID
    LPCTSTR path;       // 图集路径模板
    int num_frame;      // 图集包含的帧数

public:
    AtlasResInfo() = default;
    AtlasResInfo(const std::string& id, LPCTSTR path, int num_frame) : id(id), path(path), num_frame(num_frame) {}
    
    // 获取资源ID
    const std::string& get_id() const { return id; }
    
    // 获取图集路径
    LPCTSTR get_path() const { return path; }
    
    // 获取帧数
    int get_num_frame() const { return num_frame; }
};

// 资源管理器类，使用单例模式
class ResourcesManager
{
public:
    // 获取单例实例
    static ResourcesManager* instance();

    // 加载所有资源：一次性加载所有图片、音频、翻转资源
    void load();

    // 查询接口：O(1)哈希查找，返回nullptr表示未找到
    Atlas* find_atlas(const std::string& id) const;
    IMAGE* find_image(const std::string& id) const;

private:
    // 单例静态成员：类外定义，保证唯一性
    static ResourcesManager* manager;

    // 资源池：使用unordered_map做缓存，string做key，实现O(1)查找
    std::unordered_map<std::string, Atlas*> atlas_pool;
    std::unordered_map<std::string, IMAGE*> image_pool;

private:
    // 构造/析构：私有，禁止外部new，只能通过instance()获取
    ResourcesManager();
    ~ResourcesManager();

    // 图片翻转工具函数
    void flip_image(IMAGE* src_image, IMAGE* dst_image, int num_h = 1);
    void flip_image(const std::string& src_id, const std::string dst_id, int num_h = 1);
    void flip_atlas(const std::string& src_id, const std::string dst_id);
};

