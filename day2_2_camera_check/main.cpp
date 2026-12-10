// ============================================================
// day2_2_camera_check — カメラに接続して、映像を表示する（2 日目 #3 実践 B）
//
// 進め方
//   手順 2 〜 4 は、行の先頭に // を付けて、動かないようにしてある（コメントアウト）。
//   授業の進行に合わせて、手順を 1 つずつ有効にし、実行して結果を見る。
//   有効にする方法 : 「ここから」の行から「ここまで」の行までを選び、Mac は ⌘ + /、Windows は Ctrl + / を押す。
//                    もう一度押すと、もとに戻る。
//                    説明の行は //// で始めてあるので、一緒に選んでも // が残り、説明のままになる。
//
// カメラの番号
//   VideoCapture cap(0); のかっこの中が、カメラの番号。パソコンにつながっているカメラに、0 から順に番号が付く。
//   映像が出ないときや、使いたいカメラと違うときは、1、2 と書き換えて実行し直す。
//
// 画像のウィンドウを選んで ESC キーを押すと、終了する。
//
// もとにしたもの: 配布環境の 03_check_camera.cpp
// ============================================================
#include <iostream>
#include "opencv_all.hpp"

using namespace std;
using namespace cv;

int main()
{
    // 手順 1: カメラに接続する（かっこの中が、カメラの番号）
    VideoCapture cap(0);
    if (!cap.isOpened()) {
        cout << "カメラを開けません。番号を変えるか、接続と使用許可を確認して、もう一度実行してください。" << endl;
        return 1;
    }

    //// 手順 2: カメラの今の設定（画像の大きさと、1 秒あたりのコマ数）を調べて、ターミナルに表示する
    //// ---- 手順 2 ここから ----
    // cout << "今の設定   幅: " << cap.get(CAP_PROP_FRAME_WIDTH)
    //      << "  高さ: " << cap.get(CAP_PROP_FRAME_HEIGHT)
    //      << "  fps: " << cap.get(CAP_PROP_FPS) << endl;
    //// ---- 手順 2 ここまで ----

    //// 手順 3: 設定を変えて、もう一度調べる（カメラが対応していない値は、そのとおりにはならない）
    //// ---- 手順 3 ここから ----
    // cap.set(CAP_PROP_FRAME_WIDTH, 640);
    // cap.set(CAP_PROP_FRAME_HEIGHT, 480);
    // cap.set(CAP_PROP_FPS, 30);
    // cout << "変えたあと 幅: " << cap.get(CAP_PROP_FRAME_WIDTH)
    //      << "  高さ: " << cap.get(CAP_PROP_FRAME_HEIGHT)
    //      << "  fps: " << cap.get(CAP_PROP_FPS) << endl;
    //// ---- 手順 3 ここまで ----

    TickMeter timer;   // 時間を測る道具（手順 4 で使う）
    double fps = 0;    // 測った 1 秒あたりのコマ数（手順 4 で使う）

    while (1) {
        // カメラから、画像を 1 コマ受け取る（次のコマが届くまで、ここで待つ）
        Mat image;
        cap >> image;
        if (image.empty()) {
            if (waitKey(10) == 27) break;
            continue;
        }

        Mat view;   // 表示用に、幅 640 画素に縮小した画像（高さは、縦横の比が変わらないように決める）
        resize(image, view, Size(640, 640 * image.rows / image.cols));

        //// 手順 4: 実際に届いた画像の大きさと、1 秒あたりのコマ数を測って、画像に書き込む
        //// ---- 手順 4 ここから ----
        // timer.stop();                      // 前のコマからここまでの時間を、足し込む
        // if (timer.getCounter() == 30) {    // 30 コマぶんたまったら、平均の fps を求めて、測り直す
        //     fps = timer.getFPS();
        //     timer.reset();
        // }
        // timer.start();
        // putText(view, format("%d x %d   %.1f fps", image.cols, image.rows, fps),
        //         Point(10, 30), FONT_HERSHEY_SIMPLEX, 0.8, {0, 0, 255}, 2);
        //// ---- 手順 4 ここまで ----

        imshow("camera", view);        // 表示する（ここは変えない）
        if (waitKey(1) == 27) break;   // ESC キーで終了
    }
    return 0;
}
