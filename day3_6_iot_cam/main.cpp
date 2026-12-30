// ============================================================
// day3_6_iot_cam — 1 台のカメラで求めた光線を、Wi-Fi で送る（3 日目 #5 の発展）
//
// day3_3_two_cameras は、1 台の PC に 2 台のカメラをつないで、対象の 3 次元の位置を求めた。
// ここでは、カメラを PC ごとに 1 台ずつにして、PC どうしを Wi-Fi でつなぐ。
//   このプログラム（各 PC で動かす）    : day3_2_pnp と同じ方法で、カメラの位置と、対象へ向かう光線を求めて、Wi-Fi に送る。
//   day3_6_iot_viewer（どの PC でもよい）: 送られてきた光線を集めて、対象の 3 次元の位置を求め、3D 表示に描く。
// カメラが 3 台、4 台と増えても、同じしくみで動く。
//
// 空白はなく、そのまま動く。
//
// 用意するもの
//   ・day3_2_pnp と同じシート（マーカー 4 個。1 辺 15 cm の正方形）と、追跡する対象 1 個。
//     シートは、参加する全員のカメラに写る所に、1 枚だけ置く。全員が同じシートを写すことで、世界座標（原点と軸）がそろう。
//   ・day3_1_calibration の結果（output/camera.yml）。
//   ・全員の PC を、同じ Wi-Fi につなぐ。
//
// 使い方
//   1. 実行すると、はじめての時だけ、ターミナルで、カメラの名前を聞かれる。「TERMINAL」タブをクリックしてから、名前を打ち込んで Enter キーを押す
//      （ほかの人と、ちがう名前にする。アルファベットと数字で、16 文字まで。何も打たずに Enter キーを押すと、PC の名前になる）。
//      名前は output/cam_name.txt に保存され、次からは聞かれない。変えるときは、このファイルを消すか、中身を書きかえる。
//   2. 色のバー（origin・others・target）を合わせる。はじめの値は、day3_2_pnp で合わせた値である。
//   3. マーカーが 4 個見つかると、格子と軸がシートに重なり、カメラの位置が出る。ここから、結果が送られる。
//   4. 格子と軸がシートにぴったり重なったら、画像のウィンドウを選んで Enter キーを押し、カメラを固定する。
//      固定している間は、マーカーの追跡と PnP を行わず、そのときの値を使い続ける。対象や手がマーカーを隠してもよい。
//      カメラを動かしたら、もう一度 Enter キーを押して解除し、固定し直す。
//   5. 対象が見つかると、丸が付き、光線が送られる（左上に ray: sending と出る）。
//
// 送るもの（1 コマに 1 通。中身は common_functions/iot_net.hpp の CamMessage）
//   カメラの名前、カメラの位置、回転の行列 R、カメラ行列 K の中身、対象へ向かう光線の向き。
//   位置と向きは、どれも世界座標（単位は cm）で表したものである。画像は送らない。
//
// 通信のしくみと、届かないときの対処は、common_functions/iot_net.hpp のはじめに書いてある。
//   ・Windows では、はじめて実行したときに、通信を許可するかどうかを聞かれる。「許可」を選ぶ。
//   ・大学などの Wi-Fi は、PC どうしの通信を止めていることがある。そのときは、自分たちで用意した Wi-Fi につなぐ。
//   ・全員あて（ブロードキャスト）が届かないときは、send_to に、day3_6_iot_viewer を動かしている PC の IP アドレスを書く。
//
// 画像のウィンドウを選んで ESC キーを押すと、終了する。
//
// もとにしたもの: day3_2_pnp（計測）と、day3_3_two_cameras（カメラの固定）
// ============================================================
#include <filesystem>
#include <fstream>
#include <iostream>
#include <vector>
#include "OpenCV_functions.hpp"
#include "iot_net.hpp"
#include "opencv_all.hpp"
#include "world_views.hpp"

using namespace std;
using namespace cv;

const vector<string> send_to = {};       // 送り先の IP アドレス（例 : {"192.168.1.23"}）。空のままでも、同じ Wi-Fi の全員には送られる

