import re
import math

def parse_cpp_style_data(file_content):
    curves = []
    # 按 '//' 分割每条曲线，跳过第一个空分割
    raw_curves = file_content.split('//')[1:]
    
    for raw in raw_curves:
        # 使用正则提取所有 {x, y}
        points_str = re.findall(r'\{\s*(-?\d+),\s*(-?\d+)\s*\}', raw)
        if points_str:
            points = [(int(x), int(y)) for x, y in points_str]
            curves.append(points)
    return curves

def perpendicular_distance(point, start, end):
    """计算点到直线的垂直距离"""
    if start == end:
        return math.hypot(point[0] - start[0], point[1] - start[1])
    
    n = abs((end[0] - start[0]) * (start[1] - point[1]) - (start[0] - point[0]) * (end[1] - start[1]))
    d = math.hypot(end[0] - start[0], end[1] - start[1])
    return n / d

def ramer_douglas_peucker(points, epsilon):
    """
    RDP 算法实现
    points: [(x,y), ...]
    epsilon: 阈值，越大曲线越简略，越小越精细
    """
    dmax = 0.0
    index = 0
    end = len(points) - 1
    
    for i in range(1, end):
        d = perpendicular_distance(points[i], points[0], points[end])
        if d > dmax:
            index = i
            dmax = d
            
    result = []
    if dmax > epsilon:
        # 递归处理
        rec_results1 = ramer_douglas_peucker(points[:index+1], epsilon)
        rec_results2 = ramer_douglas_peucker(points[index:], epsilon)
        # 拼接结果，避免重复中间点
        result = rec_results1[:-1] + rec_results2
    else:
        result = [points[0], points[end]]
    
    return result

def process_bronze_pattern(file_path, epsilon=5.0, min_points=10):

    with open(file_path, 'r', encoding='utf-8') as f:
        content = f.read()
    
    original_curves = parse_cpp_style_data(content)
    optimized_curves = []
    
    total_orig_points = sum(len(c) for c in original_curves)
    total_new_points = 0
    
    print(f"原始数据: {len(original_curves)} 条曲线, 共 {total_orig_points} 个控制点")
    print("-" * 30)

    for i, curve in enumerate(original_curves):
        # 1. 简化曲线
        simplified = ramer_douglas_peucker(curve, epsilon)
        
        # 2. 过滤过短的曲线 (噪音)
        if len(simplified) < min_points:
            print(f"  [删除] 第 {i+1} 条曲线 (简化后仅 {len(simplified)} 点)")
            continue
            
        optimized_curves.append(simplified)
        total_new_points += len(simplified)
        print(f"  [保留] 第 {i+1} 条曲线: {len(curve)} -> {len(simplified)} 点")

    print("-" * 30)
    print(f"处理完成: 剩余 {len(optimized_curves)} 条曲线, 共 {total_new_points} 个控制点")
    print(f"压缩率: {(1 - total_new_points/total_orig_points)*100:.2f}%")
    
    return optimized_curves

def format_output(curves):
    """将结果格式化回 C++ 风格"""
    output = ""
    for i, curve in enumerate(curves):
        output += f"// Optimized Curve {i+1}\n"
        output += "    {\n"
        # 每行打印 10 个点以保持整洁
        chunk_size = 10
        for j in range(0, len(curve), chunk_size):
            chunk = curve[j:j+chunk_size]
            line_str = ", ".join([f"{{{p[0]}, {p[1]}}}" for p in chunk])
            if j + chunk_size < len(curve):
                line_str += ","
            elif i < len(curves) - 1: # 只有不是最后一条曲线的最后一行才加逗号
                 line_str += "," 
            output += f"        {line_str}\n"
        output += "    },\n"
    return output

# --- 使用示例 ---
# 假设文件名为 'bspline_control_points_integer.txt'
# 你可以调整 epsilon 的值：
# epsilon = 2.0 (轻微平滑，保留细节)
# epsilon = 5.0 (标准平滑，去除抖动)
# epsilon = 10.0 (高度抽象，仅保留主要转折)

try:
    final_curves = process_bronze_pattern('bspline_control_points_integer.txt', epsilon=20, min_points=6)
    
    # 输出结果到新文件
    result_text = format_output(final_curves)
    with open('optimized_bspline.txt', 'w', encoding='utf-8') as f:
        f.write(result_text)
    print("\n结果已保存至 'optimized_bspline.txt'")
    
except FileNotFoundError:
    print("错误：找不到文件，请确认文件名正确。")