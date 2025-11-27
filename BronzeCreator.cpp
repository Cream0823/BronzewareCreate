#include "BronzeCreator.h"
#include <windows.h>
#include <windowsx.h>
#include <commctrl.h>
#include <algorithm>
#include <vector>

using namespace std;

// =========================================================
// 静态辅助函数：几何计算与裁剪算法
// =========================================================

// 计算两条线段 p1-p2 和 p3-p4 的交点
// 返回值：p1-p2 的参数 t (0.0 到 1.0)，如果不相交则返回 -1.0
static float GetSegmentIntersection(const std::vector<int>& p1, const std::vector<int>& p2,
    const std::vector<int>& p3, const std::vector<int>& p4) {
    long long x1 = p1[0], y1 = p1[1], x2 = p2[0], y2 = p2[1];
    long long x3 = p3[0], y3 = p3[1], x4 = p4[0], y4 = p4[1];
    long long denom = (y4 - y3) * (x2 - x1) - (x4 - x3) * (y2 - y1);
    if (denom == 0) return -1.0f; // 平行

    float ua = (float)((x4 - x3) * (y1 - y3) - (y4 - y3) * (x1 - x3)) / denom;
    float ub = (float)((x2 - x1) * (y1 - y3) - (y2 - y1) * (x1 - x3)) / denom;

    // 只有当两个参数都在 [0, 1] 范围内时才认为线段相交
    if (ua >= 0.0f && ua <= 1.0f && ub >= 0.0f && ub <= 1.0f) {
        return ua;
    }
    return -1.0f;
}

// 将 B样条 裁剪到 青铜器轮廓内
// 返回值：位于轮廓内的线段列表（每个线段由一系列点组成）
static std::vector<std::vector<std::vector<int>>> ClipBSplineToContour(const BSpline& pattern, const Bronzeware& bronze) {
    std::vector<std::vector<std::vector<int>>> resultSegments;

    // 获取青铜器轮廓多边形（无论是否剔除，后续都需要用到，所以先获取）
    auto contourPoly = bronze.getContourPolygon();
    if (contourPoly.size() < 3) return resultSegments;

    // 计算轮廓的包围盒
    int cMinX = INT_MAX, cMinY = INT_MAX;
    int cMaxX = INT_MIN, cMaxY = INT_MIN;

    for (const auto& pt : contourPoly) {
        if (pt.x < cMinX) cMinX = pt.x;
        if (pt.x > cMaxX) cMaxX = pt.x;
        if (pt.y < cMinY) cMinY = pt.y;
        if (pt.y > cMaxY) cMaxY = pt.y;
    }

    // 获取花纹的包围盒
    std::vector<int> pRect = pattern.getBoundingRect();
    if (pRect.size() < 4) return resultSegments;

    // 获取 B样条的采样点（近似为多段线）
    auto samplePoints = pattern.getSamplePoints();
    if (samplePoints.size() < 2) return resultSegments;


    // 构建轮廓边列表
    std::vector<std::vector<int>> edges;
    for (size_t i = 0; i < contourPoly.size(); ++i) {
        edges.push_back({ (int)contourPoly[i].x, (int)contourPoly[i].y });
    }

    std::vector<std::vector<int>> currentSegment;

    // 3. 遍历样条的每一段，进行裁剪
    for (size_t i = 0; i < samplePoints.size() - 1; ++i) {
        std::vector<int> p1 = samplePoints[i];
        std::vector<int> p2 = samplePoints[i + 1];

        // 寻找当前样条线段与所有轮廓边的交点
        std::vector<float> tValues;
        tValues.push_back(0.0f);
        tValues.push_back(1.0f);

        for (size_t j = 0; j < edges.size(); ++j) {
            std::vector<int> e1 = edges[j];
            std::vector<int> e2 = edges[(j + 1) % edges.size()];
            float t = GetSegmentIntersection(p1, p2, e1, e2);
            // 避免端点处的浮点误差，稍微收缩范围
            if (t > 0.0001f && t < 0.9999f) {
                tValues.push_back(t);
            }
        }
        std::sort(tValues.begin(), tValues.end());

        // 处理被交点分割的子线段
        for (size_t k = 0; k < tValues.size() - 1; ++k) {
            float tStart = tValues[k];
            float tEnd = tValues[k + 1];
            if (tEnd - tStart < 1e-5f) continue;

            // 检查子线段的中点是否在轮廓内
            float tMid = (tStart + tEnd) / 2.0f;
            int midX = p1[0] + (int)((p2[0] - p1[0]) * tMid);
            int midY = p1[1] + (int)((p2[1] - p1[1]) * tMid);

            if (bronze.isPointInContourPolygon(midX, midY)) {
                // 在内部，添加到当前线段
                std::vector<int> ptStart = {
                    p1[0] + (int)((p2[0] - p1[0]) * tStart),
                    p1[1] + (int)((p2[1] - p1[1]) * tStart)
                };
                std::vector<int> ptEnd = {
                    p1[0] + (int)((p2[0] - p1[0]) * tEnd),
                    p1[1] + (int)((p2[1] - p1[1]) * tEnd)
                };

                if (currentSegment.empty()) {
                    currentSegment.push_back(ptStart);
                    currentSegment.push_back(ptEnd);
                }
                else {
                    // 连续性检查：如果新起点与上一段终点非常接近，直接添加终点
                    // 否则说明有跳跃（理论上这里应该是连续的，除非刚好切过顶点）
                    currentSegment.push_back(ptEnd);
                }
            }
            else {
                // 在外部，结束当前线段的记录
                if (!currentSegment.empty()) {
                    resultSegments.push_back(currentSegment);
                    currentSegment.clear();
                }
            }
        }
    }
    // 处理最后剩余的线段
    if (!currentSegment.empty()) {
        resultSegments.push_back(currentSegment);
    }

    return resultSegments;
}


// =========================================================
// BronzewareCreator 类方法实现
// =========================================================

