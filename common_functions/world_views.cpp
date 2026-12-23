// 世界座標のものを描く関数（使い方は、world_views.hpp を見る）
#include "world_views.hpp"

using namespace std;
using namespace cv;

// ---- カメラの画像に、面の上の格子を描く ----

// 世界座標の点 X が、カメラの画像（幅 width x 高さ height）の中に写るかどうかを調べる（レンズのゆがみは、考えに入れない）。
// 画像の外に出る点は、ゆがみの式が成り立たず、projectPoints が、でたらめな位置を返すことがある。そのような点を、描かないために使う
static bool insideImage(Point3f X, const Mat& K, const Mat& R, const Mat& tvec, int width, int height)
{
    Mat camera = R * Mat(Vec3d(X.x, X.y, X.z)) + tvec;                              // カメラ座標での位置
    double xc = camera.at<double>(0), yc = camera.at<double>(1), zc = camera.at<double>(2);
    if (zc <= 0) return false;                                                      // カメラの後ろにある
    double u = K.at<double>(0, 0) * xc / zc + K.at<double>(0, 2);                   // 画像の上での位置（u = fx × Xc / Zc + cx）
    double v = K.at<double>(1, 1) * yc / zc + K.at<double>(1, 2);
    return u >= 0 && u < width && v >= 0 && v < height;
}

void drawWorldGrid(Mat& image, const Mat& K, const Mat& dist, const Mat& rvec, const Mat& tvec)
{
    // projectPoints : 世界座標の点を、画像の上の位置 [画素] に写す（K・ゆがみ・回転・平行移動を使う。PnP と逆向きの計算）。
    // 線の上に、2 cm ごとに点を取り、画像に写してから、となりどうしを線で結ぶ（レンズのゆがみで、線が少し曲がるため）。
    // 両はしの点が、どちらも画像の中に写るときだけ、線を引く
    Mat R;
    Rodrigues(rvec, R);
    for (int g = -20; g <= 40; g += 10) {
        vector<Point3f> alongX, alongY;   // x の向きの線（y = g）と、y の向きの線（x = g）の上の点（世界座標 [cm]）
        for (int k = -20; k <= 40; k += 2) {
            alongX.push_back(Point3f(k, g, 0));
            alongY.push_back(Point3f(g, k, 0));
        }
        vector<Point2f> imageX, imageY;   // 画像の上での位置 [画素]
        projectPoints(alongX, rvec, tvec, K, dist, imageX);
        projectPoints(alongY, rvec, tvec, K, dist, imageY);
        for (int k = 0; k + 1 < (int)imageX.size(); k++) {
            if (insideImage(alongX[k], K, R, tvec, image.cols, image.rows) && insideImage(alongX[k + 1], K, R, tvec, image.cols, image.rows)) {
                line(image, imageX[k], imageX[k + 1], {128, 128, 128}, 1);
            }
            if (insideImage(alongY[k], K, R, tvec, image.cols, image.rows) && insideImage(alongY[k + 1], K, R, tvec, image.cols, image.rows)) {
                line(image, imageY[k], imageY[k + 1], {128, 128, 128}, 1);
            }
        }
    }
}

// ---- 別の視点から見た図 ----

// 世界座標の点 (x, y, z) [cm] の、図の上での位置 [画素] を求める（1 cm を 4 画素にする。画像では下が正なので、縦は符号を逆にする）。
//   which が "top" なら、真上から見た図での位置（x と y を使う）。
//   which が "side" なら、横から見た図での位置（y と z を使う）。"front" なら、正面から見た図での位置（x と z を使う）
static Point toView(const string& which, double x, double y, double z)
{
    if (which == "top")   return Point(170, 140) + Point(cvRound(x * 4), cvRound(-y * 4));
    if (which == "front") return Point(170, 380) + Point(cvRound(x * 4), cvRound(-z * 4));
    return Point(260, 380) + Point(cvRound(y * 4), cvRound(-z * 4));
}

// どの関数も、はじめに、views の左半分（topView）と右半分（secondView）を取り出す。
// 取り出したものは、views の一部を指しているので、そこに描くと、views に描かれる。線が、となりの図にはみ出すこともない

