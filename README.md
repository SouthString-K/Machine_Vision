# Machine_Vision

机器视觉课程 课堂测试

## 目录结构

```
machine_vision/
├── src/        代码：paperclips.cpp（回形针计数）、coins.cpp（硬币计数）、holes.cpp（圆孔检测计数）
├── images/     图片：原图、二值化图、结果图
├── CMakeLists.txt
└── build.bat   一键编译并运行（MSVC + OpenCV 4.13）

test2/
├── work1/      课堂测试2-练习3/4：霍夫直线检测
│   ├── code/     01_canny.cpp、02_hough_lines.cpp、03_hough_lines_p.cpp
│   ├── result/   结果图
│   └── part.jpg  零件原图
└── work2/      课堂测试2-图像校正
    ├── code/     01_rotate_correct.cpp（旋转校正）、02_perspective_correct.cpp（透视校正）
    ├── result/   结果图
    ├── lena.jpg  倾斜的 Lena 图
    └── book.jpg  透视拍摄的书本图
```

## 结果

| 任务 | 数量 |
|------|------|
| 回形针计数 | 13 |
| 硬币计数 | 10 |
| 圆孔检测计数 | 4 |

## 课堂测试2

### work1：霍夫直线检测

- `01_canny.cpp` — Canny 边缘检测（练习3 左图）
- `02_hough_lines.cpp` — 标准霍夫变换 `HoughLines`，按票数去重后只保留最强的 2 条直线（零件上下长边），画线贯穿整幅图像（练习3 右图）
- `03_hough_lines_p.cpp` — 概率霍夫变换 `HoughLinesP`，按长度过滤零碎线段，共线分组后用 `fitLine` 对真实边缘像素做最小二乘拟合，画出贴合边缘的连续直边（练习4）

### work2：图像校正

- `01_rotate_correct.cpp` — 旋转校正：`minAreaRect` 检测倾斜角（9.5°），`warpAffine` 反向旋转扶正并裁掉白边
- `02_perspective_correct.cpp` — 透视校正：HSV 阈值分割 + 凸包 + 多边形逼近检测书本 4 个角点，`warpPerspective` 拉正为正视矩形

### 编译运行（Linux + conda OpenCV）

```bash
source ~/anaconda3/etc/profile.d/conda.sh && conda activate train
export PKG_CONFIG_PATH=$CONDA_PREFIX/lib/pkgconfig
cd test2/work1/code   # 或 test2/work2/code
g++ -O2 01_canny.cpp -o 01_canny $(pkg-config --cflags --libs opencv5)
./01_canny            # 在 code/ 目录下运行，结果自动存到 ../result/
```
