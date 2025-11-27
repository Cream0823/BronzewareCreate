#ifndef GRAPHICS_BASE_H
#define GRAPHICS_BASE_H

#include <windows.h>
#include <vector>
#include <cmath>
#include <algorithm>
#include <iostream>
#include <memory>
#include <string>
#include <stack>
#include <queue>
#include "geometry.h"

#define M_PI 3.14159265358979323846 
using namespace std;

// 选中判断距离阈值（5像素）
const float SELECT_DISTANCE = 5.0f;

// 线型枚举
enum LineStyle {
    SOLID,      // 实线
    DASHED,     // 虚线
    DOTTED,     // 点线
    DASH_DOT    // 点划线
};

// 颜色结构
struct Color {
    unsigned char r, g, b, a;
    Color(unsigned char r = 0, unsigned char g = 0, unsigned char b = 0, unsigned char a = 255)
        : r(r), g(g), b(b), a(a) {
    }

    COLORREF toUint32() const {
        return RGB(r,g,b);
    }
};

// 齐次坐标点创建辅助函数
vector<int> createHomogeneousPoint(int x, int y, int z = 1);
vector<int> createHomogeneousPoint(const vector<int>& point);

// 3x3齐次变换矩阵
class Matrix3x3 {
public:
    vector<vector<float>> data;

    Matrix3x3() : data(3, vector<float>(3, 0.0f)) {
        data[0][0] = 1.0f;
        data[1][1] = 1.0f;
        data[2][2] = 1.0f;
    }

    static Matrix3x3 translate(int dx, int dy) {
        Matrix3x3 mat;
        mat.data[0][2] = static_cast<float>(dx);
        mat.data[1][2] = static_cast<float>(dy);
        return mat;
    }

    static Matrix3x3 rotate(float angle, const vector<int>& pivot) {
        float rad = angle * M_PI / 180.0f;
        float cosA = cos(rad);
        float sinA = sin(rad);
        int px = pivot[0], py = pivot[1];

        Matrix3x3 mat;
        mat.data[0][0] = cosA;
        mat.data[0][1] = -sinA;
        mat.data[0][2] = static_cast<float>(px) * (1 - cosA) + static_cast<float>(py) * sinA;

        mat.data[1][0] = sinA;
        mat.data[1][1] = cosA;
        mat.data[1][2] = static_cast<float>(py) * (1 - cosA) - static_cast<float>(px) * sinA;

        return mat;
    }

    static Matrix3x3 scale(float sx, float sy, const vector<int>& pivot) {
        int px = pivot[0], py = pivot[1];
        Matrix3x3 mat;

        mat.data[0][0] = sx;
        mat.data[0][2] = static_cast<float>(px) * (1 - sx);

        mat.data[1][1] = sy;
        mat.data[1][2] = static_cast<float>(py) * (1 - sy);
        return mat;
    }

    Matrix3x3 operator*(const Matrix3x3& other) const {
        Matrix3x3 res;
        for (int i = 0; i < 3; ++i) {
            for (int j = 0; j < 3; ++j) {
                res.data[i][j] = 0.0f;
                for (int k = 0; k < 3; ++k) {
                    res.data[i][j] += this->data[i][k] * other.data[k][j];
                }
            }
        }
        return res;
    }
};

// 齐次坐标点变换
vector<int> transformPoint(const vector<int>& point, const Matrix3x3& mat);

// 基础图形函数声明
inline void PutPixelSafe(HDC hdc, int x, int y, unsigned int color);
inline unsigned int GetPixelSafe(HDC hdc, int x, int y);

void GetBitmapSizeFromDC(HDC hdc, int& width, int& height);

// 裁剪窗口类
class ClippingWindow {
private:
    vector<vector<int>> vertices;

public:
    ClippingWindow() {};

    ClippingWindow(const vector<vector<int>>& vs);

    bool isPointInside(int x, int y) const;

    vector<int> computeIntersection(const vector<int>& p1, const vector<int>& p2,
        const vector<int>& edgeP1, const vector<int>& edgeP2) const;

    shared_ptr<vector<vector<int>>> clipLine(const vector<int>& p1, const vector<int>& p2) const;

    vector<int> getBounds() const;

    vector<vector<int>> getVertices() const { return vertices; }

    void setVertices(const vector<vector<int>> &newVertices);
};

// 图元基类
class Primitive {
protected:
    Color color;
    int lineWidth;
    LineStyle lineStyle;
    Color fillColor;

public:
    Primitive(Color c = Color(), int width = 1, LineStyle style = SOLID, Color fill = Color(255, 255, 255, 0));
    virtual ~Primitive() = default;

    // 属性访问函数
    Color getColor() const { return color; }
    void setColor(Color c) { color = c; }

    int getLineWidth() const { return lineWidth; }
    void setLineWidth(int width) { lineWidth = width; }

