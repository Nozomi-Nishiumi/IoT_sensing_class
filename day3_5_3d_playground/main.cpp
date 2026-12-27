// ============================================================
// day3_5_3d_playground — 付録 : 2 台のカメラで測った対象の位置を、3D で見る（3 日目 #6）
//
// 自由に遊ぶためのプログラムである。空白はなく、そのまま動く。どこを書きかえてもよい。
// day3_4_ar_playground（カメラ 1 台）と対になる、カメラ 2 台の付録である。3D 表示の見た目・視点の操作・プログラムの作りは、2 つでそろえてある。
// 計測のしかたは、day3_3_two_cameras と同じ（2 台のカメラの光線が、最も近づく所を、対象の位置にする）。
// 結果を、OpenGL の 3D 表示に描く。視点を自由に動かして、カメラ・光線・対象の位置関係を、いろいろな向きから見られる。
// カメラの視点に切りかえると、実際の映像の上に、同じ 3D の図が重なる（AR）。対象の速さと、動いた長さも表示する。
//
// 用意するもの
//   ・day3_3_two_cameras と同じもの（カメラ 2 台、シート、対象。カメラは、動かないように置く）。
//   ・day3_1_calibration の結果（output/camera.yml。カメラ 1 の分があれば camera_2.yml）。
//   ・day3_3_two_cameras で調整した色（output の camera0_origin.yml・camera0_others.yml・camera0_target.yml と、camera1_ で始まる同じ 3 個）。
//     このプログラムには、色のバーがない。色を調整し直すときは、day3_3_two_cameras を実行する。
//
// 使い方
//   1. 実行すると、3D 表示のウィンドウが開く。左上に、2 台のカメラの画像が出る（左がカメラ 0、右がカメラ 1）。文字（状態や数字、キーの案内）は、左下に出る。
//   2. 2 台とも、マーカーが 4 個見つかると（画像に黄色の丸が 4 個付く）、3D 表示に、カメラ（紫と水色の四角すい）が出る。
//   3. Enter キーで、カメラを固定する（day3_3_two_cameras と同じ。固定したあとは、マーカーが隠れてもよい）。
//      もう一度 Enter キーを押すと、解除される。解除している間は、1 コマごとに、カメラの位置と向きを求め直すので、
//      マーカーが 4 個とも写っていれば、カメラを手で動かしても、表示が付いてくる。
//   4. 対象を動かすと、黄色の球が、同じように動く。通った所に、線（軌跡）が残る。
//   5. v キーで、カメラの視点に切りかえる（押すたびに、自由な視点 → カメラ 0 → カメラ 1 → 自由な視点）。
//      カメラの視点では、そのカメラの映像の上に、軌跡や、もう 1 台のカメラと光線が重なる（AR）。
//
// 操作（3D 表示のウィンドウを選んで行う。Enter・t・c のほかは、day3_4_ar_playground と同じ）
//   マウスの左ボタンを押したまま動かす : 視点を回す        矢印キー : 視点を回す
//   z / x   : 近づく / 離れる（マウスのホイールでもよい）
//   1       : 手前の斜め上から見る（はじめの視点）    2 : 真上から    3 : 正面から    4 : 横から
//   v       : 視点の切りかえ（自由に動かせる視点 → カメラ 0 の視点 → カメラ 1 の視点 → …）
//   Enter   : カメラの固定と解除
//   t       : 軌跡を描く / 描かない             c : 軌跡を消し、動いた長さを 0 に戻す
//   ESC     : 終了
//
// 3D 表示に描かれるもの（単位は cm。座標は、day3_3_two_cameras と同じ。描く関数は、common_functions/scene_3d.cpp にある）
//   灰色の格子     : マーカーを置いた面（z = 0）。10 cm ごと。
//   白い四角と軸   : マーカーの正方形と、世界座標の軸（x が赤、y が緑、z が青。5 cm）。
//   四角すい       : カメラ（紫がカメラ 0、水色がカメラ 1）。頂点がカメラの位置。底の面に、そのカメラの画像を貼ってある。
//                    カメラから面へ下ろした線と、カメラに写る範囲（面の上の、暗い色の四角）も出る。
//   細い線         : カメラから対象へ向かう光線。面に当たる所まで描く。
//   黄色の球       : 2 台で求めた対象の位置。球から面へ下ろした線の長さが、高さ z である。
//   赤い線         : 2 本の光線の、すれ違い（最も近づく 2 点を結んだ線）。短いほど、結果を信用できる。
//   黄色の線       : 対象の軌跡（最近の 300 点）。
//
// 速さと、動いた長さ（画面の左下に出る）
//   speed : 対象の速さ [cm/s]。いまの位置と、約 0.5 秒前の位置との間の長さを、その間の時間で割ったもの。
//   path  : 対象が動いた長さ [cm]。前に数えた位置から 0.5 cm 以上離れるたびに、その長さを足していく
//           （止まっているときの、位置の細かいゆれを、数えないため）。c キーで、0 に戻る。
//
// カメラの視点（v キー。AR）
//   3D の図を、そのカメラと同じ位置・向き・画角（K から決まる）で描くと、実際の映像に写っている物と、ぴったり重なる。
//   背景には、レンズのゆがみを取り除いた映像を使う（3D の図は、ゆがみのないカメラとして描くため）。
//   対象の球は、実際の対象が見えるように、線だけで描く。自分のカメラの四角すいと光線は、描かない（視点と重なるため）。
//   そのカメラの位置と向きが求まっていない間は、映像だけが出る。
//
// プログラムの作り
//   計測（カメラから画像を受け取り、対象の位置を求める）は、関数 measure() が、別のスレッドで、くり返し行う。
//   描画（3D 表示）は、関数 display() が、メインスレッドで、1 秒に約 60 回行う。
//   計測の結果は、変数 shared に入れて渡す。2 つのスレッドが、同時に読み書きしないように、mutex（かぎ）を掛けてから使う。
//   3D の図を描く関数（視点・面・カメラ・光線・文字）は、day3_4_ar_playground と共通で、common_functions/scene_3d.cpp にある。
//
// もとにしたもの: day3_3_two_cameras（計測）と、day3_4_ar_playground（OpenGL の表示）
// ============================================================
#define GL_SILENCE_DEPRECATION
// scene_3d.hpp を、はじめに読み込む（Windows では、OpenGL のヘッダを、OpenCV より先に読み込む必要がある）
#include "scene_3d.hpp"
#include "OpenCV_functions.hpp"
#include <atomic>
#include <cmath>
#include <deque>
#include <mutex>
#include <thread>
using namespace std;
using namespace cv;

