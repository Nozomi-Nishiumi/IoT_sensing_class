// ============================================================
// day2_3_live_tracking — ライブ映像で、色で対象を追跡する（2 日目 #3 実践 B）
//
// 静止画のプログラム（day2_1_color_image）と同じ処理を、カメラから届く 1 コマごとにくり返す。
// 対象を動かすと、重心の丸が付いてくる。
//
// 進め方
//   手順 2 〜 5 は、行の先頭に // を付けて、動かないようにしてある（コメントアウト）。
//   有効にする方法 : 「ここから」の行から「ここまで」の行までを選び、Mac は ⌘ + /、Windows は Ctrl + / を押す。
//                    もう一度押すと、もとに戻る。
//                    説明の行は //// で始めてあるので、一緒に選んでも // が残り、説明のままになる。
//   ____ と書いてある所は、空白である。その手順を有効にしたら、行の右の説明を読んで、自分で書き入れる。
//                    書き入れないと、ビルドがエラーになる（エディタでは、その場所に赤い波線が出る）。
//   手順は、番号の順に有効にする（あとの手順は、前の手順の結果を使う）。
//
// 「camera_track」ウィンドウのバー（手順 3 から使う）
//   ch0 = H（色相、0〜180）、ch1 = S（彩度、0〜255）、ch2 = V（明度、0〜255）
//   バーの下の ▲ が min、上の ▼ が max。ドラッグして動かす。色の付いた部分が、取り出す範囲になる。
//   min を max より大きくすると、「0〜max」と「min〜上限」の 2 か所が範囲になる（赤のように、色相が 0 をまたぐ色に使う）。
//   バーの値は output/camera_track.yml に保存され、次に起動したときも使われる。
//
// 画像の表示
//   表示する前に resize() で、幅 640 画素に縮小する（高さは、縦横の比が変わらないように決める）。
//
// 画像のウィンドウを選んで ESC キーを押すと、終了する。
//
// もとにしたもの: 配布環境の 04_cam_liveTracking_basics.cpp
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
    bar.setName("camera_track");
    bar.setNMaxValue(0);   // 対象の数（N）のバーは、今回は使わないので出さない
    bar.loadparameters();
    bar.createTrackbar("camera_track", 180, 255, 255);

    // 手順 1: カメラに接続する（かっこの中が、カメラの番号。day2_2_camera_check で映った番号にする）
    VideoCapture cap(0);
    if (!cap.isOpened()) {
        cout << "カメラを開けません。番号を変えるか、接続と使用許可を確認して、もう一度実行してください。" << endl;
        return 1;
    }

    while (1) {
        // カメラから、画像を 1 コマ受け取る（色の値は B・G・R の順に並ぶ）
        Mat image;
        cap >> image;
        if (image.empty()) {
            if (waitKey(10) == 27) break;
            continue;
        }
        Size viewSize(640, 640 * image.rows / image.cols);   // 表示する大きさ（幅 640 画素）
        Mat view = image.clone();                            // 結果を描き込むための画像（もとの画像の写し）

        //// 手順 2: HSV（色相・彩度・明度）に変換する
        //// ---- 手順 2 ここから ----
        // Mat hsv;
        // cvtColor(image, hsv, ____);   // ← ____ に、「B・G・R から H・S・V へ」の変換の指定を書く（day2_1 と同じ）
        //// ---- 手順 2 ここまで ----

        //// 手順 3: 範囲に入る画素を白、それ以外を黒にした画像（マスク）を作る
        //// ---- 手順 3 ここから ----
        // Mat mask;
        // colorRange(hsv, mask,
        //            bar.ch0_min, bar.ch0_max,
        //            bar.ch1_min, bar.ch1_max,
        //            bar.ch2_min, bar.ch2_max);
        // Mat maskView;
        // resize(mask, maskView, viewSize);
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
        //     Point2d center(____, ____);   // ← ____ に、重心の横の位置の式と、縦の位置の式を書く（day2_1 と同じ）
        //     circle(view, center, 20, {255, 255, 255}, -1);
        //     putText(view, format("area=%d  center=(%d, %d)", (int)maxArea, cvRound(center.x), cvRound(center.y)),
        //             Point(20, 50), FONT_HERSHEY_SIMPLEX, 1.4, {0, 0, 0}, 3);
        // } else {
        //     putText(view, "NOT FOUND", Point(20, 50), FONT_HERSHEY_SIMPLEX, 1.4, {0, 0, 255}, 3);
        // }
        //// ---- 手順 5 ここまで ----

        resize(view, view, viewSize);    // 表示用に縮小する
        imshow("live image", view);      // 結果を表示する（ここは変えない）
        if (waitKey(1) == 27) break;     // ESC キーで終了
    }
    return 0;
}
