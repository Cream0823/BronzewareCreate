#include "graphics_primitives.h"
#include <vector>
#include<algorithm>
using namespace std;

///////////////////////////////////////////////////////////////////////////////
// Line类实现
Line::Line(const vector<int>& s, const vector<int>& e, Color c, int width,
    LineStyle style, Color fill)
    : Primitive(c, width, style, fill) {
    start = createHomogeneousPoint(s);
    end = createHomogeneousPoint(e);
}

Line::Line(const int& x1, const int& y1, const int& x2, const int& y2, Color c,
    int width, LineStyle style, Color fill) {
    start = createHomogeneousPoint(x1, y1);
    end = createHomogeneousPoint(x2, y2);
}

vector<int> Line::getCentroid() const {
    int cx = (start[0] + end[0]) / 2;
    int cy = (start[1] + end[1]) / 2;
    return createHomogeneousPoint(cx, cy);
}

void Line::translate(int dx, int dy, const vector<int>& pivot) {
    Matrix3x3 mat = Matrix3x3::translate(dx, dy);
    start = transformPoint(start, mat);
    end = transformPoint(end, mat);
}

void Line::rotate(float angle, const vector<int>& pivot) {
    Matrix3x3 mat = Matrix3x3::rotate(angle, pivot);
    start = transformPoint(start, mat);
    end = transformPoint(end, mat);
}

void Line::scale(float sx, float sy, const vector<int>& pivot) {
    Matrix3x3 mat = Matrix3x3::scale(sx, sy, pivot);
    start = transformPoint(start, mat);
    end = transformPoint(end, mat);
}

vector<vector<int>> Line::getControlPoints() const { return { start, end }; }

pair<vector<int>, vector<int>> Line::getEndPoints() const {
    return { start, end };
}

void Line::SetEndpoints(const vector<int>& s, const vector<int>& e) {
    start = createHomogeneousPoint(s);
    end = createHomogeneousPoint(e);
}

// 直线选中
float Line::pointToLineDistance(int px, int py) const {
    int x1 = start[0], y1 = start[1];
    int x2 = end[0], y2 = end[1];

    if (x1 == x2 && y1 == y2) {
        return sqrtf(powf(px - x1, 2) + powf(py - y1, 2));
    }

    float A = y2 - y1;
    float B = x1 - x2;
    float C = x2 * y1 - x1 * y2;
    return fabsf(A * px + B * py + C) / sqrtf(A * A + B * B);
}

bool Line::isSelected(int mouseX, int mouseY) const {
    return pointToLineDistance(mouseX, mouseY) <= SELECT_DISTANCE;
}

vector<int> Line::getBoundingRect() const {
    int xmin = min(start[0], end[0]);
    int ymin = min(start[1], end[1]);
    int xmax = max(start[0], end[0]);
    int ymax = max(start[1], end[1]);
    return { xmin, ymin, xmax, ymax };
}

// 直线裁剪
shared_ptr<Primitive> Line::clip(const ClippingWindow& window) const {
    auto clippedPoints = window.clipLine(start, end);
    if (clippedPoints && clippedPoints->size() >= 2) {
        return make_shared<Line>((*clippedPoints)[0], (*clippedPoints)[1], color,
            lineWidth, lineStyle, fillColor);
    }
    return nullptr;
}

string Line::getType() const { return "Line"; }

// ---------- 辅助：线型 pattern ----------
struct LinePatternDesc {
    uint64_t pattern;
    int patternLength;
};

// 预定义比例常数
static const int DASH_LENGTH_RATIO = 4; // 虚线长度比例
static const int DOT_LENGTH_RATIO = 1;  // 点长度比例
static const int GAP_LENGTH_RATIO = 2;  // 间隔长度比例

static LinePatternDesc GetLinePatternDesc(LineStyle style, int lineWidth = 1) {
    int baseUnit = max(1, lineWidth);

    switch (style) {
    case SOLID:
        return { 0xFFFFFFFFu, 32 };

    case DASHED: {
        int dash = DASH_LENGTH_RATIO * baseUnit;
        int gap = GAP_LENGTH_RATIO * baseUnit;
        uint64_t pattern = (1ull << dash) - 1; // dash部分全1
        pattern = pattern << gap;              // gap部分全0
        return { pattern, dash + gap };
    }

    case DOTTED: {
        int dot = DOT_LENGTH_RATIO * baseUnit;
        int gap = GAP_LENGTH_RATIO * baseUnit;
        uint64_t pattern = (1ull << dot) - 1; // dot部分全1
        pattern = pattern << gap;             // gap部分全0
        return { pattern, dot + gap };
    }

    case DASH_DOT: {
        int dash = DASH_LENGTH_RATIO * baseUnit;
        int dot = DOT_LENGTH_RATIO * baseUnit;
        int gap = GAP_LENGTH_RATIO * baseUnit;

        uint64_t pattern = (1ull << dash) - 1; // dash
        pattern = pattern << gap;              // gap1
        pattern = pattern << dot;              // 为dot留位置
        pattern |= (1ull << dot) - 1;          // dot
        pattern = pattern << gap;              // gap2

        return { pattern, dash + dot + 2 * gap };
    }

    default:
        return { 0xFFFFFFFFu, 32 };
    }
}
static inline bool PatternShouldDraw(int stepCount, LineStyle style,
    int lineWidth = 1) {
    LinePatternDesc p = GetLinePatternDesc(style, lineWidth);
    int idx = stepCount % p.patternLength;

    // 从高位到低位检查模式位
    return ((p.pattern >> (p.patternLength - 1 - idx)) & 1u) != 0u;
}

// Bresenham直线算法
static void DrawLineBresenham(HDC hdc, int x0, int y0, int x1, int y1,
    Color color, LineStyle lineStyle) {
    // 处理特殊情况
    if (x0 == x1 && y0 == y1) {
        PutPixelSafe(hdc, x0, y0, color.toUint32());
        return;
    }

    bool steep = abs(y1 - y0) > abs(x1 - x0);
    if (steep) {
        swap(x0, y0);
        swap(x1, y1);
    }

    if (x0 > x1) {
        swap(x0, x1);
        swap(y0, y1);
    }

    int dx = x1 - x0;
    int dy = abs(y1 - y0);
    int error = -dx;
    int y = y0;
    int ystep = (y0 < y1) ? 1 : -1;
    int stepCount = 0;

    for (int x = x0; x <= x1; x++) {
        if (PatternShouldDraw(stepCount, lineStyle)) {
            if (steep) {
                PutPixelSafe(hdc, y, x, color.toUint32());
            }
            else {
                PutPixelSafe(hdc, x, y, color.toUint32());
            }
        }

        stepCount++;
        error += 2 * dy;
        if (error >= 0) {
            y += ystep;
            error -= 2 * dx;
        }
    }
}