namespace {

// ---- 計測の結果（measure() が書き、display() が読む） ----
struct Result {
    int count = 0;                       // 何回目の計測か
    double time = 0;                     // 計測した時刻 [秒]（プログラムを始めてからの時間）
    bool fixed = false;                  // カメラを固定しているか
    Mat image[2];                        // カメラの画像（見つけたマーカーと対象に、丸を付けたもの）
    bool solved[2] = {false, false};     // カメラの位置と向きが、求まっているか
    Mat R[2], tvec[2], position[2];      // 回転の行列、平行移動、カメラの位置（世界座標 [cm]）
    Mat direction[2];                    // 対象へ向かう光線の向き（世界座標。求まらなかったときは、空）
    bool hasPoint = false;               // 対象の位置が、求まっているか
    Point3d point, point0, point1;       // 対象の位置と、それぞれの光線の上で、相手の光線に最も近い点
    double gap = 0;                      // 2 本の光線の、すれ違いの幅 [cm]
};
Result shared;                           // 最新の結果
mutex sharedMutex;                       // shared を使うときに掛ける、かぎ
atomic<bool> fixRequest(false);          // Enter キーが押されたことを、measure() に伝える

Mat K[2], dist[2];                       // カメラ行列と、ゆがみの係数
Trackbar colorOrigin[2], colorOthers[2], colorTarget[2];   // カメラごとの色の範囲（バーは出さない。値だけを使う）

// ---- 視点（display() と、キー・マウスの関数が使う） ----
int viewCamera = -1;                                                // −1 : 自由に動かせる視点、0・1 : そのカメラの視点（AR）。v キーで切りかえる
double viewAzimuth = -100, viewElevation = 35, viewDistance = 105;   // 自由な視点の、見る向き [度] と、注目する点からの距離 [cm]
int mouseX = 0, mouseY = 0;                                         // マウスを押している間の、直前の位置
GLuint cameraTexture[3];                                            // テクスチャ（[0]・[1] はカメラの画像、[2] は AR の背景）

// ---- 軌跡・速さ・動いた長さ（display() が使う） ----
bool showTrail = true;
deque<Point3d> trail;                                               // 対象の軌跡（最近の 300 点）
deque<double> trailTime;                                            // 軌跡のそれぞれの点を、計測した時刻 [秒]
int lastCount = -1;
double speed = 0;                                                   // 対象の速さ [cm/s]
double pathLength = 0;                                              // 対象が動いた長さ [cm]
Point3d pathFrom;                                                   // 動いた長さを、最後に数えた位置
bool hasPathFrom = false;

// ほかの演習で保存した色の範囲（バーの値）を読み込む
bool loadColor(Trackbar& bar, const string& path)
{
    FileStorage fs(path, FileStorage::READ);
    if (!fs.isOpened()) {
        cout << "色の設定を読み込めません: " << path << "（先に day3_3_two_cameras で、色を調整してください）" << endl;
        return false;
    }
    fs["ch0_min"] >> bar.ch0_min; fs["ch0_max"] >> bar.ch0_max;
    fs["ch1_min"] >> bar.ch1_min; fs["ch1_max"] >> bar.ch1_max;
    fs["ch2_min"] >> bar.ch2_min; fs["ch2_max"] >> bar.ch2_max;
    return true;
}

// 色の範囲に入る所を、白にした画像を作る
Mat maskOf(const Mat& hsv, const Trackbar& bar)
{
    Mat mask;
    colorRange(hsv, mask, bar.ch0_min, bar.ch0_max, bar.ch1_min, bar.ch1_max, bar.ch2_min, bar.ch2_max);
    return mask;
}

// ============================================================
// 計測（別のスレッドで動く）。中身は、day3_3_two_cameras の手順 1 〜 7 と同じ
// ============================================================
void measure()
{
    VideoCapture cap[2];
    cap[0].open(0);
    cap[1].open(1);
    for (int c = 0; c < 2; c++) {
        if (!cap[c].isOpened()) {
            cout << "カメラ " << c << " を開けません。番号を変えるか、接続と使用許可を確認して、もう一度実行してください。" << endl;
            exit(1);
        }
        cap[c].set(CAP_PROP_FRAME_WIDTH, 640);
        cap[c].set(CAP_PROP_FRAME_HEIGHT, 480);
    }
    vector<Point3f> objectPoints = { {0, 0, 0}, {0, 15, 0}, {15, 15, 0}, {15, 0, 0} };   // マーカーの中心の、世界座標での位置 [cm]
    Mat rvec[2], tvec[2];              // 回転と平行移動（固定している間は、同じ値を使い続ける）
    bool solved[2] = {false, false};
    bool fixed = false;
    int count = 0;
    auto startTime = chrono::steady_clock::now();

    while (1) {
        Mat image[2];
        cap[0] >> image[0];
        cap[1] >> image[1];
        if (image[0].empty() || image[1].empty()) {
            this_thread::sleep_for(chrono::milliseconds(10));
            continue;
        }
        if (fixRequest.exchange(false)) {          // Enter キーが押されていたら、固定と解除を切り替える
            if (fixed) fixed = false;
            else if (solved[0] && solved[1]) fixed = true;
        }

        Result r;
        r.count = ++count;
        r.time = chrono::duration<double>(chrono::steady_clock::now() - startTime).count();
        r.fixed = fixed;
        for (int c = 0; c < 2; c++) {
            resize(image[c], image[c], Size(640, 640 * image[c].rows / image[c].cols));
            Mat hsv;
            cvtColor(image[c], hsv, COLOR_BGR2HSV);
            Mat view = image[c].clone();

            // マーカーを追跡して、PnP 法で、回転と平行移動を求める（固定している間は、行わない）
            if (!fixed) {
                solved[c] = false;
                Mat maskOrigin = maskOf(hsv, colorOrigin[c]), maskOthers = maskOf(hsv, colorOthers[c]);
                vector<Point2f> markers = get_N_targetpoints(maskOrigin, 1);
                vector<Point2f> others  = get_N_targetpoints(maskOthers, 3);
                markers.insert(markers.end(), others.begin(), others.end());
                for (int i = 0; i < (int)markers.size(); i++) {         // 丸の色は、day3_3_two_cameras の色のバーの輪郭と同じ色（先頭が原点のマーカー）
                    bool isOrigin = (i + (int)others.size() < (int)markers.size());
                    circle(view, markers[i], 8, isOrigin ? colorOrigin[c].lineColor() : colorOthers[c].lineColor(), 2);
                }
                if (markers.size() == 4) {
                    vector<Point2f> imagePoints = sortClockwise(markers);
                    solved[c] = solvePnP(objectPoints, imagePoints, K[c], dist[c], rvec[c], tvec[c]);
                }
            }
            r.solved[c] = solved[c];
            if (solved[c]) {
                Rodrigues(rvec[c], r.R[c]);
                r.tvec[c] = tvec[c].clone();
                r.position[c] = -r.R[c].t() * tvec[c];                     // カメラの位置
            }

            // 対象を追跡して、光線の向きを求める
            Mat maskTarget = maskOf(hsv, colorTarget[c]);
            vector<Point2f> target = get_N_targetpoints(maskTarget, 1);
            if (target.size() == 1) circle(view, target[0], 12, colorTarget[c].lineColor(), 2);
            if (solved[c] && target.size() == 1) {
                vector<Point2f> corrected;
                undistortPoints(target, corrected, K[c], dist[c], noArray(), K[c]);
                Mat inCamera = K[c].inv() * Mat(Vec3d(corrected[0].x, corrected[0].y, 1));
                r.direction[c] = r.R[c].t() * inCamera;                    // 世界座標での、光線の向き
            }
            r.image[c] = view;
        }

        // 2 本の光線が最も近づく所を求めて、対象の位置にする
        if (!r.direction[0].empty() && !r.direction[1].empty()) {
            Mat D, st;
            hconcat(r.direction[0], -r.direction[1], D);
            solve(D, r.position[1] - r.position[0], st, DECOMP_SVD);
            Mat point0 = r.position[0] + st.at<double>(0) * r.direction[0];
            Mat point1 = r.position[1] + st.at<double>(1) * r.direction[1];
            Mat point = (point0 + point1) / 2;
            r.point0 = Point3d(Vec3d(point0));
            r.point1 = Point3d(Vec3d(point1));
            r.point = Point3d(Vec3d(point));
            r.gap = norm(point0 - point1);
            r.hasPoint = true;
        }

        lock_guard<mutex> lock(sharedMutex);       // かぎを掛けてから、結果を置く（この関数の終わりで、かぎは外れる）
        shared = r;
    }
}

// ============================================================
// 描画（メインスレッドで動く）
// ============================================================
void vertex(const Mat& p) { glVertex3d(p.at<double>(0), p.at<double>(1), p.at<double>(2)); }
void vertex(Point3d p)    { glVertex3d(p.x, p.y, p.z); }

// 3D の図を描く。skip に 0 か 1 を渡すと、そのカメラの四角すいと光線は描かず、対象の球は、線だけで描く（そのカメラの視点で見るとき）
void drawScene(const Result& r, int skip)
{
    drawFloor3D();                                 // マーカーを置いた面（共通の関数）

    const double cameraColor[2][3] = { {1, 0, 1}, {0, 1, 1} };   // カメラ 0 は紫、カメラ 1 は水色
    for (int c = 0; c < 2; c++) {
        if (!r.solved[c] || c == skip) continue;
        drawCamera3D(cameraTexture[c], K[c], r.R[c], r.position[c], r.image[c].size(), cameraColor[c], "camera " + to_string(c));
        if (!r.direction[c].empty()) drawRay3D(r.position[c], r.direction[c], cameraColor[c]);   // 対象へ向かう光線
    }

    if (showTrail && trail.size() > 1) {           // 軌跡
        glColor3d(1, 0.85, 0);
        glLineWidth(2);
        glBegin(GL_LINE_STRIP);
        for (Point3d p : trail) vertex(p);
        glEnd();
    }

    if (r.hasPoint) {
        glLineWidth(1);
        glColor3d(0.6, 0.6, 0.6);                  // 対象から、面へ下ろした線（長さが、高さ z）
        glBegin(GL_LINES);
        vertex(r.point); glVertex3d(r.point.x, r.point.y, 0);
        glEnd();
        glLineWidth(4);
        glColor3d(1, 0, 0);                        // 2 本の光線の、すれ違い
        glBegin(GL_LINES);
        vertex(r.point0); vertex(r.point1);
        glEnd();
        glPushMatrix();
        glTranslated(r.point.x, r.point.y, r.point.z);
        if (skip >= 0) {                           // カメラの視点 : 実際の対象が見えるように、線だけの球にする
            glLineWidth(1);
            glColor3d(1, 1, 0);
            glutWireSphere(1.6, 12, 8);
        } else {                                   // 自由な視点 : 光を当てて、立体に見える球にする（半径 1.2 cm）
            glEnable(GL_LIGHTING);
            glEnable(GL_LIGHT0);
            glEnable(GL_COLOR_MATERIAL);
            GLfloat light[] = {0.3f, -0.5f, 1.0f, 0.0f};
            glLightfv(GL_LIGHT0, GL_POSITION, light);
            glColor3d(1, 0.9, 0);
            glutSolidSphere(1.2, 24, 16);
            glDisable(GL_LIGHTING);
        }
        glPopMatrix();
        glColor3d(1, 1, 0);
        drawText3D(r.point.x, r.point.y, r.point.z + 3, format("(%.1f, %.1f, %.1f)", r.point.x, r.point.y, r.point.z));
    }
}

// 画面の左上に、2 台のカメラの画像を並べ、左下に、文字を書く
void drawOverlay(const Result& r)
{
    int height = glutGet(GLUT_WINDOW_HEIGHT);
    for (int c = 0; c < 2; c++) {
        if (r.image[c].empty()) continue;
        double h = 225, w = h * r.image[c].cols / r.image[c].rows, x = c * (w + 6);   // 左上から、カメラ 0・カメラ 1 の順に並べる（day3_4_ar_playground と同じ場所）
        drawImage2D(cameraTexture[c], x, height - h, w, h);
        if (c == 0) glColor3d(1, 0, 1); else glColor3d(0, 1, 1);
        drawText2D(x + 6, height - h - 22, "camera " + to_string(c) + (c == viewCamera ? "  (view)" : ""));
    }
    // 文字は、下の行から順に書く
    double y = 14;
    glColor3d(0.6, 0.6, 0.6);
    drawText2D(12, y, "drag / arrows: rotate   z x: zoom   1 2 3 4: views   v: camera view   Enter: fix   t: trail   c: clear   ESC: quit");
    y += 26;
    glColor3d(1, 0.85, 0);
    drawText2D(12, y, format("speed=%.1f cm/s    path=%.1f cm", speed, pathLength));
    y += 26;
    if (r.hasPoint) {
        glColor3d(1, 1, 0);
        drawText2D(12, y, format("target: x=%.1f  y=%.1f  z=%.1f cm    gap=%.2f cm", r.point.x, r.point.y, r.point.z, r.gap));
        y += 26;
    }
    glColor3d(1, 1, 1);
    string viewName = (viewCamera < 0) ? "free view" : format("camera %d view (AR)", viewCamera);
    drawText2D(12, y, viewName + (r.fixed ? "    cameras: fixed (Enter: release)" : "    cameras: not fixed (Enter: fix)"));
    y += 26;
    if (viewCamera >= 0 && !r.solved[viewCamera]) {
        glColor3d(1, 0.4, 0.4);
        drawText2D(12, y, format("camera %d: position not found (show 4 markers)", viewCamera));
    }
}

// 新しい計測の結果が来たら、軌跡に足し、速さと、動いた長さを求め直す
void updateTrail(const Result& r)
{
    if (r.count == lastCount) return;              // 前に描いたときと、同じ結果
    lastCount = r.count;
    if (!r.hasPoint) { speed = 0; return; }
    trail.push_back(r.point);
    trailTime.push_back(r.time);
    if (trail.size() > 300) { trail.pop_front(); trailTime.pop_front(); }

    // 速さ : いまの位置と、0.5 秒以上前の位置（そのうち、いちばん新しいもの）との間の長さを、その間の時間で割る
    speed = 0;
    for (int i = (int)trail.size() - 1; i >= 0; i--) {
        double dt = r.time - trailTime[i];
        if (dt >= 0.5) {
            if (dt < 1.5) speed = norm(r.point - trail[i]) / dt;   // 1.5 秒より前の点しかないとき（見失っていたとき）は、0 のままにする
            break;
        }
    }
    // 動いた長さ : 前に数えた位置から 0.5 cm 以上離れたら、その長さを足して、数えた位置を進める
    if (!hasPathFrom) { pathFrom = r.point; hasPathFrom = true; }
    double step = norm(r.point - pathFrom);
    if (step >= 0.5) { pathLength += step; pathFrom = r.point; }
}

void display()
{
    Result r;
    {
        lock_guard<mutex> lock(sharedMutex);       // かぎを掛けてから、最新の結果の写しを取る
        r = shared;
    }
    updateTrail(r);
    for (int c = 0; c < 2; c++) {
        if (!r.image[c].empty()) uploadTexture(cameraTexture[c], r.image[c]);
    }

    glViewport(0, 0, glutGet(GLUT_WINDOW_WIDTH), glutGet(GLUT_WINDOW_HEIGHT));
    glClearColor(0, 0, 0, 0);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glDisable(GL_LIGHTING);
    glEnable(GL_DEPTH_TEST);

    if (viewCamera < 0) {                          // 自由に動かせる視点
        setFreeView3D(viewAzimuth, viewElevation, viewDistance);
        drawScene(r, -1);
    } else {                                       // カメラの視点（AR）。位置と向きが求まっているときだけ、3D の図を重ねる
        int c = viewCamera;
        if (setCameraView3D(cameraTexture[2], r.image[c], K[c], dist[c], r.R[c], r.tvec[c], r.solved[c])) drawScene(r, c);
    }

    drawOverlay(r);
}

// ---- キーとマウス ----
void setView(double azimuth, double elevation, double distance)
{
    viewCamera = -1;                               // 自由に動かせる視点に戻す
    viewAzimuth = azimuth; viewElevation = elevation; viewDistance = distance;
}

void keyboard(unsigned char key, int, int)
{
    if (key == 27) exit(0);                        // ESC
    if (key == 13) fixRequest = true;              // Enter : カメラの固定と解除
    if (key == 'z') viewDistance = max(20.0, viewDistance * 0.9);
    if (key == 'x') viewDistance = min(600.0, viewDistance / 0.9);
    if (key == '1') setView(-100, 35, 105);        // 手前の斜め上から
    if (key == '2') setView(-90, 89, 130);         // 真上から（右が x、上が y）
    if (key == '3') setView(-90, 0, 110);          // 正面から（右が x、上が z）
    if (key == '4') setView(0, 0, 110);            // 横から（右が y、上が z）
    if (key == 'v') viewCamera = (viewCamera + 2) % 3 - 1;   // 視点の切りかえ（−1 → 0 → 1 → −1。−1 が、自由に動かせる視点）
    if (key == 't') showTrail = !showTrail;
    if (key == 'c') { trail.clear(); trailTime.clear(); pathLength = 0; hasPathFrom = false; }
}

void specialKey(int key, int, int)
{
    if (key == GLUT_KEY_LEFT)  viewAzimuth -= 5;
    if (key == GLUT_KEY_RIGHT) viewAzimuth += 5;
    if (key == GLUT_KEY_UP)    viewElevation = min(89.0, viewElevation + 5);
    if (key == GLUT_KEY_DOWN)  viewElevation = max(-10.0, viewElevation - 5);
}

void mouseButton(int button, int state, int x, int y)
{
    mouseX = x; mouseY = y;
    if (state == GLUT_DOWN && button == 3) viewDistance = max(20.0, viewDistance * 0.95);    // ホイール（使える環境だけ）
    if (state == GLUT_DOWN && button == 4) viewDistance = min(600.0, viewDistance / 0.95);
}

void mouseDrag(int x, int y)
{
    viewAzimuth -= (x - mouseX) * 0.4;
    viewElevation = min(89.0, max(-10.0, viewElevation + (y - mouseY) * 0.4));
    mouseX = x; mouseY = y;
}

}  // anonymous namespace

