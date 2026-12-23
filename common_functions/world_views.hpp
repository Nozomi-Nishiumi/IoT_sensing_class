// ============================================================
// world_views — 世界座標のものを描く関数（4 日目の day4_2_pnp・day4_3_two_cameras で使う）
//
// 1. カメラの画像に、面の上の格子を描く関数（drawWorldGrid）
// 2. 別の視点から見た図を描く関数（makeWorldViews・drawReferencePoints・drawCamera・drawRay・drawPoint）
// どれも、OpenCV の circle や line と同じで、描き込む画像を、1 つ目に渡す。
// 描き方は、world_views.cpp に書いてある。OpenCV の描画の関数（line・circle・rectangle・arrowedLine・putText）だけを使っている。
//
// ---- 別の視点から見た図 ----
// マーカーを置いた面と、カメラ・光線・対象の位置を、世界座標のまま、2 つの向きから見た図に描く。
// 図は、幅 800 x 高さ 400 画素の 1 枚の画像（Mat）で、左半分と右半分に、1 つずつ図が入る。
//   左の図 : 真上から見た図。右が x、上が y（奥）。
//   右の図 : second に "side" を渡すと、横から見た図（x の向きから見る。右が y、上が z）。
//            second に "front" を渡すと、正面から見た図（手前から見る。右が x、上が z）。
// どちらも、1 cm を 4 画素で描く。背景は黒。真上から見た図の、暗い灰色の格子は、10 cm ごとである。
// 白い線が、マーカーの正方形（1 辺 15 cm）。矢印が、世界座標の軸（x が赤、y が緑、z が明るい青）。
//
// 使い方（くり返しの中で、1 コマごとに、新しく作って描く）
//   Mat views = makeWorldViews("side");                                     // 図を用意する（格子・面・正方形・軸までが描かれる）
//   drawReferencePoints(views, "side", objectPoints);                       // 参照点（マーカーの中心）
//   drawCamera(views, "side", position, R, K, image.size(), 色);            // カメラの位置・向き・視野
//   drawRay(views, "side", position, direction, 色);                        // カメラから伸びる光線
//   drawPoint(views, "side", point, 色, "target");                          // 点
//   imshow("views", views);                                                 // 表示する
// second（"side" か "front"）は、どの関数にも、同じものを渡す。
// ============================================================
#pragma once
#include <string>
#include <vector>
#include "opencv_all.hpp"

// カメラの画像 image に、マーカーを置いた面（z = 0）の上の、10 cm ごとの格子（灰色）を描く。x・y とも −20 〜 40 cm の範囲。
// 渡すものと、その順番は、世界座標の軸を描く OpenCV の関数 drawFrameAxes と同じ（K・ゆがみの係数・回転 rvec・平行移動 tvec）。
// PnP がうまくいっていれば、格子は、シートの上にぴったり重なる
void drawWorldGrid(cv::Mat& image, const cv::Mat& K, const cv::Mat& dist, const cv::Mat& rvec, const cv::Mat& tvec);

// 図を用意して返す（幅 800 x 高さ 400 画素）。second は、右の図の向き（"side" か "front"）
cv::Mat makeWorldViews(const std::string& second);

// 参照点（マーカーの中心。世界座標 [cm]）を描く。1 つ目（原点）はオレンジ、ほかは黄緑。真上から見た図には、座標も書く
void drawReferencePoints(cv::Mat& views, const std::string& second, const std::vector<cv::Point3f>& objectPoints);

// カメラを描く。
//   position  : カメラの位置（世界座標。3 行 1 列 [cm]）
//   R         : 世界座標をカメラ座標に直す回転の行列（3 行 3 列）
//   K         : カメラ行列
//   imageSize : カメラの画像の大きさ [画素]
//   number    : カメラの番号（カメラが 2 台あるときに、0 か 1 を渡す。丸の横に、番号を書く。1 台のときは、書かなくてよい）
// 丸がカメラの位置、太い線がカメラの向いている向き（10 cm の長さ）、暗い色の細い線がカメラの視野である。
// 視野は、画像の 4 つの角を通る光線を、カメラから 15 cm 先まで描いた四角すい（レンズのゆがみは、考えに入れていない）。
// 位置の座標 [cm] は、真上から見た図の左下に書く
void drawCamera(cv::Mat& views, const std::string& second, const cv::Mat& position, const cv::Mat& R, const cv::Mat& K,
                cv::Size imageSize, cv::Scalar color, int number = -1);

// 光線を描く。position（世界座標の点）から、direction（世界座標の向き。長さは自由）へ伸びる線。
// 面より上から、下を向いているときは、面（z = 0）に当たる所まで描き、当たる所に小さい丸を付ける。それ以外は、60 cm の長さだけ描く
void drawRay(cv::Mat& views, const std::string& second, const cv::Mat& position, const cv::Mat& direction, cv::Scalar color);

// 点（世界座標。3 行 1 列 [cm]）を描く。label を書くと、真上から見た図の左下に、label と座標 [cm] を書く
void drawPoint(cv::Mat& views, const std::string& second, const cv::Mat& point, cv::Scalar color, const std::string& label = "");
