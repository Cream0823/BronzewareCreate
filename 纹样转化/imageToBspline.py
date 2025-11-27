import cv2
import numpy as np
import matplotlib.pyplot as plt
from scipy.interpolate import splprep, splev

def save_bspline_to_custom_txt(bspline_data, output_path="bspline_output.txt"):
    """
    将B样条控制点数据保存为特定的文本格式，并将坐标输出为整数。
    """
    if not bspline_data:
        print("没有数据可保存。")
        return

    try:
        with open(output_path, "w", encoding="utf-8") as f:
            f.write("{\n")  # 总起始大括号

            for i, (t, c, k) in enumerate(bspline_data):
                x_coords = c[0]
                y_coords = c[1]
                
                # 写入注释
                f.write(f"// 第{i+1}条曲线\n")
                f.write("    {\n") # 曲线起始大括号
                
                points_str_list = []
                for x, y in zip(x_coords, y_coords):
                    # 四舍五入并转换为整数
                    x_int = int(round(x))
                    y_int = int(round(y))
                    
                    # 格式为 {x, y}
                    points_str_list.append(f"{{{x_int}, {y_int}}}")
                
                # 将所有点用逗号连接
                content = ", ".join(points_str_list)
                f.write("        " + content)
                
                f.write("\n    }") # 曲线结束大括号

                # 如果不是最后一条曲线，加上逗号
                if i < len(bspline_data) - 1:
                    f.write(",")
                
                f.write("\n")
            f.write("}") # 总结束大括号
            
        print(f"成功保存 txt 文件至: {output_path}")
        
    except Exception as e:
        print(f"保存文件时出错: {e}")

def image_to_bspline(image_path, smoothness=5.0):
    """
    读取图像并将其轮廓转换为3次B样条数据。
    """
    # 1. 读取图像
    img = cv2.imread(image_path)
    if img is None:
        print(f"错误：无法找到图片 '{image_path}'，请检查路径。")
        return []

    # 转为灰度图
    gray = cv2.cvtColor(img, cv2.COLOR_BGR2GRAY)
    
    # 2. 二值化处理
    _, binary = cv2.threshold(gray, 127, 255, cv2.THRESH_BINARY_INV + cv2.THRESH_OTSU)

    # 去除噪点
    kernel = np.ones((3,3), np.uint8)
    binary = cv2.morphologyEx(binary, cv2.MORPH_OPEN, kernel)

    # 3. 提取轮廓
    contours, _ = cv2.findContours(binary, cv2.RETR_LIST, cv2.CHAIN_APPROX_SIMPLE)

    print(f"检测到 {len(contours)} 条轮廓线。正在拟合B样条...")

    # 准备绘图验证
    plt.figure(figsize=(10, 6))
    plt.imshow(cv2.cvtColor(img, cv2.COLOR_BGR2RGB))
    
    bspline_data_list = []

    for i, cnt in enumerate(contours):
        # 过滤掉过小的噪点
        if len(cnt) < 10:
            continue

        # 提取坐标点
        points = cnt.reshape(-1, 2).T 
        
        try:
            # 4. B样条拟合
            tck, u = splprep(points, u=None, s=smoothness, k=3, per=True) 
            
            # 保存数据 (t, c, k)
            bspline_data_list.append(tck)

            # 绘图可视化
            new_points = splev(np.linspace(0, 1, 100), tck)
            plt.plot(new_points[0], new_points[1], 'r-', linewidth=2)
            
        except Exception as e:
            print(f"轮廓 {i} 拟合失败: {e}")

    plt.title("B-Spline Fitting Result")
    plt.axis('off')
    plt.show()

    return bspline_data_list

# --- 主程序入口 ---
if __name__ == "__main__":
    # 1. 设置输入图片路径 (请修改此处)
    input_image = "pattern2.png" 
    
    # 2. 设置输出 txt 文件路径
    output_txt = "bspline_control_points_integer.txt"

    # 3. 运行转换
    data = image_to_bspline(input_image, smoothness=20)

    # 4. 保存为指定格式的 txt (整型数据)
    if data:
        save_bspline_to_custom_txt(data, output_txt)