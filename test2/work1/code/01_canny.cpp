// 练习3-1：Canny 边缘检测
#include <opencv2/opencv.hpp>
#include <iostream>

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

    cv::imwrite("../result/result_canny.jpg", edges);
    cv::imshow("canny", edges);
    cv::waitKey(0);
    return 0;
}