Mat makeWorldViews(const string& second)
{
    Mat views(400, 800, CV_8UC3, Scalar(0, 0, 0));           // 背景は黒
    Mat topView = views(Rect(0, 0, 400, 400)), secondView = views(Rect(400, 0, 400, 400));
    for (int g = -100; g <= 100; g += 10) {                  // 真上から見た図の、10 cm ごとの格子（暗い灰色）
        line(topView, toView("top", g, -100, 0), toView("top", g, 100, 0), {50, 50, 50}, 1);
        line(topView, toView("top", -100, g, 0), toView("top", 100, g, 0), {50, 50, 50}, 1);
    }
    line(secondView, toView(second, -100, -100, 0), toView(second, 100, 100, 0), {150, 150, 150}, 1);   // マーカーを置いた面（z = 0。明るい灰色）
    rectangle(topView, toView("top", 0, 0, 0), toView("top", 15, 15, 0), {255, 255, 255}, 1);           // マーカーの正方形（白）
    line(secondView, toView(second, 0, 0, 0), toView(second, 15, 15, 0), {255, 255, 255}, 2);           // 正方形（右の図では、線になる）
    arrowedLine(topView, toView("top", 0, 0, 0), toView("top", 5, 0, 0), {0, 0, 255}, 2);               // x 軸（赤）
    arrowedLine(topView, toView("top", 0, 0, 0), toView("top", 0, 5, 0), {0, 255, 0}, 2);               // y 軸（緑）
    if (second == "front") arrowedLine(secondView, toView(second, 0, 0, 0), toView(second, 5, 0, 0), {0, 0, 255}, 2);   // 右の図の横の軸（正面からなら x）
    else                   arrowedLine(secondView, toView(second, 0, 0, 0), toView(second, 0, 5, 0), {0, 255, 0}, 2);   // （横からなら y）
    arrowedLine(secondView, toView(second, 0, 0, 0), toView(second, 0, 0, 5), {255, 160, 0}, 2);        // z 軸（黒の背景で見えるよう、明るい青にする）
    putText(topView, "top (x: right, y: up)", Point(10, 20), FONT_HERSHEY_SIMPLEX, 0.5, {255, 255, 255}, 1);
    putText(secondView, (second == "front") ? "front (x: right, z: up)" : "side (y: right, z: up)", Point(10, 20), FONT_HERSHEY_SIMPLEX, 0.5, {255, 255, 255}, 1);
    return views;
}

void drawReferencePoints(Mat& views, const string& second, const vector<Point3f>& objectPoints)
{
    Mat topView = views(Rect(0, 0, 400, 400)), secondView = views(Rect(400, 0, 400, 400));
    for (int i = (int)objectPoints.size() - 1; i >= 0; i--) {   // 原点を最後に描く（右の図で、ほかの点と重なっても見えるように）
        Point3f q = objectPoints[i];
        Scalar color = (i == 0) ? Scalar(20, 110, 255) : Scalar(30, 230, 170);   // 原点はオレンジ、ほかは黄緑（シートと同じ色）
        circle(topView, toView("top", q.x, q.y, q.z), 5, color, -1);
        circle(secondView, toView(second, q.x, q.y, q.z), 5, color, -1);
        Point shift((q.x < 7.5) ? -95 : 10, (q.y < 7.5) ? 18 : -10);            // 座標の文字を、正方形の外側に書く（7.5 は、正方形の中心）
        putText(topView, format("(%.0f, %.0f, %.0f)", q.x, q.y, q.z), toView("top", q.x, q.y, q.z) + shift, FONT_HERSHEY_SIMPLEX, 0.45, color, 1);
    }
}