// ---------- 绘制粗线：矩形填充法（核心统一函数） ----------
// 辅助函数
// 矩形填充
// 扫描线多边形填充
void Line::FillPolygonScanline(HDC hdc, const vector<POINT>& poly,
    Color color) const {
    if (poly.size() < 3)
        return;
    int width, height;
    GetBitmapSizeFromDC(hdc, width, height);
    int ymin = height - 1, ymax = 0;
    for (auto& p : poly) {
        ymin = min(ymin, (int)p.y);
        ymax = max(ymax, (int)p.y);
    }
    ymin = max(ymin, 0);
    ymax = min(ymax, height - 1);

    int n = (int)poly.size();
    for (int y = ymin; y <= ymax; y++) {
        vector<int> interx;
        for (int i = 0; i < n; i++) {
            POINT a = poly[i];
            POINT b = poly[(i + 1) % n];
            if (a.y == b.y)
                continue;

            int yminE = min(a.y, b.y);
            int ymaxE = max(a.y, b.y);
            if (y < yminE || y >= ymaxE)
                continue;

            float x =
                a.x + (float)(b.x - a.x) * (float)(y - a.y) / (float)(b.y - a.y);
            interx.push_back((int)floorf(x + 0.5f));
        }

        sort(interx.begin(), interx.end());

        for (size_t k = 0; k + 1 < interx.size(); k += 2) {
            int x0 = interx[k], x1 = interx[k + 1];
            if (x0 > x1)
                swap(x0, x1);
            x0 = max(x0, 0);
            x1 = min(x1, width - 1);

            MoveToEx(hdc, x0, y, nullptr); // 移动到线段起点
            LineTo(hdc, x1, y);            // 绘制到线段终点（水平直线）
        }
    }
}

// 内联函数：计算线段矩形的四个角点
inline vector<POINT> CalculateLineRect(float px0, float py0, float px1,
    float py1, float nx, float ny,
    float halfWidth) {
    POINT corners[4];
    corners[0] = { max(0, int(round(px0 + nx * halfWidth))),
                  max(0, int(round(py0 + ny * halfWidth))) };
    corners[1] = {
        max(0, int(round(px0 - nx * halfWidth))),
        max(0, int(round(py0 - ny * halfWidth)))
        /*int(round(px0 - nx * halfWidth)),
        int(round(py0 - ny * halfWidth))*/
    };
    corners[2] = {
        max(0, int(round(px1 - nx * halfWidth))),
        max(0, int(round(py1 - ny * halfWidth)))
        /*int(round(px1 - nx * halfWidth)),
        int(round(py1 - ny * halfWidth))*/
    };
    corners[3] = {
        max(0, int(round(px1 + nx * halfWidth))),
        max(0, int(round(py1 + ny * halfWidth)))
        /*int(round(px1 + nx * halfWidth)),
        int(round(py1 + ny * halfWidth))*/
    };

    return vector<POINT>(corners, corners + 4);
}
// 辅助函数：填充直线的一段
void Line::FillLineSegment(HDC hdc, int x0, int y0, int x1, int y1,
    int segStart, int segEnd, int sx0, int sx1, float nx,
    float ny, float halfWidth, Color color) const {
    if (sx1 == sx0)
        return; // 避免除零

    // 计算段的参数范围
    float t0 = (float)(segStart - sx0) / (float)(sx1 - sx0);
    float t1 = (float)(segEnd - sx0) / (float)(sx1 - sx0);

    // 计算段在原始直线上的端点
    float px0 = x0 + (x1 - x0) * t0;
    float py0 = y0 + (y1 - y0) * t0;
    float px1 = x0 + (x1 - x0) * t1;
    float py1 = y0 + (y1 - y0) * t1;

    // 使用内联函数计算矩形角点
    auto segmentPoly = CalculateLineRect(px0, py0, px1, py1, nx, ny, halfWidth);
    FillPolygonScanline(hdc, segmentPoly, color);
}

