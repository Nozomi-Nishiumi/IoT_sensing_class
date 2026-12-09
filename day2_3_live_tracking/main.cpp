// ============================================================
// day2_3_live_tracking — ライブ映像で、色で対象を追跡する（2 日目 #3 実践 B）
//
// 静止画のプログラム（day2_1_color_image）と同じ処理を、カメラから届く 1 コマごとにくり返す。
// 1 コマの処理時間と、1 秒あたりのコマ数（fps）を画面に表示する。
// 毎コマの重心をつないだ線が、対象の軌跡になる。
//
// 操作
//   「camera_track」ウィンドウのバー : 色の範囲（ch0 = H、ch1 = S、ch2 = V。▲ が min、▼ が max）
//   r キー : 記録の開始・終了（時刻と重心の座標を output/track.csv に保存する）
//   c キー : 軌跡を消す
//   ESC キー : 終了する
//
// もとにしたもの: 配布環境の 04_cam_liveTracking_basics.cpp
// ============================================================
#include <fstream>
#include <iostream>
#include <vector>
#include "OpenCV_functions.hpp"
#include "opencv_all.hpp"

using namespace std;
using namespace cv;

const int CAMERA_ID = 0;       // カメラの番号（day2_2_camera_check で調べた番号）
const int WIDTH = 1280;        // 解像度（幅）。640 x 480 や 1920 x 1080 に変えて、処理時間を比べる
const int HEIGHT = 720;        // 解像度（高さ）
const double MIN_AREA = 200;   // 輪郭の面積がこれより小さいときは、「見つからない」とする [画素]

int main()
{
    Trackbar bar;
    bar.setName("camera_track");
    bar.setNMaxValue(0);   // 対象の数（N）のバーは、今回は使わないので出さない
    bar.loadparameters();
    bar.createTrackbar("camera_track", 180, 255, 255);

    VideoCapture cap(CAMERA_ID);
    cap.set(CAP_PROP_FRAME_WIDTH, WIDTH);
    cap.set(CAP_PROP_FRAME_HEIGHT, HEIGHT);
    if (!cap.isOpened()) {
        cout << "カメラを開けません。接続と使用許可を確認して、もう一度実行してください。" << endl;
        return 1;
    }

    vector<Point> trail;   // 軌跡（毎コマの重心）
    ofstream csv;          // 記録用のファイル
    double fps = 0, lastTime = 0, recordStart = 0;
    const double startTick = (double)getTickCount();

    while (1) {
        Mat image;
        cap >> image;
        if (image.empty()) {
            if (waitKey(10) == 27) break;
            continue;
        }

        // 起動してからの時間 [秒] と、前のコマからの間隔から fps を求める（値がばたつかないよう、なめらかにする）
        double now = ((double)getTickCount() - startTick) / getTickFrequency();
        fps = 0.9 * fps + 0.1 / (now - lastTime);
        lastTime = now;

        // ---- ここから 1 コマ分の処理（静止画のプログラムと同じ）。かかった時間を測る ----
        TickMeter timer;
        timer.start();
        Mat hsv, mask;
        cvtColor(image, hsv, COLOR_BGR2HSV);
        colorRange(hsv, mask,
                   bar.ch0_min, bar.ch0_max,
                   bar.ch1_min, bar.ch1_max,
                   bar.ch2_min, bar.ch2_max,
                   1);
        vector<vector<Point>> contours;
        findContours(mask, contours, RETR_EXTERNAL, CHAIN_APPROX_SIMPLE);
        int largest = -1;
        double maxArea = 0;
        for (int i = 0; i < (int)contours.size(); i++) {
            double area = contourArea(contours[i]);
            if (area > maxArea) {
                maxArea = area;
                largest = i;
            }
        }
        timer.stop();
        // ---- ここまで ----

        bool found = (maxArea >= MIN_AREA);
        Point2d center(0, 0);
        if (found) {
            Moments m = moments(contours[largest]);
            center = Point2d(m.m10 / m.m00, m.m01 / m.m00);
            trail.push_back(center);
            drawContours(image, contours, largest, {0, 255, 0}, 3);
            circle(image, center, 20, {255, 255, 255}, -1);
        }
        // 記録中は、1 コマごとに「時間, u, v」を書く。見つからなかったコマは、座標を空欄にする
        if (csv.is_open()) {
            if (found) csv << now - recordStart << "," << center.x << "," << center.y << "\n";
            else       csv << now - recordStart << ",,\n";
        }

        polylines(image, trail, false, {0, 255, 255}, 3);
        putText(image, format("%dx%d  process %.1f ms  %.1f fps%s", image.cols, image.rows, timer.getTimeMilli(), fps,
                              csv.is_open() ? "  REC" : ""),
                Point(20, 50), FONT_HERSHEY_SIMPLEX, 1.2, {0, 0, 255}, 3);

        // 表示用に、幅 640 画素に縮小する（高さは、縦横の比が変わらないように決める）
        Size viewSize(640, 640 * image.rows / image.cols);
        resize(image, image, viewSize);
        resize(mask, mask, viewSize);
        imshow("live image", image);
        imshow("mask", mask);

        int key = waitKey(1);
        if (key == 27) break;          // ESC キーで終了
        if (key == 'c') trail.clear();
        if (key == 'r') {
            if (csv.is_open()) {
                csv.close();
                cout << "記録を終了しました: output/track.csv" << endl;
            } else {
                csv.open("output/track.csv");
                csv << "time_s,u,v\n";
                recordStart = now;
                cout << "記録を開始しました。" << endl;
            }
        }
    }
    return 0;
}
