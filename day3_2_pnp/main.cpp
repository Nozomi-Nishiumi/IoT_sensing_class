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
//   光線         : 対象が写っている画素が分かると、対象は、カメラの位置から、ある向きへ伸びる 1 本の線（光線）の上にある（手順 6）。
//                  1 台のカメラで分かるのは、ここまでである。光線の上のどこにあるかは、次の day3_3_two_cameras で、2 台のカメラを使って求める。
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
//   ・追跡する対象 1 個（手順 6）。マーカーの 2 色とは別の色にする（合わせて 3 色を使う）。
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
//   「target」 : 追跡する対象の色（手順 6）。
//   見つかったマーカーに、丸が付く。4 個とも見つかると、番号（0 が原点。そこから時計回りに 1・2・3）が付く。
//   見つかった対象にも、丸が付く（手順 6）。
//   丸と番号の色は、色のバーのウィンドウの輪郭と同じ色（origin・others・target のそれぞれで選んでいる範囲の色を、明るくしたもの）である。
//
// 別の視点から見た図（手順 5・6。「views」ウィンドウ。背景は黒）
//   図は、共通の関数（makeWorldViews・drawReferencePoints・drawCamera・drawRay）で描く。
//   描き方を知りたいときは、関数の名前を選んで、右クリック →「定義へ移動」で、common_functions/world_views.cpp を開く。
//   使い方は、world_views.hpp のはじめに、まとめてある。
//   左 : 真上から見た図。右が x、上が y（奥）。
//   右 : 正面から見た図。y の小さい側（手前）から見る。右が x、上が z（高さ）。
//   どちらも、1 cm を 4 画素で描く。真上から見た図の、暗い灰色の格子は、10 cm ごとである。
//   白い線がマーカーの正方形、矢印が世界座標の軸（x が赤、y が緑、z が明るい青）。
//   オレンジと黄緑の丸が、参照点（手順 3 に書いた、マーカーの中心。オレンジが原点）。真上から見た図には、座標 [cm] を書く。
//   紫の丸がカメラの位置、そこから伸びる太い紫の線が、カメラの向いている向き（10 cm の長さ）である。
//   カメラの位置の座標 [cm] は、真上から見た図の左下に書く。
//   暗い紫の細い線は、カメラの視野である。画像の 4 つの角を通る光線を、カメラから 15 cm 先まで描いた四角すいになる。
//   四角すいの開き具合は K（較正の結果）で決まり、置き場所と向きは R と t（PnP の結果）で決まる。
//   レンズのゆがみは、考えに入れていない（おおよその形である）。
//   手順 6 : 明るい紫の細い線が、カメラから対象へ向かう光線。面（z = 0）に当たる所まで描き、当たる所に小さい丸を付ける。
//            対象が面の上にあれば、小さい丸が、対象の位置になる。対象を面から持ち上げると、小さい丸は、対象の真下からずれる。
//   「camera」ウィンドウ（カメラの画像）には、手順 3 で、世界座標の軸と、面の上の 10 cm ごとの格子（灰色）を描いてある。
//   格子は、x・y とも −20 〜 40 cm の範囲だけを描く（共通の関数 drawWorldGrid）。
//
// 画像のウィンドウを選んで ESC キーを押すと、終了する。
//
// もとにしたもの: 配布環境の 07_cam_PnP_VR.cpp（PnP 法でカメラの位置を求める部分）
// ============================================================
#include <iostream>
#include <vector>
#include "OpenCV_functions.hpp"
#include "opencv_all.hpp"
#include "world_views.hpp"