// 统一直线
void Line::DrawLineUnified(HDC hdc, int x0, int y0, int x1, int y1, int width,
    Color c, LineStyle style) const {
    // 单点
    if (x0 == x1 && y0 == y1) {
        int half = width / 2;
        for (int dy = -half; dy <= half; ++dy)
            for (int dx = -half; dx <= half; ++dx)
                PutPixelSafe(hdc, x0 + dx, y0 + dy, color.toUint32());
        return;
    }
    // 细线
    if (width <= 1) {
        DrawLineBresenham(hdc, x0, y0, x1, y1, color, style);
        return;
    }

    // 计算直线方向向量
    float dx = float(x1 - x0), dy = float(y1 - y0);
    float len = sqrtf(dx * dx + dy * dy);

    // 极短线
    if (len < 1e-6f) {
        int half = width / 2;
        for (int yy = y0 - half; yy <= y0 + half; ++yy)
            for (int xx = x0 - half; xx <= x0 + half; ++xx)
                PutPixelSafe(hdc, xx, yy, color.toUint32());
        return;
    }

    // 改进的法向量计算
    float nx, ny;
    if (len < 1e-6f) {
        nx = 1.0f;
        ny = 0.0f;
        return;
    }
    nx = -dy / len;
    ny = dx / len;

    // 如果接近垂直，确保法向量稳定
    if (fabsf(dx) < 1e-3f) {
        // 接近垂直的线，强制法向量为水平方向
        nx = (dx >= 0) ? 1.0f : -1.0f;
        ny = 0.0f;
    }
    else if (fabsf(dy) < 1e-3f) {
        // 接近水平的线，强制法向量为垂直方向
        nx = 0.0f;
        ny = (dy >= 0) ? 1.0f : -1.0f;
    }

    // 半线宽
    float halfWidth = (float)width / 2.0f;

    // 实线直接填充整个矩形
    if (style == SOLID) {
        auto polygon = CalculateLineRect(x0, y0, x1, y1, nx, ny, halfWidth);
        FillPolygonScanline(hdc, polygon, color);
        return;
    }

    // 非实线：使用参数化方法，根据线型模式分段绘制
    LinePatternDesc patternDesc = GetLinePatternDesc(style, width);

    // 根据线型和线宽确定采样密度
    int minStepsPerSegment = 4; // 每个模式段至少采样4次
    int totalSteps =
        max((int)len, patternDesc.patternLength * minStepsPerSegment);

    // 预先计算哪些段需要绘制
    vector<bool> drawSegments(totalSteps, false);
    for (int i = 0; i < totalSteps; i++) {
        drawSegments[i] = PatternShouldDraw(i, style, width);
    }

    // 分段绘制逻辑
    int segmentStart = -1;
    for (int i = 0; i <= totalSteps; i++) {
        bool shouldDraw = (i < totalSteps) ? drawSegments[i] : false;

        if (shouldDraw) {
            if (segmentStart == -1) {
                segmentStart = i; // 开始新段
            }
        }
        else {
            if (segmentStart != -1) {
                // 确保最小段长度（防止浮点精度问题）
                if (i - segmentStart >= 1) {
                    // 填充从segmentStart到i-1的段
                    float t0 = (float)segmentStart / totalSteps;
                    float t1 = (float)(i - 1) / totalSteps;

                    float px0 = x0 + (x1 - x0) * t0;
                    float py0 = y0 + (y1 - y0) * t0;
                    float px1 = x0 + (x1 - x0) * t1;
                    float py1 = y0 + (y1 - y0) * t1;

                    auto segmentPoly =
                        CalculateLineRect(px0, py0, px1, py1, nx, ny, halfWidth);
                    FillPolygonScanline(hdc, segmentPoly, color);
                }
                segmentStart = -1;
            }
        }
    }

    // 填充剩余的段
    if (segmentStart != -1 && totalSteps - segmentStart >= 1) {
        float t0 = (float)segmentStart / totalSteps;
        float t1 = 1.0f; // 到终点

        float px0 = x0 + (x1 - x0) * t0;
        float py0 = y0 + (y1 - y0) * t0;
        float px1 = x1;
        float py1 = y1;

        auto segmentPoly = CalculateLineRect(px0, py0, px1, py1, nx, ny, halfWidth);
        FillPolygonScanline(hdc, segmentPoly, color);
    }
}

void Line::draw(HDC hdc) {
    DrawLineUnified(hdc, start[0], start[1], end[0], end[1], lineWidth, color,
        lineStyle);
}

void Line::update(int mouse_x, int mouse_y) {
    end = createHomogeneousPoint(mouse_x, mouse_y);
}

///////////////////////////////////////////////////////////////////////////////
// Ellipse类实现
ellipse::ellipse(const vector<int>& c, int rx, int ry, Color color, int width,
    LineStyle style, Color fill)
    : Primitive(color, width, style, fill), rx(rx), ry(ry) {
    center = createHomogeneousPoint(c);
    start = c;
    start[1] -= rx;
    end = c;
    end[1] -= rx;
    start = createHomogeneousPoint(start);
    end = createHomogeneousPoint(end);
}

ellipse::ellipse(const vector<int>& c, int rx, int ry, const vector<int>& startPoint, const vector<int>& endPoint, Color color, int width,
    LineStyle style, Color fill)
    : Primitive(color, width, style, fill), rx(rx), ry(ry), start(startPoint), end(endPoint) {
    center = createHomogeneousPoint(c);
    start = createHomogeneousPoint(start);
    end = createHomogeneousPoint(end);
}


vector<int> ellipse::getCentroid() const { return center; }

void ellipse::translate(int dx, int dy, const vector<int>& pivot) {
    Matrix3x3 mat = Matrix3x3::translate(dx, dy);
    center = transformPoint(center, mat);
}

void ellipse::rotate(float angle, const vector<int>& pivot) {
    Matrix3x3 mat = Matrix3x3::rotate(angle, pivot);
    center = transformPoint(center, mat);
}

void ellipse::scale(float sx, float sy, const vector<int>& pivot) {
    rx = static_cast<int>(round(rx * sx));
    ry = static_cast<int>(round(ry * sy));
    Matrix3x3 mat = Matrix3x3::scale(sx, sy, pivot);
    center = transformPoint(center, mat);
}

vector<vector<int>> ellipse::getControlPoints() const {
    return { createHomogeneousPoint(center[0] + rx, center[1]),
            createHomogeneousPoint(center[0] - rx, center[1]),
            createHomogeneousPoint(center[0], center[1] + ry),
            createHomogeneousPoint(center[0], center[1] - ry) };
}

void ellipse::CirclePoints(HDC hdc, int x, int y, unsigned int color, int cx,
    int cy) const {
    PutPixelSafe(hdc, cx + x, cy + y, color);
    PutPixelSafe(hdc, cx + y, cy + x, color);
    PutPixelSafe(hdc, cx - x, cy + y, color);
    PutPixelSafe(hdc, cx - y, cy + x, color);
    PutPixelSafe(hdc, cx + x, cy - y, color);
    PutPixelSafe(hdc, cx + y, cy - x, color);
    PutPixelSafe(hdc, cx - x, cy - y, color);
    PutPixelSafe(hdc, cx - y, cy - x, color);
}

void ellipse::DrawCircleMidpoint(HDC hdc, int cx, int cy, int radius,
    unsigned int color) const {
    int x = 0, y = radius;
    int err = 1 - radius;
    CirclePoints(hdc, x, y, color, cx, cy);

    while (x <= y) {
        if (err < 0)
            err += 2 * x + 3;
        else {
            err += 2 * (x - y) + 5;
            y--;
        }
        x++;
        CirclePoints(hdc, x, y, color, cx, cy);
    }
}

float ellipse::Distance(int x1, int y1, int x2, int y2) const {
    return sqrtf((x2 - x1) * (x2 - x1) + (y2 - y1) * (y2 - y1));
}

float ellipse::AngleBetweenPoints(int cx, int cy, int x, int y) const {
    return atan2f(y - cy, x - cx);
}

