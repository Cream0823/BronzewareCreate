// 图元管理器：负责图元管理、分层和光栅化
#include "PrimitiveManager.h"
#include "graphics_primitives.h"
#include <vector>

void PrimitiveManager::InitBuffer(HWND hwnd) {
    RECT rc;
    GetClientRect(hwnd, &rc);
    int w = rc.right - rc.left;
    int h = rc.bottom - rc.top;
    if (w <= 0 || h <= 0)
        return;

    // 释放旧缓冲区
    Cleanup();

    // 创建新缓冲区
    HDC hdc = GetDC(hwnd);
    backBuffer = CreateCompatibleBitmap(hdc, w, h);
    bufferDC = CreateCompatibleDC(hdc);

    // 初始化缓冲区为白色
    HGDIOBJ oldBmp = SelectObject(bufferDC, backBuffer);
    HBRUSH bg = CreateSolidBrush(RGB(255, 255, 255));
    FillRect(bufferDC, &rc, bg);
    SelectObject(bufferDC, oldBmp);

    // 初始化背景缓冲区
    backgroundBuffer = CreateCompatibleBitmap(hdc, w, h);
    HDC backgroundDCTemp = CreateCompatibleDC(bufferDC);
    HGDIOBJ oldBackgroundBmp = SelectObject(backgroundDCTemp, backgroundBuffer);
    FillRect(backgroundDCTemp, &rc, bg);



    // 清理临时资源
    ReleaseDC(hwnd, hdc);
    DeleteObject(bg);
    SelectObject(backgroundDCTemp, oldBackgroundBmp); // 恢复选中状态
    DeleteDC(backgroundDCTemp); // 释放临时DC

    bufferSize = { w, h };
    SelectObject(bufferDC, oldBmp); // 选回原始位图
}

void PrimitiveManager::Cleanup() {
    if (backBuffer) {
        DeleteObject(backBuffer);
        backBuffer = nullptr;
    }
    if (bufferDC) {
        DeleteDC(bufferDC);
        bufferDC = nullptr;
    }
    bufferSize = { 0, 0 };
}

void PrimitiveManager::AddPrimitive(std::unique_ptr<Primitive> prim) {
    primitives.push_back(std::move(prim));
}

void PrimitiveManager::AddTempReference(Primitive* p) {
    if (p) {
        tempReferences.push_back(p);
    }
}

int PrimitiveManager::GetBufferWidth()
{
    return bufferSize.cx;
}

int PrimitiveManager::GetBufferHeight()
{
    return bufferSize.cy;
}

void PrimitiveManager::ClearPrimitives() { primitives.clear(); }

void PrimitiveManager::AddTempPrimitive(std::unique_ptr<Primitive> tempPrim) {
    tempPrimitives.push_back(std::move(tempPrim));
}

void PrimitiveManager::ClearTempPrimitives() { tempPrimitives.clear(); }

void PrimitiveManager::CommitTempPrimitives() {
    for (auto& temp : tempPrimitives) {
        primitives.push_back(std::move(temp));
    }
    tempPrimitives.clear();
}

const std::vector<std::unique_ptr<Primitive>>&
PrimitiveManager::GetTempPrimitives() const {
    return tempPrimitives;
}

