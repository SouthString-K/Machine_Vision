// 图像校正 1：旋转校正（仿射变换）
// 检测倾斜照片的旋转角度，反向旋转扶正并裁剪掉白边
#include <opencv2/opencv.hpp>
#include <opencv2/geometry/2d.hpp>   // OpenCV5 中轮廓/旋转等几何函数移到此头文件
#include <iostream>
#include <vector>
#include <algorithm>

int main(int argc, char** argv)
{
    std::string path = (argc > 1) ? argv[1] : "../lena.jpg";

    cv::Mat src = cv::imread(path, cv::IMREAD_COLOR);
    if (src.empty()) {
        std::cerr << "无法读取图像: " << path << std::endl;
        return -1;
    }

    // 去掉图像外圈的黑框，避免干扰内容定位
    cv::Mat img = src(cv::Rect(5, 5, src.cols - 10, src.rows - 10)).clone();

    // 非白色区域 = 照片内容（白色背景灰度接近 255）
    cv::Mat gray, mask;
    cv::cvtColor(img, gray, cv::COLOR_BGR2GRAY);
    cv::threshold(gray, mask, 240, 255, cv::THRESH_BINARY_INV);
    cv::Mat kernel = cv::getStructuringElement(cv::MORPH_RECT, cv::Size(15, 15));
    cv::morphologyEx(mask, mask, cv::MORPH_CLOSE, kernel);
    cv::morphologyEx(mask, mask, cv::MORPH_OPEN, kernel);

    // 最大轮廓的最小外接矩形 -> 倾斜角
    std::vector<std::vector<cv::Point>> contours;
    cv::findContours(mask, contours, cv::RETR_EXTERNAL, cv::CHAIN_APPROX_SIMPLE);
    auto c = std::max_element(contours.begin(), contours.end(),
                              [](const auto& a, const auto& b) {
                                  return cv::contourArea(a) < cv::contourArea(b);
                              });
    cv::RotatedRect rect = cv::minAreaRect(*c);

    // OpenCV>=4.5 的 angle ∈ [-90, 0)，归一化到 [-45, 45] 的倾斜角
    float angle = rect.angle;
    if (angle < -45) angle += 90;
    std::cout << "检测到倾斜角: " << angle << " 度" << std::endl;

    // 反向旋转扶正，空白处填白色
    int w = img.cols, h = img.rows;
    cv::Mat M = cv::getRotationMatrix2D(cv::Point2f(w / 2.0f, h / 2.0f), angle, 1.0);
    cv::Mat rotated;
    cv::warpAffine(img, rotated, M, cv::Size(w, h),
                   cv::INTER_LINEAR, cv::BORDER_CONSTANT, cv::Scalar(255, 255, 255));

    // 重新定位扶正后的内容，裁剪掉四周白边
    cv::Mat gray2, mask2;
    cv::cvtColor(rotated, gray2, cv::COLOR_BGR2GRAY);
    cv::threshold(gray2, mask2, 240, 255, cv::THRESH_BINARY_INV);
    cv::morphologyEx(mask2, mask2, cv::MORPH_CLOSE, kernel);
    std::vector<std::vector<cv::Point>> contours2;
    cv::findContours(mask2, contours2, cv::RETR_EXTERNAL, cv::CHAIN_APPROX_SIMPLE);
    auto c2 = std::max_element(contours2.begin(), contours2.end(),
                               [](const auto& a, const auto& b) {
                                   return cv::contourArea(a) < cv::contourArea(b);
                               });
    cv::Mat result = rotated(cv::boundingRect(*c2)).clone();

    cv::imwrite("../result/result_rotate.jpg", result);
    cv::imshow("rotate_correct", result);
    cv::waitKey(0);
    return 0;
}