// --- 新增：实现 InitPatterns ---
void BronzewareCreator::InitPatterns() {
    availablePatterns.clear();

    // 1. 窃曲纹 (ComplexPatternGroup 已在头文件中定义)
    availablePatterns.push_back({ L"窃曲纹", qieQuPattern });

    // 2. 中式回文 (来自 SafePatterns.h)
    availablePatterns.push_back({ L"重环纹", { echoLoopPattern } });

    // 3. 复杂回文波 (来自 SafePatterns.h)
    availablePatterns.push_back({ L"龙纹", { longPattern } });

    // 4. 规则回文 (来自 SafePatterns.h)
    availablePatterns.push_back({ L"凸纹", { cp_huiwen } });

    // 5. 波浪曲线 (来自 SafePatterns.h)
    availablePatterns.push_back({ L"波浪纹", { cp_wave } });

    // 6. 直线
    availablePatterns.push_back({ L"直线", { wave3 } });
}

// --- 新增：设置和获取花纹信息 ---
void BronzewareCreator::SetPatternIndex(int index) {
    if (index >= 0 && index < availablePatterns.size()) {
        currentPatternIndex = index;
        // 如果正在放置中，重置状态以应用新花纹
        if (stat == Carving && isPlacingPatternGroup) {
            currentPatternGroup.clear();
            isPlacingPatternGroup = false;
            UpdateModel();
        }
    }
}

std::wstring BronzewareCreator::GetPatternName(int index) const {
    if (index >= 0 && index < availablePatterns.size()) {
        return availablePatterns[index].name;
    }
    return L"";
}

void BronzewareCreator::Initialize(HWND hwnd) {
    primManager.InitBuffer(hwnd);
    stat = Modeling;
    // 获取窗口客户区大小
    RECT clientRect;
    GetClientRect(hwnd, &clientRect);
    int centerX = clientRect.right / 2;
    int centerY = clientRect.bottom / 2;
    // 读入背景
    primManager.LoadBackgroundImage(L"Background.png");
    // 在建模阶段，初始化青铜器的控制点 - 使用4个控制点的简化版
    vector<vector<int>> leftBezierVertices, rightBezierVertices;
    int baseY = centerY;
    int leftBaseX = centerX - 150;
    int rightBaseX = centerX + 150;
    int height = 200; // 高度
    int width = 100;  // 宽度
    // 控制点 - 4个控制点的简化版
    leftBezierVertices = {
        {leftBaseX, baseY - height / 2},           // 左上角控制点1
        {leftBaseX, baseY - height / 4},      // 左上角控制点2
        {leftBaseX, baseY + height / 4},      // 左下角控制点1
        {leftBaseX, baseY + height / 2}            // 左下角控制点2
    };
    // 右侧控制点 - 4个控制点的简化版  
    rightBezierVertices = {
        {rightBaseX, baseY - height / 2},          // 右上角控制点1
        {rightBaseX, baseY - height / 4},     // 右上角控制点2
        {rightBaseX, baseY + height / 4},     // 右下角控制点1
        {rightBaseX, baseY + height / 2}           // 右下角控制点2
    };
    // 初始化青铜器
    const Color defaultColor(151, 106, 102);
    Bronzeware tempBronzewareObj(leftBezierVertices, rightBezierVertices, (97, 67, 64), 3, SOLID, defaultColor);
    bronzewares.push_back(tempBronzewareObj);
    // 初始化雕刻阶段专用变量
    currentPatternGroup.clear();
    isPlacingPatternGroup = false;
    // 初始化外范建模阶段
    selectedFan = -1;
    // 初始化控制点
    InitControlPointsForCurrentStat();
    // 初始化花纹样式
    InitPatterns();
    // 初始化显示青铜器
    UpdateModel();
}

