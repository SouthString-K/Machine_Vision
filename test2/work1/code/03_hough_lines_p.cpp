// 练习4：概率霍夫变换 HoughLinesP
// 1) 按长度过滤掉孔洞、圆弧处的零碎线段
// 2) 把同一条直边上被打断的共线线段分组
// 3) 收集每组附近的真实边缘像素，用 fitLine 拟合出贴合边缘的直线再画
#include <opencv2/opencv.hpp>
#include <opencv2/geometry/2d.hpp>   // OpenCV5 中 fitLine 移到此头文件
#include <iostream>
#include <cmath>
#include <vector>
#include <algorithm>

struct Seg {
    cv::Point2f p1, p2;  // 两端点
    double angle;        // 方向角，归一化到 [0, PI)
    double rho;          // 直线法向距离（判断共线用）
};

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

    // 概率霍夫变换检测直线段
    std::vector<cv::Vec4i> lines;
    cv::HoughLinesP(edges, lines, 1, CV_PI / 180, 10, 5, 3);

    // 只保留长度 >= 15 的线段，并计算角度和 rho
    std::vector<Seg> segs;
    for (const cv::Vec4i& l : lines) {
        double len = std::hypot(l[2] - l[0], l[3] - l[1]);
        if (len < 15) continue;
        Seg s;
        s.p1 = cv::Point2f(l[0], l[1]);
        s.p2 = cv::Point2f(l[2], l[3]);
        s.angle = std::atan2(l[3] - l[1], l[2] - l[0]);
        if (s.angle < 0) s.angle += CV_PI;              // 归一化到 [0, PI)
        double nx = std::cos(s.angle + CV_PI / 2);      // 法向量
        double ny = std::sin(s.angle + CV_PI / 2);
        s.rho = s.p1.x * nx + s.p1.y * ny;              // 同一直线上的点 rho 相同
        segs.push_back(s);
    }

    // 共线分组：角度差 < 8° 且 rho 差 < 3 像素的线段属于同一条直边
    // （同一条边因模糊/抖动，各段角度可能相差数度；不同的边靠 rho 区分）
    std::sort(segs.begin(), segs.end(),
              [](const Seg& a, const Seg& b) { return a.angle < b.angle; });
    std::vector<std::vector<Seg>> groups;
    for (const Seg& s : segs) {
        bool placed = false;
        for (auto& g : groups) {
            double da = std::abs(s.angle - g.front().angle);
            if (da < 8 * CV_PI / 180 && std::abs(s.rho - g.front().rho) < 3) {
                g.push_back(s);
                placed = true;
                break;
            }
        }
        if (!placed) groups.push_back({s});
    }

    // 全部边缘像素，供拟合使用
    std::vector<cv::Point2f> edgePts;
    cv::findNonZero(edges, edgePts);

    int drawn = 0;
    for (const auto& g : groups) {
        // 组的粗略直线：平均角度、平均 rho，仅用于收集附近的边缘点
        double angle = 0, rho = 0, tMin = 1e9, tMax = -1e9;
        for (const auto& s : g) { angle += s.angle; rho += s.rho; }
        angle /= g.size();
        rho /= g.size();
        double nx = -std::sin(angle), ny = std::cos(angle);   // 法向量
        double dx = std::cos(angle), dy = std::sin(angle);    // 方向向量
        for (const auto& s : g) {
            for (const cv::Point2f& p : {s.p1, s.p2}) {
                double t = p.x * dx + p.y * dy;
                tMin = std::min(tMin, t);
                tMax = std::max(tMax, t);
            }
        }

        // 收集落在粗线两侧 2 像素内、且在组覆盖范围内的真实边缘点
        std::vector<cv::Point2f> pts;
        for (const cv::Point2f& p : edgePts) {
            double dist = std::abs(p.x * nx + p.y * ny - rho);
            double t = p.x * dx + p.y * dy;
            if (dist < 2.0 && t > tMin - 5 && t < tMax + 5) pts.push_back(p);
        }
        if (pts.size() < 5) continue;

        // 对真实边缘点做最小二乘直线拟合 -> 贴合边缘
        cv::Vec4f fit;
        cv::fitLine(pts, fit, cv::DIST_L2, 0, 0.01, 0.01);
        double vx = fit[0], vy = fit[1], x0 = fit[2], y0 = fit[3];

        // 边缘点投影到拟合方向上，取两端画出完整直边
        double fMin = 1e9, fMax = -1e9;
        for (const cv::Point2f& p : pts) {
            double t = (p.x - x0) * vx + (p.y - y0) * vy;
            fMin = std::min(fMin, t);
            fMax = std::max(fMax, t);
        }
        cv::Point q1(cvRound(x0 + fMin * vx), cvRound(y0 + fMin * vy));
        cv::Point q2(cvRound(x0 + fMax * vx), cvRound(y0 + fMax * vy));
        cv::line(src, q1, q2, cv::Scalar(0, 255, 255), 1, cv::LINE_AA);
        drawn++;
    }

    std::cout << "拟合后提取了 " << drawn << " 条主要直边" << std::endl;

    cv::imwrite("../result/result_hough_lines_p.jpg", src);
    cv::imshow("src", src);
    cv::waitKey(0);
    return 0;
}
