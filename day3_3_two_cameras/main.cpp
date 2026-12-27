// ============================================================
// day3_3_two_cameras — 2 台のカメラで、対象の 3 次元の位置を求める（3 日目 #6）
//
// 1 台のカメラの画像からは、対象が「カメラから伸びる 1 本の光線の上のどこかにある」ことしか分からない（day3_2_pnp の手順 6）。
// 2 台のカメラで同じ対象を写すと、光線が 2 本になり、その交点として、対象の位置（x・y・z）が決まる。
//
// プログラムの作り
//   手順 1 〜 6 は、day3_2_pnp の手順 1 〜 6 と同じことを、2 台のカメラについて行う。
//     変数は、2 台分を入れられる形（配列）にしてある。[0] がカメラ 0、[1] がカメラ 1 のものである。
//     for (int c = 0; c < 2; c++) { … } のくり返しの中で、c 番のカメラについて、day3_2_pnp と同じ処理をする。
//   手順 7 が、このプログラムで新しく加わる所である。2 本の光線の交点を求める。
//
//   手順 1 : 2 台のカメラに接続し、較正の結果を読み込む
//   手順 2 : 4 個のマーカーを、色で追跡する
//   手順 3 : PnP 法で、回転と平行移動を求める
//   手順 4 : カメラの位置を求める
//   手順 5 : カメラの位置と向きを、別の視点から見た図に描く
//   手順 6 : 対象を色で追跡し、カメラから対象へ向かう光線を、図に描く
//   手順 7 : 2 本の光線の交点を求めて、対象の位置にする
//
// 計算のしかた（手順 7）
//   光線は、「通る点」と「向き」で決まる。通る点は、カメラの位置（手順 4）。向きは、手順 6 で求めたものである。
//   光線の上の点は、（カメラの位置）＋（長さ）×（向き）と書ける。長さを変えると、点が光線の上を動く。
//   対象は、2 本の光線の両方の上にあるので、
//       （カメラ 0 の位置）＋ s ×（カメラ 0 の向き）＝（カメラ 1 の位置）＋ t ×（カメラ 1 の向き）
//   となる s と t を求めればよい。x・y・z のそれぞれについて式が 1 本、合わせて 3 本できる。知りたい数は、s と t の 2 つである。
//   画素の位置には誤差があるので、実際の 2 本の光線は、わずかにすれ違い、ぴったりとは交わらない。
//   そこで、3 本の式に、できるだけよく合う s と t を求める（最小二乗法）。これは、2 本の光線が最も近づく所を求めることにあたる。
//   その所での、カメラ 0 の光線の上の点と、カメラ 1 の光線の上の点の、まん中を、対象の位置にする。
//   2 つの点の間の長さ（すれ違いの幅）は、結果がどのくらい信用できるかの目安になる。
//   DLT 法（Direct Linear Transformation 法）で 3 次元の位置を求める計算も、同じ 2 本の光線を、式の形で表して解くものである。
//
// 進め方
//   手順 2 〜 7 は、行の先頭に // を付けて、動かないようにしてある（コメントアウト）。
//   有効にする方法 : 「ここから」の行から「ここまで」の行までを選び、Mac は ⌘ + /、Windows は Ctrl + / を押す。
//                    もう一度押すと、もとに戻る。
//                    説明の行は //// で始めてあるので、一緒に選んでも // が残り、説明のままになる。
//   ____ と書いてある所は、空白である。その手順を有効にしたら、行の右の説明を読んで、自分で書き入れる。
//                    書き入れないと、ビルドがエラーになる（エディタでは、その場所に赤い波線が出る）。
//   手順は、番号の順に有効にする（あとの手順は、前の手順の結果を使う）。
//
// 用意するもの（2 人 1 組で行う）
//   ・カメラ 2 台。1 台の PC に、2 台ともつなぐ。離して置き、どちらにも、シートの全体と対象が写るようにする。
//     カメラは、動かないように置く（下の「カメラの固定」）。
//   ・day3_2_pnp と同じシート（マーカー 4 個。1 辺 15 cm の正方形）。
//   ・測る対象 1 個。マーカーの 2 色とは別の色にする（合わせて 3 色を使う）。
//   ・台（箱や本）。対象を台の上に置き、求めた z が、台の高さだけ大きくなることを確かめる。
//   ・2 台のカメラそれぞれの、較正の結果。day3_1_calibration の output フォルダに、次の名前で置く。
//       カメラ 0 : camera.yml  （この PC で day3_1_calibration を実行したときに、保存されたもの）
//       カメラ 1 : camera_2.yml（相手の PC の camera.yml をもらい、名前を変えて置く）
//     camera_2.yml がないときは、カメラ 1 にも camera.yml の値を使う（同じ機種でも、値は少し違うので、位置がずれる）。
//
// カメラの固定（手順 3 から使う。day3_2_pnp にはない、このプログラムだけのしくみ）
//   はじめは、1 コマごとに、マーカーを追跡して、2 台のカメラの回転と平行移動を求め直す。
//   2 台とも求まり、格子と軸がシートに重なったら、画像のウィンドウを選んで Enter キーを押す。
//   それからは、マーカーの追跡（手順 2）と PnP（手順 3）を行わず、そのときの値を使い続ける（画像の左下に fixed と出る）。
//   固定したあとは、対象や台がマーカーを隠しても、位置を測れる。シートを取り除いてもよい。
//   固定したあとにカメラが動くと、測った位置がずれる。格子と軸がシートからずれて見えたら、カメラが動いている。
//   もう一度 Enter キーを押すと、固定が解除され、求め直す状態に戻る。置き直したら、固定し直す。
//
// 位置の表し方（世界座標。単位は cm。day3_2_pnp と同じ）
//   原点は、原点のマーカーの中心。x は右、y は奥、z は上（原点のマーカーを、左手前に置いたとき）。
//
// カメラの設定
//   day3_1_calibration と同じ設定（幅 640 x 高さ 480 を要求し、届いた画像を幅 640 画素にそろえる）にする。
//   2 台の画像は、続けて 1 コマずつ受け取る。同時に写したものではないので、対象は、止めた状態で測る。
//
// 色のバー（動かし方は、day3_2_pnp と同じ。カメラごとに、別々に合わせる）
//   カメラごとに、1 つのウィンドウ（「color_camera0」「color_camera1」）に、次のバーが縦に並ぶ。
//   「origin」 : 原点のマーカーの色（手順 2）。
//   「others」 : ほかの 3 個のマーカーの色（手順 2）。
//   「target」 : 測る対象の色（手順 6）。
//   バーの帯には、その値の色が付く（H は色相、S はあざやかさ、V は明るさ）。選んでいる範囲は明るく、範囲の外は暗く表示される。
//   ウィンドウの右側には、そのカメラの画像が出て、それぞれのバーの範囲に入った所が、すべて輪郭で囲まれる。
//   輪郭の色は、そのバーで選んでいる範囲の色の平均を、いちばん明るくしたものである（範囲が広いと、白に近づく）。同じ所を 2 つ以上のバーが拾ったときは、最後に動かしたバーの輪郭が手前になる。
//   目的のマーカーだけが囲まれ、ほかの物が囲まれなくなるように、範囲をせばめる。
//   「color_camera1」の上にある「copy camera0」の四角をクリックすると、チェックが入り、カメラ 0 のバーの値が、カメラ 1 にそのまま写される。
//   チェックがある間は、カメラ 0 のバーを動かすたびに、カメラ 1 も同じ値になる（カメラ 1 のバーは、動かせない）。
//   もう一度クリックすると、チェックが外れ、そのときの値から、カメラ 1 だけを動かせる。はじめは、チェックが入っていない。
//
// カメラの画像（「camera0」「camera1」ウィンドウ）
//   手順 2 : 見つかったマーカーに、丸と番号（固定している間は、出ない）。丸と番号の色は、色のバーのウィンドウの輪郭と同じ色。
//   手順 3 : 面の上の 10 cm ごとの格子（灰色）と、世界座標の軸。左下に、固定しているかどうか。
//            格子と軸が、2 台とも、シートの上にぴったり重なっていることを確かめてから、Enter キーで固定する。
//   手順 4 : 左上に、そのカメラの位置 [cm]（赤い文字）。
//   手順 6 : 見つかった対象に、丸。丸の色は、色のバー「target」の輪郭と同じ色。
//   手順 7 : カメラの位置の下に、求めた対象の位置 [cm] と、光線のすれ違いの幅（gap）[cm]（黄色の文字）。
//
// 別の視点から見た図（手順 5 〜 7。「views」ウィンドウ。day3_2_pnp と同じ、common_functions/world_views.cpp の関数で描く）
//   左 : 真上から見た図。右が x、上が y（奥）。
//   右 : 正面から見た図。y の小さい側（手前）から見る。右が x、上が z（高さ）。
//        day3_2_pnp と同じ向きである。2 台のカメラを左右に置いても、正面からなら重ならずに見える。
//   手順 5 : 紫がカメラ 0、水色がカメラ 1。丸が位置、太い線が向き、暗い色の細い線が視野である。
//   手順 6 : 明るい色の細い線が、そのカメラから対象へ向かう光線。面（z = 0）に当たる所まで描く。
//            線の先（面に当たる所）は、「対象が面の上にある」と考えて、1 台だけで求めた位置にあたる。
//   手順 7 : 黄色の丸が、2 台で求めた対象の位置。2 本の光線が交わる所に来る。
//            対象を台の上に置くと、2 本の光線の先は、別々の所に離れる（1 台だけでは、高さのある対象の位置を、正しく求められない）。
//
// 画像のウィンドウを選んで ESC キーを押すと、終了する。Enter キーは、カメラの固定と解除（手順 3 から）。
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
    // 手順 1: 2 台のカメラに接続する（かっこの中が、カメラの番号）。カメラごとに、較正の結果（カメラ行列 K と、ゆがみの係数）を読み込む
    VideoCapture cap[2];
    cap[0].open(____);   // ← ____ に、カメラ 0 にするカメラの番号を書く（番号が分からないときは、_cam_detecter で調べる）
    ____;     // ← ____ に、上の行にならって、カメラ 1 に接続する文を書く（番号は、カメラ 0 とは別のもの）
    string files[2] = { "../day3_1_calibration/output/camera.yml", "../day3_1_calibration/output/camera_2.yml" };
    Mat K[2], dist[2];   // カメラ行列と、ゆがみの係数
    for (int c = 0; c < 2; c++) {
        if (!cap[c].isOpened()) {
            cout << "カメラ " << c << " を開けません。番号を変えるか、接続と使用許可を確認して、もう一度実行してください。" << endl;
            return 1;
        }
        cap[c].set(CAP_PROP_FRAME_WIDTH, 640);
        cap[c].set(CAP_PROP_FRAME_HEIGHT, 480);
        FileStorage file(files[c], FileStorage::READ);
        if (file.isOpened()) {
            file["K"] >> K[c];
            file["dist"] >> dist[c];
        }
    }
    if (K[0].empty()) {
        cout << "較正の結果を読み込めません。先に day3_1_calibration を手順 5 まで実行してください。" << endl;
        return 1;
    }
    if (K[1].empty()) {
        cout << "camera_2.yml がないので、カメラ 1 にも、camera.yml の値を使います。" << endl;
        K[1] = K[0].clone();
        dist[1] = dist[0].clone();
    }
    printMatrix("カメラ 0 のカメラ行列 K", K[0]);
    printMatrix("カメラ 1 のカメラ行列 K", K[1]);

    // カメラを固定している間は、回転と平行移動を、くり返しをまたいで使い続ける。そのために、くり返しの前に用意しておく
    Mat rvec[2], tvec[2];              // 回転（3 個の数で表したもの）と、平行移動 [cm]（手順 3 で求める）
    bool solved[2] = {false, false};   // 求まっているかどうか
    bool fixed = false;                // カメラを固定しているかどうか（Enter キーで切り替える）

    while (1) {
        // 2 台のカメラから、画像を 1 コマずつ受け取り、幅 640 画素にそろえる（較正したときと同じ大きさ）
        Mat image[2], view[2];   // view は、カメラの画像に、結果を描き込むための写し
        cap[0] >> image[0];
        cap[1] >> image[1];
        if (image[0].empty() || image[1].empty()) {
            if (waitKey(10) == 27) break;
            continue;
        }
        for (int c = 0; c < 2; c++) {
            resize(image[c], image[c], Size(640, 640 * image[c].rows / image[c].cols));
            view[c] = image[c].clone();
        }

        //// 手順 2: カメラごとに、4 個のマーカー（原点 1 個と、ほかの 3 個）を色で追跡して、画像の上での位置 [画素] を求める。
        ////         方法は、day3_2_pnp の手順 2 と同じ。カメラを固定している間は、この手順の全体を行わない
        //// ---- 手順 2 ここから ----
        // vector<Point2f> imagePoints[2];             // マーカーの中心の、画像の上での位置（4 個そろったときだけ入れる）
        // if (!fixed) {                               // 固定している間は、マーカーを追跡しない
        //     for (int c = 0; c < 2; c++) {
        //         Trackbar& barOrigin = colorBar("origin", c);   // c 番のカメラの、原点のマーカーの色のバー（はじめて呼ばれたときに作られる）
        //         Trackbar& barOthers = colorBar("others", c);   // c 番のカメラの、ほかの 3 個のマーカーの色のバー
        //         Mat hsv, maskOrigin, maskOthers;
        //         cvtColor(image[c], hsv, COLOR_BGR2HSV);
        //         colorRange(hsv, maskOrigin,
        //                    barOrigin.ch0_min, barOrigin.ch0_max,
        //                    barOrigin.ch1_min, barOrigin.ch1_max,
        //                    barOrigin.ch2_min, barOrigin.ch2_max);
        //         colorRange(hsv, maskOthers,
        //                    barOthers.ch0_min, barOthers.ch0_max,
        //                    barOthers.ch1_min, barOthers.ch1_max,
        //                    barOthers.ch2_min, barOthers.ch2_max);
        //         vector<Point2f> markers = get_N_targetpoints(maskOrigin, 1);   // 原点のマーカー（面積が最大のもの 1 個）
        //         vector<Point2f> others  = get_N_targetpoints(maskOthers, 3);   // ほかのマーカー（面積の大きい順に 3 個）
        //         markers.insert(markers.end(), others.begin(), others.end());   // 原点を先頭にして、1 つにまとめる
        //         for (int i = 0; i < (int)markers.size(); i++) {
        //             bool isOrigin = (i + (int)others.size() < (int)markers.size());   // 先頭の（markers の数 − others の数）個が、原点のマーカー
        //             circle(view[c], markers[i], 8, isOrigin ? barOrigin.lineColor() : barOthers.lineColor(), 2);   // 見つけたマーカーに、色のバーの輪郭と同じ色の丸を付ける
        //         }
        //         if (markers.size() == 4) {
        //             imagePoints[c] = sortClockwise(markers);                   // 原点を先頭にして、時計回りの順に並べる（共通の関数）
        //             for (int i = 0; i < 4; i++) {
        //                 putText(view[c], to_string(i), imagePoints[c][i] + Point2f(10, -10), FONT_HERSHEY_SIMPLEX, 0.8, (i == 0) ? barOrigin.lineColor() : barOthers.lineColor(), 2);   // 番号も、丸と同じ色
        //             }
        //         }
        //     }
        // }
        //// ---- 手順 2 ここまで ----

        //// 手順 3: カメラごとに、PnP 法で、世界座標をカメラ座標に直す回転（rvec）と平行移動（tvec）を求める（day3_2_pnp の手順 3 と同じ）。
        ////         2 台とも、同じシートを基準にするので、2 台のカメラの位置と向きが、同じ世界座標で求まる。
        ////         カメラを固定している間は、求め直さずに、固定したときの値を使う
        //// ---- 手順 3 ここから ----
        // vector<Point3f> objectPoints = { {0, 0, 0}, {0, 15, 0}, {15, 15, 0}, {15, 0, 0} };   // マーカーの中心の、世界座標での位置 [cm]（原点から時計回り）
        // for (int c = 0; c < 2; c++) {
        //     if (!fixed) {
        //         solved[c] = false;
        //         if (imagePoints[c].size() == 4) {
        //             solved[c] = solvePnP(objectPoints, imagePoints[c], K[c], dist[c], rvec[c], tvec[c]);
        //         }
        //     }
        //     // 固定しているかどうかを、画像の左下に書く
        //     putText(view[c], fixed ? "fixed (Enter: release)" : "Enter: fix cameras", Point(10, view[c].rows - 12),
        //             FONT_HERSHEY_SIMPLEX, 0.6, fixed ? Scalar(0, 255, 0) : Scalar(255, 255, 255), 2);
        //     if (solved[c]) {
        //         drawWorldGrid(view[c], K[c], dist[c], rvec[c], tvec[c]);      // 面（z = 0）の上の 10 cm ごとの格子（共通の関数）
        //         drawFrameAxes(view[c], K[c], dist[c], rvec[c], tvec[c], 5);   // 世界座標の軸（原点から 5 cm）
        //     }
        // }
        //// ---- 手順 3 ここまで ----

        //// 手順 4: カメラごとに、カメラの位置（世界座標）を求めて、表示する（day3_2_pnp の手順 4 と同じ）
        //// ---- 手順 4 ここから ----
        // Mat R[2];          // 回転の行列（3 行 3 列）
        // Mat position[2];   // カメラの位置（世界座標。3 行 1 列で、上から x・y・z [cm]）
        // for (int c = 0; c < 2; c++) {
        //     if (solved[c]) {
        //         Rodrigues(rvec[c], R[c]);                 // 回転を、3 個の数（rvec）から、3 行 3 列の行列（R）に直す
        //         position[c] = -R[c].t() * tvec[c];        // カメラの位置
        //         putText(view[c], format("camera: x=%.1f  y=%.1f  z=%.1f", position[c].at<double>(0), position[c].at<double>(1), position[c].at<double>(2)),
        //                 Point(10, 30), FONT_HERSHEY_SIMPLEX, 0.7, {0, 0, 255}, 2);
        //     }
        // }
        //// ---- 手順 4 ここまで ----

        //// 手順 5: 2 台のカメラの位置と向きを、別の視点から見た図に描く（左が真上から、右が正面から見た図）。
        ////         day3_2_pnp の手順 5 と同じ、共通の関数で描く。"front" は、右の図を、正面から見た図にする指定
        //// ---- 手順 5 ここから ----
        // Mat views = makeWorldViews("front");                 // 図を用意する（格子・面・マーカーの正方形・世界座標の軸までが描かれる）
        // Scalar cameraColor[2] = { Scalar(255, 0, 255), Scalar(255, 255, 0) };   // カメラを描く色（カメラ 0 は紫、カメラ 1 は水色）
        // drawReferencePoints(views, "front", objectPoints);   // 参照点（手順 3 の objectPoints）
        // for (int c = 0; c < 2; c++) {
        //     if (solved[c]) {
        //         drawCamera(views, "front", position[c], R[c], K[c], image[c].size(), cameraColor[c], c);   // カメラの位置・向き・視野（最後の c は、カメラの番号）
        //     }
        // }
        // imshow("views", views);
        //// ---- 手順 5 ここまで ----

        //// 手順 6: カメラごとに、対象を色で追跡し、カメラから対象へ向かう光線を、図に描く（day3_2_pnp の手順 6 と同じ）
        //// ---- 手順 6 ここから ----
        // Mat direction[2];                            // 光線の向き（世界座標。3 行 1 列）。求まらなかったカメラの分は、空のままになる
        // for (int c = 0; c < 2; c++) {
        //     Trackbar& barTarget = colorBar("target", c);                  // c 番のカメラの、対象の色のバー
        //     Mat hsv, maskTarget;
        //     cvtColor(image[c], hsv, COLOR_BGR2HSV);                       // 手順 2 は、固定している間は行わないので、ここで、もう一度 HSV に直す
        //     colorRange(hsv, maskTarget,
        //                barTarget.ch0_min, barTarget.ch0_max,
        //                barTarget.ch1_min, barTarget.ch1_max,
        //                barTarget.ch2_min, barTarget.ch2_max);
        //     vector<Point2f> target = get_N_targetpoints(maskTarget, 1);   // 対象の、画像の上での位置 [画素]（面積が最大の輪郭の重心）
        //     if (target.size() == 1) {
        //         circle(view[c], target[0], 12, barTarget.lineColor(), 2);   // 見つけた対象に、色のバー「target」の輪郭と同じ色の丸を付ける
        //     }
        //     if (solved[c] && target.size() == 1) {
        //         vector<Point2f> corrected;                                // レンズのゆがみによるずれを、取り除いた位置 [画素]
        //         undistortPoints(target, corrected, K[c], dist[c], noArray(), K[c]);
        //         Mat inCamera = K[c].inv() * Mat(Vec3d(corrected[0].x, corrected[0].y, 1));   // カメラ座標での、光線の向き
        //         direction[c] = ____ * inCamera;             // ← ____ に、カメラ座標の向きを、世界座標の向きに直す行列を書く（day3_2_pnp の手順 6 と同じ）
        //         drawRay(views, "front", position[c], direction[c], cameraColor[c]);   // カメラの位置から、direction の向きへ伸びる線
        //     }
        // }
        // imshow("views", views);                                           // 光線を描き足したので、もう一度表示する
        //// ---- 手順 6 ここまで ----

        //// 手順 7: 2 本の光線が最も近づく所を求めて、対象の位置（世界座標）にする。考え方は、このファイルのはじめの「計算のしかた」を見る
        //// ---- 手順 7 ここから ----
        // if (!direction[0].empty() && !direction[1].empty()) {   // 2 台とも、光線が求まっているときだけ
        //     // s ×（カメラ 0 の向き）− t ×（カメラ 1 の向き）＝（カメラ 1 の位置）−（カメラ 0 の位置）を、s と t について解く。
        //     // solve : 連立 1 次方程式を解く。DECOMP_SVD を指定すると、式（3 本）が未知数（2 つ）より多いときに、最小二乗法で解く
        //     Mat D;                                             // 左辺の係数（3 行 2 列）。1 列目が s、2 列目が t に掛かる
        //     hconcat(direction[0], -direction[1], D);
        //     Mat st;                                            // 答え（2 行 1 列で、上から s・t）
        //     solve(D, ____, st, DECOMP_SVD);   // ← ____ に、式の右辺を書く。カメラの位置は、position[0] と position[1]
        //     Mat point0 = position[0] + st.at<double>(0) * direction[0];      // カメラ 0 の光線の上で、カメラ 1 の光線に最も近い点
        //     Mat point1 = position[1] + st.at<double>(1) * direction[1];      // カメラ 1 の光線の上で、カメラ 0 の光線に最も近い点
        //     Mat point = ____;                     // ← ____ に、point0 と point1 のまん中の点を求める式を書く。これが、対象の位置（3 行 1 列で、上から x・y・z [cm]）
        //     double gap = norm(point0 - point1);                              // 2 本の光線の、すれ違いの幅 [cm]
        //     double x = point.at<double>(0), y = point.at<double>(1), z = point.at<double>(2);
        //     for (int c = 0; c < 2; c++) {
        //         putText(view[c], format("target: x=%.1f  y=%.1f  z=%.1f", x, y, z), Point(10, 60), FONT_HERSHEY_SIMPLEX, 0.7, {0, 255, 255}, 2);
        //         putText(view[c], format("gap=%.2f cm", gap), Point(10, 90), FONT_HERSHEY_SIMPLEX, 0.7, {0, 255, 255}, 2);
        //     }
        //     drawPoint(views, "front", point, {0, 255, 255}, "target");       // 図に、対象の位置（黄色の丸）を描く
        // }
        // imshow("views", views);                                              // 対象の位置を描き足したので、もう一度表示する
        //// ---- 手順 7 ここまで ----

        imshow("camera0", view[0]);      // 2 台のカメラの画像を表示する（ここは変えない）
        imshow("camera1", view[1]);
        colorBarImage(0, image[0]);      // 色のバーのウィンドウの右側に、カメラの画像と、色の範囲に入った所の輪郭を出す（ここは変えない）
        colorBarImage(1, image[1]);
        int key = waitKey(1);
        if (key == 27) break;            // ESC キーで終了
        if (key == 13) {                 // Enter キーで、カメラの固定と解除を切り替える（固定できるのは、2 台とも回転と平行移動が求まっているときだけ）
            if (fixed) fixed = false;
            else if (solved[0] && solved[1]) fixed = true;
        }
    }
    return 0;
}