void ellipse::DrawArcSegment(HDC hdc, int startX, int startY, int endX,
    int endY, int centerX, int centerY,
    Color color, bool counterClockwise) const {
    float radius = Distance(centerX, centerY, startX, startY);

    float startAngle = AngleBetweenPoints(centerX, centerY, startX, startY);
    float endAngle = AngleBetweenPoints(centerX, centerY, endX, endY);

    if (startAngle < 0)
        startAngle += 2 * M_PI;
    if (endAngle < 0)
        endAngle += 2 * M_PI;

    if (!counterClockwise) {
        swap(startAngle, endAngle);
    }
    if (endAngle < startAngle) {
        endAngle += 2 * M_PI;
    }

    float totalAngle = endAngle - startAngle;
    int steps = max(20, (int)(radius * totalAngle / 2));

    POINT prevPoint = { startX, startY };
    for (int i = 1; i <= steps; ++i) {
        float t = (float)i / steps;
        float currentAngle = startAngle + totalAngle * t;

        int x = centerX + (int)(radius * cosf(currentAngle));
        int y = centerY + (int)(radius * sinf(currentAngle));

        Line segment({ prevPoint.x, prevPoint.y }, { x, y }, color, lineWidth,
            lineStyle);
        segment.draw(hdc);
        prevPoint = { x, y };
    }
}

// 圆选中
bool ellipse::isPointInEllipse(int x, int y) const {
    if (rx == 0 && ry == 0) {
        return Distance(x, y, center[0], center[1]) <= SELECT_DISTANCE;
    }
    float dx = (x - center[0]) / (float)rx;
    float dy = (y - center[1]) / (float)ry;
    return (dx * dx + dy * dy) <= 1.0f;
}


bool ellipse::isSelected(int mouseX, int mouseY) const {
    return isPointInEllipse(mouseX, mouseY);
}

vector<int> ellipse::getBoundingRect() const {
    int cx = center[0], cy = center[1];

    int r = rx;

    int xmin = cx - r;
    int ymin = cy - r;
    int xmax = cx + r;
    int ymax = cy + r;
    return { xmin, ymin, xmax, ymax };
}

void ellipse::drawArc(HDC hdc, int startX, int startY, int endX, int endY,
    bool counterClockwise) const {
    DrawArcSegment(hdc, startX, startY, endX, endY, center[0], center[1],
        color.toUint32(), counterClockwise);
}

shared_ptr<Primitive> ellipse::clip(const ClippingWindow& window) const {
    return make_shared<ellipse>(center, rx, ry, color, lineWidth, lineStyle,
        fillColor);
}

string ellipse::getType() const { return "Ellipse"; }

void ellipse::draw(HDC hdc) {
    if (start == end)
    {
        DrawCircleMidpoint(hdc, center[0], center[1], rx, color.toUint32());
    }
    else
    {
        DrawArcSegment(hdc, start[0], start[1], end[0], end[1], center[0], center[1], color);
    }
}

void ellipse::update(int mouse_x, int mouse_y) {
    rx = abs(mouse_x - center[0]);
    ry = abs(mouse_y - center[1]);
    start = center;
    start[1] -= rx;
    end = center;
    end[1] -= rx;
}

///////////////////////////////////////////////////////////////////////////////
// Polygon类实现
polygon::polygon(const vector<vector<int>>& vs, Color color, int width,
    LineStyle style, Color fill)
    : Primitive(color, width, style, fill) {
    for (const auto& v : vs) {
        vertices.push_back(createHomogeneousPoint(v));
    }
}

vector<int> polygon::getCentroid() const {
    if (vertices.empty())
        return createHomogeneousPoint(0, 0);
    double sumX = 0, sumY = 0;
    for (const auto& v : vertices) {
        sumX += v[0];
        sumY += v[1];
    }
    int cx = static_cast<int>(round(sumX / static_cast<double>(vertices.size())));
    int cy = static_cast<int>(round(sumY / static_cast<double>(vertices.size())));
    return createHomogeneousPoint(cx, cy);
}

void polygon::translate(int dx, int dy, const vector<int>& pivot) {
    Matrix3x3 mat = Matrix3x3::translate(dx, dy);
    for (auto& v : vertices) {
        v = transformPoint(v, mat);
    }
}

void polygon::rotate(float angle, const vector<int>& pivot) {
    Matrix3x3 mat = Matrix3x3::rotate(angle, pivot);
    for (auto& v : vertices) {
        v = transformPoint(v, mat);
    }
}

void polygon::scale(float sx, float sy, const vector<int>& pivot) {
    Matrix3x3 mat = Matrix3x3::scale(sx, sy, pivot);
    for (auto& v : vertices) {
        v = transformPoint(v, mat);
    }
    if (isPolygonClockwise(vertices)) {
        reverse(vertices.begin(), vertices.end());
    }
}

vector<vector<int>> polygon::getControlPoints() const { return vertices; }

// 多边形选中
bool polygon::isPointInPolygon(int x, int y) const {
    if (vertices.size() < 3)
        return false;

    bool inside = false;
    int n = vertices.size();
    for (int i = 0, j = n - 1; i < n; j = i++) {
        int xi = vertices[i][0], yi = vertices[i][1];
        int xj = vertices[j][0], yj = vertices[j][1];

        if (((yi > y) != (yj > y)) &&
            (x < (xj - xi) * (y - yi) / (float)(yj - yi) + xi)) {
            inside = !inside;
        }
    }
    return inside;
}

bool polygon::isSelected(int mouseX, int mouseY) const {
    return isPointInPolygon(mouseX, mouseY);
}

vector<int> polygon::getBoundingRect() const {
    if (vertices.empty())
        return { 0, 0, 0, 0 };

    int xmin = vertices[0][0], xmax = vertices[0][0];
    int ymin = vertices[0][1], ymax = vertices[0][1];

    for (const auto& v : vertices) {
        xmin = min(xmin, v[0]);
        xmax = max(xmax, v[0]);
        ymin = min(ymin, v[1]);
        ymax = max(ymax, v[1]);
    }
    return { xmin - 10, ymin - 10, xmax + 10, ymax + 10 };
}