void PrimitiveManager::Rasterize() {
    if (!bufferDC || !backBuffer)
        return;
    HGDIOBJ oldBmp = SelectObject(bufferDC, backBuffer);

    // 1. 【关键】首先将整个背景填充为白色 (制作中间的白色画布)
        // 无论是否有背景图，先把底色刷白
    RECT rc = { 0, 0, bufferSize.cx, bufferSize.cy };
    HBRUSH whiteBrush = CreateSolidBrush(RGB(255, 255, 255));
    FillRect(bufferDC, &rc, whiteBrush);

    // 2. 如果有背景图，在白色画布之上绘制顶部和底部的滚动条
    if (m_hasBgImage) {
        DrawScrollingBackground(bufferDC, bufferSize.cx, bufferSize.cy);
    }

    // 定义中间矩形：顶部避开 imgH，底部避开 imgH
    RECT middleRect;
    middleRect.left = 0;
    middleRect.right = bufferSize.cx;
    middleRect.top = 200; // 从上边框下方开始


   middleRect.bottom = 600; // 窗口太小，就不留底边了，防止交叉

    // 执行填充：这块区域变成了“白色画布”
    FillRect(bufferDC, &middleRect, whiteBrush);
    DeleteObject(whiteBrush);

    // 绘制裁剪窗口
    vector<vector<int>> clipWindowVertices = clipWindow.getVertices();
    for (size_t i = 0; i < clipWindowVertices.size(); ++i) {
        const auto& v1 = clipWindowVertices[i];
        const auto& v2 = clipWindowVertices[(i + 1) % clipWindowVertices.size()];
        Line edge(v1, v2, Color{ 125,125,125 }, 1, DASH_DOT);
        edge.draw(bufferDC);
    }

    // 绘制正式图元
    for (const auto& prim : primitives) {
        if (prim->getType() == "Line")
        {
            //prim->draw(bufferDC);
            const Line* line = dynamic_cast<const Line*>(prim.get());
            if (line) {  // 若启用裁剪
                // 调用Line自带的clip方法获取裁剪后的直线
                auto clippedLine = line->clip(clipWindow);
                if (clippedLine) {  // 裁剪后直线有效
                    clippedLine->draw(bufferDC);  // 绘制裁剪后的直线
                }
                // 裁剪后无效则不绘制
            }
            //else {
            //    // 未启用裁剪或转换失败，直接绘制原图元
            //    prim->draw(bufferDC);
            //}
        }
        else
        {
            prim->draw(bufferDC);
        }
    }
    // 绘制临时引用的图元
    for (auto p : tempReferences) {
        if (p) p->draw(bufferDC);
    }
    // 绘制临时图元
    for (const auto& tempPrim : tempPrimitives) {
        tempPrim->draw(bufferDC);
    }


    SelectObject(bufferDC, oldBmp);
}

void PrimitiveManager::SeedFill(int x, int y, Color fillColor) {
    if (!bufferDC || !backBuffer)
        return;
    //创建背景DC
    HDC backgroundDC = CreateCompatibleDC(bufferDC);
    if (!backgroundDC) return;
    //将Buffer选入HDC
    HGDIOBJ oldBmp = SelectObject(bufferDC, backBuffer);
    HGDIOBJ oldBackgroundBmp = SelectObject(backgroundDC, backgroundBuffer);
    SeedFiller::fill(bufferDC, backgroundDC, x, y, RGB(fillColor.r, fillColor.g, fillColor.b));
    //清除资源
    SelectObject(bufferDC, oldBmp);
    SelectObject(backgroundDC, oldBackgroundBmp);
    DeleteDC(backgroundDC);
}

void PrimitiveManager::RebuildClipWindow(const std::vector<std::vector<int>>& vertices)
{
    clipWindow.setVertices(vertices);
}

void PrimitiveManager::ClearBackground()
{
    // 初始化背景缓冲区
    HDC backgroundDCTemp = CreateCompatibleDC(bufferDC);
    HGDIOBJ oldBackgroundBmp = SelectObject(backgroundDCTemp, backgroundBuffer);
    RECT rc;
    rc.left = 0;
    rc.top = 0;
    rc.right = bufferSize.cx;  // 位图宽度
    rc.bottom = bufferSize.cy; // 位图高度
    HBRUSH bg = CreateSolidBrush(RGB(255, 255, 255));
    FillRect(backgroundDCTemp, &rc, bg);
    SelectObject(backgroundDCTemp, oldBackgroundBmp); // 恢复选中状态
    DeleteDC(backgroundDCTemp); // 释放临时DC
    DeleteObject(bg);
}

void PrimitiveManager::RotateLastPrimitive(float angle) {
    if (primitives.empty())
        return;
    primitives.back()->rotate(angle, primitives.back()->getCentroid());
}

void PrimitiveManager::ScaleLastPrimitive(float sx, float sy) {
    if (primitives.empty())
        return;
    primitives.back()->scale(sx, sy, primitives.back()->getCentroid());
}

void PrimitiveManager::TranslateLastPrimitive(float dx, float dy) {
    if (primitives.empty())
        return;
    primitives.back()->translate(dx, dy);
}

void PrimitiveManager::UpdateTempPrimitives(int mouse_x, int mouse_y) {
    for (const auto& tempPrim : tempPrimitives) {
        tempPrim->update(mouse_x, mouse_y);
    }
}

void PrimitiveManager::BlitTo(HDC hdc, const RECT& destRect) {
    if (!backBuffer || !bufferDC)
        return;
    HGDIOBJ oldBmp = SelectObject(bufferDC, backBuffer);
    BitBlt(hdc, destRect.left, destRect.top, destRect.right - destRect.left,
        destRect.bottom - destRect.top, bufferDC, 0, 0, SRCCOPY);
    SelectObject(bufferDC, oldBmp);
}