    LineStyle getLineStyle() const { return lineStyle; }
    void setLineStyle(LineStyle style) { lineStyle = style; }

    Color getFillColor() const { return fillColor; }
    void setFillColor(Color fill) { fillColor = fill; }

    virtual void translate(int dx, int dy, const vector<int>& pivot = createHomogeneousPoint(0, 0)) = 0;
    virtual void rotate(float angle, const vector<int>& pivot) = 0;
    virtual void scale(float sx, float sy, const vector<int>& pivot) = 0;
    virtual vector<int> getCentroid() const = 0;
    virtual vector<vector<int>> getControlPoints() const = 0;
    virtual shared_ptr<Primitive> clip(const ClippingWindow& window) const = 0;
    virtual string getType() const = 0;
    virtual void draw(HDC hdc) = 0;
    virtual void update(int mouse_x, int mouse_y) = 0;

    virtual bool isSelected(int mouseX, int mouseY) const = 0;
    virtual vector<int> getBoundingRect() const = 0;
};

// 种子填充工具类
class SeedFiller {
public:
    static void searchNewLineSeed(std::stack<std::vector<int>>& stack, int x_left, int x_right, int y, COLORREF targetColor, HDC readDC) {
        // 标记当前是否处于一个目标颜色连续段内
        bool in_segment = false;

        // 遍历 x 坐标，从当前填充线段的左边界 x_left 开始，到右边界 x_right 结束。
        for (int x = x_left; x <= x_right; ++x) {
            // 1. 获取 (x, y) 处的像素颜色。
            COLORREF current_color = GetPixel(readDC, x, y);

            // 2. 判断是否属于目标区域 (即颜色是否为 targetColor)
            if (current_color == targetColor) {
                // 如果颜色是目标颜色，说明可能找到了新的种子点。
                if (!in_segment) {
                    // 如果当前不在一个目标颜色连续段内，那么 (x, y) 就是一个新的连续段的起点（种子点）。
                    // 将 (x, y) 压入栈中。
                    stack.push({ x, y });
                    in_segment = true; // 进入连续段
                }
                // 如果已经在连续段内 (in_segment == true)，则继续向右遍历。
            }
            else {
                // 如果颜色不是目标颜色，说明当前连续段结束了（或者本来就不是目标颜色）。
                in_segment = false; // 退出连续段
            }
        }
    }
    // 扫描线填充算法实现
    static void fill(HDC readDC, HDC writeDC, int sx, int sy, COLORREF newColor) {
        // 1. 获取目标颜色（待填充区域的当前颜色）并设置画笔
        COLORREF targetColor = GetPixel(readDC, sx, sy);

        // 如果起始点颜色就是新颜色，或起始点已经是边界（颜色不同于目标颜色），则无需填充。
        // 注意：由于是连通区域填充，我们只检查是否和目标颜色相同
        if (targetColor == newColor) {
            return;
        }

        // 2. 初始化队列，并将起始点入队
        std::stack<vector<int>> stack;
        stack.push({ sx, sy });

        // 3. 主循环
        while (!stack.empty()) {
            vector<int> p = stack.top();
            stack.pop();

            int x = p[0];
            int y = p[1];
            RECT rc;
            if (!GetClipBox(readDC, &rc)) {  // 获取DC的有效绘制范围
                return;
            }

            // 确保当前点未被填充，且颜色仍为目标颜色。
            COLORREF curColor = GetPixel(readDC, x, y);
            if (curColor != targetColor) {
                continue;
            }

            // 找到当前线段的左右边界 (x_left 和 x_right)

            // 向左扩展
            int x_left = x;
            while (GetPixel(readDC, x_left - 1, y) == targetColor && x_left >= rc.left) {
                x_left--;
            }

            // 向右扩展
            int x_right = x;
            while (GetPixel(readDC, x_right + 1, y) == targetColor && x_right <= rc.right) {
                x_right++;
            }

            // 3.2 填充线段
            // 从 x_left 到 x_right 填充当前扫描线 y 上的所有像素

            for (int i = x_left; i <= x_right; i++) {
                // 使用 writeDC 设置像素
                SetPixel(writeDC, i, y, newColor);
                SetPixel(readDC, i, y, newColor);
                // 注意：如果 readDC 和 writeDC 是同一个 HDC，
                // 那么此处 SetPixel 会立即改变 readDC 的颜色，影响后续 GetPixelSafe 的结果。
            }

            // 寻找新的种子点（检查上一行和下一行）
            if (y + 1 <= rc.bottom) {
                searchNewLineSeed(stack, x_left, x_right, y + 1, targetColor, readDC);
			}
            if (y - 1 >= rc.top) {
                searchNewLineSeed(stack, x_left, x_right, y - 1, targetColor, readDC);
            }
            
        }
    }
};


#endif // GRAPHICS_BASE_H