// 扫描线多边形填充
void polygon::FillPolygonScanline(HDC hdc, const vector<POINT>& poly,
    Color color) const {
    if (poly.size() < 3)
        return;
    int width, height;
    GetBitmapSizeFromDC(hdc, width, height);
    int ymin = height - 1, ymax = 0;
    // 将Color转换为RGB值（假设Color包含r, g, b成员）
    COLORREF rgbColor = RGB(color.r, color.g, color.b);
    HPEN hPen = CreatePen(PS_SOLID, 1, rgbColor);
    HPEN hOldPen = (HPEN)SelectObject(hdc, hPen);
    for (auto& p : poly) {
        ymin = min(ymin, (int)p.y);
        ymax = max(ymax, (int)p.y);
    }
    ymin = max(ymin, 0);
    ymax = min(ymax, height - 1);

    int n = (int)poly.size();
    for (int y = ymin; y <= ymax; y++) {
        vector<int> interx;
        for (int i = 0; i < n; i++) {
            POINT a = poly[i];
            POINT b = poly[(i + 1) % n];
            if (a.y == b.y)
                continue;

            int yminE = min(a.y, b.y);
            int ymaxE = max(a.y, b.y);
            if (y < yminE || y >= ymaxE)
                continue;

            float x =
                a.x + (float)(b.x - a.x) * (float)(y - a.y) / (float)(b.y - a.y);
            interx.push_back((int)floorf(x + 0.5f));
        }

        sort(interx.begin(), interx.end());

        for (size_t k = 0; k + 1 < interx.size(); k += 2) {
            int x0 = interx[k], x1 = interx[k + 1];
            if (x0 > x1)
                swap(x0, x1);
            x0 = max(x0, 0);
            x1 = min(x1, width - 1);

            MoveToEx(hdc, x0, y, nullptr); // 移动到线段起点
            LineTo(hdc, x1, y);            // 绘制到线段终点（水平直线）
        }
    }
    SelectObject(hdc, hOldPen);
    DeleteObject(hPen);
}

shared_ptr<Primitive> polygon::clip(const ClippingWindow& window) const {
    return make_shared<polygon>(vertices, color, lineWidth, lineStyle, fillColor);
}

string polygon::getType() const { return "Polygon"; }

void polygon::draw(HDC hdc) {
    vector<POINT> points;
    for (const auto& v : vertices) {
        points.push_back({ v[0], v[1] });
    }

    // 填充多边形
    if (fillColor.a != 0) {
        FillPolygonScanline(hdc, points, fillColor);
    }

    // 绘制边界
    if (color.a != 0) {
        for (size_t i = 0; i < vertices.size(); ++i) {
            const auto& v1 = vertices[i];
            const auto& v2 = vertices[(i + 1) % vertices.size()];
            Line edge(v1, v2, color, lineWidth, lineStyle);
            edge.draw(hdc);
        }
    }
}
void polygon::update(int mouse_x, int mouse_y) {
    // 对于多边形，可以更新最后一个顶点或添加新顶点
    if (!vertices.empty()) {
        // 更新最后一个顶点到鼠标位置
        vertices.back() = createHomogeneousPoint(mouse_x, mouse_y);
    }
}

///////////////////////////////////////////////////////////////////////////////
// Curve类实现
Curve::Curve(const vector<vector<int>>& points, int segments, Color color,
    int width, LineStyle style, Color fill)
    : Primitive(color, width, style, fill), numSegments(segments) {
    for (const auto& p : points) {
        controlPoints.push_back(createHomogeneousPoint(p));
    }
}

vector<int> Curve::getCentroid() const {
    if (controlPoints.empty())
        return createHomogeneousPoint(0, 0);
    double sumX = 0, sumY = 0;
    for (const auto& p : controlPoints) {
        sumX += p[0];
        sumY += p[1];
    }
    int cx =
        static_cast<int>(round(sumX / static_cast<double>(controlPoints.size())));
    int cy =
        static_cast<int>(round(sumY / static_cast<double>(controlPoints.size())));
    return createHomogeneousPoint(cx, cy);
}

void Curve::translate(int dx, int dy, const vector<int>& pivot) {
    Matrix3x3 mat = Matrix3x3::translate(dx, dy);
    for (auto& point : controlPoints) {
        point = transformPoint(point, mat);
    }
}

void Curve::rotate(float angle, const vector<int>& pivot) {
    Matrix3x3 mat = Matrix3x3::rotate(angle, pivot);
    for (auto& point : controlPoints) {
        point = transformPoint(point, mat);
    }
}

void Curve::scale(float sx, float sy, const vector<int>& pivot) {
    Matrix3x3 mat = Matrix3x3::scale(sx, sy, pivot);
    for (auto& point : controlPoints) {
        point = transformPoint(point, mat);
    }
}

vector<vector<int>> Curve::getControlPoints() const { return controlPoints; }

shared_ptr<Primitive> Curve::clip(const ClippingWindow& window) const {
    return make_shared<Curve>(controlPoints, numSegments, color, lineWidth,
        lineStyle, fillColor);
}

string Curve::getType() const { return "Curve"; }

/////////////////////////////////////////////////////////////////////////////
// 简化的Bezier曲线绘制（减少分段数）
POINT Curve::DeCasteljauPoint(const vector<POINT>& ctrl, float t) const {
    vector<POINT> tmp = ctrl;
    int n = (int)tmp.size() - 1;
    for (int k = 1; k <= n; k++) {
        for (int i = 0; i <= n - k; i++) {
            tmp[i].x = (int)round((1 - t) * tmp[i].x + t * tmp[i + 1].x);
            tmp[i].y = (int)round((1 - t) * tmp[i].y + t * tmp[i + 1].y);
        }
    }
    return tmp[0];
}

void Curve::DrawBezier(HDC hdc, const vector<POINT>& ctrl, Color color,
    LineStyle lineStyle) const {
    if (ctrl.size() < 2)
        return;

    // 减少分段数以提高性能
    const int steps = 50; // 从200减少到50
    POINT prev = ctrl[0];

    for (int i = 1; i <= steps; i++) {
        float t = (float)i / steps;
        POINT p = DeCasteljauPoint(ctrl, t);
        DrawLineBresenham(hdc, prev.x, prev.y, p.x, p.y, color, lineStyle);
        prev = p;
    }
}

