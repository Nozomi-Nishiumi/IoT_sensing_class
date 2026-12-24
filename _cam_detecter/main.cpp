// ============================================================
// _cam_detecter — カメラの番号を調べる
//
// 使う場面
//   VideoCapture cap(0); のかっこの中の番号を、何番にすればよいか分からないとき。
//   （使いたいカメラの映像が出ない。「カメラを開けません」と表示される。別のカメラの映像が出る。）
//
// 動き
//   0 番から 5 番まで、順に 1 台ずつ開いてみる。
//   ターミナルに、番号ごとの結果を表示する。
//   「cameras」ウィンドウに、使える番号のカメラに写っているものを、並べて表示する。画像の左上に、番号と画像の大きさが出る。
//   使いたいカメラの前に手をかざすなどして、どの番号がそのカメラかを確かめる。
//
// 結果の読み方
//   使える       : その番号で、映像を受け取れる。演習のプログラムの番号を、これに書き換える。
//   真っ黒       : 開けるが、映像が真っ黒。ほかのプログラムがそのカメラを使っているか、レンズにふたがしてある。
//   映像が届かない : 開けるが、映像を受け取れない。ほかのプログラムがそのカメラを使っていることが多い。
//   開けない     : その番号のカメラがないか、このプログラムからは使えないカメラ（顔認証用の赤外線カメラなど）。
//   番号は、途中が抜けることがある（例 : 0 番と 2 番が使えて、1 番は開けない）。
//
// うまくいかないとき
//   ・カメラを使うほかのアプリ（カメラ、Zoom、Teams、ブラウザなど）と、前に実行した演習のウィンドウを、すべて閉じてから実行する。
//   ・USB のカメラは、差し直してから実行する。差し直すと、番号が変わることがある。
//
// 操作
//   画像のウィンドウを選んで、ESC キーを押すと終了する。ほかのキーを押すと、もう一度調べ直す。
// ============================================================
#include <iostream>
#include <opencv2/core/utils/logger.hpp>
#include "OpenCV_functions.hpp"
#include "opencv_all.hpp"

using namespace std;
using namespace cv;

const int LAST_NUMBER = 5;     // 調べる最後の番号（0 番からこの番号まで調べる）
const int TILE_W = 400;        // 並べて表示するときの、1 台ぶんの幅 [画素]
const int TILE_H = 300;        // 同じく、高さ [画素]

int main()
{
    // OpenCV が出す英語の警告を、表示しない（番号にカメラがないときに、長い警告が出るため）
    utils::logging::setLogLevel(utils::logging::LOG_LEVEL_SILENT);

    while (1) {
        cout << endl << "カメラを 0 番から " << LAST_NUMBER << " 番まで、順に調べます（数秒かかります）。" << endl;

        vector<Mat> tiles;        // 使える番号ごとの、表示用の画像
        vector<int> usable;       // 使える番号

        for (int number = 0; number <= LAST_NUMBER; number++) {
            // 演習のプログラムと同じ書き方で、カメラを開く
            VideoCapture cap(number);
            if (!cap.isOpened()) {
                cout << "  " << number << " 番 : 開けない" << endl;
                continue;
            }

            // 開いた直後のコマは、暗いことや、届かないことがあるので、何コマか受け取って、最後のコマを使う
            Mat image;
            for (int k = 0; k < 10; k++) {
                Mat frame;
                cap >> frame;
                if (!frame.empty()) image = frame;
            }
            cap.release();   // 次の番号を調べる前に、このカメラを閉じる

            if (image.empty()) {
                cout << "  " << number << " 番 : 映像が届かない（ほかのプログラムが使っていないか、確かめてください）" << endl;
                continue;
            }

            // 画像が真っ黒かどうかを調べる（すべての画素の明るさの平均が、とても小さい）
            Scalar average = mean(image);
            bool black = (average[0] + average[1] + average[2]) / 3 < 3;

            cout << "  " << number << " 番 : " << (black ? "真っ黒" : "使える")
                 << "（幅 " << image.cols << " x 高さ " << image.rows << " 画素）";
            if (black) cout << "  ほかのプログラムが使っていないか、レンズにふたがないか、確かめてください";
            cout << endl;

            // 表示用の画像を作る。縦横の比を変えずに、TILE_W x TILE_H の中に収まる大きさに縮小して、黒い背景の中央に置く
            double scale = min(double(TILE_W) / image.cols, double(TILE_H) / image.rows);
            Mat small;
            resize(image, small, Size(cvRound(image.cols * scale), cvRound(image.rows * scale)));
            Mat tile(TILE_H, TILE_W, CV_8UC3, Scalar(0, 0, 0));
            small.copyTo(tile(Rect((TILE_W - small.cols) / 2, (TILE_H - small.rows) / 2, small.cols, small.rows)));

            // 左上に、番号と画像の大きさを書く（黒でふちどりした黄色の文字）
            string label = format("camera %d   %d x %d", number, image.cols, image.rows);
            putText(tile, label, Point(10, 28), FONT_HERSHEY_SIMPLEX, 0.7, {0, 0, 0}, 5);
            putText(tile, label, Point(10, 28), FONT_HERSHEY_SIMPLEX, 0.7, {0, 255, 255}, 2);
            rectangle(tile, Rect(0, 0, TILE_W, TILE_H), {255, 255, 255}, 1);

            tiles.push_back(tile);
            usable.push_back(number);
        }

        if (tiles.empty()) {
            cout << "映像を受け取れるカメラが、見つかりませんでした。" << endl;
            cout << "カメラの接続と使用許可を確かめ、カメラを使うほかのプログラムを閉じてから、もう一度実行してください。" << endl;
            return 1;
        }

        cout << "映像を受け取れた番号 :";
        for (int number : usable) cout << " " << number;
        cout << endl;
        cout << "「cameras」ウィンドウで、使いたいカメラの番号を確かめ、演習のプログラムの VideoCapture cap(0); の 0 を、その番号に書き換えてください。" << endl;
        cout << "ウィンドウを選んで、ESC キーで終了。ほかのキーで、もう一度調べます。" << endl;

        // 横に 3 台ぶんまで並べ、それより多いときは、下の段に続ける
        int columns = min(int(tiles.size()), 3);
        int rows = (int(tiles.size()) + columns - 1) / columns;
        Mat all(rows * TILE_H, columns * TILE_W, CV_8UC3, Scalar(0, 0, 0));
        for (int i = 0; i < int(tiles.size()); i++) {
            tiles[i].copyTo(all(Rect((i % columns) * TILE_W, (i / columns) * TILE_H, TILE_W, TILE_H)));
        }

        imshow("cameras", all);
        if (waitKey(0) == 27) break;   // ESC キーで終了。ほかのキーなら、はじめに戻って調べ直す
    }
    return 0;
}
