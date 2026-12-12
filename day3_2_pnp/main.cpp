// ============================================================
// day3_2_pnp — PnP 法で、カメラの位置を求める（3 日目 #5）
//
// 世界座標での位置が分かっている点が、画像のどこに写っているかを調べると、カメラの位置と向きを求められる。
// この問題を PnP（Perspective-n-Point）問題といい、これを解く方法を PnP 法という。
//   使うもの     : 点の、世界座標での位置（4 個のマーカーの中心。単位は cm）
//                  その点が写っている、画像の上での位置 [画素]
//                  カメラ行列 K と、ゆがみの係数（day3_1_calibration で求めた値）
//   求まるもの   : 世界座標をカメラ座標に直す、回転 R と平行移動 t。
//                  世界座標の点 X は、カメラ座標では R X + t になる。
//   カメラの位置 : カメラ座標の原点（0, 0, 0）にあたる、世界座標の点。R X + t = 0 を、X について解く（手順 4）。
//
// 進め方
//   手順 2 〜 6 は、行の先頭に // を付けて、動かないようにしてある（コメントアウト）。
//   有効にする方法 : 「ここから」の行から「ここまで」の行までを選び、Mac は ⌘ + /、Windows は Ctrl + / を押す。
//                    もう一度押すと、もとに戻る。
//                    説明の行は //// で始めてあるので、一緒に選んでも // が残り、説明のままになる。
//   ____ と書いてある所は、空白である。その手順を有効にしたら、行の右の説明を読んで、自分で書き入れる。
//                    書き入れないと、ビルドがエラーになる（エディタでは、その場所に赤い波線が出る）。
//   手順は、番号の順に有効にする（あとの手順は、前の手順の結果を使う）。
//
// 用意するもの
//   ・マーカー 4 個。中心どうしが正方形（1 辺 15 cm。2 日目と同じ）になるように置く。
//     原点にするマーカーは 1 色、ほかの 3 個は、それとは別の 1 色にそろえる（2 日目のシートを、そのまま使える）。
//   ・定規。求めたカメラの位置を、実際に測った値と比べる（手順 4・5）。
//   ・先に day3_1_calibration を手順 5 まで実行して、較正の結果（output/camera.yml）を保存しておく。
//
// 位置の表し方（世界座標。単位は cm）
//   原点は、原点のマーカーの中心。
//   x は、原点から反時計回りに次のマーカーへ向かう向き。y は、原点から時計回りに次のマーカーへ向かう向き。
//   z は、マーカーを置いた面から、上へ離れる向き（カメラのある側）。面の上の点は、すべて z = 0 になる。
//   原点のマーカーが左手前に来るように置くと、x は右、y は奥、z は上になる。
//   2 日目（day2_5）とは、x と y が入れかわっている。z を上向きにするためである（手順 3 で確かめる）。
//
// カメラの設定
//   day3_1_calibration と同じ設定（幅 640 x 高さ 480 を要求し、届いた画像を幅 640 画素にそろえる）にする。
//   カメラも、較正したときと同じものを使う。
//
// 色のバー（手順 2 から使う。使い方は、day2_5 と同じ）
//   「origin」 : 原点のマーカーの色。
//   「others」 : ほかの 3 個のマーカーの色。
//   見つかったマーカーに、黄色の丸が付く。4 個とも見つかると、番号（0 が原点。そこから時計回りに 1・2・3）が付く。
//
// 別の視点から見た図（手順 6。「views」ウィンドウ。背景は黒）
//   左 : 真上から見た図。右が x、上が y（奥）。
//   右 : 横から見た図。x の向き（右）から見る。右が y（奥）、上が z（高さ）。
//   どちらも、1 cm を 4 画素で描く。真上から見た図の、暗い灰色の格子は、10 cm ごとである。
//   白い線がマーカーの正方形、矢印が世界座標の軸（x が赤、y が緑、z が明るい青）。
//   オレンジと黄緑の丸が、参照点（手順 3 に書いた、マーカーの中心。オレンジが原点）。真上から見た図には、座標 [cm] を書く。
//   紫の丸がカメラの位置、そこから伸びる太い紫の線が、カメラの向いている向き（10 cm の長さ）である。
//   カメラの位置の座標 [cm] は、真上から見た図の左下に書く。
//   細い紫の線は、カメラの視野である。画像の 4 つの角を通る光線を、カメラから 15 cm 先まで描いた四角すいになる。
//   四角すいの開き具合は K（較正の結果）で決まり、置き場所と向きは R と t（PnP の結果）で決まる。
//   レンズのゆがみは、考えに入れていない（おおよその形である）。
//   「camera」ウィンドウ（カメラの画像）には、手順 3 で、世界座標の軸と、面の上の 10 cm ごとの格子（灰色）を描いてある。
//   格子は、x・y とも −20 〜 40 cm の範囲だけを描く。
//
// 画像のウィンドウを選んで ESC キーを押すと、終了する。
//
// もとにしたもの: 配布環境の 07_cam_PnP_VR.cpp（PnP 法でカメラの位置を求める部分）
// ============================================================
#include <iostream>
#include <vector>
#include "OpenCV_functions.hpp"
#include "opencv_all.hpp"

