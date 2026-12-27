// ============================================================
// day3_1_calibration — カメラの較正（3 日目 #5）
//
// カメラの較正（キャリブレーション）は、カメラごとに決まっている値（内部パラメータ）を求める作業である。
//   カメラ行列 K : 焦点距離（fx, fy）と、画像の中心（cx, cy）をまとめた、3 行 3 列の行列。単位は画素。
//                      | fx  0  cx |
//                  K = |  0  fy cy |
//                      |  0   0  1 |
//   ゆがみの係数 : レンズによる画像のゆがみを表す、5 個の数。
// 求めた値は、ファイル（output/camera.yml）に保存する。次の day3_2_pnp が、この値を読み込んで使う。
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
//   チェスボード（common_data/chessboard_10x7.png）。印刷して平らな板に貼るか、スマートフォンなどの画面に表示する。
//   黒と白の四角が接する点（交点）が、横に 10 個、縦に 7 個ある。
//   四角の実際の大きさは、何 cm でもよい（K とゆがみの係数は、チェスボードの大きさによらない）。
//
// 写し方（手順 3）
//   交点がすべて見つかると、交点に色の付いた印が出る。そのときに Enter キーを押すと、1 枚ぶんが記録される。
//   チェスボード（またはカメラ）を動かして、写り方を変えながら、10 枚ほど記録する。
//     ・正面からだけでなく、左右や上下に傾けた向きでも写す。
//     ・画像の中央だけでなく、四すみに近い位置でも写す。
//   記録が終わったら、ESC キーを押す。手順 4 を有効にしてあれば、そこで K とゆがみの係数が求まる。
//
// カメラの設定
//   2 日目と同じ設定（幅 640 x 高さ 480 を要求し、届いた画像を幅 640 画素にそろえる）にする。
//   K は、画像の大きさによって変わる。較正したときと違う大きさの画像には、使えない。
//
// もとにしたもの: 配布環境の 06_cam_livecalibration.cpp
// ============================================================
#include <iostream>
#include <vector>
#include <filesystem>
#include "OpenCV_functions.hpp"
#include "opencv_all.hpp"

using namespace std;
using namespace cv;

int main()
{
    // 手順 1: カメラに接続する（かっこの中が、カメラの番号）。設定は、2 日目と同じにする
    VideoCapture cap(0);
    if (!cap.isOpened()) {
        cout << "カメラを開けません。番号を変えるか、接続と使用許可を確認して、もう一度実行してください。" << endl;
        return 1;
    }
    cap.set(CAP_PROP_FRAME_WIDTH, 640);
    cap.set(CAP_PROP_FRAME_HEIGHT, 480);

    // 準備: チェスボードの交点の数と、チェスボードの上での交点の位置を決めておく
    Size patternSize(10, 7);                  // 交点の数（横 10 個 x 縦 7 個）
    vector<Point3f> boardPoints;              // チェスボードの上での、交点の位置（四角の 1 辺を 1 とする。厚みの向きは 0）
    for (int i = 0; i < patternSize.height; i++) {
        for (int j = 0; j < patternSize.width; j++) {
            boardPoints.push_back(Point3f(j, i, 0));
        }
    }
    vector<vector<Point2f>> imagePoints;      // 記録した、画像の上での交点の位置 [画素]（1 枚ぶんが 70 個）
    vector<vector<Point3f>> objectPoints;     // それに対応する、チェスボードの上での交点の位置
    Size imageSize;                           // 画像の大きさ（較正に使う）

    while (1) {
        // カメラから、画像を 1 コマ受け取り、幅 640 画素にそろえる
        Mat image;
        cap >> image;
        if (image.empty()) {
            if (waitKey(10) == 27) break;
            continue;
        }
        resize(image, image, Size(640, 640 * image.rows / image.cols));
        imageSize = image.size();
        Mat view = image.clone();   // 結果を描き込むための写し

        // 手順 2: 画像の中から、チェスボードの交点を探す。すべて見つかったら、印を付ける
        // ---- 手順 2 ここから ----
        vector<Point2f> corners;    // 見つかった交点の位置 [画素]
        bool found = findChessboardCorners(image, patternSize, corners);   // ← ____ に、チェスボードの交点を探す関数の名前を書く
        drawChessboardCorners(view, patternSize, corners, found);
        // ---- 手順 2 ここまで ----

        imshow("camera", view);     // カメラの画像を表示する（ここは変えない）
        int key = waitKey(1);       // 押されたキーの番号（押されていなければ -1）

        // 手順 3: 交点がすべて見つかっているときに Enter キーが押されたら、交点の位置を記録する
        // ---- 手順 3 ここから ----
        if (key == 13 && found) {                    // 13 は、Enter キーの番号
            imagePoints.push_back(corners);          // 画像の上での位置
            objectPoints.push_back(boardPoints);     // チェスボードの上での位置
            cout << "記録しました: " << imagePoints.size() << " 枚" << endl;
        }
        // ---- 手順 3 ここまで ----

        if (key == 27) break;       // ESC キーで、くり返しを終える
    }

    // 手順 4: 記録した交点の位置から、カメラ行列 K と、ゆがみの係数を求める
    // ---- 手順 4 ここから ----
    if (imagePoints.size() < 5) {
        cout << "記録が少なすぎます（" << imagePoints.size() << " 枚）。もう一度実行して、10 枚ほど記録してください。" << endl;
        return 1;
    }
    Mat K, dist;                // カメラ行列と、ゆがみの係数
    vector<Mat> rvecs, tvecs;   // 1 枚ごとの、チェスボードの位置と向き（今回は使わない）
    double rms = calibrateCamera(objectPoints, imagePoints, imageSize, K, dist, rvecs, tvecs);   // ← ____ に、カメラを較正する関数の名前を書く
    printMatrix("カメラ行列 K", K);
    printMatrix("ゆがみの係数", dist);
    cout << "再投影誤差: " << rms << " 画素（求めた値で計算した交点の位置と、画像の上で見つけた位置との、ずれの大きさ）" << endl;
    // ---- 手順 4 ここまで ----

    // 手順 5: 求めた値を、ファイルに保存する（day3_2_pnp が読み込む）
    // ---- 手順 5 ここから ----
    filesystem::create_directories("output");
    FileStorage file("output/camera.yml", FileStorage::WRITE);
    file << "K" << K;
    file << "dist" << dist;
    file << "imageSize" << imageSize;
    file.release();
    cout << "保存しました: output/camera.yml" << endl;
    // ---- 手順 5 ここまで ----

    return 0;
}
