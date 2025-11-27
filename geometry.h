#pragma once
#include <vector>
#include <cmath>
#include <algorithm>
#include <iostream>

using namespace std;
//
//using Point = std::vector<int>;
//
//// 计算两点的欧氏距离平方（避免浮点运算）
//long long dist2(const Point& a, const Point& b) {
//    long long dx = a[0] - b[0];
//    long long dy = a[1] - b[1];
//    return dx * dx + dy * dy;
//}
//
//// 计算向量 (x1,y1) 和 (x2,y2) 的叉积
//int cross(const Point& a, const Point& b, const Point& c) {
//    // 向量 ab = (b.x - a.x, b.y - a.y)
//    // 向量 ac = (c.x - a.x, c.y - a.y)
//    return (b[0] - a[0]) * (c[1] - a[1]) - (b[1] - a[1]) * (c[0] - a[0]);
//}
//
//// 按与质心的夹角排序顶点（逆时针）
//void sortVertices(std::vector<Point>& vertices) {
//    if (vertices.size() < 3) return;
//
//    // 计算质心（平均坐标）
//    Point centroid = { 0, 0 };
//    for (const auto& p : vertices) {
//        centroid[0] += p[0];
//        centroid[1] += p[1];
//    }
//    centroid[0] /= vertices.size();
//    centroid[1] /= vertices.size();
//
//    // 按极角排序（以质心为极点）
//    std::sort(vertices.begin(), vertices.end(), [&](const Point& a, const Point& b) {
//        int cr = cross(centroid, a, b);
//        if (cr != 0) {
//            return cr > 0; // 正叉积表示a在b的逆时针方向
//        }
//        else {
//            // 共线时，近的点排前面
//            return dist2(centroid, a) < dist2(centroid, b);
//        }
//        });
//}
//
//// 判断线段ab和线段cd是否相交（含端点）
//bool segmentsIntersect(const Point& a, const Point& b, const Point& c, const Point& d) {
//    auto ccw = [](const Point& p, const Point& q, const Point& r) {
//        int val = (q[1] - p[1]) * (r[0] - q[0]) - (q[0] - p[0]) * (r[1] - q[1]);
//        if (val == 0) return 0; // 共线
//        return val > 0 ? 1 : 2; // 逆时针/顺时针
//        };
//
//    int o1 = ccw(a, b, c);
//    int o2 = ccw(a, b, d);
//    int o3 = ccw(c, d, a);
//    int o4 = ccw(c, d, b);
//
//    // 一般情况：两线段交叉
//    if (o1 != o2 && o3 != o4) return true;
//
//    // 特殊情况：共线且端点重合
//    auto onSegment = [](const Point& p, const Point& q, const Point& r) {
//        return q[0] <= max(p[0], r[0]) && q[0] >= min(p[0], r[0]) &&
//            q[1] <= max(p[1], r[1]) && q[1] >= min(p[1], r[1]);
//        };
//
//    if (o1 == 0 && onSegment(a, c, b)) return true;
//    if (o2 == 0 && onSegment(a, d, b)) return true;
//    if (o3 == 0 && onSegment(c, a, d)) return true;
//    if (o4 == 0 && onSegment(c, b, d)) return true;
//
//    return false;
//}
//
//// 检查多边形是否自相交（非简单多边形）
//bool isSelfIntersecting(const std::vector<Point>& vertices) {
//    int n = vertices.size();
//    for (int i = 0; i < n; ++i) {
//        int j = (i + 1) % n;
//        // 只检查非相邻边（相邻边共享顶点，不算自交）
//        for (int k = i + 2; k < n; ++k) {
//            if (k == j) continue; // 跳过与i相邻的j
//            int l = (k + 1) % n;
//            if (segmentsIntersect(vertices[i], vertices[j], vertices[k], vertices[l])) {
//                return true;
//            }
//        }
//    }
//    return false;
//}
//
//// 判断多边形是否为凸多边形（处理无序和交叉情况）
//bool isConvexPolygon(std::vector<Point> vertices) {
//    int n = vertices.size();
//    if (n < 3) return false; // 少于3个顶点，不是多边形
//
//    // 步骤1：对无序顶点排序（按逆时针排列）
//    sortVertices(vertices);
//
//    // 步骤2：检查是否自相交（自交多边形一定不是凸多边形）
//    if (isSelfIntersecting(vertices)) {
//        return false;
//    }
//
//    // 步骤3：用叉积判断凸性
//    int sign = 0; // 叉积符号（1:正，-1:负）
//    for (int i = 0; i < n; ++i) {
//        const Point& p1 = vertices[i];
//        const Point& p2 = vertices[(i + 1) % n];
//        const Point& p3 = vertices[(i + 2) % n];
//        int cr = cross(p1, p2, p3);
//
//        if (cr != 0) {
//            int currentSign = cr > 0 ? 1 : -1;
//            if (sign == 0) {
//                sign = currentSign;
//            }
//            else if (currentSign != sign) {
//                return false; // 符号不一致，是凹多边形
//            }
//        }
//    }
//
//    return true;
//}
//
// 判断多边形顶点顺序是否为逆时针
bool isPolygonClockwise(vector<vector<int>> Vertices);