using namespace std;
using namespace cv;

// 手順 6 で使う : 図の上での位置 [画素] を求める。図の原点 origin から、右へ a [cm]、上へ b [cm] の点（1 cm を 4 画素にする）
Point toView(Point origin, double a, double b)
{
    return origin + Point(cvRound(a * 4), cvRound(-b * 4));
}

int main()
{
    // 手順 1: カメラに接続する（かっこの中が、カメラの番号）。較正の結果（カメラ行列 K と、ゆがみの係数）を読み込む
    VideoCapture cap(0);
    if (!cap.isOpened()) {
        cout << "カメラを開けません。番号を変えるか、接続と使用許可を確認して、もう一度実行してください。" << endl;
        return 1;
    }
    cap.set(CAP_PROP_FRAME_WIDTH, 640);
    cap.set(CAP_PROP_FRAME_HEIGHT, 480);
    Mat K, dist;   // カメラ行列と、ゆがみの係数
    FileStorage file("../day3_1_calibration/output/camera.yml", FileStorage::READ);
    if (file.isOpened()) {
        file["K"] >> K;
        file["dist"] >> dist;
    }
    if (K.empty()) {
        cout << "較正の結果を読み込めません。先に day3_1_calibration を手順 5 まで実行してください。" << endl;
        return 1;
    }
    printMatrix("カメラ行列 K", K);

    while (1) {
        // カメラから、画像を 1 コマ受け取り、幅 640 画素にそろえる（較正したときと同じ大きさ）
        Mat image;
        cap >> image;
        if (image.empty()) {
            if (waitKey(10) == 27) break;
            continue;
        }
        resize(image, image, Size(640, 640 * image.rows / image.cols));
        Mat view = image.clone();   // カメラの画像に、結果を描き込むための写し

        //// 手順 2: 4 個のマーカー（原点 1 個と、ほかの 3 個）を色で追跡して、画像の上での位置 [画素] を求める。
        ////         方法は、day2_5 の手順 5 と同じ
        //// ---- 手順 2 ここから ----
        // Trackbar& barOrigin = colorBar("origin");   // 原点のマーカーの色のバー（はじめて呼ばれたときに作られる）
        // Trackbar& barOthers = colorBar("others");   // ほかの 3 個のマーカーの色のバー
        // Mat hsv, maskOrigin, maskOthers;
        // cvtColor(image, hsv, COLOR_BGR2HSV);
        // colorRange(hsv, maskOrigin,
        //            barOrigin.ch0_min, barOrigin.ch0_max,
        //            barOrigin.ch1_min, barOrigin.ch1_max,
        //            barOrigin.ch2_min, barOrigin.ch2_max);
        // colorRange(hsv, maskOthers,
        //            barOthers.ch0_min, barOthers.ch0_max,
        //            barOthers.ch1_min, barOthers.ch1_max,
        //            barOthers.ch2_min, barOthers.ch2_max);
        // vector<Point2f> markers = get_N_targetpoints(maskOrigin, 1);   // 原点のマーカー（面積が最大のもの 1 個）
        // vector<Point2f> others  = get_N_targetpoints(maskOthers, 3);   // ほかのマーカー（面積の大きい順に 3 個）
        // markers.insert(markers.end(), others.begin(), others.end());   // 原点を先頭にして、1 つにまとめる
        // for (int i = 0; i < (int)markers.size(); i++) {
        //     circle(view, markers[i], 8, {0, 255, 255}, 2);             // 見つけたマーカーに、黄色の丸を付ける
        // }
        // vector<Point2f> imagePoints;                                   // マーカーの中心の、画像の上での位置（4 個そろったときだけ入れる）
        // if (markers.size() == 4) {
        //     imagePoints = sortClockwise(markers);                      // 原点を先頭にして、時計回りの順に並べる（共通の関数）
        //     for (int i = 0; i < 4; i++) {
        //         putText(view, to_string(i), imagePoints[i] + Point2f(10, -10), FONT_HERSHEY_SIMPLEX, 0.8, {0, 255, 255}, 2);
        //     }
        // }
        //// ---- 手順 2 ここまで ----

        //// 手順 3: PnP 法で、世界座標をカメラ座標に直す回転（rvec）と平行移動（tvec）を求める。
        ////         求まったら、面の上の 10 cm ごとの格子（灰色）と、世界座標の軸（原点から 5 cm。x が赤、y が緑、z が青）を、画像に描く。
        ////         PnP がうまくいっていれば、格子と軸は、シートの上にぴったり重なる
        //// ---- 手順 3 ここから ----
        // vector<Point3f> objectPoints = { ____ };   // ← ____ に、マーカーの中心の、世界座標での位置 [cm] を 4 つ書く。{x, y, z} を、コンマで区切る（原点から時計回り。imagePoints と同じ順）
        // Mat rvec, tvec;        // 回転（3 個の数で表したもの）と、平行移動 [cm]
        // bool solved = false;   // 求まったかどうか
        // if (imagePoints.size() == 4) {
        //     solved = ____(objectPoints, imagePoints, K, dist, rvec, tvec);   // ← ____ に、PnP 問題を解く関数の名前を書く
        // }
        // if (solved) {
        //     // projectPoints : 世界座標の点を、画像の上の位置 [画素] に写す（K・ゆがみ・R・t を使う。PnP と逆向きの計算）
        //     // カメラの画像に、面（z = 0）の上の 10 cm ごとの格子を描く（−20 〜 40 cm の範囲。2 cm ごとの点を写して、線で結ぶ）
        //     for (int c = -20; c <= 40; c += 10) {
        //         vector<Point3f> alongX, alongY;   // x の向きの線（y = c）と、y の向きの線（x = c）の上の点
        //         for (int k = -20; k <= 40; k += 2) {
        //             alongX.push_back(Point3f(k, c, 0));
        //             alongY.push_back(Point3f(c, k, 0));
        //         }
        //         vector<Point2f> imageX, imageY;
        //         projectPoints(alongX, rvec, tvec, K, dist, imageX);
        //         projectPoints(alongY, rvec, tvec, K, dist, imageY);
        //         for (int k = 0; k + 1 < (int)imageX.size(); k++) {
        //             line(view, imageX[k], imageX[k + 1], {128, 128, 128}, 1);
        //             line(view, imageY[k], imageY[k + 1], {128, 128, 128}, 1);
        //         }
        //     }
        //     drawFrameAxes(view, K, dist, rvec, tvec, 5);   // 世界座標の軸（原点から 5 cm）
        // }
        //// ---- 手順 3 ここまで ----

        //// 手順 4: カメラの位置（世界座標）を求めて、表示する。
        ////         世界座標の点 X は、カメラ座標では R X + t になる。カメラの位置は、R X + t = 0 を満たす X である
        //// ---- 手順 4 ここから ----
        // Mat R;          // 回転の行列（3 行 3 列）
        // Mat position;   // カメラの位置（世界座標。3 行 1 列で、上から x・y・z [cm]）
        // if (solved) {
        //     Rodrigues(rvec, R);                       // 回転を、3 個の数（rvec）から、3 行 3 列の行列（R）に直す
        //     position = ____;       // ← ____ に、カメラの位置を求める式を書く。R と tvec を使う（回転の行列の逆行列は、転置 R.t() に等しい）
        //     putText(view, format("x=%.1f  y=%.1f  z=%.1f", position.at<double>(0), position.at<double>(1), position.at<double>(2)),
        //             Point(10, 30), FONT_HERSHEY_SIMPLEX, 0.8, {0, 0, 255}, 2);
        // }
        //// ---- 手順 4 ここまで ----

        //// 手順 5: 原点からカメラまでの距離を求めて、表示する。定規で測った長さと比べる
        //// ---- 手順 5 ここから ----
        // if (solved) {
        //     double distance = ____;   // ← ____ に、position の長さ（原点からの距離）を求める関数の呼び出しを書く
        //     putText(view, format("distance=%.1f", distance), Point(10, 60), FONT_HERSHEY_SIMPLEX, 0.8, {0, 0, 255}, 2);
        // }
        //// ---- 手順 5 ここまで ----

        //// 手順 6: カメラの位置と向きを、別の視点から見た図に描く（左が真上から、右が横から見た図）。
        ////         カメラの向きは、カメラ座標の前方 (0, 0, 1) を、世界座標の向きに直したものである
        //// ---- 手順 6 ここから ----
        // Mat topView(400, 400, CV_8UC3, Scalar(0, 0, 0));    // 真上から見た図（背景は黒。右が x、上が y）
        // Mat sideView(400, 400, CV_8UC3, Scalar(0, 0, 0));   // 横から見た図（背景は黒。右が y、上が z）
        // Point topOrigin(170, 140);                          // 真上から見た図での、原点の位置 [画素]
        // Point sideOrigin(260, 380);                         // 横から見た図での、原点の位置 [画素]
        // Scalar cameraColor(255, 0, 255);                    // カメラを描く色（紫）
        // for (int c = -100; c <= 100; c += 10) {             // 真上から見た図の、10 cm ごとの格子（暗い灰色）
        //     line(topView, toView(topOrigin, c, -100), toView(topOrigin, c, 100), {50, 50, 50}, 1);
        //     line(topView, toView(topOrigin, -100, c), toView(topOrigin, 100, c), {50, 50, 50}, 1);
        // }
        // line(sideView, toView(sideOrigin, -100, 0), toView(sideOrigin, 100, 0), {150, 150, 150}, 1);   // マーカーを置いた面（z = 0。明るい灰色）
        // rectangle(topView, toView(topOrigin, 0, 0), toView(topOrigin, 15, 15), {255, 255, 255}, 1);   // マーカーの正方形（白）
        // line(sideView, toView(sideOrigin, 0, 0), toView(sideOrigin, 15, 0), {255, 255, 255}, 2);      // 正方形（横から見ると、線になる）
        // arrowedLine(topView, topOrigin, toView(topOrigin, 5, 0), {0, 0, 255}, 2);       // x 軸（赤）
        // arrowedLine(topView, topOrigin, toView(topOrigin, 0, 5), {0, 255, 0}, 2);       // y 軸（緑）
        // arrowedLine(sideView, sideOrigin, toView(sideOrigin, 5, 0), {0, 255, 0}, 2);    // y 軸（緑）
        // arrowedLine(sideView, sideOrigin, toView(sideOrigin, 0, 5), {255, 160, 0}, 2);  // z 軸（黒の背景で見えるよう、明るい青にする）
        // for (int i = 3; i >= 0; i--) {   // 参照点（手順 3 の objectPoints）。原点を最後に描く（横から見た図で、ほかの点と重なっても見えるように）
        //     Point3f q = objectPoints[i];
        //     Scalar color = (i == 0) ? Scalar(20, 110, 255) : Scalar(30, 230, 170);   // 原点はオレンジ、ほかは黄緑（シートと同じ色）
        //     circle(topView, toView(topOrigin, q.x, q.y), 5, color, -1);
        //     circle(sideView, toView(sideOrigin, q.y, q.z), 5, color, -1);
        //     Point shift((q.x < 7.5) ? -95 : 10, (q.y < 7.5) ? 18 : -10);   // 座標の文字を、正方形の外側に書く（7.5 は、正方形の中心）
        //     putText(topView, format("(%.0f, %.0f, %.0f)", q.x, q.y, q.z), toView(topOrigin, q.x, q.y) + shift,
        //             FONT_HERSHEY_SIMPLEX, 0.45, color, 1);
        // }
        // if (solved) {
        //     double x = position.at<double>(0), y = position.at<double>(1), z = position.at<double>(2);
        //     Mat forward = ____ * Mat(Vec3d(0, 0, 1));   // ← ____ に、カメラ座標の向きを、世界座標の向きに直す行列を書く（向きには、平行移動は関係しない）
        //     double fx = forward.at<double>(0) * 10, fy = forward.at<double>(1) * 10, fz = forward.at<double>(2) * 10;   // 10 cm の長さにする
        //     line(sideView, toView(sideOrigin, y, 0), toView(sideOrigin, y, z), {150, 150, 150}, 1);        // 面からの高さ（明るい灰色）
        //     circle(topView, toView(topOrigin, x, y), 6, cameraColor, -1);                                  // カメラの位置
        //     circle(sideView, toView(sideOrigin, y, z), 6, cameraColor, -1);
        //     line(topView, toView(topOrigin, x, y), toView(topOrigin, x + fx, y + fy), cameraColor, 2);     // カメラの向き
        //     line(sideView, toView(sideOrigin, y, z), toView(sideOrigin, y + fy, z + fz), cameraColor, 2);
        //     putText(topView, format("camera (%.1f, %.1f, %.1f)", x, y, z), Point(10, 385), FONT_HERSHEY_SIMPLEX, 0.5, cameraColor, 1);
        //     // カメラの視野（四角すい）: 画像の 4 つの角を通る光線を、カメラから 15 cm 先まで描く
        //     vector<Point2d> imageCorners = { {0, 0}, {(double)image.cols, 0}, {(double)image.cols, (double)image.rows}, {0, (double)image.rows} };
        //     vector<Vec3d> ends;                                         // 光線の先の点（世界座標）
        //     for (Point2d p : imageCorners) {
        //         Mat ray = K.inv() * Mat(Vec3d(p.x, p.y, 1)) * 15;       // カメラ座標での、光線の先の点（奥行き 15 cm）
        //         Mat end = R.t() * ray + position;                       // 世界座標に直す（R X + t = ray を、X について解いたもの）
        //         ends.push_back(Vec3d(end));
        //     }
        //     for (int i = 0; i < 4; i++) {
        //         Vec3d a = ends[i], b = ends[(i + 1) % 4];               // となり合う 2 つの角
        //         line(topView, toView(topOrigin, x, y), toView(topOrigin, a[0], a[1]), cameraColor, 1);        // カメラから角へ
        //         line(topView, toView(topOrigin, a[0], a[1]), toView(topOrigin, b[0], b[1]), cameraColor, 1);  // 角と角を結ぶ
        //         line(sideView, toView(sideOrigin, y, z), toView(sideOrigin, a[1], a[2]), cameraColor, 1);
        //         line(sideView, toView(sideOrigin, a[1], a[2]), toView(sideOrigin, b[1], b[2]), cameraColor, 1);
        //     }
        // }
        // putText(topView, "top (x: right, y: up)", Point(10, 20), FONT_HERSHEY_SIMPLEX, 0.5, {255, 255, 255}, 1);
        // putText(sideView, "side (y: right, z: up)", Point(10, 20), FONT_HERSHEY_SIMPLEX, 0.5, {255, 255, 255}, 1);
        // Mat views;
        // hconcat(topView, sideView, views);   // 2 つの図を、横に並べて 1 枚にする
        // imshow("views", views);
        //// ---- 手順 6 ここまで ----

        imshow("camera", view);          // カメラの画像を表示する（ここは変えない）
        if (waitKey(1) == 27) break;     // ESC キーで終了
    }
    return 0;
}
