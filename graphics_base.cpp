#include "graphics_base.h"

using namespace std;

// 全局图形变量定义
HBITMAP hBitmap = NULL;
HDC memDC = NULL;
unsigned int* pixels = nullptr;

// 齐次坐标点函数实现
vector<int> createHomogeneousPoint(int x, int y, int z) {
    return { x, y, z };
}

vector<int> createHomogeneousPoint(const vector<int>& point) {
    int x = point[0];
    int y = point[1];
    int z = (point.size() >= 3) ? point[2] : 1;
    return { x, y, z };
}
// 点变换函数实现
vector<int> transformPoint(const vector<int>& point, const Matrix3x3& mat) {
    vector<int> p = point;
    p.resize(3, 1);

    float x = static_cast<float>(p[0]) * mat.data[0][0] +
        static_cast<float>(p[1]) * mat.data[0][1] +
        static_cast<float>(p[2]) * mat.data[0][2];
    float y = static_cast<float>(p[0]) * mat.data[1][0] +
        static_cast<float>(p[1]) * mat.data[1][1] +
        static_cast<float>(p[2]) * mat.data[1][2];
    return createHomogeneousPoint(static_cast<int>(round(x)), static_cast<int>(round(y)));
}

void GetBitmapSizeFromDC(HDC hdc, int& width, int& height)
{
    if (hdc == nullptr) {
        width = 0;
        height = 0;
        return;
    }

    // 获取 DC 的裁剪区域（内存位图的尺寸通常等于裁剪区域）
    RECT rc;
    if (GetClipBox(hdc, &rc) != SIMPLEREGION) {
        width = 0;
        height = 0;
        return;
    }

    // 计算宽度和高度
    width = rc.right - rc.left;
    height = rc.bottom - rc.top;
}

// ClippingWindow类实现
ClippingWindow::ClippingWindow(const vector<vector<int>>& vs) {
    for (const auto& v : vs) {
        vertices.push_back(createHomogeneousPoint(v));
    }
}

// 首先改进基础几何函数
vector<int> ClippingWindow::computeIntersection(const vector<int>& p1, const vector<int>& p2,
    const vector<int>& edgeP1, const vector<int>& edgeP2) const {
    int x1 = p1[0], y1 = p1[1];
    int x2 = p2[0], y2 = p2[1];
    int x3 = edgeP1[0], y3 = edgeP1[1];
    int x4 = edgeP2[0], y4 = edgeP2[1];

    // 计算分母
    double denom = (double)(x1 - x2) * (y3 - y4) - (double)(y1 - y2) * (x3 - x4);

    // 如果分母接近0，线段平行
    if (fabs(denom) < 1e-12) {
        // 对于平行线段，检查端点是否在另一条线段上
        auto isOnSegment = [](int x, int y, int x1, int y1, int x2, int y2) -> bool {
            // 检查点是否在线段的边界框内
            if (x < min(x1, x2) || x > max(x1, x2) || y < min(y1, y2) || y > max(y1, y2)) {
                return false;
            }

            // 检查三点共线
            double area = (double)(x2 - x1) * (y - y1) - (double)(y2 - y1) * (x - x1);
            return fabs(area) < 1e-6;
            };

        if (isOnSegment(x1, y1, x3, y3, x4, y4)) return { x1, y1 };
        if (isOnSegment(x2, y2, x3, y3, x4, y4)) return { x2, y2 };
        return {};
    }

    // 计算交点参数
    double t = ((double)(x1 - x3) * (y3 - y4) - (double)(y1 - y3) * (x3 - x4)) / denom;
    double u = -((double)(x1 - x2) * (y1 - y3) - (double)(y1 - y2) * (x1 - x3)) / denom;

    // 检查交点是否在线段上
    if (t >= 0.0 && t <= 1.0 && u >= 0.0 && u <= 1.0) {
        int x = (int)round(x1 + t * (x2 - x1));
        int y = (int)round(y1 + t * (y2 - y1));
        return { x, y };
    }

    return {};
}

// 完全重写的点内判断函数
bool ClippingWindow::isPointInside(int x, int y) const {
    if (vertices.size() < 3) return false;

    bool inside = false;
    int n = vertices.size();

    for (int i = 0, j = n - 1; i < n; j = i++) {
        int xi = vertices[i][0], yi = vertices[i][1];
        int xj = vertices[j][0], yj = vertices[j][1];

        // 检查点是否在多边形边界上
        if ((xi == x && yi == y) || (xj == x && yj == y)) {
            return true;
        }

        // 检查点是否在边的延长线上
        if ((yi < y && yj >= y) || (yj < y && yi >= y)) {
            // 计算交点x坐标
            double intersectX = (double)(xj - xi) * (y - yi) / (double)(yj - yi) + xi;

            if (x <= intersectX) {
                inside = !inside;
            }
        }
    }

    return inside;
}

