#ifndef NOMINMAX
#define NOMINMAX
#endif // !NOMINMAX

#include "graphics_primitives.h"
#include "BronzeWare.h"
#include <vector>
#include <climits>
#include <algorithm>
#include <memory>

using namespace std;


// BronzeWare的实现
void Bronzeware::addPattern(const std::vector<std::vector<int>>& patternPoints) {
    if (patternPoints.size() >= 2) {
        // ... 原有的创建样条逻辑 ...
        int segments = std::max(50, static_cast<int>(patternPoints.size()) * 25);
        int degree = std::min(3, static_cast<int>(patternPoints.size()) - 1);

        // 创建并加入列表
        auto newPattern = std::make_unique<BSpline>(
            patternPoints, segments, degree,
            color, lineWidth, lineStyle, fillColor);

        // 如果有裁剪逻辑，请在此处对 newPattern 进行裁剪
        // auto clipped = newPattern->clipToContour(*this);
        // patterns.emplace_back(std::move(clipped ? clipped : newPattern));

        patterns.emplace_back(std::move(newPattern));

        UpdatePatternBitmap();
    }
}

void Bronzeware::draw(HDC hdc) {
    // 获取轮廓点集 (POINT 格式)
    std::vector<POINT> polyPoints = getContourPolygon();

    if (polyPoints.size() >= 3) {
        // 转换格式：vector<POINT> -> vector<vector<int>>
        std::vector<std::vector<int>> vertices;
        vertices.reserve(polyPoints.size()); // 预分配内存优化性能
        for (const auto& pt : polyPoints) {
            vertices.push_back({ (int)pt.x, (int)pt.y });
        }

        polygon tempPoly(vertices, fillColor, 1, SOLID, fillColor);

        // 调用 polygon 的绘制方法
        tempPoly.draw(hdc);
    }

    // 【新增】懒加载检查：如果缓存为空（例如刚被复制过来），立即重建
    if (!m_hMemDC || !m_hCacheBitmap) {
        UpdatePatternBitmap();
    }

    // 2. 绘制花纹缓存 (BitBlt)
    if (m_hMemDC && m_hCacheBitmap) {
        // 使用 TransparentBlt 处理透明背景
        // 参数：目标DC, 目标X, 目标Y, 目标宽, 目标高, 源DC, 源X, 源Y, 源宽, 源高, 透明色
        TransparentBlt(hdc,
            m_cacheX, m_cacheY, m_cacheW, m_cacheH,
            m_hMemDC,
            0, 0, m_cacheW, m_cacheH,
            TRANSPARENT_COLOR);
    }
}

// BronzeWare构造函数
Bronzeware::Bronzeware(const std::vector<std::vector<int>>& leftContourPoints,
    const std::vector<std::vector<int>>& rightContourPoints,
    Color color, int width, LineStyle style, Color fill)
    : Primitive(color, width, style, fill), m_hMemDC(nullptr), m_hCacheBitmap(nullptr), m_hOldBitmap(nullptr),
    m_cacheX(0), m_cacheY(0), m_cacheW(0), m_cacheH(0)
{
    // 初始化轮廓曲线
    if (!leftContourPoints.empty() && leftContourPoints.size() >= 2) {
        contours.emplace_back(std::make_unique<Curve>(leftContourPoints, 50, color, width, style, fill));
    }

    if (!rightContourPoints.empty() && rightContourPoints.size() >= 2) {
        contours.emplace_back(std::make_unique<Curve>(rightContourPoints, 50, color, width, style, fill));
    }

    // 初始化边界直线
    if (!leftContourPoints.empty() && !rightContourPoints.empty()) {
        setTopLine(leftContourPoints[0], rightContourPoints[0]);
        setBottomLine(leftContourPoints.back(), rightContourPoints.back());
    }
}