void PrimitiveManager::SplicePrimitives(const std::vector<int>& list, int edge1, int edge2, float point1, float point2)
{
    if (edge1 == 0 || edge2 == 0)
        return;
    vector<vector<int>> controlPoints1 = primitives[list[0]]->getControlPoints();
    vector<vector<int>> controlPoints2 = primitives[list[1]]->getControlPoints();
    edge1 = edge1 % controlPoints1.size();
    edge2 = edge2 % controlPoints2.size();
    if (edge1 == 0)
        edge1 = controlPoints1.size();
    if (edge2 == 0)
        edge2 = controlPoints2.size();
    if (point1 < 0.0) point1 = 0.0;
    if (point1 > 1.0) point1 = 1.0;
    if (point2 < 0.0) point2 = 0.0;
    if (point2 > 1.0) point2 = 1.0;
    //获取第一个多边形拼接点坐标
    vector<int> splicePoint1;

    splicePoint1.push_back(((controlPoints1[edge1 - 1])[0] * (1 - point1)) + controlPoints1[edge1 % controlPoints1.size()][0] * point1);
    splicePoint1.push_back(((controlPoints1[edge1 - 1])[1] * (1 - point1)) + controlPoints1[edge1 % controlPoints1.size()][1] * point1);
    //获取第二个多边形拼接点坐标
    vector<int> splicePoint2;
    splicePoint2.push_back(((controlPoints2[edge2 - 1])[0] * (1 - point2)) + controlPoints2[edge2 % controlPoints2.size()][0] * point2);
    splicePoint2.push_back(((controlPoints2[edge2 - 1])[1] * (1 - point2)) + controlPoints2[edge2 % controlPoints2.size()][1] * point2);

    vector<int> delta;
    delta.push_back(splicePoint1[0] - splicePoint2[0]);
    delta.push_back(splicePoint1[1] - splicePoint2[1]);

    vector<int> rotatedCenter = splicePoint2;  // 旋转中心就是重合的拼接点
    // 第一个多边形边的方向向量（不变）
    int dx1 = controlPoints1[edge1 - 1][0] - controlPoints1[edge1 % controlPoints1.size()][0];
    int dy1 = controlPoints1[edge1 - 1][1] - controlPoints1[edge1 % controlPoints1.size()][1];

    int dx2 = controlPoints2[edge2 - 1][0] - controlPoints2[edge2 % controlPoints2.size()][0];
    int dy2 = controlPoints2[edge2 - 1][1] - controlPoints2[edge2 % controlPoints2.size()][1];

    // 计算两条边与x轴的夹角（弧度）
    float angle1 = atan2f(dy1, dx1);  // 第一条边的目标角度
    float angle2 = atan2f(dy2, dx2);

    // 计算需要旋转的角度（角度差），转换为角度制（假设rotate函数接受角度制）
    float rotateAngle = ((angle1 - angle2) * 180.0f / M_PI + 180);
    primitives[list[1]]->rotate(rotateAngle, rotatedCenter);
    primitives[list[1]]->translate(delta[0], delta[1]);
    //primitives[0]->translate(50, 50);
}

void PrimitiveManager::Clear()
{
    ClearPrimitives();
    ClearTempPrimitives();
    ClearBackground();
    tempReferences.clear(); // 【新增】只需清空指针列表，不销毁对象本身
}

// 选中功能
int PrimitiveManager::GetHittedPrim(int mouse_x, int mouse_y) {
    for (int i = primitives.size() - 1; i >= 0; i--) {
        if (primitives[i]->isSelected(mouse_x, mouse_y)) {
            return i;
        }
    }
    return -1;
}

int PrimitiveManager::GetHittedTempPrim(int mouse_x, int mouse_y) {
    for (int i = tempPrimitives.size() - 1; i >= 0; i--) {
        if (tempPrimitives[i]->isSelected(mouse_x, mouse_y)) {
            return i;
        }
    }
    return -1;
}

std::vector<int> PrimitiveManager::GetBoundingRect(std::vector<int> list) {
    int minX = INT_MAX, minY = INT_MAX;
    int maxX = INT_MIN, maxY = INT_MIN;

    enum { MINX, MINY, MAXX, MAXY };

    for (int idx : list) {
        std::vector<int> bounding = primitives[idx]->getBoundingRect();

        minX = min(minX, bounding[MINX]);
        minY = min(minY, bounding[MINY]);
        maxX = max(maxX, bounding[MAXX]);
        maxY = max(maxY, bounding[MAXY]);
    }
    return { minX, minY, maxX, maxY };
}