// カメラの名前を決める。output/cam_name.txt に保存してあれば、それを使う。なければ、ターミナルで聞いて、保存する。
// 名前を main.cpp ではなくファイルに置くのは、main.cpp を書きかえると、次の git pull が止まるためである（output フォルダは、git pull の対象にならない）
string readCamName()
{
    // 名前に使えるのは、アルファベット・数字・_・- だけ（通信では、空白で区切って送るため）。ほかの文字は取り除き、16 文字までにする
    auto clean = [](const string& text) {
        string name;
        for (char c : text) {
            if (isalnum((unsigned char)c) || c == '_' || c == '-') name += c;
        }
        return name.substr(0, 16);
    };
    const string path = "output/cam_name.txt";
    string name;
    ifstream in(path);
    if (in) getline(in, name);
    name = clean(name);
    if (!name.empty()) return name;

    string pc = clean(hostName());
    if (pc.empty()) pc = "pc";
    cout << "カメラの名前を打ち込んで、Enter キーを押してください（アルファベットと数字。何も打たずに Enter キーを押すと「" << pc << "」になります）: " << flush;
    string typed;
    bool answered = (bool)getline(cin, typed);       // 入力を受け取れなかったとき（ターミナルから実行していないときなど）は、保存せずに、PC の名前を使う
    name = clean(typed);
    if (name.empty()) name = pc;
    if (answered) {
        ofstream out(path);
        out << name << endl;
    }
    return name;
}