void BronzewareCreator::UpdateModel()
{
    // 清空临时图元
    primManager.Clear();

    if (stat == Fan_Modeling) {

        // --- 绘制左外范 ---
        if (!leftFanShape.empty()) {
            Color fanColor(128, 128, 128); // 灰色
            if (leftFanShape.size() == 6) {
                std::vector<std::vector<int>> straightLine;
                straightLine.push_back(leftFanShape[1]); // 外下
                straightLine.push_back(leftFanShape[0]); // 外上

                // 2. 计算内侧曲线边
                // 使用 Curve 类来获取贝塞尔曲线的采样点
                std::vector<std::vector<int>> curveControls = { leftFanShape[2], leftFanShape[3], leftFanShape[4], leftFanShape[5] };
                primManager.AddPrimitive(std::make_unique<Bronzeware>(straightLine, curveControls, fanColor, 1, SOLID, fanColor));
            }
            else {
                // 初始矩形
                primManager.AddPrimitive(std::make_unique<polygon>(
                    leftFanShape, fanColor, 1, SOLID, fanColor
                ));
            }
        }

        // --- 绘制右外范 ---
        if (!rightFanShape.empty()) {
            Color fanColor(128, 128, 128);
            if (rightFanShape.size() == 6) {
                // 已制范：绘制3条直线 + 1条贝塞尔曲线
                // 点序：0:外上, 1:外下, 2:内下(曲线始), 3:C1, 4:C2, 5:内上(曲线终)

                if (rightFanShape.size() == 6) {
                    std::vector<std::vector<int>> straightLine;
                    straightLine.push_back(rightFanShape[1]); // 外下
                    straightLine.push_back(rightFanShape[0]); // 外上

                    // 2. 计算内侧曲线边
                    // 使用 Curve 类来获取贝塞尔曲线的采样点
                    std::vector<std::vector<int>> curveControls = { rightFanShape[2], rightFanShape[3], rightFanShape[4], rightFanShape[5] };
                    primManager.AddPrimitive(std::make_unique<Bronzeware>(straightLine, curveControls, fanColor, 1, SOLID, fanColor));
                }
            }
            else {
                // 初始矩形
                primManager.AddPrimitive(std::make_unique<polygon>(
                    rightFanShape, fanColor, 1, SOLID, fanColor));

            }
        }
    }

    // 添加青铜器正式图元 (现在会覆盖在外范之上)
    primManager.AddTempReference(&bronzewares[selectedBronzeware]);


    switch (stat)
    {
    case Modeling:
    {

        for (auto& controlPoint : controlPoints) {
            primManager.AddTempPrimitive(std::make_unique<ellipse>(controlPoint));
        }
        break;
    }
    case Carving:
    {
        if (isPlacingPatternGroup) {
            for (const auto& pattern : currentPatternGroup) {
                if (pattern) {
                    primManager.AddTempPrimitive(std::make_unique<BSpline>(
                        pattern->getControlPoints(), 50, 3,
                        pattern->getColor(), pattern->getLineWidth(), pattern->getLineStyle()
                    ));
                }
            }
        }
        break;
    }
    // Fan_Modeling 的绘制已移至上方
    case Fan_Modeling:
    case Melting:
    case Casting:
    {
        // 1. 绘制浇铸液体 (橙色)
        if (liquidLevel > 0) {
            Color liquidColor(255, 165, 0); // Orange
            // 冷却阶段透明度降低或高度降低


            int halfW = liquidWidth / 2;
            std::vector<std::vector<int>> liquidRect = {
                {liquidCenterX - halfW, liquidBaseY - liquidLevel},
                {liquidCenterX + halfW, liquidBaseY - liquidLevel},
                {liquidCenterX + halfW, liquidBaseY},
                {liquidCenterX - halfW, liquidBaseY}
            };
            // 液体作为临时多边形覆盖在模型上
            primManager.AddTempPrimitive(std::make_unique<polygon>(liquidRect, liquidColor, 1, SOLID, liquidColor));
        }

        // 2. 绘制桶
        if (!bucketShape.empty()) {
            Color bucketColor(169, 169, 169); // Gray
            auto tempBucket = std::make_unique<polygon>(bucketShape, bucketColor, 2, SOLID, bucketColor);

            // 应用旋转
            if (abs(bucketAngle) > 0.1f) {
                tempBucket->rotate(bucketAngle, bucketPivot);
            }

            // 绘制桶流出的液体线条
            if (castState == CAST_POURING || castState == CAST_FILLING) {
                Color flowColor(255, 165, 0);
                // 计算桶口位置 (假设 bucketShape[1] 是左上开口处)
                // 需要手动计算旋转后的点
                vector<int> spout = bucketShape[0]; // 假设索引0是倒水口
                Matrix3x3 rotMat = Matrix3x3::rotate(bucketAngle, bucketPivot);
                spout = transformPoint(spout, rotMat);

                // 画一条线垂直到液面
                int targetY = liquidBaseY - liquidLevel;
                primManager.AddTempPrimitive(std::make_unique<Line>(spout, vector<int>{spout[0], targetY}, flowColor, 1));
            }

            primManager.AddTempPrimitive(std::move(tempBucket));
        }

        // --- 绘制左外范 ---
        if (!leftFanShape.empty()) {
            Color fanColor(128, 128, 128); // 灰色
            if (leftFanShape.size() == 6) {
                std::vector<std::vector<int>> straightLine;
                straightLine.push_back(leftFanShape[1]); // 外下
                straightLine.push_back(leftFanShape[0]); // 外上

                // 2. 计算内侧曲线边
                // 使用 Curve 类来获取贝塞尔曲线的采样点
                std::vector<std::vector<int>> curveControls = { leftFanShape[2], leftFanShape[3], leftFanShape[4], leftFanShape[5] };
                primManager.AddTempPrimitive(std::make_unique<Bronzeware>(straightLine, curveControls, fanColor, 1, SOLID, fanColor));
            }
        }

        // --- 绘制右外范 ---
        if (!rightFanShape.empty()) {
            Color fanColor(128, 128, 128);
            if (rightFanShape.size() == 6) {
                // 已制范：绘制3条直线 + 1条贝塞尔曲线
                // 点序：0:外上, 1:外下, 2:内下(曲线始), 3:C1, 4:C2, 5:内上(曲线终)

                if (rightFanShape.size() == 6) {
                    std::vector<std::vector<int>> straightLine;
                    straightLine.push_back(rightFanShape[1]); // 外下
                    straightLine.push_back(rightFanShape[0]); // 外上

                    // 2. 计算内侧曲线边
                    // 使用 Curve 类来获取贝塞尔曲线的采样点
                    std::vector<std::vector<int>> curveControls = { rightFanShape[2], rightFanShape[3], rightFanShape[4], rightFanShape[5] };
                    primManager.AddTempPrimitive(std::make_unique<Bronzeware>(straightLine, curveControls, fanColor, 1, SOLID, fanColor));
                }
            }
        }
        break;
    }
    case Oxydizing:
        break;
    }
}

void BronzewareCreator::Rasterize(HDC hdc, const RECT& destRect)
{
    primManager.Rasterize();
    primManager.BlitTo(hdc, destRect);
}

bool BronzewareCreator::IsPointInPolygon(const std::vector<std::vector<int>>& poly, int x, int y) {
    if (poly.size() < 3) return false;
    // 简单的包围盒判断作为近似
    int minX = 10000, maxX = -10000, minY = 10000, maxY = -10000;
    for (const auto& p : poly) {
        if (p[0] < minX) minX = p[0];
        if (p[0] > maxX) maxX = p[0];
        if (p[1] < minY) minY = p[1];
        if (p[1] > maxY) maxY = p[1];
    }
    return (x >= minX && x <= maxX && y >= minY && y <= maxY);
}

