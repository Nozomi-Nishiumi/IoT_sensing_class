// ============================================================
// day2_1_color_image — 静止画から、色で対象を取り出す（2 日目 #3 実践 A）
//
// 進め方
//   手順 2 〜 5 は、行の先頭に // を付けて、動かないようにしてある（コメントアウト）。
//   授業の進行に合わせて、手順を 1 つずつ有効にし、実行して結果を見る。
//   有効にする方法 : 「ここから」の行から「ここまで」の行までを選び、Mac は ⌘ + /、Windows は Ctrl + / を押す。
//                    もう一度押すと、もとに戻る。
//                    説明の行は //// で始めてあるので、一緒に選んでも // が残り、説明のままになる。
//   ____ と書いてある所は、空白である。その手順を有効にしたら、行の右の説明を読んで、自分で書き入れる。
//                    書き入れないと、ビルドがエラーになる（エディタでは、その場所に赤い波線が出る）。
//   手順は、番号の順に有効にする（あとの手順は、前の手順の結果を使う）。
//
// 「colortrack」ウィンドウのバー（手順 3 から使う）
//   ch0 = H（色相、0〜180）、ch1 = S（彩度、0〜255）、ch2 = V（明度、0〜255）
//   バーの下の ▲ が min、上の ▼ が max。ドラッグして動かす。色の付いた部分が、取り出す範囲になる。
//   min を max より大きくすると、「0〜max」と「min〜上限」の 2 か所が範囲になる（赤のように、色相が 0 をまたぐ色に使う）。
//   バーの値は output/colortrack.yml に保存され、次に起動したときも使われる。
//
// 画像の表示
//   もとの画像は大きいので、表示する前に resize() で縮小する。Size(幅, 高さ) の数値が、表示する大きさ [画素] になる。
//   数値は、ノートパソコンの画面の縦・横およそ 1/2 に収まる大きさ（幅 640 x 高さ 360 画素まで）にしてある。
//
// ESC キーで終了する。
//
// もとにしたもの: 配布環境の 02_colorTracking.cpp
// ============================================================
#include <iostream>
#include "OpenCV_functions.hpp"
#include "opencv_all.hpp"

using namespace std;
using namespace cv;

const double MIN_AREA = 200;   // 輪郭の面積がこれより小さいときは、「見つからない」とする [画素]

int main()
{
    // 準備: 色の範囲を決めるバーを用意する
    Trackbar bar;
    bar.setName("colortrack");
    bar.setNMaxValue(0);   // 対象の数（N）のバーは、今回は使わないので出さない
    bar.loadparameters();
    bar.createTrackbar("colortrack", 180, 255, 255);

    // 手順 1: 画像を読み込む（色の値は B・G・R の順に並ぶ）
    Mat image = imread("../common_data/camera_image.png");
    if (image.empty()) {
        cout << "画像を読み込めません。このフォルダの main.cpp を開いてから実行してください。" << endl;
        return 1;
    }
    cout << "画像の大きさ: 幅 " << image.cols << " x 高さ " << image.rows << " 画素" << endl;

    //// 手順 2: HSV（色相・彩度・明度）に変換する。H・S・V の 3 枚に分け、横に並べて表示する
    //// ---- 手順 2 ここから ----
    // Mat hsv;
    // cvtColor(image, hsv, ____);   // ← ____ に、「B・G・R から H・S・V へ」の変換の指定を書く
    // vector<Mat> channels;
    // split(hsv, channels);            // channels[0] = H、channels[1] = S、channels[2] = V
    // Mat hsvView;
    // hconcat(channels, hsvView);      // 左から H、S、V の順に並べる（値が大きい画素ほど白い）
    // resize(hsvView, hsvView, Size(640, 153));
    // imshow("H | S | V", hsvView);
    //// ---- 手順 2 ここまで ----

    while (1) {
        Mat view = image.clone();   // 結果を描き込むための画像（もとの画像の写し）

        //// 手順 3: 範囲に入る画素を白、それ以外を黒にした画像（マスク）を作る
        //// ---- 手順 3 ここから ----
        // Mat mask;
        // colorRange(hsv, mask,
        //            bar.ch0_min, bar.ch0_max,
        //            bar.ch1_min, bar.ch1_max,
        //            bar.ch2_min, bar.ch2_max);
        // Mat maskView;                               // 表示用に縮小したマスク（mask そのものは、手順 4 で使うので縮小しない）
        // resize(mask, maskView, Size(502, 360));
        // imshow("mask", maskView);
        //// ---- 手順 3 ここまで ----

        //// 手順 4: 白いかたまりの輪郭を取り出し、面積が最大のものを選ぶ（小さなノイズは選ばれない）
        //// ---- 手順 4 ここから ----
        // vector<vector<Point>> contours;
        // findContours(mask, contours, RETR_EXTERNAL, CHAIN_APPROX_SIMPLE);
        // int largest = -1;
        // double maxArea = 0;
        // for (int i = 0; i < (int)contours.size(); i++) {
        //     double area = contourArea(contours[i]);
        //     if (area > maxArea) {
        //         maxArea = area;
        //         largest = i;
        //     }
        // }
        // drawContours(view, contours, -1, {255, 0, 0}, 2);        // すべての輪郭を青い線で描く
        // drawContours(view, contours, largest, {0, 255, 0}, 3);   // 面積が最大の輪郭を緑の線で描く
        //// ---- 手順 4 ここまで ----

        //// 手順 5: 選んだ輪郭の重心（m10 / m00, m01 / m00）を求める。m00 は面積にあたる
        //// ---- 手順 5 ここから ----
        // if (maxArea >= MIN_AREA) {
        //     Moments m = moments(contours[largest]);
        //     Point2d center(____, ____);   // ← ____ に、重心の横の位置の式と、縦の位置の式を書く（m.m00・m.m10・m.m01 を使う）
        //     circle(view, center, 20, {255, 255, 255}, -1);
        //     putText(view, format("area=%d  center=(%d, %d)", (int)maxArea, cvRound(center.x), cvRound(center.y)),
        //             Point(20, 50), FONT_HERSHEY_SIMPLEX, 1.4, {0, 0, 0}, 3);
        // } else {
        //     putText(view, "NOT FOUND", Point(20, 50), FONT_HERSHEY_SIMPLEX, 1.4, {0, 0, 255}, 3);
        // }
        //// ---- 手順 5 ここまで ----

        resize(view, view, Size(502, 360));   // 表示用に縮小する（幅 502 x 高さ 360 画素）
        imshow("window", view);               // 結果を表示する（ここは変えない）
        if (waitKey(1) == 27) break;   // ESC キーで終了
    }
    return 0;
}