// 复制构造函数
Bronzeware::Bronzeware(const Bronzeware& bronzeware)
    : Primitive(bronzeware), // 复制基础成员
    m_hMemDC(nullptr),
    m_hCacheBitmap(nullptr),
    m_hOldBitmap(nullptr),
    m_cacheX(0), m_cacheY(0), m_cacheW(0), m_cacheH(0)
{
    fillColor = bronzeware.fillColor;
    color = bronzeware.color;
    // 深复制轮廓
    for (const auto& contour : bronzeware.contours) {
        if (contour) {
            auto newContour = std::make_unique<Curve>(
                contour->getControlPoints(),
                contour->getSamplePoints().size(),
                contour->getColor(),
                contour->getLineWidth(),
                contour->getLineStyle(),
                contour->getFillColor()
            );
            contours.push_back(std::move(newContour));
        }
    }

    // 深复制图案
    for (const auto& pattern : bronzeware.patterns) {
        if (pattern) {
            auto newPattern = std::make_unique<BSpline>(
                pattern->getControlPoints(),
                pattern->getNumSegments(),
                pattern->getDegree(),
                pattern->getColor(),
                pattern->getLineWidth(),
                pattern->getLineStyle(),
                pattern->getFillColor()
            );
            patterns.push_back(std::move(newPattern));
        }
    }

    // 复制直线
    if (bronzeware.topLine) {
        auto endpoints = bronzeware.topLine->getEndPoints();
        topLine = std::make_unique<Line>(endpoints.first, endpoints.second,
            bronzeware.topLine->getColor(),
            bronzeware.topLine->getLineWidth(),
            bronzeware.topLine->getLineStyle(),
            bronzeware.topLine->getFillColor());
    }

    if (bronzeware.bottomLine) {
        auto endpoints = bronzeware.bottomLine->getEndPoints();
        bottomLine = std::make_unique<Line>(endpoints.first, endpoints.second,
            bronzeware.bottomLine->getColor(),
            bronzeware.bottomLine->getLineWidth(),
            bronzeware.bottomLine->getLineStyle(),
            bronzeware.bottomLine->getFillColor());
    }
}

// 析构函数清理资源
Bronzeware::~Bronzeware() {
    CleanupCache();
}

void Bronzeware::CleanupCache() {
    if (m_hMemDC) {
        if (m_hOldBitmap) SelectObject(m_hMemDC, m_hOldBitmap);
        DeleteDC(m_hMemDC);
        m_hMemDC = nullptr;
    }
    if (m_hCacheBitmap) {
        DeleteObject(m_hCacheBitmap);
        m_hCacheBitmap = nullptr;
    }
}

// BronzeWare.cpp

void Bronzeware::ReplaceCacheColor(Color oldColor, Color newColor) {
    if (!m_hCacheBitmap || !m_hMemDC) return;

    // 1. 获取位图信息
    BITMAP bm;
    GetObject(m_hCacheBitmap, sizeof(BITMAP), &bm);
    int width = bm.bmWidth;
    int height = bm.bmHeight;

    // 2. 准备 BITMAPINFO，请求 32位 RGB 格式 (方便操作)
    BITMAPINFO bi = { 0 };
    bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bi.bmiHeader.biWidth = width;
    bi.bmiHeader.biHeight = -height; // 负数表示自顶向下
    bi.bmiHeader.biPlanes = 1;
    bi.bmiHeader.biBitCount = 32;
    bi.bmiHeader.biCompression = BI_RGB;

    // 3. 分配缓冲区
    int imageSize = width * height * 4;
    std::vector<BYTE> bits(imageSize);

    // 4. 获取像素数据 (注意：GetDIBits 可能需要解选位图，但在很多实现中直接操作也是允许的，
    //    最安全的方式是先解选，但为了性能这里尝试直接获取，如果失败则需由于 m_hOldBitmap 恢复)
    //    为了稳妥，我们临时通过一个新 DC 来操作，或者假设当前 m_hMemDC 状态允许。
    //    更通用的做法是直接传 m_hMemDC。
    if (!GetDIBits(m_hMemDC, m_hCacheBitmap, 0, height, bits.data(), &bi, DIB_RGB_COLORS)) {
        return;
    }

    // 5. 准备颜色值 (注意：32位位图通常是 BGRA 或 BGRX 顺序)
    // 我们需要把 Color 转换为内存中的字节序
    BYTE oldB = oldColor.b;
    BYTE oldG = oldColor.g;
    BYTE oldR = oldColor.r;

    BYTE newB = newColor.b;
    BYTE newG = newColor.g;
    BYTE newR = newColor.r;

    // 6. 遍历像素进行替换
    // 指针步进为4 (32位)
    BYTE* pPixel = bits.data();
    int totalPixels = width * height;

    for (int i = 0; i < totalPixels; ++i) {
        // 内存布局通常为: B, G, R, A (或 Reserved)
        if (pPixel[0] == oldB && pPixel[1] == oldG && pPixel[2] == oldR) {
            pPixel[0] = newB;
            pPixel[1] = newG;
            pPixel[2] = newR;
            // Alpha通道通常保持不变
        }
        pPixel += 4;
    }

    // 7. 将修改后的数据写回位图
    SetDIBits(m_hMemDC, m_hCacheBitmap, 0, height, bits.data(), &bi, DIB_RGB_COLORS);
}