void BronzewareCreator::OnMouseDown(LPARAM lParam)
{
    POINT mousePos;
    mousePos.x = GET_X_LPARAM(lParam);
    mousePos.y = GET_Y_LPARAM(lParam);
    switch (stat)
    {
    case Modeling:
    {
        // 建模阶段，检查是否点击了控制点
        for (size_t i = 0; i < controlPoints.size(); ++i) {
            if (controlPoints[i].isSelected(mousePos.x, mousePos.y)) {
                selectedPoint = i;
                break;
            }
        }
        break;
    }
    case Carving:
    {
        // 雕刻阶段，从当前位置开始预览放置图案组
        if (!isPlacingPatternGroup) {
            // 清空当前图案组
            currentPatternGroup.clear();

            // --- 修改：使用当前选中的花纹数据 ---
            if (currentPatternIndex >= availablePatterns.size()) return;
            const auto& targetPatternShapes = availablePatterns[currentPatternIndex].shapes;

            // 计算图案组的中心位置
            int groupCenterX = 0, groupCenterY = 0;
            int totalPoints = 0;
            for (const auto& patternPoints : targetPatternShapes) {
                for (const auto& point : patternPoints) {
                    groupCenterX += point[0];
                    groupCenterY += point[1];
                    totalPoints++;
                }
            }
            if (totalPoints > 0) {
                groupCenterX /= totalPoints;
                groupCenterY /= totalPoints;
            }

            // 根据不同设置缩放因子
            float scaleFactor = 0.15;
			if (currentPatternIndex == 0) { // 窃曲纹
				scaleFactor = 0.3f;
			}
			else if (currentPatternIndex == 1) { // 重环纹
				scaleFactor = 0.1f;
			}
			else if (currentPatternIndex == 2) { // 龙纹
				scaleFactor = 0.05f;
			}

                

            // 为图案组中的每个图案创建B样条
            for (const auto& patternPoints : targetPatternShapes) {
                // 计算平移后的控制点
                std::vector<std::vector<int>> translatedPoints;
                for (const auto& point : patternPoints) {
                    int x = mousePos.x + static_cast<int>((point[0] - groupCenterX) * scaleFactor);
                    int y = mousePos.y + static_cast<int>((point[1] - groupCenterY) * scaleFactor);
                    translatedPoints.push_back({ x, y });
                }
                // 创建B样条并添加到图案组
                auto pattern = std::make_unique<BSpline>(
                    translatedPoints, 50, 3,
                    Color(255, 0, 0), 2, SOLID, Color(255, 0, 0));
                currentPatternGroup.push_back(std::move(pattern));
            }
            isPlacingPatternGroup = true;
            UpdateModel();
        }
        break;
    }
    case Fan_Modeling:
    {
        // 检查是否点击了外范
        selectedFan = -1;
        if (IsPointInPolygon(leftFanShape, mousePos.x, mousePos.y)) {
            selectedFan = 0; // Left
        }
        else if (IsPointInPolygon(rightFanShape, mousePos.x, mousePos.y)) {
            selectedFan = 1; // Right
        }
        break;
    }
    case Casting:
    {
        if (castState == CAST_IDLE)
        {
            castState = CAST_POURING;
        }
        break;
    }
    default:
        break;
    }
}

bool BronzewareCreator::OnMouseMove(LPARAM lParam)
{
    POINT mousePos;
    mousePos.x = GET_X_LPARAM(lParam);
    mousePos.y = GET_Y_LPARAM(lParam);
    static POINT lastMousePos = mousePos; // 记录上一次位置用于计算delta
    int dx = mousePos.x - lastMousePos.x;
    int dy = mousePos.y - lastMousePos.y;
    lastMousePos = mousePos;

    switch (stat)
    {
    case Modeling:
    {
        if (selectedPoint != -1)
        {
            // 动态计算移动限制范围
            UpdateControlPointLimits();
            int newX = mousePos.x;
            int newY = mousePos.y;
            // 应用移动范围限制
            if (selectedPoint < controlPointLimits.size() / 2) {
                auto xLimit = controlPointLimits[selectedPoint * 2];
                auto yLimit = controlPointLimits[selectedPoint * 2 + 1];
                newX = max(xLimit.first, min(xLimit.second, newX));
                newY = max(yLimit.first, min(yLimit.second, newY));
            }
            // 获取当前所有控制点位置信息
            auto allPoints = bronzewares[selectedBronzeware].getAllControlPoints();
            if (allPoints.size() >= 8) {
                // 计算中线，取左边的第一个点和右边的第一个点的中间
                int centerLineX = (allPoints[0][0] + allPoints[4][0]) / 2;
                // 移动控制点
                controlPoints[selectedPoint].translate(
                    newX - controlPoints[selectedPoint].getCenter()[0],
                    newY - controlPoints[selectedPoint].getCenter()[1], {});
                // 更新青铜器形状
                bronzewares[selectedBronzeware].updateSelCP(selectedPoint,
                    controlPoints[selectedPoint].getCenter()[0],
                    controlPoints[selectedPoint].getCenter()[1]);
                // 对称变换，找到对称点并更新
                int symmetricPointIndex = -1;
                if (selectedPoint < 4) { // 左侧控制点 (0,1,2,3)
                    symmetricPointIndex = selectedPoint + 4; // 对应右侧控制点 (4,5,6,7)
                }
                else if (selectedPoint >= 4 && selectedPoint < 8) { // 右侧控制点 (4,5,6,7)
                    symmetricPointIndex = selectedPoint - 4; // 对应左侧控制点 (0,1,2,3)
                }
                if (symmetricPointIndex != -1 && symmetricPointIndex < controlPoints.size()) {
                    // 计算对称位置，基于中线对称
                    int symmetricX = 2 * centerLineX - newX;
                    int symmetricY = newY;
                    // 移动对称点
                    controlPoints[symmetricPointIndex].translate(
                        symmetricX - controlPoints[symmetricPointIndex].getCenter()[0],
                        symmetricY - controlPoints[symmetricPointIndex].getCenter()[1], {});
                    // 更新青铜器形状
                    bronzewares[selectedBronzeware].updateSelCP(symmetricPointIndex,
                        controlPoints[symmetricPointIndex].getCenter()[0],
                        controlPoints[symmetricPointIndex].getCenter()[1]);
                }
            }
            UpdateModel();
            return true;
        }
        break;
    }
    case Carving:
    {
        // 雕刻阶段，如果正在放置图案组，移动整个图案组
        if (isPlacingPatternGroup && !currentPatternGroup.empty()) {
            // 计算图案组的当前位置
            int patternCenterX = 0, patternCenterY = 0;
            int totalPoints = 0;
            for (const auto& pattern : currentPatternGroup) {
                auto patternControlPoints = pattern->getControlPoints();
                for (const auto& point : patternControlPoints) {
                    patternCenterX += point[0];
                    patternCenterY += point[1];
                    totalPoints++;
                }
            }
            patternCenterX /= totalPoints;
            patternCenterY /= totalPoints;
            // 计算偏移量并移动图案组
            int deltaX = mousePos.x - patternCenterX;
            int deltaY = mousePos.y - patternCenterY;
            for (auto& pattern : currentPatternGroup) {
                pattern->translate(deltaX, deltaY);
            }
            UpdateModel();
            return true;
        }
        break;
    }
    case Fan_Modeling:
    {
        // 1. 检查锁定状态：如果已制范，则禁止移动
        if (selectedFan == 0 && isLeftFanMolded) return false;
        if (selectedFan == 1 && isRightFanMolded) return false;

        // 2. 准备数据：模型中心线
        if (bronzewares.empty()) break;
        auto allPoints = bronzewares[selectedBronzeware].getAllControlPoints();
        if (allPoints.empty()) break;
        int centerX = (allPoints[0][0] + allPoints[4][0]) / 2;

        if (selectedFan != -1) {
            std::vector<std::vector<int>>* pShape = (selectedFan == 0) ? &leftFanShape : &rightFanShape;

            // 3. 计算实际允许的移动量 (actualDx)
            int actualDx = dx;

            if (selectedFan == 0) {
                // --- 左外范 ---
                // 内边缘是矩形的右侧边 (索引1或2的X坐标)
                // 假设初始形状是 {TL, TR, BR, BL, ...}，则 TR(1) 和 BR(2) 是右侧
                if (pShape->size() > 1) {
                    int innerX = (*pShape)[1][0];
                    // 限制：内边缘 X + dx 不能超过 centerX
                    if (innerX + actualDx > centerX) {
                        actualDx = centerX - innerX; // 刚好贴到中心
                    }
                }
            }
            else {
                // --- 右外范 ---
                // 内边缘是矩形的左侧边 (索引0或3的X坐标)
                // 假设初始形状是 {TL, TR, BR, BL, ...}，则 TL(0) 和 BL(3) 是左侧
                if (pShape->size() > 0) {
                    int innerX = (*pShape)[0][0];
                    // 限制：内边缘 X + dx 不能小于 centerX
                    if (innerX + actualDx < centerX) {
                        actualDx = centerX - innerX; // 刚好贴到中心
                    }
                }
            }

            // 4. 应用移动
            if (actualDx >= 0 && selectedFan == 0)
            {
                for (auto& pt : *pShape) {
                    pt[0] += actualDx;
                }
            }
			else if (actualDx <= 0 && selectedFan == 1)
			{
				for (auto& pt : *pShape) {
					pt[0] += actualDx;
				}
			}
            UpdateModel();
            return true;
        }
        break;
    }
    default:
        break;
    }
    return false;
}

