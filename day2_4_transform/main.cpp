// ============================================================
// day2_4_transform — 透視変換（2 日目 #4）
//
// 画像の上の点を、決まった規則で別の位置へ移すことを、変換という。
// 透視変換は、4 点の移動先を決めると、1 つに決まる。平行な線が、平行でなくなることがある。
// 斜めから見た平面を、真上から見た形に直すことができる。
//
// 進め方
//   手順 2・3 は、行の先頭に // を付けて、動かないようにしてある（コメントアウト）。
//   有効にする方法 : 「ここから」の行から「ここまで」の行までを選び、Mac は ⌘ + /、Windows は Ctrl + / を押す。
//                    もう一度押すと、もとに戻る。
//                    説明の行は //// で始めてあるので、一緒に選んでも // が残り、説明のままになる。
//   ____ と書いてある所は、空白である。その手順を有効にしたら、行の右の説明を読んで、自分で書き入れる。
//                    書き入れないと、ビルドがエラーになる（エディタでは、その場所に赤い波線が出る）。
//   移動先の点の数値を書き換えて、実行し直す。結果がどう変わるかを見る。
//
// 画像（どちらも幅 640 x 高さ 360 画素）
//   common_data/transform_grid.png : 40 画素ごとの格子と、中央の長方形。
//       長方形の角に、番号の印がある（0 左上 = 赤、1 右上 = 緑、2 右下 = 青、3 左下 = 黄）。
//   common_data/oblique_floor.png  : 床の上の正方形（30 cm x 30 cm、5 cm ごとの線）を、斜め上から見た画像。
//
// ツール : showCursorPosition(ウィンドウの名前, 画像);   ← imshow のすぐあとに書く
//   画像の上にカーソルを置くと、その位置に小さな点が出て、位置 [画素] が「cursor」ウィンドウに出る。
//   クリックすると、その位置が「cursor」ウィンドウに残り（4 つまで。いちばん新しいものに new と付く）、ターミナルにも出る。
//   点の位置を調べて、数値を書き換えるときに使う。
//   使い方が分かれば十分である（しくみは、授業では扱わない）。
//
// 点の位置は (横, 縦) の順に書く。単位は画素で、画像の左上が (0, 0)、右へ行くと横が増え、下へ行くと縦が増える。
// 画像のウィンドウを選んで何かキーを押すと、終了する。
// ============================================================
#include <iostream>
#include <vector>
#include "OpenCV_functions.hpp"
#include "opencv_all.hpp"

using namespace std;
using namespace cv;

int main()
{
    // 手順 1: 画像を読み込んで、表示する
    Mat image = imread("../common_data/transform_grid.png");
    if (image.empty()) {
        cout << "画像を読み込めません。このフォルダの main.cpp を開いてから実行してください。" << endl;
        return 1;
    }
    imshow("image", image);
    showCursorPosition("image", image);   // ツール : カーソルの位置を表示する

    //// 手順 2: 透視変換。4 点（印の 0・1・2・3）の移動先を決める
    //// ---- 手順 2 ここから ----
    // vector<Point2f> from4 = { {170, 80}, {470, 80}, {470, 280}, {170, 280} };   // もとの位置（印の 0・1・2・3）
    // vector<Point2f> to4   = { {220, 80}, {420, 80}, {470, 280}, {170, 280} };   // 移動先。ここを書き換える
    // Mat P = ____;   // ← ____ に、from4 と to4 から、透視変換の行列（3 行 3 列）を求める関数の呼び出しを書く
    // printMatrix("透視変換の行列", P);                                           // 行列の中身を、ターミナルに表示する
    // Mat perspective;
    // warpPerspective(image, perspective, P, image.size());                       // 画像全体を変換する
    // imshow("perspective", perspective);
    // showCursorPosition("perspective", perspective);
    //// ---- 手順 2 ここまで ----

    //// 手順 3: 斜めから見た床の画像を、真上から見た画像に直す。
    ////         正方形（15 cm x 15 cm）の 4 つの角を、幅 360 x 高さ 360 画素の画像の 4 つの角へ移す（1 cm が 24 画素になる）
    //// ---- 手順 3 ここから ----
    // Mat oblique = imread("../captured_images/1210_175117.png");
    // vector<Point2f> corners    = { {190, 110}, {470, 120}, {585, 320}, {65, 335} };   // 斜めの画像での、正方形の角（印の 0・1・2・3）
    // vector<Point2f> topCorners = { {0, 0}, {360, 0}, {360, 360}, {0, 360} };          // 真上から見た画像での、正方形の角
    // Mat H = ____;   // ← ____ に、corners と topCorners から、透視変換の行列を求める関数の呼び出しを書く（手順 2 と同じ関数）
    // Mat top;
    // warpPerspective(oblique, top, H, Size(360, 360));
    // imshow("oblique", oblique);
    // showCursorPosition("oblique", oblique);
    // imshow("top view", top);
    // showCursorPosition("top view", top);
    //// ---- 手順 3 ここまで ----

    waitKey(0);   // キーが押されるまで待つ
    return 0;
}
