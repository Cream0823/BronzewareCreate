#ifndef GRAPHICS_PRIMITIVES_H
#define GRAPHICS_PRIMITIVES_H

#include "graphics_base.h"
#include"BronzeWare.h"

using namespace std;

//通用绘制函数
inline void PutPixelSafe(HDC hdc, int x, int y, unsigned int color)
{
    // 1. 校验 DC 有效性
    if (hdc == nullptr) {
        return;
    }

    // 2. 校验坐标有效性（获取 DC 对应的绘制区域大小）
    RECT rc;
    if (!GetClipBox(hdc, &rc)) {  // 获取 DC 的裁剪区域（有效绘制范围）
        return;
    }
    // 检查 (x,y) 是否在裁剪区域内
    if (x < rc.left || x >= rc.right || y < rc.top || y >= rc.bottom) {
        return;
    }


    // 4. 绘制像素（使用 GDI 的 SetPixel 函数）
    SetPixel(hdc, x, y, color);
}

inline unsigned int GetPixelSafe(HDC hdc, int x, int y)
{
    // 1. 校验 DC 有效性
    if (hdc == nullptr) {
        return 0; // 无效DC返回默认值（可根据需求调整）
    }

    // 2. 校验坐标有效性（通过裁剪区域判断）
    RECT rc;
    if (!GetClipBox(hdc, &rc)) {  // 获取DC的有效绘制范围
        return 0;
    }
    // 检查坐标是否在裁剪区域内
    if (x < rc.left || x >= rc.right || y < rc.top || y >= rc.bottom) {
        return 0; // 坐标无效返回默认值
    }

    // 3. 获取像素颜色（GDI的COLORREF格式：0x00BBGGRR）
    COLORREF gdiColor = GetPixel(hdc, x, y);
    if (gdiColor == CLR_INVALID) { // 检查获取是否成功
        return 0; // 获取失败返回默认值
    }

    // 4. 转换颜色格式：COLORREF（0x00BBGGRR）→ unsigned int（0xRRGGBB）
    BYTE r = GetRValue(gdiColor); // 提取红色分量（0-255）
    BYTE g = GetGValue(gdiColor); // 提取绿色分量
    BYTE b = GetBValue(gdiColor); // 提取蓝色分量
    return (r << 16) | (g << 8) | b; // 组合为0xRRGGBB格式
}

// 直线类
class Line : public Primitive {
private:
    vector<int> start;
    vector<int> end;
    void FillPolygonScanline(HDC hdc, const vector<POINT>& poly, Color color) const;
    void FillLineSegment(HDC hdc, int x0, int y0, int x1, int y1, int segStart, int segEnd, int sx0, int sx1, float nx, float ny, float halfWidth, Color color) const;
    void DrawLineUnified(HDC hdc, int x0, int y0, int x1, int y1, int width, Color c, LineStyle style) const;
    float pointToLineDistance(int px, int py) const;


public:
    Line(const vector<int>& s, const vector<int>& e,
        Color c = Color(), int width = 1,
        LineStyle style = SOLID, Color fill = Color(255, 255, 255, 0));
    Line(const int& x1, const int& y1, const int& x2, const int& y2,
        Color c = Color(), int width = 1,
        LineStyle style = SOLID, Color fill = Color(255, 255, 255, 0));

    vector<int> getCentroid() const override;

    // 仿射变换
    void translate(int dx, int dy, const vector<int>& pivot) override;
    void rotate(float angle, const vector<int>& pivot) override;
    void scale(float sx, float sy, const vector<int>& pivot) override;

    // 获取控制点和端点
    vector<vector<int>> getControlPoints() const override;
    pair<vector<int>, vector<int>> getEndPoints() const;
    void SetEndpoints(const vector<int>& s, const vector<int>& e);

    virtual bool isSelected(int mouseX, int mouseY) const;
    virtual vector<int> getBoundingRect() const;

    shared_ptr<Primitive> clip(const ClippingWindow& window) const override;
    string getType() const override;
    void draw(HDC hdc) override;
    void update(int mouse_x, int mouse_y) override;

};

//椭圆类
class ellipse : public Primitive {
private:
    vector<int> center;
    int rx, ry;
    vector<int> start;
    vector<int> end;


    // 显示圆弧上八个对称点
    void CirclePoints(HDC hdc, int x, int y, unsigned int color, int cx, int cy) const;

    // 中点画圆算法
    void DrawCircleMidpoint(HDC hdc, int cx, int cy, int radius, unsigned int color) const;

    // 计算两点之间的距离
    float Distance(int x1, int y1, int x2, int y2) const;

    // 计算两点之间的角度（弧度）
    float AngleBetweenPoints(int cx, int cy, int x, int y) const;

    // 绘制圆弧段
    void DrawArcSegment(HDC hdc, int startX, int startY, int endX, int endY,
        int centerX, int centerY, Color color,
        bool counterClockwise = true) const;

    // 判定某点是否在椭圆内
    bool isPointInEllipse(int x, int y) const;

public:
    ellipse(const vector<int>& c, int rx, int ry,
        Color color = Color(), int width = 1,
        LineStyle style = SOLID, Color fill = Color(255, 255, 255, 0));
    ellipse(const vector<int>& c, int rx, int ry, const vector<int>& startPoint, const vector<int>& endPoint,
        Color color = Color(), int width = 1,
        LineStyle style = SOLID, Color fill = Color(255, 255, 255, 0));