void PrimitiveManager::transSelectedDirect(int option,
    const std::vector<int>& list,
    const std::vector<int>& startP,
    const std::vector<int>& endP,
    const Focus& focus) {
    switch (option) {
    case MOVE: {
        this->translateSelected(list, endP[0] - startP[0], endP[1] - startP[1]);
        break;
    }
    case ROTATE: {
        float px = (focus.minX + focus.maxX) / 2.0f;
        float py = (focus.minY + focus.maxY) / 2.0f;
        float dx = startP[0] - px;
        float dy = startP[1] - py;
        float dx2 = endP[0] - px;
        float dy2 = endP[1] - py;
        float a = acos(dy / sqrt(dx * dx + dy * dy));
        float b = acos(dy2 / sqrt(dx2 * dx2 + dy2 * dy2));
        this->rotateSelected(list, -1.0f * (b - a) / M_PI * 180.0f,
            { (int)round(px), (int)round(py) });
        break;
    }
    case SCALE_LD:
    case SCALE_LU:
    case SCALE_RD:
    case SCALE_RU: {
        int x0 = controlBlock[5 - option][0];
        int y0 = controlBlock[5 - option][1];
        int endx = endP[0] - x0;
        int endy = endP[1] - y0;
        int startx = startP[0] - x0;
        int starty = startP[1] - y0;
        this->scaleSelected(list, endx / (float)startx, endy / (float)starty,
            { x0, y0 });
    }; break;
    }
}

void PrimitiveManager::translateSelected(const std::vector<int>& list, int dx,
    int dy) {
    for (int e : list) {
        primitives[e]->translate(dx, dy);
    }
}

void PrimitiveManager::rotateSelected(const std::vector<int>& list, float angle,
    const std::vector<int>& pivot) {
    for (int e : list) {
        primitives[e]->rotate(angle, pivot);
    }
}
void PrimitiveManager::rotateSelected(const int& target, float angle) {
    std::vector<int> pivot = primitives[target]->getCentroid();
    primitives[target]->rotate(angle, pivot);
}

void PrimitiveManager::scaleSelected(const std::vector<int>& list, float sx,
    float sy, const std::vector<int>& pivot) {
    for (int e : list) {
        primitives[e]->scale(sx, sy, pivot);
    }
}
void PrimitiveManager::scaleSelected(const int& target, float sx, float sy) {
    std::vector<int> pivot = primitives[target]->getCentroid();
    primitives[target]->scale(sx, sy, pivot);
}

void PrimitiveManager::DeleteSelected(const int& target)
{
    primitives.erase(primitives.begin() + target);
}

void PrimitiveManager::DeleteSelected(std::vector<int> list)
{
    // 从后往前删除，避免索引错乱
    sort(list.begin(), list.end());
    for (int i = list.size() - 1; i >= 0; --i) {
        primitives.erase(primitives.begin() + list[i]);
    }
}

string PrimitiveManager::getType(const int& target) const {
    return primitives[target]->getType();
}

std::vector<std::vector<int>>
PrimitiveManager::getControlPoints(const int& target) const {
    return primitives[target].get()->getControlPoints();
}

void PrimitiveManager::LoadBackgroundImage(const std::wstring& filepath) {
    if (!m_bgImage.IsNull()) {
        m_bgImage.Destroy();
    }
    HRESULT hr = m_bgImage.Load(filepath.c_str());
    if (SUCCEEDED(hr)) {
        OutputDebugString(L"Successful Load\n"); // 在VS的"输出"窗口查看
        m_hasBgImage = true;
    }
    else  OutputDebugString(L"Failed to Load\n"); // 在VS的"输出"窗口查看
}

void PrimitiveManager::UpdateBackgroundScroll() {
    if (!m_hasBgImage) return;
    m_bgScrollX += m_bgSpeed;
    // 如果滚动超过图片宽度，重置，防止整数溢出
    if (m_bgScrollX >= m_bgImage.GetWidth()) {
        m_bgScrollX = 0;
    }
}

void PrimitiveManager::DrawScrollingBackground(HDC hdc, int width, int height) {
    // 1. 安全检查：确保图片已加载
    if (!m_hasBgImage || m_bgImage.IsNull()) return;

    int imgW = m_bgImage.GetWidth();
    int imgH = m_bgImage.GetHeight();

    // 2. 计算起始位置
    int x = -m_bgScrollX;

    // 3. 循环绘制（使用 BitBlt 代替 AlphaBlend）
    // SRCCOPY 表示直接拷贝源像素，不进行混合
    while (x < width) {
        // 绘制顶部条
        m_bgImage.BitBlt(hdc, x, 0, imgW, imgH, 0, 0, SRCCOPY);



        x += imgW;
    }
}