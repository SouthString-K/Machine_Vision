// 练习3-2：标准霍夫变换 HoughLines
// 只提取最强的 2 条直线（零件的上下两条长边），画线贯穿整幅图像
#include <opencv2/opencv.hpp>
#include <iostream>
#include <cmath>

int main(int argc, char** argv)
{
    std::string path = (argc > 1) ? argv[1] : "../part.jpg";

    cv::Mat src = cv::imread(path, cv::IMREAD_COLOR);
    if (src.empty()) {
        std::cerr << "无法读取图像: " << path << std::endl;
        return -1;
    }

    // 灰度 + 高斯滤波 + Canny 边缘检测
    cv::Mat gray, blur, edges;
    cv::cvtColor(src, gray, cv::COLOR_BGR2GRAY);
    cv::GaussianBlur(gray, blur, cv::Size(3, 3), 0);
    cv::Canny(blur, edges, 50, 150);

    // 标准霍夫变换，返回按票数从高到低排序的 (rho, theta)
    std::vector<cv::Vec2f> lines;
    cv::HoughLines(edges, lines, 1, CV_PI / 180, 20);

    // 去重：(rho, theta) 相近的视为同一条边，只保留票数最高的，共取 2 条
    std::vector<cv::Vec2f> picked;
    for (const cv::Vec2f& l : lines) {
        bool dup = false;
        for (const cv::Vec2f& p : picked) {
            if (std::abs(l[0] - p[0]) < 5 && std::abs(l[1] - p[1]) < 0.1f) {
                dup = true;
                break;
            }
        }
        if (!dup) picked.push_back(l);
        if (picked.size() == 2) break;
    }

    // 用黄色画出这 2 条直线（按 rho/theta 延长，贯穿整幅图像）
    for (const cv::Vec2f& l : picked) {
        float rho = l[0], theta = l[1];
        double a = std::cos(theta), b = std::sin(theta);
        double x0 = a * rho, y0 = b * rho;
        cv::Point p1(cvRound(x0 + 1000 * (-b)), cvRound(y0 + 1000 * (a)));
        cv::Point p2(cvRound(x0 - 1000 * (-b)), cvRound(y0 - 1000 * (a)));
        cv::line(src, p1, p2, cv::Scalar(0, 255, 255), 1, cv::LINE_AA);
    }

    std::cout << "提取了 " << picked.size() << " 条直线" << std::endl;

    cv::imwrite("../result/result_hough_lines.jpg", src);
    cv::imshow("canny", edges);
    cv::imshow("src", src);
    cv::waitKey(0);
    return 0;
}