    vector<int> getCentroid() const override;

    void translate(int dx, int dy, const vector<int>& pivot) override;
    void rotate(float angle, const vector<int>& pivot) override;
    void scale(float sx, float sy, const vector<int>& pivot) override;

    vector<vector<int>> getControlPoints() const override;
    pair<int, int> getRadii() const { return { rx, ry }; }
    vector<int> getCenter() const { return center; }

    virtual bool isSelected(int mouseX, int mouseY) const;
    virtual vector<int> getBoundingRect() const;

    // 绘制圆弧段的方法
    void drawArc(HDC hdc, int startX, int startY, int endX, int endY, bool counterClockwise = true) const;

    shared_ptr<Primitive> clip(const ClippingWindow& window) const override;
    string getType() const override;
    void draw(HDC hdc) override;
    void update(int mouse_x, int mouse_y) override;
};

// 多边形类
class polygon : public Primitive {
private:
    vector<vector<int>> vertices;

    // 扫描线多边形填充算法
    void FillPolygonScanline(HDC hdc, const vector<POINT>& poly, Color color) const;
    bool isPointInPolygon(int x, int y) const;

public:
    polygon(const vector<vector<int>>& vs,
        Color color = Color(), int width = 1,
        LineStyle style = SOLID, Color fill = Color(255, 255, 255, 0));

    vector<int> getCentroid() const override;

    void translate(int dx, int dy, const vector<int>& pivot) override;
    void rotate(float angle, const vector<int>& pivot) override;
    void scale(float sx, float sy, const vector<int>& pivot) override;

    vector<vector<int>> getControlPoints() const override;
    vector<vector<int>> getVertices() const { return vertices; }

    virtual bool isSelected(int mouseX, int mouseY) const;
    virtual vector<int> getBoundingRect() const;

    shared_ptr<Primitive> clip(const ClippingWindow& window) const override;
    string getType() const override;
    void draw(HDC hdc) override;
    void update(int mouse_x, int mouse_y) override;
};

// 曲线类（贝塞尔曲线）
class Curve : public Primitive {
private:
    vector<vector<int>> controlPoints;
    int numSegments;

    // de Casteljau算法
    POINT DeCasteljauPoint(const vector<POINT>& ctrl, float t) const;
    void DrawBezier(HDC hdc, const vector<POINT>& ctrl, Color color, LineStyle lineStyle) const;
    float pointToCurveDistance(int px, int py) const;

public:

    Curve(const vector<vector<int>>& points, int segments = 50,
        Color color = Color(), int width = 1,
        LineStyle style = SOLID, Color fill = Color(255, 255, 255, 0));

    vector<int> getCentroid() const override;

    void translate(int dx, int dy, const vector<int>& pivot) override;
    void rotate(float angle, const vector<int>& pivot) override;
    void scale(float sx, float sy, const vector<int>& pivot) override;

    vector<vector<int>> getControlPoints() const override;
    vector<vector<int>> getBezierControls() const { return controlPoints; }
    vector<POINT> getSamplePoints() const;

    virtual bool isSelected(int mouseX, int mouseY) const;
    virtual vector<int> getBoundingRect() const;

    shared_ptr<Primitive> clip(const ClippingWindow& window) const override;
    string getType() const override;
    void draw(HDC hdc) override;
    void update(int mouse_x, int mouse_y) override;
    void updateSelCP(int target, int x, int y);//by scl
};

// B样条类
class BSpline : public Primitive {
private:
    vector<vector<int>> controlPoints;
    int numSegments;
    int degree;
    vector<float> knots;

    vector<float> generateUniformKnots() const;
    float coxDeBoor(int i, int k, float t) const;
    vector<int> calculateBSplinePoint(float t) const;
    float pointToBSplineDistance(int px, int py) const;

public:
    BSpline(const vector<vector<int>>& points, int segments = 50, int deg = 3,
        Color color = Color(), int width = 1,
        LineStyle style = SOLID, Color fill = Color(255, 255, 255, 0));

    void translate(int dx, int dy, const vector<int>& pivot = createHomogeneousPoint(0, 0)) override;
    void rotate(float angle, const vector<int>& pivot) override;
    void scale(float sx, float sy, const vector<int>& pivot) override;

    vector<int> getCentroid() const override;
    vector<vector<int>> getControlPoints() const override;

    virtual bool isSelected(int mouseX, int mouseY) const;
    virtual vector<int> getBoundingRect() const;

    string getType() const override;
    vector<vector<int>> getSamplePoints() const;
    void draw(HDC hdc);
    shared_ptr<Primitive> clip(const ClippingWindow& window) const override;

    int getDegree() const { return degree; }
    vector<float> getKnots() const { return knots; }
    int getNumSegments() const { return numSegments; }

    void update(int mouse_x, int mouse_y) override;

    void updateSelCP(int target, int x, int y);//by scl

    std::unique_ptr<BSpline> clipToContour(const Bronzeware& bronzeware) const;

};

#endif // GRAPHICS_PRIMITIVES_H