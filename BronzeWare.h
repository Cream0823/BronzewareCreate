#pragma once
#include "graphics_base.h"
#include "graphics_primitives.h"  // 确保包含所有图形基类和对象
#pragma comment(lib, "Msimg32.lib")

// 前向声明，如果需要
class Curve;
class BSpline;
class Line;

// BronzeWare类
class Bronzeware : public Primitive {
private:
    std::vector<std::unique_ptr<Curve>> contours; // 青铜器轮廓曲线
    std::vector<std::unique_ptr<BSpline>> patterns; // 雕刻图案B样条
    std::unique_ptr<Line> topLine; // 顶部直线
    std::unique_ptr<Line> bottomLine; // 底部直线

    // HBITMAP 缓存相关成员
    HDC m_hMemDC;           // 内存 DC，用于在后台绘制
    HBITMAP m_hCacheBitmap; // 缓存位图
    HBITMAP m_hOldBitmap;   //用于恢复内存DC的旧位图
    int m_cacheX, m_cacheY; // 缓存位图在世界坐标中的左上角位置
    int m_cacheW, m_cacheH; // 缓存位图的宽和高
    const COLORREF TRANSPARENT_COLOR = RGB(255, 0, 255); // 定义透明色（洋红色）

    // 更新缓存位图内容
    void UpdatePatternBitmap();
    // 清理GDI资源
    void CleanupCache();

    void ReplaceCacheColor(Color oldColor, Color newColor);

public:
    Bronzeware(const std::vector<std::vector<int>>& leftContourPoints,
        const std::vector<std::vector<int>>& rightContourPoints,
        Color color = Color(), int width = 1,
        LineStyle style = SOLID, Color fill = Color(255, 255, 255, 0));

    Bronzeware(const Bronzeware& bronzeware);

    ~Bronzeware() override;

    // 添加图案
    void addPattern(const std::vector<std::vector<int>>& patternPoints);

    vector<int> getCentroid() const override;

    void translate(int dx, int dy, const vector<int>& pivot = createHomogeneousPoint(0, 0)) override;
    void rotate(float angle, const vector<int>& pivot) override;
    void scale(float sx, float sy, const vector<int>& pivot) override;

    vector<vector<int>> getControlPoints() const override;

    virtual bool isSelected(int mouseX, int mouseY) const;
    virtual vector<int> getBoundingRect() const;

    shared_ptr<Primitive> clip(const ClippingWindow& window) const override;
    string getType() const override;
    void draw(HDC hdc) override;
    void update(int mouse_x, int mouse_y) override;

    // 设置青铜器顶部和底部直线
    void setTopLine(const std::vector<int>& start, const std::vector<int>& end);
    void setBottomLine(const std::vector<int>& start, const std::vector<int>& end);

    // 更新选中的控制点
    void updateSelCP(int target, int x, int y);

    // 获取所有控制点的方法，供外部使用
    vector<vector<int>> getAllControlPoints() const;

    void updateLineEndpointsFromContours();

    // 判断点是否在轮廓内部，供外部使用：
    bool isPointInsideContour(int x, int y) const;
    bool isPointInContourPolygon(int x, int y) const;

    // 获取轮廓多边形（顺时针 + 逆时针组合）
    vector<POINT> getContourPolygon() const;

    // 更改颜色
    void ChangeColor(Color newColor);
    void SetFillColor(Color newFill);

};