// 核心方法：更新缓存位图
void Bronzeware::UpdatePatternBitmap() {
    // 1. 计算所有花纹的包围盒
    if (patterns.empty()) return;

    int minX = INT_MAX, minY = INT_MAX;
    int maxX = INT_MIN, maxY = INT_MIN;

    // 遍历所有花纹找到最大范围
    for (const auto& pat : patterns) {
        auto rect = pat->getBoundingRect(); // 假设 BSpline 实现了 getBoundingRect
        if (rect.size() >= 4) {
            minX = std::min(minX, rect[0]);
            minY = std::min(minY, rect[1]);
            maxX = std::max(maxX, rect[2]);
            maxY = std::max(maxY, rect[3]);
        }
    }

    // 稍微扩大一点范围以防止边缘被切
    int padding = 5;
    minX -= padding; minY -= padding;
    maxX += padding; maxY += padding;
    int newW = maxX - minX;
    int newH = maxY - minY;

    if (newW <= 0 || newH <= 0) return;

    // 2. 初始化或重建位图（如果尺寸不够大）
    // 注意：为了简单，这里每次都重建。如果追求极致，可以只在变大时重建。
    CleanupCache(); // 先清理旧的

    HDC hScreenDC = GetDC(NULL); // 获取屏幕DC用于创建兼容位图
    m_hMemDC = CreateCompatibleDC(hScreenDC);
    m_hCacheBitmap = CreateCompatibleBitmap(hScreenDC, newW, newH);
    m_hOldBitmap = (HBITMAP)SelectObject(m_hMemDC, m_hCacheBitmap);
    ReleaseDC(NULL, hScreenDC);

    // 更新位置信息
    m_cacheX = minX;
    m_cacheY = minY;
    m_cacheW = newW;
    m_cacheH = newH;

    // 3. 填充透明背景色
    HBRUSH hBr = CreateSolidBrush(TRANSPARENT_COLOR);
    RECT rc = { 0, 0, newW, newH };
    FillRect(m_hMemDC, &rc, hBr);
    DeleteObject(hBr);

    // 4. 绘制所有花纹到内存DC
    // 关键：我们需要把花纹“平移”到位图的局部坐标系 (0,0) 开始绘制
    // 技巧：直接修改 DC 的原点 (Viewport Origin)
    SetViewportOrgEx(m_hMemDC, -m_cacheX, -m_cacheY, NULL);

    for (const auto& pat : patterns) {
        pat->draw(m_hMemDC); // 调用 BSpline 自己的绘制方法
    }

    // 恢复原点（好习惯，虽然后面不怎么用了）
    SetViewportOrgEx(m_hMemDC, 0, 0, NULL);
}


vector<int> Bronzeware::getCentroid() const {
    if (contours.empty()) return createHomogeneousPoint(0, 0);
    return contours[0]->getCentroid();
}