void BronzewareCreator::MoldFanToModel(bool isLeft) {
    if (bronzewares.empty()) return;

    // 1. 获取模型的所有控制点
    auto allPoints = bronzewares[selectedBronzeware].getAllControlPoints();
    if (allPoints.size() < 8) return; // 确保至少有左右各4个点

    // 2. 准备新的形状数据 (6个点：2个外角 + 4个内侧曲线控制点)
    std::vector<std::vector<int>> newShape;

    // 3. 确定移动距离 (向外移开)
    int moveDistance = 40;

    if (isLeft) {
        // --- 左范 ---
        // 原始矩形的左边缘作为外边缘 (leftFanShape[0]是左上角)
        int outerX = leftFanShape[0][0];

        // 获取模型左侧控制点 (索引0-3: Top->Bottom)
        // 构造顺序：外上 -> 外下 -> 内下(P3) -> P2 -> P1 -> 内上(P0)
        // 这样可以直接画线和曲线闭合

        // 0: 外上
        newShape.push_back({ outerX, allPoints[0][1] });
        // 1: 外下
        newShape.push_back({ outerX, allPoints[3][1] });
        // 2: 内下 (对应模型左侧底部 P3)
        newShape.push_back(allPoints[3]);
        // 3: C1 (P2)
        newShape.push_back(allPoints[2]);
        // 4: C2 (P1)
        newShape.push_back(allPoints[1]);
        // 5: 内上 (对应模型左侧顶部 P0)
        newShape.push_back(allPoints[0]);


        leftFanShape = newShape;
        isLeftFanMolded = true;

        // --- 触发动画 ---
        isLeftAnimating = true;
        animDistLeft = 0;
    }
    else {
        // --- 右范 ---
        // 原始矩形的右边缘作为外边缘 (rightFanShape[1]是右上角，见Init函数)
        // 所以索引1是TR(右上), 索引2是BR(右下)
        int outerX = rightFanShape[1][0];

        // 获取模型右侧控制点 (索引4-7: Top->Bottom)
        // 构造顺序：外上 -> 外下 -> 内下(P7) -> P6 -> P5 -> 内上(P4)

        // 0: 外上
        newShape.push_back({ outerX, allPoints[4][1] });
        // 1: 外下
        newShape.push_back({ outerX, allPoints[7][1] });
        // 2: 内下 (对应模型右侧底部 P7)
        newShape.push_back(allPoints[7]);
        // 3: C1 (P6)
        newShape.push_back(allPoints[6]);
        // 4: C2 (P5)
        newShape.push_back(allPoints[5]);
        // 5: 内上 (对应模型右侧顶部 P4)
        newShape.push_back(allPoints[4]);

        rightFanShape = newShape;
        isRightFanMolded = true;

        // --- 触发动画 ---
        isRightAnimating = true;
        animDistRight = 0;
    }

    UpdateModel();
}

