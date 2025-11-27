#pragma once
#include "dialogs.h"
#include "graphics_base.h"
#include "graphics_primitives.h"
#include <memory>
#include <vector>
#include <windows.h>
#include <atlimage.h> // 用于加载PNG

// 图元管理器：负责图元管理、分层和光栅化
class PrimitiveManager {
private:
    // 存储正式图
    std::vector<std::unique_ptr<Primitive>> primitives;
    // 存储临时图元（绘制中的中间状态）
    std::vector<std::unique_ptr<Primitive>> tempPrimitives;
    // 临时引用列表（只存指针，不管理内存，用于显示已存在的对象）
    std::vector<Primitive*> tempReferences;
    //裁剪窗口
    ClippingWindow clipWindow;

    // 缓冲区相关
    HBITMAP backBuffer;
    HBITMAP backgroundBuffer;
    SIZE bufferSize;
    HDC bufferDC;

    // 背景滚动相关
    CImage m_bgImage;          // 背景图片对象
    int m_bgScrollX = 0;       // 当前X轴滚动偏移量
    const int m_bgSpeed = 1;   // 滚动速度
    bool m_hasBgImage = false; // 是否加载了图片

public:
    // 初始化缓存区
    void InitBuffer(HWND hwnd);
    void Cleanup();

    // 添加正式图元
    void AddPrimitive(std::unique_ptr<Primitive> prim);

    // 添加临时引用图元
    void AddTempReference(Primitive* p);

    // 获取缓冲区大小
    int GetBufferWidth();
    int GetBufferHeight();

    // 清空正式图元
    void ClearPrimitives();

    // 添加临时图元
    void AddTempPrimitive(std::unique_ptr<Primitive> tempPrim);

    // 清空临时图元
    void ClearTempPrimitives();

    // 提交临时图元
    void CommitTempPrimitives();

    // 获取临时图元
    const std::vector<std::unique_ptr<Primitive>>& GetTempPrimitives() const;

    // 更新临时图元
    void UpdateTempPrimitives(int mouse_x, int mouse_y);

    // 光栅化所有图元
    void Rasterize();

    // 种子填充背景
    void SeedFill(int x, int y, Color fillColor);

    // 根据点集重新构建裁剪窗口
    void RebuildClipWindow(const std::vector<std::vector<int>>& vertices);

    // 清空背景
    void ClearBackground();

    // 旋转最后一个图元
    void RotateLastPrimitive(float angle);
    // 缩放最后一个图元
    void ScaleLastPrimitive(float sx, float sy);
    // 平移最后一个图元
    void TranslateLastPrimitive(float dx, float dy);

    // 将缓冲区内容绘制到指定 HDC
    void BlitTo(HDC hdc, const RECT& destRect);

    // 拼接功能
    void SplicePrimitives(const std::vector<int>& list, int edge1, int edge2, float point1, float point2);

    // 清除图元以及填充背景
    void Clear();

    /**
     * @author scl
     */
     // 获取点击的最上层图元的索引
    int GetHittedPrim(int mouse_x, int mouse_y);

    // 获取点击的最上层图元的索引
    int GetHittedTempPrim(int mouse_x, int mouse_y);

    /**
     * @brief 获取list中索引对应的正式图元的外边框
     *
     * @param list
     * @return std::vector<int> MINX, MINY, MAXX, MAXY
     */
    std::vector<int> GetBoundingRect(std::vector<int> list);

    // 根据外框直接操作结果转换为操作选项
    void transSelectedDirect(int option, const std::vector<int>& list,
        const std::vector<int>& startP,
        const std::vector<int>& endP,
        const Focus& focus);

    void translateSelected(const std::vector<int>& list, int dx, int dy);

    void rotateSelected(const std::vector<int>& list, float angle,
        const std::vector<int>& pivot);
    void rotateSelected(const int& target, float angle);

    void scaleSelected(const std::vector<int>& list, float sx, float sy,
        const std::vector<int>& pivot);
    void scaleSelected(const int& target, float sx, float sy);

    // 删除指定索引的图元
    void DeleteSelected(const int& target);
    // 支持批量删除
    void DeleteSelected(std::vector<int> list);



    string getType(const int& target) const;

    std::vector<std::vector<int>> getControlPoints(const int& target) const;

    template<class T>
    void updateSelCP(const int& prim, const int& target, int x, int y) {
        dynamic_cast<T*>(primitives[prim].get())->updateSelCP(target, x, y);
    }

    void LoadBackgroundImage(const std::wstring& filepath); // 加载图片
    void UpdateBackgroundScroll(); // 更新滚动位置
    void DrawScrollingBackground(HDC hdc, int width, int height); // 绘制滚动背景
};