// 简化的裁剪算法 - 使用Cohen-Sutherland算法思想
shared_ptr<vector<vector<int>>> ClippingWindow::clipLine(const vector<int>& p1, const vector<int>& p2) const {
    if (vertices.size() < 3) return nullptr;

    int x1 = p1[0], y1 = p1[1];
    int x2 = p2[0], y2 = p2[1];

    vector<vector<int>> result;

    // 检查两个端点是否都在多边形内部
    bool p1Inside = isPointInside(x1, y1);
    bool p2Inside = isPointInside(x2, y2);

    if (p1Inside && p2Inside) {
        // 完全在多边形内部
        result.push_back(p1);
        result.push_back(p2);
        return make_shared<vector<vector<int>>>(result);
    }

    if (!p1Inside && !p2Inside) {
        // 完全在多边形外部，但可能穿过多边形
        // 需要检查与各边的交点
        vector<vector<int>> intersections;

        for (size_t i = 0; i < vertices.size(); i++) {
            const auto& edgeP1 = vertices[i];
            const auto& edgeP2 = vertices[(i + 1) % vertices.size()];

            auto intersect = computeIntersection(p1, p2, edgeP1, edgeP2);
            if (!intersect.empty()) {
                intersections.push_back(intersect);
            }
        }

        // 如果有两个交点，则线段穿过多边形
        if (intersections.size() >= 2) {
            // 按距离p1排序交点
            sort(intersections.begin(), intersections.end(),
                [&](const vector<int>& a, const vector<int>& b) {
                    double distA = pow(a[0] - x1, 2) + pow(a[1] - y1, 2);
                    double distB = pow(b[0] - x1, 2) + pow(b[1] - y1, 2);
                    return distA < distB;
                });

            result.push_back(intersections[0]);
            result.push_back(intersections[1]);
            return make_shared<vector<vector<int>>>(result);
        }

        return nullptr;
    }

    // 一个端点在内部，一个在外部
    vector<int> insidePt = p1Inside ? p1 : p2;
    vector<int> outsidePt = p1Inside ? p2 : p1;

    // 找到与多边形的交点
    vector<vector<int>> intersections;
    for (size_t i = 0; i < vertices.size(); i++) {
        const auto& edgeP1 = vertices[i];
        const auto& edgeP2 = vertices[(i + 1) % vertices.size()];

        auto intersect = computeIntersection(insidePt, outsidePt, edgeP1, edgeP2);
        if (!intersect.empty()) {
            intersections.push_back(intersect);
        }
    }

    if (!intersections.empty()) {
        // 选择离内部点最近的那个交点
        sort(intersections.begin(), intersections.end(),
            [&](const vector<int>& a, const vector<int>& b) {
                double distA = pow(a[0] - insidePt[0], 2) + pow(a[1] - insidePt[1], 2);
                double distB = pow(b[0] - insidePt[0], 2) + pow(b[1] - insidePt[1], 2);
                return distA < distB;
            });

        result.push_back(insidePt);
        result.push_back(intersections[0]);
        return make_shared<vector<vector<int>>>(result);
    }

    return nullptr;
}

vector<int> ClippingWindow::getBounds() const {
    if (vertices.empty()) return createHomogeneousPoint(0, 0, 0);

    int xmin = vertices[0][0], xmax = vertices[0][0];
    int ymin = vertices[0][1], ymax = vertices[0][1];

    for (const auto& v : vertices) {
        xmin = min(xmin, v[0]);
        xmax = max(xmax, v[0]);
        ymin = min(ymin, v[1]);
        ymax = max(ymax, v[1]);
    }

    return { xmin, ymin, xmax, ymax };
}

void ClippingWindow::setVertices(const vector<vector<int>>& newVertices)
{
    vertices.clear();
    vertices = newVertices;
    if (isPolygonClockwise(vertices))
    {
        reverse(vertices.begin(), vertices.end());
    }
}


// Primitive基类
Primitive::Primitive(Color c, int width, LineStyle style, Color fill)
{
    color = c;
    lineWidth = width;
    lineStyle = style;
    fillColor = fill;
}