void BronzewareCreator::OnMouseUp()
{
    switch (stat)
    {
    case Modeling:
        selectedPoint = -1;  // 释放选中的控制点
        break;
    case Carving:
        // 雕刻阶段，释放未固定图案组
        if (isPlacingPatternGroup) {
            FixCurrentPatternGroup();
            isPlacingPatternGroup = false;
            UpdateModel();
        }
        break;
    case Fan_Modeling:
        // 触发制范逻辑：如果正在拖动且靠近模型
        // 如果正在拖动某个外范
        if (selectedFan != -1 && !bronzewares.empty()) {
            auto& shape = (selectedFan == 0) ? leftFanShape : rightFanShape;
            bool isMolded = (selectedFan == 0) ? isLeftFanMolded : isRightFanMolded;

            // 仅当尚未制范时检测
            if (!shape.empty() && !isMolded) {
                auto allPoints = bronzewares[selectedBronzeware].getAllControlPoints();
                int centerX = (allPoints[0][0] + allPoints[4][0]) / 2;

                // 检测内边缘是否到达中心 (允许微小误差，例如 5px)
                bool reachedCenter = false;
                if (selectedFan == 0) {
                    // 左范：检查其右边缘 (索引1)
                    if (abs(shape[1][0] - centerX) <= 5) reachedCenter = true;
                }
                else {
                    // 右范：检查其左边缘 (索引0)
                    if (abs(shape[0][0] - centerX) <= 5) reachedCenter = true;
                }

                // 如果到达中心，执行制范
                if (reachedCenter) {
                    MoldFanToModel(selectedFan == 0);
                }
            }
        }
        // 释放选中状态
        selectedFan = -1;
        break;
    default:
        break;
    }
}

void BronzewareCreator::OnKeyDown(WPARAM wParam)
{
    // Enter键切换状态
    if (wParam == VK_RETURN) {
        NextStage();
    }
}

void BronzewareCreator::OnKeyUp(WPARAM wParam)
{
    // 不需要处理
}

void BronzewareCreator::InitControlPointsForCurrentStat()
{
    controlPoints.clear();
    controlPointLimits.clear();

    // 切换状态时重置进出场动画状态
    isFanEntering = false;
    isFanLeaving = false;
    fanAnimDistCounter = 0;

    switch (stat) {
    case Modeling:
        if (!bronzewares.empty()) {
            auto allPoints = bronzewares[selectedBronzeware].getAllControlPoints();
            int halfPoints = allPoints.size() / 2;
            for (int i = 0; i < halfPoints; i++) {
                controlPoints.emplace_back(allPoints[i], 5, 5, Color(0, 255, 0), 1, SOLID, Color(0, 255, 0));
            }
            for (int i = halfPoints; i < allPoints.size(); i++) {
                controlPoints.emplace_back(allPoints[i], 5, 5, Color(0, 255, 0), 1, SOLID, Color(0, 255, 0));
            }
            // 初始化移动范围
            UpdateControlPointLimits();
        }
        break;
    case Carving:
        currentPatternGroup.clear();
        isPlacingPatternGroup = false;
        break;
    case Fan_Modeling:
        // 重置动画状态
        isLeftAnimating = false;
        isRightAnimating = false;
        animDistLeft = 0;
        animDistRight = 0;
        selectedFan = -1;
        // 外范制作
        isLeftFanMolded = false;
        isRightFanMolded = false;
        selectedFan = -1;

        // 开启进场动画
        isFanEntering = true;
        fanAnimDistCounter = 0;

        if (!bronzewares.empty()) {
            auto allPoints = bronzewares[selectedBronzeware].getAllControlPoints();
            if (allPoints.size() >= 8) {
                // 1. 获取模型高度
                int modelTopY = allPoints[0][1];
                int modelBottomY = allPoints[3][1];

                // 2. 获取模型左右边缘X坐标
                int modelLeftX = allPoints[0][0];  // 左侧边缘
                int modelRightX = allPoints[4][0]; // 右侧边缘

                // 3. 定义外范参数
                int fanWidth = 450;
                int gap = 100;

                // --- 创建左侧外范 ---
                int l_rightX = modelLeftX - gap;
                int l_leftX = l_rightX - fanWidth;

                leftFanShape = {
                    {l_leftX, modelTopY},
                    {l_rightX, modelTopY},
                    {l_rightX, modelBottomY},
                    {l_leftX, modelBottomY},
                    {l_leftX, modelTopY}
                };

                // --- 创建右侧外范 ---
                int r_leftX = modelRightX + gap;
                int r_rightX = r_leftX + fanWidth;

                rightFanShape = {
                    {r_leftX, modelTopY},
                    {r_rightX, modelTopY},
                    {r_rightX, modelBottomY},
                    {r_leftX, modelBottomY},
                    {r_leftX, modelTopY}
                };

                // 将外范初始位置向外偏移，以便产生移入效果 ---
                for (auto& p : leftFanShape) p[0] -= FAN_ANIM_TOTAL;
                for (auto& p : rightFanShape) p[0] += FAN_ANIM_TOTAL;
            }
        }
        break;
    case Casting:
    {
        castState = CAST_IDLE;
        bucketAngle = 0.0f;
        liquidLevel = 0;

        // 优先使用外范定义的边界 (要求外范已成型，即 >= 6个点)
        if (!leftFanShape.empty() && !rightFanShape.empty() && leftFanShape.size() >= 6 && rightFanShape.size() >= 6) {
            // 外范内侧顶点：Left[5] (Inner Top), Left[2] (Inner Bottom)
            // Right[5] (Inner Top), Right[2] (Inner Bottom)
            int l_inner_x = leftFanShape[0][0];
            int r_inner_x = rightFanShape[0][0];
            int top_y = leftFanShape[5][1];
            int bot_y = leftFanShape[2][1];

            // 液体参数：基于外范上下左右
            liquidBaseY = bot_y;
            // 高度设为完全充满范 (下底 - 上顶)
            maxLiquidLevel = bot_y - top_y;
            if (maxLiquidLevel < 0) maxLiquidLevel = -maxLiquidLevel; // 安全检查

            liquidWidth = abs(r_inner_x - l_inner_x);
            liquidCenterX = (l_inner_x + r_inner_x) / 2;

            // 桶的位置：右外范内侧最高点 (rightFanShape[5])
            // 桶嘴 (bucketShape[0]) 对齐该点
            int bucketX = rightFanShape[5][0];
            int bucketY = rightFanShape[5][1] - 100;

            int wTop = 60;
            int wBot = 40;
            int h = 70;

            // 0:LeftTop(Spout), 1:RightTop, 2:RightBot, 3:LeftBot
            bucketShape = {
                {bucketX, bucketY}, // 0: 桶嘴
                {bucketX + wTop, bucketY},
                {bucketX + wTop - (wTop - wBot) / 2, bucketY + h},
                {bucketX + (wTop - wBot) / 2, bucketY + h}
            };
            // 旋转中心设在桶的左下角
            bucketPivot = bucketShape[3];
        }
        break;
    }
    case Oxydizing:
        // 开启离场动画 (沿用之前的逻辑)
        isFanLeaving = true;
        fanAnimDistCounter = 0;

        // 开启氧化变色动画 (新增)
        isOxidizingAnimating = true;
        oxidationProgress = 0;
        break;
    default:
        break;
    }
    // 状态切换后更新显示
    UpdateModel();
}