void Curve::draw(HDC hdc) {
    vector<POINT> ctrlPoints;
    for (const auto& p : controlPoints) {
        ctrlPoints.push_back({ p[0], p[1] });
    }

    if (ctrlPoints.size() < 2)
        return;

    // 使用简化的Bezier绘制，减少分段数
    DrawBezier(hdc, ctrlPoints, color, lineStyle);
}
// 贝塞尔曲线选中
vector<POINT> Curve::getSamplePoints() const {
    vector<POINT> ctrlPoints;
    for (const auto& p : controlPoints) {
        ctrlPoints.push_back({ p[0], p[1] });
    }

    vector<POINT> samples;
    if (ctrlPoints.size() < 2)
        return samples;

    for (int i = 0; i <= numSegments; i++) {
        float t = (float)i / numSegments;
        samples.push_back(DeCasteljauPoint(ctrlPoints, t));
    }
    return samples;
}

float Curve::pointToCurveDistance(int px, int py) const {

    vector<POINT> samples = getSamplePoints();
    if (samples.empty())
        return INFINITY;

    float minDist = INFINITY;
    for (const auto& p : samples) {
        float dist = sqrtf(powf(px - p.x, 2) + powf(py - p.y, 2));
        minDist = min(minDist, dist);
    }
    return minDist;
}

bool Curve::isSelected(int mouseX, int mouseY) const {
    return pointToCurveDistance(mouseX, mouseY) <= SELECT_DISTANCE;
}

vector<int> Curve::getBoundingRect() const {
    if (controlPoints.empty())
        return { 0, 0, 0, 0 };

    int xmin = controlPoints[0][0], xmax = controlPoints[0][0];
    int ymin = controlPoints[0][1], ymax = controlPoints[0][1];

    for (const auto& p : controlPoints) {
        xmin = min(xmin, p[0]);
        xmax = max(xmax, p[0]);
        ymin = min(ymin, p[1]);
        ymax = max(ymax, p[1]);
    }
    return { xmin - 10, ymin - 10, xmax + 10, ymax + 10 };
}

void Curve::update(int mouse_x, int mouse_y) {
    if (controlPoints.size() > 2) {
        controlPoints[controlPoints.size() - 2] = vector<int>{ mouse_x, mouse_y };
    }
}

void Curve::updateSelCP(int target, int x, int y) {
    controlPoints[target] = vector<int>{ x, y };
}

// BSpline类实现
BSpline::BSpline(const vector<vector<int>>& points, int segments, int deg,
    Color color, int width, LineStyle style, Color fill)
    : Primitive(color, width, style, fill), numSegments(segments), degree(deg) {
    for (const auto& p : points) {
        controlPoints.push_back(createHomogeneousPoint(p));
    }

    if (controlPoints.size() < degree + 1) {
        cerr << "警告：控制点数量需≥次数+1，自动调整次数为"
            << controlPoints.size() - 1 << endl;
        degree = max(0, static_cast<int>(controlPoints.size()) - 1);
    }

    knots = generateUniformKnots();
}

void BSpline::translate(int dx, int dy, const vector<int>& pivot) {
    Matrix3x3 mat = Matrix3x3::translate(dx, dy);
    for (auto& point : controlPoints) {
        point = transformPoint(point, mat);
    }
}

void BSpline::rotate(float angle, const vector<int>& pivot) {
    Matrix3x3 mat = Matrix3x3::rotate(angle, pivot);
    for (auto& point : controlPoints) {
        point = transformPoint(point, mat);
    }
}

void BSpline::scale(float sx, float sy, const vector<int>& pivot) {
    Matrix3x3 mat = Matrix3x3::scale(sx, sy, pivot);
    for (auto& point : controlPoints) {
        point = transformPoint(point, mat);
    }
}

vector<int> BSpline::getCentroid() const {
    if (controlPoints.empty())
        return createHomogeneousPoint(0, 0);

    double sumX = 0, sumY = 0;
    for (const auto& p : controlPoints) {
        sumX += p[0];
        sumY += p[1];
    }
    int cx = static_cast<int>(round(sumX / controlPoints.size()));
    int cy = static_cast<int>(round(sumY / controlPoints.size()));
    return createHomogeneousPoint(cx, cy);
}

vector<vector<int>> BSpline::getControlPoints() const { return controlPoints; }

bool BSpline::isSelected(int mouseX, int mouseY) const {
    if (controlPoints.size() < degree + 1) return false;
    return pointToBSplineDistance(mouseX, mouseY) <= SELECT_DISTANCE;
}

float BSpline::pointToBSplineDistance(int px, int py) const {
    vector<vector<int>> samples = getSamplePoints();
    if (samples.empty()) return INFINITY;

    float minDist = INFINITY;
    for (const auto& p : samples) {
        float dist = sqrtf(powf(px - p[0], 2) + powf(py - p[1], 2));
        minDist = min(minDist, dist);
    }
    return minDist;
}

vector<int> BSpline::getBoundingRect() const {
    if (controlPoints.empty()) return { 0, 0, 0, 0 };

    int xmin = controlPoints[0][0], xmax = controlPoints[0][0];
    int ymin = controlPoints[0][1], ymax = controlPoints[0][1];

    for (const auto& p : controlPoints) {
        // 修正：不要在循环里累积减 5，这会导致包围盒错误
        xmin = min(xmin, p[0]);
        xmax = max(xmax, p[0]);
        ymin = min(ymin, p[1]);
        ymax = max(ymax, p[1]);
    }
    // 在最后统一添加 padding
    return { xmin - 5, ymin - 5, xmax + 5, ymax + 5 };
}



vector<float> BSpline::generateUniformKnots() const {
    vector<float> knots;
    int controlCount = static_cast<int>(controlPoints.size());
    int knotCount = controlCount + degree + 1;
    int head_tail_multi = 1;

    double step = 1.0 / knotCount;
    // 头尾多重节点
    for (int i = 0; i < knotCount; i++)
    {
        knots.push_back(step * i);
    }

    return knots;
}

float BSpline::coxDeBoor(int i, int k, float t) const {
    // 索引合法性校验：避免 i+k+1 超出 knots 数组范围
    if (i < 0 || i + k + 1 >= knots.size()) return 0.0f;
    // 零次基函数（左闭右开）
    if (k == 0) {
        return (knots[i] <= t && t < knots[i + 1]) ? 1.0f : 0.0f;
    }

    float denom1 = knots[i + k] - knots[i];
    float denom2 = knots[i + k + 1] - knots[i + 1];

    float term1 = (denom1 > 1e-10) ? ((t - knots[i]) / denom1) * coxDeBoor(i, k - 1, t) : 0.0f;
    float term2 = (denom2 > 1e-10) ? ((knots[i + k + 1] - t) / denom2) * coxDeBoor(i + 1, k - 1, t) : 0.0f;

    return term1 + term2;

}


