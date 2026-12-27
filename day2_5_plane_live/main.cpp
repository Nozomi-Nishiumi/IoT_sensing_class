// ============================================================
// day2_5_plane_live — ライブ映像で、平面の上の対象の位置を実際の長さで測る（2 日目 #4）
//
// 板を斜め上から写したライブ映像の上で、板の上に置いた対象の位置を、実際の長さ（cm など）で測る。
// 基準にするのは、板の上に正方形に置いた 4 個のマーカーの中心である（day2_4 と同じ、1 辺 15 cm の正方形）。
// 透視変換の行列があれば、画像の上の位置（画素）を、板の上の実際の位置に直せる。その方法は 2 つある。
//   手順 3 : 画像全体を、真上から見た形に直す。その画像の上で対象を探し、位置を読む。
//   手順 4 : 画像は直さない。カメラの画像の上で対象を探し、見つけた 1 点の位置だけを、行列で変換する。
// 行列の求め方も 2 つある。
//   手順 2 : 4 個のマーカーの中心の位置 [画素] を、数値で書く（day2_4_transform の手順 4 に書いた値を写す）。
//            カメラと板の位置関係が変わらない間だけ、使える。
//   手順 5 : マーカーを 1 コマごとに色で追跡して、行列を求め直す。カメラや板を動かしても、そのまま位置を測れる。
//
// 進め方
//   （この版は、すべての手順を有効にし、空白を埋めてある。下の説明は、空白があったときの進め方である。空白だった所には、右に「← ____ に、…」の説明が残っている。）
//   手順 2 〜 5 は、行の先頭に // を付けて、動かないようにしてある（コメントアウト）。
//   有効にする方法 : 「ここから」の行から「ここまで」の行までを選び、Mac は ⌘ + /、Windows は Ctrl + / を押す。
//                    もう一度押すと、もとに戻る。
//                    説明の行は //// で始めてあるので、一緒に選んでも // が残り、説明のままになる。
//   ____ と書いてある所は、空白である。その手順を有効にしたら、行の右の説明を読んで、自分で書き入れる。
//                    書き入れないと、ビルドがエラーになる（エディタでは、その場所に赤い波線が出る）。
//   手順は、番号の順に有効にする（あとの手順は、前の手順の結果を使う）。
//
// 用意するもの
//   ・マーカー 4 個。中心どうしが正方形（1 辺 15 cm。day2_4 と同じ）になるように置く。
//     原点にするマーカーは 1 色、ほかの 3 個は、それとは別の 1 色にそろえる。
//   ・測る対象 1 個。マーカーの 2 色とは別の色にする（合わせて 3 色を使う）。
//
// 位置の表し方
//   原点は、原点のマーカーの中心（手順 2 では、corners の 1 つ目に書いた点）。
//   x は、原点から時計回りに次のマーカーへ向かう向き。y は、原点から反時計回りに次のマーカーへ向かう向き。
//   行列で求まるのは、真上から見た画像（幅 360 x 高さ 360 画素）の上での位置 [画素] である。
//   実際の長さに直すには、1 cm が何画素にあたるかを自分で計算して、その数で割る（手順 3・4 の空白）。
//   360 は、きりのよい値を選んだだけである。縦と横の比が、実際の形（正方形）と同じであればよい。
//
// 手順のブロックの並び
//   くり返しの中では、手順 5 のブロックを、手順 3・4 のブロックより前に置いてある。
//   マーカーから求め直した行列を、同じコマの手順 3・4 ですぐに使うためである（あとに置くと、表示が 1 コマ遅れる）。
//   有効にする順番は、番号のとおり（2 → 3 → 4 → 5）でよい。
//
// カメラの設定
//   day2_2 で写真を保存したときと同じ設定にする。設定が違うと、写る範囲が変わり、角の位置が合わなくなる。
//   はじめは、day2_2 の手順 3 と同じ 幅 640 x 高さ 480 を要求している。
//
// 色のバー
//   「plane_live」 : 測る対象の色（手順 3 から使う）。使い方は、day2_1・day2_3 と同じ。
//   「origin」     : 原点のマーカーの色（手順 5）。
//   「others」     : ほかの 3 個のマーカーの色（手順 5）。
//   手順 5 では、見つかったマーカーに、カメラの画像の上で黄色の丸が付く。
//   4 個とも見つかると、番号（0 が原点。そこから時計回りに 1・2・3）が付く。
//
// 画像のウィンドウを選んで ESC キーを押すと、終了する。
// ============================================================
#include <iostream>
#include <vector>
#include "OpenCV_functions.hpp"
#include "opencv_all.hpp"