// 直接调用对象的成员方法
void Bronzeware::translate(int dx, int dy, const vector<int>& pivot) {
    for (auto& contour : contours) {
        if (contour) contour->translate(dx, dy, pivot);
    }
    for (auto& pattern : patterns) {
        if (pattern) pattern->translate(dx, dy, pivot);
    }
    if (topLine) topLine->translate(dx, dy, pivot);
    if (bottomLine) bottomLine->translate(dx, dy, pivot);
}

void Bronzeware::rotate(float angle, const vector<int>& pivot) {
    for (auto& contour : contours) {
        if (contour) contour->rotate(angle, pivot);
    }
    for (auto& pattern : patterns) {
        if (pattern) pattern->rotate(angle, pivot);
    }
    if (topLine) topLine->rotate(angle, pivot);
    if (bottomLine) bottomLine->rotate(angle, pivot);
}

void Bronzeware::scale(float sx, float sy, const vector<int>& pivot) {
    for (auto& contour : contours) {
        if (contour) contour->scale(sx, sy, pivot);
    }
    for (auto& pattern : patterns) {
        if (pattern) pattern->scale(sx, sy, pivot);
    }
    if (topLine) topLine->scale(sx, sy, pivot);
    if (bottomLine) bottomLine->scale(sx, sy, pivot);
}

vector<vector<int>> Bronzeware::getControlPoints() const {
    return getAllControlPoints();
}

bool Bronzeware::isSelected(int mouseX, int mouseY) const {
    return isPointInsideContour(mouseX, mouseY);
}

vector<int> Bronzeware::getBoundingRect() const {
    return {};
}

shared_ptr<Primitive> Bronzeware::clip(const ClippingWindow& window) const {
    return nullptr;
}

string Bronzeware::getType() const {
    return "BronzeWare";
}

void Bronzeware::update(int mouse_x, int mouse_y) {
    if (!contours.empty() && contours.back()) {
        contours.back()->update(mouse_x, mouse_y);
    }
}

void Bronzeware::setTopLine(const std::vector<int>& start, const std::vector<int>& end) {
    topLine = std::make_unique<Line>(start, end, color, lineWidth, lineStyle, fillColor);
}

void Bronzeware::setBottomLine(const std::vector<int>& start, const std::vector<int>& end) {
    bottomLine = std::make_unique<Line>(start, end, color, lineWidth, lineStyle, fillColor);
}

std::vector<POINT> Bronzeware::getContourPolygon() const {
    std::vector<POINT> polygon;

    // 左侧轮廓 - 使用 getSamplePoints 获取贝塞尔曲线上的实际点
    if (!contours.empty() && contours[0]) {
        auto leftSamples = contours[0]->getSamplePoints();
        // 将采样点添加到多边形中
        for (const auto& pt : leftSamples) {
            polygon.push_back(pt);
        }
    }

    // 右侧轮廓 - 使用 getSamplePoints
    if (contours.size() > 1 && contours[1]) {
        auto rightSamples = contours[1]->getSamplePoints();
        // 逆序添加右侧采样点，以形成闭合回路（左下->左上->右上->右下）
        // 注意：这里假设 contours[0] 是左边，contours[1] 是右边
        // 并且 getSamplePoints 返回的顺序是从上到下或从下到上一致的
        // 通常贝塞尔曲线定义是从上到下，所以右侧逆序是从下到上回到原点
        for (auto it = rightSamples.rbegin(); it != rightSamples.rend(); ++it) {
            polygon.push_back(*it);
        }
    }

    return polygon;
}

bool Bronzeware::isPointInContourPolygon(int x, int y) const {
    auto polygon = getContourPolygon();
    if (polygon.size() < 3) return false;

    bool inside = false;
    int n = polygon.size();
    for (int i = 0, j = n - 1; i < n; j = i++) {
        if (((polygon[i].y > y) != (polygon[j].y > y)) &&
            (x < (polygon[j].x - polygon[i].x) * (y - polygon[i].y) / (polygon[j].y - polygon[i].y) + polygon[i].x)) {
            inside = !inside;
        }
    }
    return inside;
}