vector<int> BSpline::calculateBSplinePoint(float t) const {
    int controlCount = static_cast<int>(controlPoints.size());
    if (controlCount == 0) return createHomogeneousPoint(0, 0);
    if (knots.empty()) return createHomogeneousPoint(0, 0); // 避免空节点向量崩溃
    // 关键：删除 t=0 或 t=1 时直接返回控制点的逻辑
    // 约束 t 在节点向量的有效范围内（[knots.front(), knots.back()]）
    float t_clamped = max(knots.front(), min(t, knots.back()));

    float x = 0.0f, y = 0.0f;
    // 遍历所有控制点，用基函数加权计算曲线点（包括端点）
    for (int i = 0; i < controlCount; ++i) {
        float basis = coxDeBoor(i, degree, t_clamped);
        x += basis * static_cast<float>(controlPoints[i][0]);
        y += basis * static_cast<float>(controlPoints[i][1]);
    }

    return createHomogeneousPoint(static_cast<int>(round(x)), static_cast<int>(round(y)));
}

string BSpline::getType() const { return "BSpline"; }

vector<vector<int>> BSpline::getSamplePoints() const {
    vector<vector<int>> samples;
    if (numSegments <= 0 || controlPoints.empty())
        return samples;

    float start = knots[degree];
    float end = knots[knots.size() - degree - 1];
    vector<int>p = calculateBSplinePoint(end);
    float step = 1.0f / static_cast<float>(numSegments);


    for (float i = start; i < end; i += step) {

        samples.push_back(calculateBSplinePoint(i));
    }
    return samples;
}

void BSpline::draw(HDC hdc) {
    auto samples = getSamplePoints();
    if (samples.size() < 2)
        return;

    // 1. 将自定义样式映射到 Win32 GDI 样式
    int fnPenStyle = PS_SOLID;
    switch (lineStyle) {
    case DASHED: fnPenStyle = PS_DASH; break;
    case DOTTED:  fnPenStyle = PS_DOT; break;
        // 如果有其他样式（如 DASHDOT），可以在此添加 case
    default:   fnPenStyle = PS_SOLID; break;
    }

    // 2. 创建并选择画笔 (一次性创建，而不是每段线都创建)
    // 假设 Color 类有 r, g, b 成员，或者您可以根据实际 Color 定义修改此处
    COLORREF colorRef = RGB(color.r, color.g, color.b);
    HPEN hPen = CreatePen(fnPenStyle, lineWidth, colorRef);
    HPEN hOldPen = (HPEN)SelectObject(hdc, hPen);

    // 3. 使用 MoveToEx 和 LineTo 绘制连续折线
    // 移动到起点
    MoveToEx(hdc, samples[0][0], samples[0][1], NULL);

    // 依次连接后续的所有点
    for (size_t i = 1; i < samples.size(); ++i) {
        LineTo(hdc, samples[i][0], samples[i][1]);
    }

    // 4. 恢复上下文并清理资源
    SelectObject(hdc, hOldPen);
    DeleteObject(hPen);
}

shared_ptr<Primitive> BSpline::clip(const ClippingWindow& window) const
{
    return shared_ptr<Primitive>();
}

void BSpline::update(int mouse_x, int mouse_y)
{
    if (!controlPoints.empty()) {
        // 更新最后一个顶点到鼠标位置
        controlPoints.back() = createHomogeneousPoint(mouse_x, mouse_y);
    }
}