bool BronzewareCreator::isPatternInsideContour(const BSpline& pattern) const
{
    if (bronzewares.empty()) return false;
    auto samplePoints = pattern.getSamplePoints();
    for (const auto& point : samplePoints) {
        if (bronzewares[selectedBronzeware].isPointInContourPolygon(point[0], point[1])) {
            return true;
        }
    }
    return false;
}

bool BronzewareCreator::isPatternGroupInsideContour(const std::vector<std::unique_ptr<BSpline>>& patternGroup) const
{
    if (bronzewares.empty()) return false;
    // 检查图案组中是否有任何一个图案部分在轮廓内
    for (const auto& pattern : patternGroup) {
        if (pattern && isPatternInsideContour(*pattern)) {
            return true;
        }
    }
    return false;
}

void BronzewareCreator::FixCurrentPatternGroup()
{
    // 使用新的裁剪函数，不再依赖 isPatternGroupInsideContour 的粗略判断
    if (!currentPatternGroup.empty()) {
        bool anyPatternAdded = false;
        for (auto& pattern : currentPatternGroup) {
            if (pattern) {
                // 使用 ClipBSplineToContour 获取精确的裁剪线段
                auto clippedSegments = ClipBSplineToContour(*pattern, bronzewares[selectedBronzeware]);

                for (const auto& points : clippedSegments) {
                    if (points.size() < 2) continue;
                    // 将保留下来的线段添加到青铜器纹样中
                    // 注意：addPattern可能期望控制点，这里传入采样点作为控制点
                    // 这样可以确保纹样形状准确贴合裁剪结果
                    bronzewares[selectedBronzeware].addPattern(points);
                    anyPatternAdded = true;
                }
            }
        }

        // 无论是否添加了纹样，都清空预览组
        currentPatternGroup.clear();
        UpdateModel();
    }
}

void BronzewareCreator::NextStage()
{
    Stats oldStat = stat;
    switch (stat) {
    case Modeling:
        SetStatusDirect(Carving);
        break;
    case Carving:
        SetStatusDirect(Fan_Modeling);
        break;
    case Fan_Modeling:
        // 修改：只有左右外范都制作完成才能进入下一步
        if (isLeftFanMolded && isRightFanMolded) {
            SetStatusDirect(Casting);
        }
        break;
    case Casting:
        // 修改：只有浇铸动画（冷却）完全结束才能进入下一步
        if (castState == CAST_DONE) {
            SetStatusDirect(Oxydizing);
        }
        break;
    case Oxydizing:
        // 可以循环回到Modeling，或停止在当前状态
        break;
    }
    // 如果状态改变了，更新模型
    if (oldStat != stat) {
        UpdateModel();
    }
}

// 更新UI状态显示
void BronzewareCreator::UpdateUIStatus(HWND hStatusText) {
    if (!hStatusText) return;
    std::wstring statusText = L"Current Status: ";
    switch (stat) {
    case Modeling:
        statusText += L"Modeling";
        break;
    case Carving:
        statusText += L"Carving";
        break;
    case Fan_Modeling:
        statusText += L"Fan Modeling";
        break;
    case Melting:
        statusText += L"Melting";
        break;
    case Casting:
        statusText += L"Casting";
        break;
    case Oxydizing:
        statusText += L"Combining";
        break;
    }
    SetWindowTextW(hStatusText, statusText.c_str());
}

// 直接设置状态（不循环）
void BronzewareCreator::SetStatusDirect(Stats newStat) {
    stat = newStat;
    InitControlPointsForCurrentStat();
    UpdateUIStatus(hStatusText);  // 确保UI同步
}

void BronzewareCreator::UpdateControlPointLimits()
{
    controlPointLimits.clear();
    if (bronzewares.empty()) return;
    auto allPoints = bronzewares[selectedBronzeware].getAllControlPoints();
    if (allPoints.size() < 8) return; // 需要8个控制点（左右各4个）

    // 计算中线
    int centerLineX = (allPoints[0][0] + allPoints[4][0]) / 2;

    // 左侧控制点限制 (索引0,1,2,3)
    for (int i = 0; i < 4; i++) {
        int minX, maxX, minY, maxY;
        // X轴限制
        minX = centerLineX - 350;
        maxX = centerLineX - 20;

        // Y轴限制
        if (i == 0) { // 左上角控制点1 (最上方点)
            minY = 250;  // 固定最高只能移动到 Y=50 的位置 (距离窗口顶部50像素)

            // 下界仍然保持依赖，防止交叉 (不能低于第二个点)
            maxY = allPoints[1][1] - 10;
        }
        else if (i == 1) { // 左上角控制点2
            minY = allPoints[0][1] + 10;  // 不能高于第一个控制点
            maxY = allPoints[2][1] - 10;  // 不能低于第三个控制点
        }
        else if (i == 2) { // 左下角控制点1
            minY = allPoints[1][1] + 10;  // 不能高于第二个控制点
            maxY = allPoints[3][1] - 10;  // 不能低于第四个控制点
        }
        else if (i == 3) { // 左下角控制点2 - 底部点
            minY = allPoints[3][1];       // 固定Y坐标 (假设底部点不上下移动)
            maxY = allPoints[3][1];
            // 底部点通常只水平移动，若需允许垂直移动可参照上方逻辑修改
        }
        controlPointLimits.push_back(std::make_pair(minX, maxX));
        controlPointLimits.push_back(std::make_pair(minY, maxY));
    }

    // 右侧控制点限制 (索引4,5,6,7) - 基于对称自动应用
    for (int i = 4; i < 8; i++) {
        int leftIndex = i - 4;
        auto leftLimit = controlPointLimits[leftIndex * 2];
        auto leftYLimit = controlPointLimits[leftIndex * 2 + 1];

        // X轴限制，对称到右侧
        int minX = 2 * centerLineX - leftLimit.second;
        int maxX = 2 * centerLineX - leftLimit.first;

        // Y轴限制，与左侧相同 (因此右侧顶点的上界也会变成固定的 50)
        int minY = leftYLimit.first;
        int maxY = leftYLimit.second;

        controlPointLimits.push_back(std::make_pair(minX, maxX));
        controlPointLimits.push_back(std::make_pair(minY, maxY));
    }
}