using namespace std;
using namespace cv;

int main()
{
    // 準備: 測る対象の色の範囲を決めるバーを用意する
    Trackbar bar;
    bar.setName("plane_live");
    bar.setNMaxValue(0);   // 対象の数（N）のバーは、今回は使わないので出さない
    bar.loadparameters();
    bar.createTrackbar("plane_live", 180, 255, 255);

    // 手順 1: カメラに接続する（かっこの中が、カメラの番号）。設定は、写真を保存したときと同じにする
    VideoCapture cap(0);
    if (!cap.isOpened()) {
        cout << "カメラを開けません。番号を変えるか、接続と使用許可を確認して、もう一度実行してください。" << endl;
        return 1;
    }
    cap.set(CAP_PROP_FRAME_WIDTH, 640);
    cap.set(CAP_PROP_FRAME_HEIGHT, 480);
    Size topSize(360, 360);   // 真上から見た画像の大きさ [画素]（day2_4 と同じ）

    // 手順 2: 透視変換の行列を求める（くり返しの前に、1 回だけ）。
    //         corners と topCorners は、day2_4 の手順 4 に書いた数値を写す
    // ---- 手順 2 ここから ----
    vector<Point2f> corners    = { {285, 300}, {214, 123}, {416, 72}, {520, 225} };   // ← ____ に、画像の上での、マーカーの中心 [画素] を 4 つ書く（原点から時計回り。day2_4 の手順 4 に書いた値を写す）
    vector<Point2f> topCorners = { {0, 0}, {360, 0}, {360, 360}, {0, 360} };   // ← ____ に、真上から見た画像（幅 360 x 高さ 360 画素）の 4 つの角を書く（corners と同じ順に）
    Mat H = getPerspectiveTransform(corners, topCorners);
    // ---- 手順 2 ここまで ----

    while (1) {
        // カメラから、画像を 1 コマ受け取り、幅 640 画素にそろえる（写真をそろえたのと同じ大きさ）
        Mat image;
        cap >> image;
        if (image.empty()) {
            if (waitKey(10) == 27) break;
            continue;
        }
        resize(image, image, Size(640, 640 * image.rows / image.cols));
        Mat view = image.clone();   // カメラの画像に、結果を描き込むための写し

        // 手順 5: 4 個のマーカー（原点 1 個と、ほかの 3 個。色を変えておく）を追跡して、行列を求め直す。
        //         このコマの手順 3・4 ですぐに使えるよう、くり返しの最初に置いてある
        // ---- 手順 5 ここから ----
        Trackbar& barOrigin = colorBar("origin");   // 原点のマーカーの色のバー（はじめて呼ばれたときに作られる）
        Trackbar& barOthers = colorBar("others");   // ほかの 3 個のマーカーの色のバー
        Mat hsvImage, maskOrigin, maskOthers;
        cvtColor(image, hsvImage, COLOR_BGR2HSV);
        colorRange(hsvImage, maskOrigin,
                   barOrigin.ch0_min, barOrigin.ch0_max,
                   barOrigin.ch1_min, barOrigin.ch1_max,
                   barOrigin.ch2_min, barOrigin.ch2_max);
        colorRange(hsvImage, maskOthers,
                   barOthers.ch0_min, barOthers.ch0_max,
                   barOthers.ch1_min, barOthers.ch1_max,
                   barOthers.ch2_min, barOthers.ch2_max);
        vector<Point2f> markers = get_N_targetpoints(maskOrigin, 1);   // 原点のマーカー（面積が最大のもの 1 個）
        vector<Point2f> others  = get_N_targetpoints(maskOthers, 3);   // ほかのマーカー（面積の大きい順に 3 個）
        markers.insert(markers.end(), others.begin(), others.end());   // 原点を先頭にして、1 つにまとめる
        for (int i = 0; i < (int)markers.size(); i++) {
            circle(view, markers[i], 8, {0, 255, 255}, 2);             // 見つけたマーカーに、黄色の丸を付ける
        }
        if (markers.size() == 4) {
            // マーカーの中心の、真上から見た画像での位置（手順 2 の topCorners。原点が先頭）を、共通の関数に渡せる形にする
            vector<Point3f> topCorners3;
            for (int i = 0; i < 4; i++) {
                topCorners3.push_back(Point3f(topCorners[i].x, topCorners[i].y, 0));
            }
            // どのマーカーがどの位置にあたるかを決める（共通の関数。どちらも、原点から時計回りの順に並べて対応させる）
            auto [markerPoints, matchedTop] = matchCorrespondingPoints(markers, topCorners3);
            vector<Point2f> topPoints;
            for (int i = 0; i < 4; i++) {
                topPoints.push_back(Point2f(matchedTop[i].x, matchedTop[i].y));   // 真上から見た画像での位置
                putText(view, to_string(i), markerPoints[i] + Point2f(10, -10), FONT_HERSHEY_SIMPLEX, 0.8, {0, 255, 255}, 2);
            }
            H = getPerspectiveTransform(markerPoints, topPoints);      // 行列を求め直す
        }
        // ---- 手順 5 ここまで ----

        // 手順 3: 1 コマごとに、真上から見た形に直し、その上で、色で対象を取り出して、実際の位置を表示する。
        //         真上から見た画像では、正方形の 1 辺（実際は 15 cm）が 360 画素になっている
        // ---- 手順 3 ここから ----
        Mat top;
        warpPerspective(image, top, H, topSize);   // ← ____ に、画像全体を変換する関数の名前と、透視変換の行列を書く
        Mat hsvTop, maskTop;
        cvtColor(top, hsvTop, COLOR_BGR2HSV);
        colorRange(hsvTop, maskTop,
                   bar.ch0_min, bar.ch0_max,
                   bar.ch1_min, bar.ch1_max,
                   bar.ch2_min, bar.ch2_max);
        vector<Point2f> foundTop = get_N_targetpoints(maskTop, 1);   // 面積が最大の輪郭の重心（day2_1 の手順 4・5 をまとめた共通の関数）
        if (!foundTop.empty()) {
            circle(top, foundTop[0], 6, {255, 255, 255}, -1);
            putText(top, format("x=%.1f  y=%.1f", foundTop[0].x / 24, foundTop[0].y / 24),   // ← ____ に、foundTop[0] の横・縦の位置 [画素] を、cm に直す式を書く（1 cm が何画素にあたるかを、自分で計算する）
                    Point(10, 30), FONT_HERSHEY_SIMPLEX, 0.8, {0, 0, 255}, 2);
        }
        resize(maskTop, maskTop, Size(), 0.5, 0.5);   // マスクは、縦・横を半分にして表示する
        imshow("mask", maskTop);
        imshow("top view", top);
        // ---- 手順 3 ここまで ----

        // 手順 4: カメラの画像の上で、色で対象を取り出す。見つけた 1 点の位置だけを、行列で変換する（画像は変換しない）
        // ---- 手順 4 ここから ----
        Mat hsv, mask;
        cvtColor(image, hsv, COLOR_BGR2HSV);
        colorRange(hsv, mask,
                   bar.ch0_min, bar.ch0_max,
                   bar.ch1_min, bar.ch1_max,
                   bar.ch2_min, bar.ch2_max);
        vector<Point2f> found = get_N_targetpoints(mask, 1);   // カメラの画像での位置 [画素]
        if (!found.empty()) {
            vector<Point2f> onTop;
            perspectiveTransform(found, onTop, H);   // ← ____ に、found の位置を行列 H で変換して、onTop に入れる関数の呼び出しを書く
            circle(view, found[0], 6, {255, 255, 255}, -1);
            putText(view, format("x=%.1f  y=%.1f", onTop[0].x / 24, onTop[0].y / 24),   // ← ____ に、onTop[0] の横・縦の位置 [画素] を、cm に直す式を書く（手順 3 と同じ直し方）
                    Point(10, 30), FONT_HERSHEY_SIMPLEX, 0.8, {0, 0, 255}, 2);
        }
        // ---- 手順 4 ここまで ----

        imshow("camera", view);          // カメラの画像を表示する（ここは変えない）
        if (waitKey(1) == 27) break;     // ESC キーで終了
    }
    return 0;
}
