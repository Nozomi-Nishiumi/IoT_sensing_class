// ============================================================
// scene_3d — OpenGL の 3D 表示に、計測の結果を描く関数（3 日目の付録 day3_4_ar_playground・day3_5_3d_playground で使う）
//
// 世界座標の単位は cm。原点は、原点のマーカーの中心で、x が右、y が奥、z が上（day3_2_pnp・day3_3_two_cameras と同じ）。
// どの関数も、OpenGL の描画の命令を出すだけである。ウィンドウを作ったり、キーやマウスを受け取ったりは、しない。
// 描画の関数（display）の中から、メインスレッドで呼ぶ。
//
// 視点を決める関数（どちらかを、はじめに呼ぶ）
//   setFreeView3D   : 自由に動かせる視点。シートの中心の少し上を、向きと距離で決まる位置から見る
//   setCameraView3D : カメラの視点（AR）。背景に、そのカメラの映像を描き、3D の図が、映像に重なるようにする
// 3D の図を描く関数
//   drawFloor3D     : マーカーを置いた面（格子・正方形・軸・マーカー）
//   drawCamera3D    : カメラ（四角すい）
//   drawRay3D       : カメラから伸びる光線
//   drawText3D      : 3D の位置に、文字を書く
// 画面の上の位置（左下が (0, 0)。単位は画素）に描く関数
//   drawImage2D     : 画像（テクスチャ）
//   drawText2D      : 文字
// そのほか
//   uploadTexture   : 画像を、テクスチャ（面に貼るための画像）にして、OpenGL に送る
// ============================================================
#pragma once
// Windows（MSYS2）では、OpenGL のヘッダを、OpenCV より先に読み込む（逆にすると、名前がぶつかって、ビルドできない）
#include "OpenGL_world.hpp"
#include "opencv_all.hpp"
#include <string>

// 画像（BGR）を、テクスチャにして送る。texture は、glGenTextures で用意した番号
void uploadTexture(GLuint texture, const cv::Mat& image);

// 自由に動かせる視点にする。
//   azimuth   : 見る位置の、水平の向き [度]（−90 で、手前（y の小さい側）から見る）
//   elevation : 見る位置の、高さの向き [度]（0 で真横、90 で真上）
//   distance  : 注目する点（シートの中心の、5 cm 上）からの距離 [cm]
void setFreeView3D(double azimuth, double elevation, double distance);

// カメラの視点にする（AR）。
//   backgroundTexture : 背景の映像を送るための、テクスチャの番号
//   image             : そのカメラの画像
//   K、dist           : カメラ行列と、ゆがみの係数
//   R、tvec           : 世界座標をカメラ座標に直す、回転の行列と、平行移動
//   solved            : R と tvec が、求まっているか
// 映像は、ウィンドウのまん中に、縦と横の比を保って描く。solved が false のときは、映像だけを描いて、false を返す（3D の図は、描かないこと）。
// 3D の図は、ゆがみのないカメラとして描くので、背景には、ゆがみを取り除いた映像を使う
bool setCameraView3D(GLuint backgroundTexture, const cv::Mat& image, const cv::Mat& K, const cv::Mat& dist,
                     const cv::Mat& R, const cv::Mat& tvec, bool solved);

// マーカーを置いた面を描く。灰色の格子（10 cm ごと）、マーカーの正方形（白）、世界座標の軸（x が赤、y が緑、z が青。5 cm）、
// マーカー（原点がオレンジ、ほかが黄緑）
void drawFloor3D();

// カメラを描く。
//   texture   : そのカメラの画像のテクスチャ（uploadTexture で送ってあるもの）
//   position  : カメラの位置（世界座標。3 行 1 列 [cm]）
//   imageSize : カメラの画像の大きさ [画素]
//   color     : 線の色（赤・緑・青の 3 つの数。0 〜 1）
//   label     : カメラの横に書く名前（位置の数字 [cm] が、うしろに付く）
// 四角すいの頂点が、カメラの位置。底の面（カメラから 10 cm 先）に、カメラの画像を貼る。
// カメラから面へ下ろした線（灰色）と、カメラに写る範囲（面の上の四角。暗い色）も描く
void drawCamera3D(GLuint texture, const cv::Mat& K, const cv::Mat& R, const cv::Mat& position, cv::Size imageSize,
                  const double color[3], const std::string& label);

// 光線を描く。position（世界座標の点）から、direction（世界座標の向き。長さは自由）へ伸びる線。
// 面より上から、下を向いているときは、面（z = 0）に当たる所まで描き、当たる所に点を付ける。それ以外は、100 cm の長さだけ描く
void drawRay3D(const cv::Mat& position, const cv::Mat& direction, const double color[3]);

// 3D の位置 (x, y, z) に、文字を書く（アルファベットと数字だけ）。色は、先に glColor3d で決めておく
void drawText3D(double x, double y, double z, const std::string& text);

// 画面の上の位置に、テクスチャを貼った四角を描く（左下が (x, y)、幅 w、高さ h [画素]）。画像の上の辺が、四角の上の辺になる
void drawImage2D(GLuint texture, double x, double y, double w, double h);

// 画面の上の位置 (x, y) に、文字を書く（アルファベットと数字だけ）。色は、先に glColor3d で決めておく
void drawText2D(double x, double y, const std::string& text);