bool BronzewareCreator::OnTimer()
{
    bool needUpdate = false;

    // 背景滚动
    primManager.UpdateBackgroundScroll();
    needUpdate = true; // 强制返回 true，让主窗口执行 Redraw(hwnd)

    // --- 进场动画（制范阶段） ---
    if (isFanEntering) {
        if (fanAnimDistCounter < FAN_ANIM_TOTAL) {
            for (auto& p : leftFanShape) p[0] += FAN_ANIM_SPEED;
            for (auto& p : rightFanShape) p[0] -= FAN_ANIM_SPEED;
            fanAnimDistCounter += FAN_ANIM_SPEED;
            needUpdate = true;
        }
        else {
            isFanEntering = false;
        }
    }

    // --- 氧化变色动画（新增） ---
    if (isOxidizingAnimating && !bronzewares.empty()) {
        oxidationProgress++;

        // 颜色定义：从金色过渡到青铜锈色 (Patina)
        // 轮廓: 金色(127, 124, 64) -> 深青铜(25, 76, 73)
        // 填充: 金色(229, 223, 114) -> 青铜绿(43, 127, 122)
        Color startOutline(127, 124, 64);
        Color endOutline(25, 76, 73);

        Color startFill(229, 223, 114);
        Color endFill(43, 127, 122);

        // 计算插值进度 t (0.0 ~ 1.0)
        float t = (float)oxidationProgress / OXIDATION_DURATION;
        if (t > 1.0f) t = 1.0f;

        // 线性插值 Helper
        auto Lerp = [&](int a, int b) { return (int)(a + (b - a) * t); };

        Color curOutline(
            Lerp(startOutline.r, endOutline.r),
            Lerp(startOutline.g, endOutline.g),
            Lerp(startOutline.b, endOutline.b)
        );

        Color curFill(
            Lerp(startFill.r, endFill.r),
            Lerp(startFill.g, endFill.g),
            Lerp(startFill.b, endFill.b)
        );

        // 应用颜色 (ChangeColor会自动处理花纹颜色变暗)
        bronzewares[selectedBronzeware].ChangeColor(curOutline);
        bronzewares[selectedBronzeware].SetFillColor(curFill);

        needUpdate = true;

        if (oxidationProgress >= OXIDATION_DURATION) {
            isOxidizingAnimating = false; // 动画结束
        }
    }

    // 左侧制范动画
    if (isLeftAnimating) {
        if (animDistLeft < ANIM_TARGET) {
            // 向左平移
            for (auto& p : leftFanShape) p[0] -= ANIM_SPEED;
            animDistLeft += ANIM_SPEED;
            needUpdate = true;
        }
        else {
            isLeftAnimating = false; // 动画结束
        }
    }

    // 右侧制范动画
    if (isRightAnimating) {
        if (animDistRight < ANIM_TARGET) {
            // 向右平移
            for (auto& p : rightFanShape) p[0] += ANIM_SPEED;
            animDistRight += ANIM_SPEED;
            needUpdate = true;
        }
        else {
            isRightAnimating = false; // 动画结束
        }
    }

    if (stat == Casting) {
        switch (castState) {
        case CAST_POURING:
            // 桶旋转
            if (bucketAngle > -60.0f) { // 负值表示逆时针
                bucketAngle -= 2.0f;
                needUpdate = true;
            }
            // 旋转一定角度后开始流出
            if (bucketAngle < -30.0f && liquidLevel == 0) {
                castState = CAST_FILLING;
            }
            break;

        case CAST_FILLING:
            // 液体上升
            if (liquidLevel < maxLiquidLevel) {
                liquidLevel += 2;
                needUpdate = true;
            }
            else {
                castState = CAST_FULL;
            }
            // 桶继续旋转到最大角度保持
            if (bucketAngle > -60.0f) {
                bucketAngle -= 2.0f;
                needUpdate = true;
            }
            break;

        case CAST_FULL:
            // 淹没完成，改变模型颜色
            if (!bronzewares.empty()) {
                // 金色/青铜色
                bronzewares[selectedBronzeware].ChangeColor(Color(127, 124, 64));
                bronzewares[selectedBronzeware].SetFillColor(Color(229, 223, 114));
            }
            // 稍微停顿后进入冷却
            castState = CAST_COOLING;
            needUpdate = true;
            break;

        case CAST_COOLING:
            // 桶转回去
            if (bucketAngle < 0.0f) {
                bucketAngle += 3.0f;
                needUpdate = true;
            }
            // 液体消失 (这里用高度下降模拟冷却退去/揭模效果)
            if (liquidLevel > 0) {
                liquidLevel -= 3;
                needUpdate = true;
            }
            else {
                castState = CAST_DONE;
            }
            break;
        case CAST_DONE:
            break;
        }
        // ...
    }

    if (needUpdate) {
        UpdateModel(); // 更新图形数据
    }
    return needUpdate;
}