using namespace std;
using namespace cv;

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
        //     bool isOrigin = (i + (int)others.size() < (int)markers.size());   // 先頭の（markers の数 − others の数）個が、原点のマーカー
        //     circle(view, markers[i], 8, isOrigin ? barOrigin.lineColor() : barOthers.lineColor(), 2);   // 見つけたマーカーに、色のバーの輪郭と同じ色の丸を付ける
        // }
        // vector<Point2f> imagePoints;                                   // マーカーの中心の、画像の上での位置（4 個そろったときだけ入れる）
        // if (markers.size() == 4) {
        //     imagePoints = sortClockwise(markers);                      // 原点を先頭にして、時計回りの順に並べる（共通の関数）
        //     for (int i = 0; i < 4; i++) {
        //         putText(view, to_string(i), imagePoints[i] + Point2f(10, -10), FONT_HERSHEY_SIMPLEX, 0.8, (i == 0) ? barOrigin.lineColor() : barOthers.lineColor(), 2);   // 番号も、丸と同じ色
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
        //     drawWorldGrid(view, K, dist, rvec, tvec);      // 面（z = 0）の上の 10 cm ごとの格子（共通の関数。描き方は、common_functions/world_views.cpp にある）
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

        //// 手順 5: カメラの位置と向きを、別の視点から見た図に描く（左が真上から、右が正面から見た図）。
        ////         図は、共通の関数で描く（描き方は、common_functions/world_views.cpp にある）。
        ////         OpenCV の circle や line と同じで、描き込む画像（views）を、1 つ目に渡す。"front" は、右の図を、正面から見た図にする指定
        //// ---- 手順 5 ここから ----
        // Mat views = makeWorldViews("front");                 // 図を用意する（格子・面・マーカーの正方形・世界座標の軸までが描かれる）
        // Scalar cameraColor(255, 0, 255);                     // カメラを描く色（紫）
        // drawReferencePoints(views, "front", objectPoints);   // 参照点（手順 3 の objectPoints）
        // if (solved) {
        //     drawCamera(views, "front", position, R, K, image.size(), cameraColor);   // カメラの位置・向き・視野
        // }
        // imshow("views", views);
        //// ---- 手順 5 ここまで ----

        //// 手順 6: 対象を色で追跡し、カメラから対象へ向かう光線を、図に描く。
        ////         対象が写っている画素 (u, v) から、光線の向きが分かる。K の逆行列 × (u, v, 1) が、カメラ座標での向きである
        //// ---- 手順 6 ここから ----
        // Trackbar& barTarget = colorBar("target");    // 対象の色のバー
        // Mat maskTarget;
        // colorRange(hsv, maskTarget,
        //            barTarget.ch0_min, barTarget.ch0_max,
        //            barTarget.ch1_min, barTarget.ch1_max,
        //            barTarget.ch2_min, barTarget.ch2_max);
        // vector<Point2f> target = get_N_targetpoints(maskTarget, 1);   // 対象の、画像の上での位置 [画素]（面積が最大の輪郭の重心）
        // if (target.size() == 1) {
        //     circle(view, target[0], 12, barTarget.lineColor(), 2);    // 見つけた対象に、色のバー「target」の輪郭と同じ色の丸を付ける
        // }
        // if (solved && target.size() == 1) {
        //     vector<Point2f> corrected;                                // レンズのゆがみによるずれを、取り除いた位置 [画素]
        //     undistortPoints(target, corrected, K, dist, noArray(), K);
        //     Mat inCamera = K.inv() * Mat(Vec3d(corrected[0].x, corrected[0].y, 1));   // カメラ座標での、光線の向き
        //     Mat direction = ____ * inCamera;               // ← ____ に、カメラ座標の向きを、世界座標の向きに直す行列を書く（向きには、平行移動は関係しない）
        //     drawRay(views, "front", position, direction, cameraColor);  // カメラの位置から、direction の向きへ伸びる線
        // }
        // imshow("views", views);                                       // 光線を描き足したので、もう一度表示する
        //// ---- 手順 6 ここまで ----

        imshow("camera", view);          // カメラの画像を表示する（ここは変えない）
        if (waitKey(1) == 27) break;     // ESC キーで終了
    }
    return 0;
}