int main(int argc, char* argv[])
{
    // 較正の結果（day3_1_calibration）を読み込む。camera_2.yml がないときは、カメラ 1 にも camera.yml の値を使う
    string files[2] = { "../day3_1_calibration/output/camera.yml", "../day3_1_calibration/output/camera_2.yml" };
    for (int c = 0; c < 2; c++) {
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

    // 色の範囲（day3_3_two_cameras で、カメラごとに調整した値）を読み込む
    bool loaded = true;
    for (int c = 0; c < 2; c++) {
        string head = "../day3_3_two_cameras/output/camera" + to_string(c) + "_";
        loaded = loadColor(colorOrigin[c], head + "origin.yml") && loaded;
        loaded = loadColor(colorOthers[c], head + "others.yml") && loaded;
        loaded = loadColor(colorTarget[c], head + "target.yml") && loaded;
    }
    if (!loaded) return 1;

    // ESC キーで終了するとき、動いているスレッドが、片付け中のデータを使って異常終了するのを防ぐ
    atexit([]{ cout.flush(); _Exit(0); });

    thread measureThread(measure);                 // 計測を、別のスレッドで始める

    app_gl.setDisplayFunction(display);            // 描画の関数を登録する
    app_gl.init(argc, argv);                       // ウィンドウを作る
    glutSetWindowTitle("day3_5_3d_playground");
    glutKeyboardFunc(keyboard);                    // キーとマウスの関数を登録する（共通の部品のものと、入れ替える）
    glutSpecialFunc(specialKey);
    glutMouseFunc(mouseButton);
    glutMotionFunc(mouseDrag);
    glGenTextures(3, cameraTexture);

    app_gl.run();                                  // 描画のくり返しに入る（ここからは、戻らない）
    return 0;
}