bool Bronzeware::isPointInsideContour(int x, int y) const {
    return isPointInContourPolygon(x, y);
}

void Bronzeware::updateSelCP(int target, int x, int y) {
    auto allPoints = getAllControlPoints();

    if (target < 0 || target >= allPoints.size()) {
        return;
    }

    int currentIndex = 0;

    // 更新左侧轮廓控制点
    if (contours.size() > 0 && contours[0]) {
        auto leftPoints = contours[0]->getControlPoints();
        if (target < currentIndex + leftPoints.size()) {
            int localIndex = target - currentIndex;
            contours[0]->updateSelCP(localIndex, x, y);
            // 更新成功后自动更新直线端点
            updateLineEndpointsFromContours();
            return;
        }
        currentIndex += leftPoints.size();
    }

    // 更新右侧轮廓控制点
    if (contours.size() > 1 && contours[1]) {
        auto rightPoints = contours[1]->getControlPoints();
        if (target < currentIndex + rightPoints.size()) {
            int localIndex = target - currentIndex;
            contours[1]->updateSelCP(localIndex, x, y);
            // 更新成功后自动更新直线端点
            updateLineEndpointsFromContours();
            return;
        }
        currentIndex += rightPoints.size();
    }
}

vector<vector<int>> Bronzeware::getAllControlPoints() const {
    vector<vector<int>> allPoints;

    // 获取左侧轮廓控制点
    if (!contours.empty() && contours[0]) {
        auto leftPoints = contours[0]->getControlPoints();
        allPoints.insert(allPoints.end(), leftPoints.begin(), leftPoints.end());
    }

    // 获取右侧轮廓控制点  
    if (contours.size() > 1 && contours[1]) {
        auto rightPoints = contours[1]->getControlPoints();
        allPoints.insert(allPoints.end(), rightPoints.begin(), rightPoints.end());
    }

    return allPoints;
}

// 根据轮廓曲线更新顶端和底端直线端点
void Bronzeware::updateLineEndpointsFromContours() {
    if (contours.size() >= 2 && contours[0] && contours[1]) {
        auto leftPoints = contours[0]->getControlPoints();
        auto rightPoints = contours[1]->getControlPoints();

        if (!leftPoints.empty() && !rightPoints.empty()) {
            // 顶端直线 - 连接第一个控制点
            setTopLine(leftPoints[0], rightPoints[0]);

            // 底端直线 - 连接最后一个控制点  
            setBottomLine(leftPoints.back(), rightPoints.back());
        }
    }
}

void Bronzeware::ChangeColor(Color newColor) {
    // 更新自身的颜色属性
    Color oldPatternColor = this->color;
    this->setColor(newColor);

    // 更新所有轮廓的颜色
    for (auto& contour : contours) {
        if (contour) contour->setColor(newColor);
    }
    // 更新直线的颜色
    if (topLine) topLine->setColor(newColor);
    if (bottomLine) bottomLine->setColor(newColor);

    // 如果花纹也要变色（通常花纹颜色深一点）
    Color patternColor = newColor;
    patternColor.r = patternColor.r;
    patternColor.g = patternColor.g;
    patternColor.b = patternColor.b;

    for (auto& pattern : patterns) {
        if (pattern) pattern->setColor(patternColor);
    }

    if (m_hMemDC && m_hCacheBitmap) {
        ReplaceCacheColor(oldPatternColor, patternColor);
    }
    else {
        // 如果没有缓存，那就按老规矩（或者什么都不做，等Draw的时候Lazy Load）
        UpdatePatternBitmap();
    }
}

void Bronzeware::SetFillColor(Color newFill) {
    this->setFillColor(newFill);
    // 轮廓通常不填充，或者填充色为newFill
    for (auto& contour : contours) {
        if (contour) contour->setFillColor(newFill);
    }
}