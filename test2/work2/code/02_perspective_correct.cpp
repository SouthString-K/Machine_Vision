// 图像校正 2：透视校正（透视变换）
// 检测书本的 4 个角点，透视变换拉正为正视矩形
#include <opencv2/opencv.hpp>
#include <opencv2/geometry/2d.hpp>   // OpenCV5 中轮廓/透视等几何函数移到此头文件
#include <iostream>
#include <vector>
#include <algorithm>
#include <cmath>

int main(int argc, char** argv)
{
    std::string path = (argc > 1) ? argv[1] : "../book.jpg";

    cv::Mat src = cv::imread(path, cv::IMREAD_COLOR);
    if (src.empty()) {
        std::cerr << "无法读取图像: " << path << std::endl;
        return -1;
    }

    // 书本封面为蓝色，在 HSV 空间阈值分割出书本区域
    cv::Mat hsv, mask;
    cv::cvtColor(src, hsv, cv::COLOR_BGR2HSV);
    cv::inRange(hsv, cv::Scalar(85, 50, 50), cv::Scalar(115, 255, 255), mask);
    cv::Mat kernel = cv::getStructuringElement(cv::MORPH_RECT, cv::Size(25, 25));
    cv::morphologyEx(mask, mask, cv::MORPH_CLOSE, kernel);
    cv::morphologyEx(mask, mask, cv::MORPH_OPEN, kernel);

    // 最大轮廓 -> 凸包 -> 多边形逼近出 4 个角点
    std::vector<std::vector<cv::Point>> contours;
    cv::findContours(mask, contours, cv::RETR_EXTERNAL, cv::CHAIN_APPROX_SIMPLE);
    auto c = std::max_element(contours.begin(), contours.end(),
                              [](const auto& a, const auto& b) {
                                  return cv::contourArea(a) < cv::contourArea(b);
                              });
    std::vector<cv::Point> hull;
    cv::convexHull(*c, hull);

    std::vector<cv::Point> corners;
    double peri = cv::arcLength(hull, true);
    for (double eps = 0.01; eps <= 0.12; eps += 0.01) {
        cv::approxPolyDP(hull, corners, eps * peri, true);
        if (corners.size() == 4) break;
    }
    if (corners.size() != 4) {
        std::cerr << "未能检测到 4 个角点" << std::endl;
        return -1;
    }

    // 角点排序：左上、右上、右下、左下
    cv::Point2f tl, tr, br, bl;
    float sumMin = 1e9, sumMax = -1e9, diffMax = -1e9, diffMin = 1e9;
    for (const cv::Point& p : corners) {
        float s = p.x + p.y, d = p.x - p.y;
        if (s < sumMin) { sumMin = s; tl = p; }
        if (s > sumMax) { sumMax = s; br = p; }
        if (d > diffMax) { diffMax = d; tr = p; }
        if (d < diffMin) { diffMin = d; bl = p; }
    }
    std::cout << "角点: tl" << tl << " tr" << tr << " br" << br << " bl" << bl << std::endl;

    // 目标尺寸取四边中较长的长度
    auto dist = [](cv::Point2f a, cv::Point2f b) {
        return std::hypot(a.x - b.x, a.y - b.y);
    };
    int W = (int)std::max(dist(tr, tl), dist(br, bl));
    int H = (int)std::max(dist(bl, tl), dist(br, tr));

    // 透视变换拉正
    std::vector<cv::Point2f> srcPts = {tl, tr, br, bl};
    std::vector<cv::Point2f> dstPts = {
        {0, 0}, {(float)W - 1, 0}, {(float)W - 1, (float)H - 1}, {0, (float)H - 1}};
    cv::Mat M = cv::getPerspectiveTransform(srcPts, dstPts);
    cv::Mat result;
    cv::warpPerspective(src, result, M, cv::Size(W, H));

    cv::imwrite("../result/result_perspective.jpg", result);
    cv::imshow("perspective_correct", result);
    cv::waitKey(0);
    return 0;
}