void drawCamera(Mat& views, const string& second, const Mat& position, const Mat& R, const Mat& K, Size imageSize, Scalar color, int number)
{
    Mat topView = views(Rect(0, 0, 400, 400)), secondView = views(Rect(400, 0, 400, 400));
    double x = position.at<double>(0), y = position.at<double>(1), z = position.at<double>(2);
    Scalar dark = color * 0.5;                                  // 視野を描く色（カメラの色を、暗くしたもの）
    // カメラの視野（四角すい）: 画像の 4 つの角を通る光線を、カメラから 15 cm 先まで描く
    vector<Point2d> imageCorners = { {0, 0}, {(double)imageSize.width, 0}, {(double)imageSize.width, (double)imageSize.height}, {0, (double)imageSize.height} };
    vector<Vec3d> ends;                                         // 光線の先の点（世界座標）
    for (Point2d p : imageCorners) {
        Mat ray = K.inv() * Mat(Vec3d(p.x, p.y, 1)) * 15;       // カメラ座標での、光線の先の点（奥行き 15 cm）
        Mat end = R.t() * ray + position;                       // 世界座標に直す（R X + t = ray を、X について解いたもの）
        ends.push_back(Vec3d(end));
    }
    for (int i = 0; i < 4; i++) {
        Vec3d a = ends[i], b = ends[(i + 1) % 4];               // となり合う 2 つの角
        line(topView, toView("top", x, y, z), toView("top", a[0], a[1], a[2]), dark, 1);                    // カメラから角へ
        line(topView, toView("top", a[0], a[1], a[2]), toView("top", b[0], b[1], b[2]), dark, 1);           // 角と角を結ぶ
        line(secondView, toView(second, x, y, z), toView(second, a[0], a[1], a[2]), dark, 1);
        line(secondView, toView(second, a[0], a[1], a[2]), toView(second, b[0], b[1], b[2]), dark, 1);
    }
    // カメラの向き : カメラ座標の前方 (0, 0, 1) を、世界座標の向きに直したもの（向きには、平行移動は関係しないので、R の転置を掛けるだけ）
    Mat forward = R.t() * Mat(Vec3d(0, 0, 1));
    double fx = forward.at<double>(0) * 10, fy = forward.at<double>(1) * 10, fz = forward.at<double>(2) * 10;   // 10 cm の長さにする
    line(secondView, toView(second, x, y, 0), toView(second, x, y, z), {150, 150, 150}, 1);                 // 面からの高さ（明るい灰色）
    line(topView, toView("top", x, y, z), toView("top", x + fx, y + fy, z + fz), color, 2);
    line(secondView, toView(second, x, y, z), toView(second, x + fx, y + fy, z + fz), color, 2);
    circle(topView, toView("top", x, y, z), 6, color, -1);                                                  // カメラの位置
    circle(secondView, toView(second, x, y, z), 6, color, -1);
    // 番号と、位置の座標を書く。座標は、左下に書く（カメラ 1 は、カメラ 0 の 1 行上）
    string name = "camera";
    int row = 0;
    if (number >= 0) {
        putText(topView, to_string(number), toView("top", x, y, z) + Point(8, -8), FONT_HERSHEY_SIMPLEX, 0.5, color, 1);
        putText(secondView, to_string(number), toView(second, x, y, z) + Point(8, -8), FONT_HERSHEY_SIMPLEX, 0.5, color, 1);
        name = "camera " + to_string(number);
        row = number;
    }
    putText(topView, format("%s (%.1f, %.1f, %.1f)", name.c_str(), x, y, z), Point(10, 385 - 20 * row), FONT_HERSHEY_SIMPLEX, 0.5, color, 1);
}

void drawRay(Mat& views, const string& second, const Mat& position, const Mat& direction, Scalar color)
{
    Mat topView = views(Rect(0, 0, 400, 400)), secondView = views(Rect(400, 0, 400, 400));
    double x = position.at<double>(0), y = position.at<double>(1), z = position.at<double>(2);
    double dx = direction.at<double>(0), dy = direction.at<double>(1), dz = direction.at<double>(2);
    bool hits = (dz < 0 && z > 0);                              // 面より上から、下を向いているか（面に当たるか）
    // 光線の上の点は、position + s × direction。面に当たるのは、z + s × dz = 0 となる s のとき
    double s = hits ? -z / dz : 60 / sqrt(dx * dx + dy * dy + dz * dz);
    double ex = x + s * dx, ey = y + s * dy, ez = z + s * dz;   // 線の先
    line(topView, toView("top", x, y, z), toView("top", ex, ey, ez), color, 1);
    line(secondView, toView(second, x, y, z), toView(second, ex, ey, ez), color, 1);
    if (hits) {
        circle(topView, toView("top", ex, ey, ez), 3, color, -1);           // 面に当たる所
        circle(secondView, toView(second, ex, ey, ez), 3, color, -1);
    }
}

void drawPoint(Mat& views, const string& second, const Mat& point, Scalar color, const string& label)
{
    Mat topView = views(Rect(0, 0, 400, 400)), secondView = views(Rect(400, 0, 400, 400));
    double x = point.at<double>(0), y = point.at<double>(1), z = point.at<double>(2);
    circle(topView, toView("top", x, y, z), 5, color, -1);
    circle(secondView, toView(second, x, y, z), 5, color, -1);
    if (!label.empty()) {   // カメラの座標（下の 2 行）の上の行に書く
        putText(topView, format("%s (%.1f, %.1f, %.1f)", label.c_str(), x, y, z), Point(10, 345), FONT_HERSHEY_SIMPLEX, 0.5, color, 1);
    }
}
