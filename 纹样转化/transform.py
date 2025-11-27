import numpy as np
import matplotlib.pyplot as plt
from svgpathtools import svg2paths, Path
from scipy.interpolate import splprep, splev

def split_into_continuous(path):
    """
    将包含断点（Move操作）的复杂路径拆分为多个连续的子路径。
    解决 AssertionError: assert self.iscontinuous() 问题。
    """
    if len(path) == 0:
        return []
    
    subpaths = []
    current_subpath = Path()
    
    # 将第一个段加入
    current_subpath.append(path[0])
    
    for i in range(1, len(path)):
        prev_seg = path[i-1]
        curr_seg = path[i]
        
        # 检查前一段的终点和当前段的起点是否重合（误差允许范围内）
        # abs(complex_num) 计算的是两点间的距离
        if np.isclose(abs(prev_seg.end - curr_seg.start), 0, atol=1e-5):
            current_subpath.append(curr_seg)
        else:
            # 如果不重合，说明断开了，保存当前子路径，开始新的
            subpaths.append(current_subpath)
            current_subpath = Path(curr_seg)
            
    # 加入最后一条子路径
    if len(current_subpath) > 0:
        subpaths.append(current_subpath)
        
    return subpaths

def svg_to_bspline(svg_file, num_samples=2000):
    # 读取 SVG
    paths, attributes = svg2paths(svg_file)
    
    if not paths:
        print("未在 SVG 中找到路径数据。")
        return []

    bspline_data_list = []
    
    plt.figure(figsize=(10, 10))
    plt.gca().invert_yaxis()
    plt.axis('equal')

    print(f"原始检测到 {len(paths)} 个路径对象，正在处理...")

    total_curves = 0

    for i, raw_path in enumerate(paths):
        if raw_path.length() == 0:
            continue

        # --- 关键修改步骤：先拆分不连续路径 ---
        # 这会将包含断点的路径炸开成多个独立的连续路径
        continuous_subpaths = split_into_continuous(raw_path)
        
        for sub_path in continuous_subpaths:
            try:
                # 现在 sub_path 保证是连续的，可以安全调用 isclosed()
                is_closed = sub_path.isclosed()

                # 采样点
                t_values = np.linspace(0, 1, num_samples)
                points_complex = [sub_path.point(t) for t in t_values]
                
                x = [p.real for p in points_complex]
                y = [p.imag for p in points_complex]
                
                # 如果点太少（例如只有2个点），splprep无法拟合k=3的样条，需要跳过或降阶
                if len(x) <= 3:
                    continue

                points_array = np.vstack((x, y))
                
                # B样条拟合
                tck, u = splprep(points_array, u=None, s=0.0, k=3, per=is_closed)
                
                bspline_data_list.append(tck)
                total_curves += 1

                # 绘图
                new_points = splev(np.linspace(0, 1, 100), tck)
                plt.plot(new_points[0], new_points[1])
            
            except Exception as e:
                # 打印具体的错误，不再直接崩溃
                print(f"    -> 子路径转换警告: {e}")

    print(f"处理完成。共生成 {total_curves} 条B样条曲线。")
    plt.title("SVG to B-Spline (Fixed Continuity)")
    plt.show()
    
    return bspline_data_list

# --- 运行 ---
if __name__ == "__main__":
    # 替换你的文件名
    file_name = '纹饰.svg' 
    svg_data = svg_to_bspline(file_name)