void BSpline::updateSelCP(int target, int x, int y) {
    controlPoints[target] = vector<int>{ x, y };
}
std::unique_ptr<BSpline> BSpline::clipToContour(const Bronzeware& bronzeware) const {
    // 使用原始采样点，不增加密度
    auto samplePoints = getSamplePoints();
    if (samplePoints.empty()) return nullptr;

    // 优化：先检查花纹是否完全在轮廓外
    bool anyPointInside = false;
    for (const auto& point : samplePoints) {
        if (bronzeware.isPointInContourPolygon(point[0], point[1])) {
            anyPointInside = true;
            break;
        }
    }

    if (!anyPointInside) {
        return nullptr; // 花纹完全在轮廓外
    }

    // 构建新的控制点列表
    std::vector<std::vector<int>> clippedControlPoints;

    // 优化：使用原始采样点，但只保留在轮廓内的点
    for (const auto& point : samplePoints) {
        if (bronzeware.isPointInContourPolygon(point[0], point[1])) {
            clippedControlPoints.push_back(point);
        }
    }

    // 如果没有足够的点，返回空指针
    if (clippedControlPoints.size() < 2) return nullptr;

    // 创建新的BSpline，只使用在轮廓内的点
    return std::make_unique<BSpline>(
        clippedControlPoints,
        numSegments,
        min(degree, static_cast<int>(clippedControlPoints.size()) - 1),
        color, lineWidth, lineStyle, fillColor);
}
//BSpline::BSpline(const vector<vector<int>>& points, int segments, int deg,
//    Color color, int width, LineStyle style, Color fill)
//    : Primitive(color, width, style, fill), numSegments(segments), degree(deg) {
//    for (const auto& p : points) {
//        controlPoints.push_back(createHomogeneousPoint(p));
//    }
//
//    if (controlPoints.size() < degree + 1) {
//        cerr << "警告：控制点数量需≥次数+1，自动调整次数为"
//            << controlPoints.size() - 1 << endl;
//        degree = max(0, static_cast<int>(controlPoints.size()) - 1);
//    }
//
//    knots = generateUniformKnots();
//}
//
//void BSpline::translate(int dx, int dy, const vector<int>& pivot) {
//    Matrix3x3 mat = Matrix3x3::translate(dx, dy);
//    for (auto& point : controlPoints) {
//        point = transformPoint(point, mat);
//    }
//}
//
//void BSpline::rotate(float angle, const vector<int>& pivot) {
//    Matrix3x3 mat = Matrix3x3::rotate(angle, pivot);
//    for (auto& point : controlPoints) {
//        point = transformPoint(point, mat);
//    }
//}
//
//void BSpline::scale(float sx, float sy, const vector<int>& pivot) {
//    Matrix3x3 mat = Matrix3x3::scale(sx, sy, pivot);
//    for (auto& point : controlPoints) {
//        point = transformPoint(point, mat);
//    }
//}
//
//vector<int> BSpline::getCentroid() const {
//    if (controlPoints.empty())
//        return createHomogeneousPoint(0, 0);
//
//    double sumX = 0, sumY = 0;
//    for (const auto& p : controlPoints) {
//        sumX += p[0];
//        sumY += p[1];
//    }
//    int cx = static_cast<int>(round(sumX / controlPoints.size()));
//    int cy = static_cast<int>(round(sumY / controlPoints.size()));
//    return createHomogeneousPoint(cx, cy);
//}
//
//vector<vector<int>> BSpline::getControlPoints() const { return controlPoints; }
//
//bool BSpline::isSelected(int mouseX, int mouseY) const {
//    if (controlPoints.size() < degree + 1) return false;
//    return pointToBSplineDistance(mouseX, mouseY) <= SELECT_DISTANCE;
//}
//
//float BSpline::pointToBSplineDistance(int px, int py) const {
//    vector<vector<int>> samples = getSamplePoints();
//    if (samples.empty()) return INFINITY;
//
//    float minDist = INFINITY;
//    for (const auto& p : samples) {
//        float dist = sqrtf(powf(px - p[0], 2) + powf(py - p[1], 2));
//        minDist = min(minDist, dist);
//    }
//    return minDist;
//}
//
//vector<int> BSpline::getBoundingRect() const {
//    if (controlPoints.empty()) return { 0, 0, 0, 0 };
//
//    int xmin = controlPoints[0][0], xmax = controlPoints[0][0];
//    int ymin = controlPoints[0][1], ymax = controlPoints[0][1];
//
//    for (const auto& p : controlPoints) {
//        xmin = min(xmin, p[0]) - 5;
//        xmax = max(xmax, p[0]) + 5;
//        ymin = min(ymin, p[1]) - 5;
//        ymax = max(ymax, p[1]) + 5;
//    }
//    return { xmin, ymin, xmax, ymax };
//}
//
//
//
//vector<float> BSpline::generateUniformKnots() const {
//    vector<float> knots;
//    int controlCount = static_cast<int>(controlPoints.size());
//    int knotCount = controlCount + degree + 1;
//    int head_tail_multi = 1;
//
//    double step = 1.0 / knotCount;
//    // 头尾多重节点
//    for (int i = 0; i < knotCount; i++)
//    {
//        knots.push_back(step * i);
//    }
//
//    return knots;
//}
//
//float BSpline::coxDeBoor(int i, int k, float t) const {
//    // 索引合法性校验：避免 i+k+1 超出 knots 数组范围
//    if (i < 0 || i + k + 1 >= knots.size()) return 0.0f;
//    // 零次基函数（左闭右开）
//    if (k == 0) {
//        return (knots[i] <= t && t < knots[i + 1]) ? 1.0f : 0.0f;
//    }
//
//    float denom1 = knots[i + k] - knots[i];
//    float denom2 = knots[i + k + 1] - knots[i + 1];
//
//    float term1 = (denom1 > 1e-10) ? ((t - knots[i]) / denom1) * coxDeBoor(i, k - 1, t) : 0.0f;
//    float term2 = (denom2 > 1e-10) ? ((knots[i + k + 1] - t) / denom2) * coxDeBoor(i + 1, k - 1, t) : 0.0f;
//
//    return term1 + term2;
//
//}
//
//
//vector<int> BSpline::calculateBSplinePoint(float t) const {
//    int controlCount = static_cast<int>(controlPoints.size());
//    if (controlCount == 0) return createHomogeneousPoint(0, 0);
//    if (knots.empty()) return createHomogeneousPoint(0, 0); // 避免空节点向量崩溃
//    // 关键：删除 t=0 或 t=1 时直接返回控制点的逻辑
//    // 约束 t 在节点向量的有效范围内（[knots.front(), knots.back()]）
//    float t_clamped = max(knots.front(), min(t, knots.back()));
//
//    float x = 0.0f, y = 0.0f;
//    // 遍历所有控制点，用基函数加权计算曲线点（包括端点）
//    for (int i = 0; i < controlCount; ++i) {
//        float basis = coxDeBoor(i, degree, t_clamped);
//        x += basis * static_cast<float>(controlPoints[i][0]);
//        y += basis * static_cast<float>(controlPoints[i][1]);
//    }
//
//    return createHomogeneousPoint(static_cast<int>(round(x)), static_cast<int>(round(y)));
//}
//
//string BSpline::getType() const { return "BSpline"; }
//
//vector<vector<int>> BSpline::getSamplePoints() const {
//    vector<vector<int>> samples;
//    if (numSegments <= 0 || controlPoints.empty())
//        return samples;
//
//    float start = knots[degree];
//    float end = knots[knots.size() - degree - 1];
//    vector<int>p = calculateBSplinePoint(end);
//    float step = 1.0f / static_cast<float>(numSegments);
//
//
//    for (float i = start; i < end; i += step) {
//
//        samples.push_back(calculateBSplinePoint(i));
//    }
//    return samples;
//}
//
//void BSpline::draw(HDC hdc) {
//    auto samples = getSamplePoints();
//    if (samples.size() < 2)
//        return;
//
//    for (size_t i = 0; i < samples.size() - 1; ++i) {
//        Line segment(samples[i], samples[i + 1], color, lineWidth, lineStyle);
//        segment.draw(hdc);
//    }
//}
//
//shared_ptr<Primitive> BSpline::clip(const ClippingWindow& window) const
//{
//    return shared_ptr<Primitive>();
//}
//
//void BSpline::update(int mouse_x, int mouse_y)
//{
//    if (!controlPoints.empty()) {
//        // 更新最后一个顶点到鼠标位置
//        controlPoints.back() = createHomogeneousPoint(mouse_x, mouse_y);
//    }
//}
//
//void BSpline::updateSelCP(int target, int x, int y) {
//    controlPoints[target] = vector<int>{ x, y };
//}