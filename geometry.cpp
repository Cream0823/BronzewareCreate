#include "geometry.h"

bool isPolygonClockwise(vector<vector<int>> Vertices)
{
    // 多边形至少需要3个顶点
    if (Vertices.size() < 3) {
        return false; // 不是有效的多边形
    }

    int n = Vertices.size();
    long long area = 0; // 使用long long避免整数溢出

    // 计算有向面积的两倍（简化计算，符号不变）
    for (int i = 0; i < n; ++i) {
        int j = (i + 1) % n; // 下一个顶点的索引，最后一个顶点的下一个是第一个顶点
        area += (long long)Vertices[i][0] * Vertices[j][1]; // x_i * y_j
        area -= (long long)Vertices[j][0] * Vertices[i][1]; // 减去 x_j * y_i
    }

    // 有向面积为正则是逆时针
    return area > 0;
}