int main()
{
    // 手順 0: カメラの名前を決める（はじめての時だけ、ターミナルで聞かれる）
    filesystem::create_directories("output");
    string camName = readCamName();
    cout << "カメラの名前: " << camName << "（変えるときは、output/cam_name.txt を消すか、書きかえる）" << endl;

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

    // 色のバーの、はじめの値 : このフォルダにまだ保存した値がなければ、day3_2_pnp で合わせた値を写して使う
    for (string bar : {"origin", "others", "target"}) {
        string own = "output/" + bar + ".yml", from = "../day3_2_pnp/output/" + bar + ".yml";
        if (!filesystem::exists(own) && filesystem::exists(from)) filesystem::copy_file(from, own);
    }

    // 手順 2: 通信を始める
    IotLink link;
    if (!link.open()) {
        cout << "通信を始められません: " << link.lastError << endl;
        return 1;
    }
    for (const string& ip : send_to) link.addDestination(ip);
    CamMessage message;                                        // 送るもの（1 コマごとに、中身を書きかえて送る）
    message.name = camName;

    vector<Point3f> objectPoints = { {0, 0, 0}, {0, 15, 0}, {15, 15, 0}, {15, 0, 0} };   // マーカーの中心の、世界座標での位置 [cm]
    Mat rvec, tvec;        // 回転と平行移動（カメラを固定している間は、同じ値を使い続けるので、くり返しの前に用意する）
    bool solved = false;   // 求まっているか
    bool fixed = false;    // カメラを固定しているか（Enter キーで切り替える）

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
        Mat hsv;
        cvtColor(image, hsv, COLOR_BGR2HSV);

        // 手順 3: 4 個のマーカーを色で追跡し、PnP 法で、回転と平行移動を求める（day3_2_pnp の手順 2・3 と同じ）。
        //         カメラを固定している間は、この手順の全体を行わない
        Trackbar& barOrigin = colorBar("origin");
        Trackbar& barOthers = colorBar("others");
        if (!fixed) {
            solved = false;
            Mat maskOrigin, maskOthers;
            colorRange(hsv, maskOrigin, barOrigin.ch0_min, barOrigin.ch0_max, barOrigin.ch1_min, barOrigin.ch1_max, barOrigin.ch2_min, barOrigin.ch2_max);
            colorRange(hsv, maskOthers, barOthers.ch0_min, barOthers.ch0_max, barOthers.ch1_min, barOthers.ch1_max, barOthers.ch2_min, barOthers.ch2_max);
            vector<Point2f> markers = get_N_targetpoints(maskOrigin, 1);   // 原点のマーカー
            vector<Point2f> others  = get_N_targetpoints(maskOthers, 3);   // ほかの 3 個のマーカー
            markers.insert(markers.end(), others.begin(), others.end());
            for (int i = 0; i < (int)markers.size(); i++) {
                bool isOrigin = (i + (int)others.size() < (int)markers.size());
                circle(view, markers[i], 8, isOrigin ? barOrigin.lineColor() : barOthers.lineColor(), 2);
            }
            if (markers.size() == 4) {
                vector<Point2f> imagePoints = sortClockwise(markers);       // 原点を先頭にして、時計回りの順に並べる
                solved = solvePnP(objectPoints, imagePoints, K, dist, rvec, tvec);
            }
        }

        // 手順 4: カメラの位置（世界座標）を求める（day3_2_pnp の手順 4 と同じ）
        Mat R, position;
        if (solved) {
            drawWorldGrid(view, K, dist, rvec, tvec);      // 面の上の 10 cm ごとの格子
            drawFrameAxes(view, K, dist, rvec, tvec, 5);   // 世界座標の軸
            Rodrigues(rvec, R);
            position = -R.t() * tvec;
            putText(view, format("x=%.1f  y=%.1f  z=%.1f", position.at<double>(0), position.at<double>(1), position.at<double>(2)),
                    Point(10, 30), FONT_HERSHEY_SIMPLEX, 0.8, {0, 0, 255}, 2);
        }

        // 手順 5: 対象を色で追跡し、カメラから対象へ向かう光線の向き（世界座標）を求める（day3_2_pnp の手順 6 と同じ）
        Trackbar& barTarget = colorBar("target");
        Mat maskTarget, direction;
        colorRange(hsv, maskTarget, barTarget.ch0_min, barTarget.ch0_max, barTarget.ch1_min, barTarget.ch1_max, barTarget.ch2_min, barTarget.ch2_max);
        vector<Point2f> target = get_N_targetpoints(maskTarget, 1);
        if (target.size() == 1) circle(view, target[0], 12, barTarget.lineColor(), 2);
        if (solved && target.size() == 1) {
            vector<Point2f> corrected;                                     // レンズのゆがみによるずれを、取り除いた位置 [画素]
            undistortPoints(target, corrected, K, dist, noArray(), K);
            Mat inCamera = K.inv() * Mat(Vec3d(corrected[0].x, corrected[0].y, 1));   // カメラ座標での、光線の向き
            direction = R.t() * inCamera;                                  // 世界座標での、光線の向き
        }

        // 手順 6: 結果を、送るもの（message）に書き入れて、送る。
        //         ここまでに求めた、カメラの位置（position）と光線の向き（direction）が、この PC から出ていく情報のすべてである
        message.count++;
        message.solved = solved;
        message.hasRay = !direction.empty();
        if (solved) {
            for (int i = 0; i < 3; i++) message.position[i] = position.at<double>(i);
            for (int i = 0; i < 9; i++) message.R[i] = R.at<double>(i / 3, i % 3);
            message.fx = K.at<double>(0, 0); message.fy = K.at<double>(1, 1);
            message.cx = K.at<double>(0, 2); message.cy = K.at<double>(1, 2);
            message.width = image.cols; message.height = image.rows;
        }
        if (message.hasRay) {
            for (int i = 0; i < 3; i++) message.direction[i] = direction.at<double>(i);
        }
        bool sent = link.send(message);

        // 状態を、画像に書く（左上 : 光線を送っているか。左下 : 名前と、カメラを固定しているか）
        string state = !sent ? "not sent (check Wi-Fi)" : message.hasRay ? "ray: sending" : solved ? "ray: no target" : "show 4 markers";
        putText(view, state, Point(10, 60), FONT_HERSHEY_SIMPLEX, 0.7, (sent && message.hasRay) ? Scalar(0, 255, 0) : Scalar(0, 200, 255), 2);
        putText(view, message.name + (fixed ? "   fixed (Enter: release)" : "   Enter: fix camera"), Point(10, view.rows - 12),
                FONT_HERSHEY_SIMPLEX, 0.6, fixed ? Scalar(0, 255, 0) : Scalar(255, 255, 255), 2);

        imshow("camera", view);
        int key = waitKey(1);
        if (key == 27) break;            // ESC キーで終了
        if (key == 13) {                 // Enter キーで、カメラの固定と解除を切り替える（固定できるのは、回転と平行移動が求まっているときだけ）
            if (fixed) fixed = false;
            else if (solved) fixed = true;
        }
    }
    return 0;
}
