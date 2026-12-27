// ============================================================
// day2_2_camera_check — カメラに接続して、映像を表示する（2 日目 #3 実践 B）
//
// 進め方
//   （この版は、すべての手順を有効にし、空白を埋めてある。下の説明は、空白があったときの進め方である。空白だった所には、右に「← ____ に、…」の説明が残っている。）
//   手順 2 〜 5 は、行の先頭に // を付けて、動かないようにしてある（コメントアウト）。
//   授業の進行に合わせて、手順を 1 つずつ有効にし、実行して結果を見る。
//   有効にする方法 : 「ここから」の行から「ここまで」の行までを選び、Mac は ⌘ + /、Windows は Ctrl + / を押す。
//                    もう一度押すと、もとに戻る。
//                    説明の行は //// で始めてあるので、一緒に選んでも // が残り、説明のままになる。
//   ____ と書いてある所は、空白である。その手順を有効にしたら、行の右の説明を読んで、自分で書き入れる。
//                    書き入れないと、ビルドがエラーになる（エディタでは、その場所に赤い波線が出る）。
//
// カメラの番号
//   VideoCapture cap(0); のかっこの中が、カメラの番号。パソコンにつながっているカメラに、0 から順に番号が付く。
//   映像が出ないときや、使いたいカメラと違うときは、1、2 と書き換えて実行し直す。
//
// 静止画の保存（手順 5）
//   画像のウィンドウを選んで Enter キーを押すと、そのときの映像が 1 枚、画像のファイルとして保存される。
//   保存先は、IoT_sensing_class フォルダの中の captured_images フォルダ。
//   ファイルの名前は、保存した日時（月日_時分秒）になる。例 : 1210_153045.png（12 月 10 日 15 時 30 分 45 秒）
//   保存した画像は、day2_4_transform の手順 3 で使う。
//   そのための画像は、灰色の基礎板（正方形）の 4 つの角がすべて入るように、斜め上から写す。
//   基礎板の上には、色の付いた薄いブロックを 3 個置いておく。
//
// 画像のウィンドウを選んで ESC キーを押すと、終了する。
//
// もとにしたもの: 配布環境の 03_check_camera.cpp
// ============================================================
#include <iostream>
#include "OpenCV_functions.hpp"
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

    // 手順 2: カメラの今の設定（画像の大きさと、1 秒あたりのコマ数）を調べて、ターミナルに表示する
    // ---- 手順 2 ここから ----
    cout << "今の設定   幅: " << cap.get(CAP_PROP_FRAME_WIDTH)
         << "  高さ: " << cap.get(CAP_PROP_FRAME_HEIGHT)   // ← ____ に、「画像の高さ」を表す項目の名前を書く（幅は CAP_PROP_FRAME_WIDTH）
         << "  fps: " << cap.get(CAP_PROP_FPS) << endl;   // ← ____ に、「1 秒あたりのコマ数」を表す項目の名前を書く
    // ---- 手順 2 ここまで ----

    // 手順 3: 設定を変えて、もう一度調べる（カメラが対応していない値は、そのとおりにはならない）
    // ---- 手順 3 ここから ----
    cap.set(CAP_PROP_FRAME_WIDTH, 640);    // ← ____ に、要求する幅 [画素] を書く
    cap.set(CAP_PROP_FRAME_HEIGHT, 480);   // ← ____ に、要求する高さ [画素] を書く
    cap.set(CAP_PROP_FPS, 30);            // ← ____ に、要求する 1 秒あたりのコマ数を書く
    cout << "変えたあと 幅: " << cap.get(CAP_PROP_FRAME_WIDTH)
         << "  高さ: " << cap.get(CAP_PROP_FRAME_HEIGHT)
         << "  fps: " << cap.get(CAP_PROP_FPS) << endl;
    // ---- 手順 3 ここまで ----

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

        // 手順 4: 実際に届いた画像の大きさと、1 秒あたりのコマ数を測って、画像に書き込む
        // ---- 手順 4 ここから ----
        timer.stop();                      // 前のコマからここまでの時間を、足し込む
        if (timer.getCounter() == 30) {    // 30 コマぶんたまったら、平均の fps を求めて、測り直す
            fps = timer.getFPS();
            timer.reset();
        }
        timer.start();
        putText(view, format("%d x %d   %.1f fps", image.cols, image.rows, fps),
                Point(10, 30), FONT_HERSHEY_SIMPLEX, 0.8, {0, 0, 255}, 2);
        // ---- 手順 4 ここまで ----

        imshow("camera", view);        // 表示する（ここは変えない）
        int key = waitKey(1);          // 押されたキーの番号（押されていなければ -1）

        // 手順 5: Enter キーが押されたら、そのときの映像（カメラから届いた画像）を保存する
        // ---- 手順 5 ここから ----
        if (key == 13) {                                                    // 13 は、Enter キーの番号
            string name = "../captured_images/" + timeStamp() + ".png";     // 保存先と名前。timeStamp() は、日時を「月日_時分秒」の文字列にする
            imwrite(name, image);
            cout << "保存しました: " << name << "  （幅 " << image.cols << " x 高さ " << image.rows << " 画素）" << endl;
        }
        // ---- 手順 5 ここまで ----

        if (key == 27) break;          // ESC キーで終了
    }
    return 0;
}
