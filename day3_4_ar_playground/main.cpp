// ============================================================
// day3_4_ar_playground — 付録 : PnP 法で、現実の映像に CG を重ねる（3 日目 #5）
//
// 自由に遊ぶためのプログラムである。空白はなく、そのまま動く。どこを書きかえてもよい。
// day3_5_3d_playground（カメラ 2 台）と対になる、カメラ 1 台の付録である。3D 表示の見た目・視点の操作・プログラムの作りは、2 つでそろえてある。
// カメラの位置と向きの求め方は、day3_2_pnp と同じ（シートの 4 個のマーカーから、PnP 法で求める）。
//
// 用意するもの
//   ・day3_2_pnp と同じシート（マーカー 4 個。1 辺 15 cm の正方形）。
//   ・day3_1_calibration の結果（output/camera.yml）と、day3_2_pnp で調整した色（output/origin.yml・others.yml・target.yml）。
//     このプログラムには、色のバーがない。色を調整し直すときは、day3_2_pnp を実行する。
//   ・ArUco マーカー（ID 0・1・2。黒い枠の 1 辺 3 cm）。common_data/ArUco_markers/aruco_markers_A4.pdf を、実際の大きさ（100 %）で印刷したもの。
//     ちがう大きさのマーカーを使うときは、黒い枠の 1 辺の長さ [cm] を aruco_marker_size に書く。
//
// 使い方
//   1. 実行すると、3D 表示のウィンドウが開く。左上に、カメラの画像が出る。文字（状態や、キーの案内）は、左下に出る。
//   2. マーカーが 4 個見つかると（画像に黄色の丸が 4 個付く）、3D 表示に、カメラ（紫の四角すい）が出る。
//   3. ArUco マーカーを写すと、その上に、CG が出る（ID 0 : レゴの人形、ID 1 : サンタ、ID 2 : トナカイとそり）。
//      マーカーを動かしたり、回したり、傾けたりすると、CG も一緒に動いて、同じ向きになる。
//   4. v キーで、カメラの視点に切りかえる。カメラの映像の上に、CG が重なる（AR）。
//   5. Enter キーで、カメラを固定する。固定したあとは、シートのマーカーが、手や ArUco マーカーで隠れてもよい。
//      もう一度 Enter キーを押すと、解除される。解除している間は、1 コマごとに、カメラの位置と向きを求め直すので、
//      マーカーが 4 個とも写っていれば、カメラを手で動かしても、表示が付いてくる。
//
// 操作（3D 表示のウィンドウを選んで行う。f のほかは、day3_5_3d_playground と同じ）
//   マウスの左ボタンを押したまま動かす : 視点を回す        矢印キー : 視点を回す
//   z / x   : 近づく / 離れる（マウスのホイールでもよい）
//   1       : 手前の斜め上から見る（はじめの視点）    2 : 真上から    3 : 正面から    4 : 横から
//   v       : 視点の切りかえ（自由に動かせる視点 ⇔ カメラの視点）
//   Enter   : カメラの固定と解除
//   f       : 色で追跡している対象の位置にも、レゴの人形を出す / 出さない
//   ESC     : 終了
//
// CG
//   aruco_model_of_id の数を変えると、その ID の ArUco マーカーに出る CG が変わる（0 : レゴの人形、1 : 壁、2 : サンタ、3 : トナカイとそり）。
//   f キーを押すと、色で追跡している対象（day3_2_pnp の手順 6 と同じ）の位置にも、レゴの人形が出る。
//   1 台のカメラでは、対象が、光線の上のどこにあるかは分からない。そこで、「対象は、面（z = 0）の上にある」と考えて、
//   光線が面に当たる所に、人形を立てる。対象を面から持ち上げると、人形は、対象の真下からずれる。
//   ArUco マーカーは、4 つの角の位置が分かっているので、1 台のカメラでも、位置と向きの両方が求まる。
//
// 3D 表示に描かれるもの（単位は cm。座標は、day3_2_pnp と同じ。描く関数は、common_functions/scene_3d.cpp にある）
//   灰色の格子     : マーカーを置いた面（z = 0）。10 cm ごと。
//   白い四角と軸   : マーカーの正方形と、世界座標の軸（x が赤、y が緑、z が青。5 cm）。
//   四角すい       : カメラ。頂点がカメラの位置。底の面に、カメラの画像を貼ってある。
//                    カメラから面へ下ろした線と、カメラに写る範囲（面の上の、暗い色の四角）も出る。
//   細い線         : カメラから、色で追跡している対象へ向かう光線。面に当たる所まで描く。
//   CG             : ArUco マーカーの位置と向き。
//
// カメラの視点（v キー。AR）
//   3D の図を、カメラと同じ位置・向き・画角（K から決まる）で描くと、実際の映像に写っている物と、ぴったり重なる。
//   背景には、レンズのゆがみを取り除いた映像を使う（3D の図は、ゆがみのないカメラとして描くため）。
//   カメラ自身の四角すいと光線は、描かない（視点と重なるため）。
//   カメラの位置と向きが求まっていない間は、映像だけが出る。
//
// プログラムの作り
//   計測（カメラから画像を受け取り、カメラと ArUco マーカーの位置と向きを求める）は、関数 measure() が、別のスレッドで、くり返し行う。
//   描画（3D 表示）は、関数 display() が、メインスレッドで、1 秒に約 60 回行う。
//   計測の結果は、変数 shared に入れて渡す。2 つのスレッドが、同時に読み書きしないように、mutex（かぎ）を掛けてから使う。
//   3D の図を描く関数（視点・面・カメラ・光線・文字）は、day3_5_3d_playground と共通で、common_functions/scene_3d.cpp にある。
//
// もとにしたもの: 配布環境の 07_cam_PnP_VR.cpp（ArUco マーカーに CG を出す部分）と、day3_2_pnp（カメラの位置と向き）
// ============================================================
#define GL_SILENCE_DEPRECATION
// scene_3d.hpp を、はじめに読み込む（Windows では、OpenGL のヘッダを、OpenCV より先に読み込む必要がある）
#include "scene_3d.hpp"
#include "OpenCV_functions.hpp"
#include <atomic>
#include <cmath>
#include <mutex>
#include <thread>
using namespace std;
using namespace cv;

namespace {

// ---- ArUco マーカー ----
const int ARUCO_MAX_ID = 3;                          // 使うマーカーの ID は、0 から ARUCO_MAX_ID − 1 まで
const int aruco_model_of_id[ARUCO_MAX_ID] = {0, 2, 3};   // マーカーの ID ごとの、出す CG の番号（0 : レゴの人形、1 : 壁、2 : サンタ、3 : トナカイとそり）
const double aruco_marker_size = 3.0;                // マーカーの黒い枠の、1 辺の長さ [cm]
const int ARUCO_MISS_LIMIT = 8;                      // マーカーを見失っても、この回数までは、直前の位置に CG を出し続ける（ちらつきを防ぐ）
struct ArucoPose {
    bool found = false;
    Point3d pos;                    // マーカーの中心の位置（世界座標 [cm]）
    Vec3d axis = Vec3d(0, 0, 1);    // 向き（回転の軸と、角度 [度]。glRotated に渡す形）
    double angle_deg = 0;
    int miss = 0;                   // 続けて見失った回数
};

// ---- 計測の結果（measure() が書き、display() が読む） ----
struct Result {
    bool fixed = false;                  // カメラを固定しているか
    Mat image;                           // カメラの画像（見つけたマーカーと対象に、印を付けたもの）
    bool solved = false;                 // カメラの位置と向きが、求まっているか
    Mat R, tvec, position;               // 回転の行列、平行移動、カメラの位置（世界座標 [cm]）
    Mat direction;                       // 色で追跡している対象へ向かう光線の向き（世界座標。求まらなかったときは、空）
    ArucoPose aruco[ARUCO_MAX_ID];       // ArUco マーカーの位置と向き
};
Result shared;                           // 最新の結果
mutex sharedMutex;                       // shared を使うときに掛ける、かぎ
atomic<bool> fixRequest(false);          // Enter キーが押されたことを、measure() に伝える

Mat K, dist;                             // カメラ行列と、ゆがみの係数
Trackbar colorOrigin, colorOthers, colorTarget;   // 色の範囲（バーは出さない。値だけを使う）
bool hasTargetColor = false;             // 対象の色を、読み込めたか
GLMmodel* models[4]{};                   // CG（[0] : レゴの人形、[1] : 壁、[2] : サンタ、[3] : トナカイとそり）

// ---- 視点（display() と、キー・マウスの関数が使う） ----
int viewCamera = -1;                                                // −1 : 自由に動かせる視点、0 : カメラの視点（AR）。v キーで切りかえる
double viewAzimuth = -100, viewElevation = 35, viewDistance = 105;   // 自由な視点の、見る向き [度] と、注目する点からの距離 [cm]
int mouseX = 0, mouseY = 0;                                         // マウスを押している間の、直前の位置
GLuint cameraTexture[2];                                            // テクスチャ（[0] はカメラの画像、[1] は AR の背景）
bool showTargetFigure = false;                                      // 色で追跡している対象の位置にも、人形を出すか（f キー）

// ほかの演習で保存した色の範囲（バーの値）を読み込む
bool loadColor(Trackbar& bar, const string& path)
{
    FileStorage fs(path, FileStorage::READ);
    if (!fs.isOpened()) {
        cout << "色の設定を読み込めません: " << path << "（先に day3_2_pnp で、色を調整してください）" << endl;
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
// 計測（別のスレッドで動く）
// ============================================================
void measure()
{
    VideoCapture cap(0);
    if (!cap.isOpened()) {
        cout << "カメラを開けません。番号を変えるか、接続と使用許可を確認して、もう一度実行してください。" << endl;
        exit(1);
    }
    cap.set(CAP_PROP_FRAME_WIDTH, 640);
    cap.set(CAP_PROP_FRAME_HEIGHT, 480);
    vector<Point3f> objectPoints = { {0, 0, 0}, {0, 15, 0}, {15, 15, 0}, {15, 0, 0} };   // マーカーの中心の、世界座標での位置 [cm]
    Mat rvec, tvec;                    // 回転と平行移動（固定している間は、同じ値を使い続ける）
    bool solved = false;
    bool fixed = false;

    // ArUco マーカーを見つける道具。辞書は DICT_4X4_50（マーカーのシートと同じ）
    aruco::Dictionary dictionary = aruco::getPredefinedDictionary(aruco::DICT_4X4_50);
    aruco::DetectorParameters parameters;
    parameters.cornerRefinementMethod = aruco::CORNER_REFINE_SUBPIX;   // 4 つの角の位置を、1 画素より細かく求める（向きの取り違えを減らす）
    aruco::ArucoDetector detector(dictionary, parameters);
    // マーカーの 4 つの角の位置（マーカーの中心を原点にした座標 [cm]。見つかる順番と同じ、左上・右上・右下・左下）
    float half = (float)aruco_marker_size / 2.0f;
    vector<Point3f> markerObjectPoints = { {-half, half, 0}, {half, half, 0}, {half, -half, 0}, {-half, -half, 0} };
    ArucoPose poses[ARUCO_MAX_ID];     // マーカーの位置と向き（見失ったときに、直前の値を残すため、くり返しの外に置く）

    while (1) {
        Mat image;
        cap >> image;
        if (image.empty()) {
            this_thread::sleep_for(chrono::milliseconds(10));
            continue;
        }
        if (fixRequest.exchange(false)) {          // Enter キーが押されていたら、固定と解除を切り替える
            if (fixed) fixed = false;
            else if (solved) fixed = true;
        }
        resize(image, image, Size(640, 640 * image.rows / image.cols));
        Mat hsv;
        cvtColor(image, hsv, COLOR_BGR2HSV);
        Mat view = image.clone();

        Result r;
        r.fixed = fixed;

        // シートのマーカーを追跡して、PnP 法で、回転と平行移動を求める（day3_2_pnp の手順 2 〜 4。固定している間は、行わない）
        if (!fixed) {
            solved = false;
            Mat maskOrigin = maskOf(hsv, colorOrigin), maskOthers = maskOf(hsv, colorOthers);
            vector<Point2f> markers = get_N_targetpoints(maskOrigin, 1);
            vector<Point2f> others  = get_N_targetpoints(maskOthers, 3);
            markers.insert(markers.end(), others.begin(), others.end());
            for (int i = 0; i < (int)markers.size(); i++) {             // 丸の色は、day3_2_pnp の色のバーの輪郭と同じ色（先頭が原点のマーカー）
                bool isOrigin = (i + (int)others.size() < (int)markers.size());
                circle(view, markers[i], 8, isOrigin ? colorOrigin.lineColor() : colorOthers.lineColor(), 2);
            }
            if (markers.size() == 4) {
                vector<Point2f> imagePoints = sortClockwise(markers);
                solved = solvePnP(objectPoints, imagePoints, K, dist, rvec, tvec);
            }
        }
        r.solved = solved;
        if (solved) {
            Rodrigues(rvec, r.R);
            r.tvec = tvec.clone();
            r.position = -r.R.t() * tvec;                                  // カメラの位置
        }

        // 色で対象を追跡して、光線の向きを求める（day3_2_pnp の手順 6）
        if (hasTargetColor) {
            Mat maskTarget = maskOf(hsv, colorTarget);
            vector<Point2f> target = get_N_targetpoints(maskTarget, 1);
            if (target.size() == 1) circle(view, target[0], 12, colorTarget.lineColor(), 2);
            if (solved && target.size() == 1) {
                vector<Point2f> corrected;
                undistortPoints(target, corrected, K, dist, noArray(), K);
                Mat inCamera = K.inv() * Mat(Vec3d(corrected[0].x, corrected[0].y, 1));
                r.direction = r.R.t() * inCamera;                          // 世界座標での、光線の向き
            }
        }

        // ArUco マーカーを見つけて、位置と向きを求める
        bool seen[ARUCO_MAX_ID] = {};
        if (solved) {
            vector<int> ids;
            vector<vector<Point2f>> corners;
            detector.detectMarkers(image, corners, ids);
            aruco::drawDetectedMarkers(view, corners, ids);
            for (int k = 0; k < (int)ids.size(); k++) {
                int id = ids[k];
                if (id < 0 || id >= ARUCO_MAX_ID) continue;
                // マーカーの 4 つの角から、PnP 法で、「マーカーの座標 → カメラ座標」の回転と平行移動を求める
                Mat rvecMarker, tvecMarker;
                if (!solvePnP(markerObjectPoints, corners[k], K, dist, rvecMarker, tvecMarker, false, SOLVEPNP_IPPE_SQUARE)) continue;
                // カメラ座標から、世界座標に直す。
                //   マーカーの中心の位置 = R の転置 ×（マーカーの平行移動 − カメラの平行移動）
                //   マーカーの向き       = R の転置 × マーカーの回転
                Mat RMarker;
                Rodrigues(rvecMarker, RMarker);
                Mat pos = r.R.t() * (tvecMarker - tvec);
                Mat RWorld = r.R.t() * RMarker;
                Vec3d axisAngle;                                           // 回転を、「軸の向き × 角度」の 3 個の数で表したもの
                Rodrigues(RWorld, axisAngle);
                double angle = norm(axisAngle);
                poses[id].pos = Point3d(Vec3d(pos));
                if (angle > 1e-9) { poses[id].axis = axisAngle / angle; poses[id].angle_deg = angle * 180.0 / CV_PI; }
                else              { poses[id].axis = Vec3d(0, 0, 1);    poses[id].angle_deg = 0; }
                poses[id].found = true;
                poses[id].miss = 0;
                seen[id] = true;
            }
        }
        for (int id = 0; id < ARUCO_MAX_ID; id++) {                        // 見えなかったマーカーは、続けて ARUCO_MISS_LIMIT 回見失ったら、消す
            if (!seen[id] && ++poses[id].miss >= ARUCO_MISS_LIMIT) poses[id].found = false;
            r.aruco[id] = poses[id];
        }
        r.image = view;

        lock_guard<mutex> lock(sharedMutex);       // かぎを掛けてから、結果を置く（この関数の終わりで、かぎは外れる）
        shared = r;
    }
}

// ============================================================
// 描画（メインスレッドで動く）
// ============================================================

// CG を描く。光を当てて、立体に見えるようにする
void drawModel(int number)
{
    if (number < 0 || number >= 4 || !models[number]) return;
    glEnable(GL_LIGHTING);
    glEnable(GL_LIGHT0);
    GLfloat light[] = {0.3f, -0.5f, 1.0f, 0.0f};
    glLightfv(GL_LIGHT0, GL_POSITION, light);
    glmDraw(models[number], GLM_SMOOTH | GLM_COLOR);
    glDisable(GL_LIGHTING);
}

// 3D の図を描く。cameraView が true のときは、カメラの四角すいと光線を描かない（カメラの視点で見るとき）
void drawScene(const Result& r, bool cameraView)
{
    drawFloor3D();                                 // マーカーを置いた面（共通の関数）

    const double cameraColor[3] = {1, 0, 1};       // カメラは紫
    if (r.solved && !cameraView) {
        drawCamera3D(cameraTexture[0], K, r.R, r.position, r.image.size(), cameraColor, "camera");
        if (!r.direction.empty()) drawRay3D(r.position, r.direction, cameraColor);   // 対象へ向かう光線
    }

    // ArUco マーカーの位置と向きに、CG を出す
    for (int id = 0; id < ARUCO_MAX_ID; id++) {
        if (!r.aruco[id].found) continue;
        glPushMatrix();
        glTranslated(r.aruco[id].pos.x, r.aruco[id].pos.y, r.aruco[id].pos.z);                       // マーカーの中心へ動かす
        glRotated(r.aruco[id].angle_deg, r.aruco[id].axis[0], r.aruco[id].axis[1], r.aruco[id].axis[2]);   // マーカーの向きに回す
        drawModel(aruco_model_of_id[id]);
        glPopMatrix();
    }

    // 色で追跡している対象 : 光線が、面（z = 0）に当たる所に、人形を出す（f キーで、出す / 出さない）
    if (showTargetFigure && r.solved && !r.direction.empty()) {
        double z = r.position.at<double>(2), dz = r.direction.at<double>(2);
        if (dz < 0 && z > 0) {
            Mat onFloor = r.position + r.direction * (-z / dz);
            glPushMatrix();
            glTranslated(onFloor.at<double>(0), onFloor.at<double>(1), 0);
            drawModel(0);
            glPopMatrix();
        }
    }
}

// 画面の左上に、カメラの画像を置き、左下に、文字を書く
void drawOverlay(const Result& r)
{
    int height = glutGet(GLUT_WINDOW_HEIGHT);
    if (!r.image.empty()) {
        double h = 300, w = h * r.image.cols / r.image.rows;   // 高さ 300 画素（配布環境の 07 と同じ大きさ・同じ場所）
        drawImage2D(cameraTexture[0], 0, height - h, w, h);
    }
    // 文字は、下の行から順に書く
    double y = 14;
    glColor3d(0.6, 0.6, 0.6);
    drawText2D(12, y, "drag / arrows: rotate   z x: zoom   1 2 3 4: views   v: camera view   Enter: fix   f: figure on target   ESC: quit");
    y += 26;
    glColor3d(1, 1, 0);
    string found;
    for (int id = 0; id < ARUCO_MAX_ID; id++) {
        if (r.aruco[id].found) found += format("   id %d (%.1f, %.1f, %.1f)", id, r.aruco[id].pos.x, r.aruco[id].pos.y, r.aruco[id].pos.z);
    }
    drawText2D(12, y, "ArUco:" + (found.empty() ? string(" not found") : found));
    y += 26;
    glColor3d(1, 1, 1);
    string viewName = (viewCamera < 0) ? "free view" : "camera view (AR)";
    drawText2D(12, y, viewName + (r.fixed ? "    camera: fixed (Enter: release)" : "    camera: not fixed (Enter: fix)"));
    y += 26;
    if (viewCamera == 0 && !r.solved) {
        glColor3d(1, 0.4, 0.4);
        drawText2D(12, y, "camera: position not found (show 4 markers)");
    }
}

void display()
{
    Result r;
    {
        lock_guard<mutex> lock(sharedMutex);       // かぎを掛けてから、最新の結果の写しを取る
        r = shared;
    }
    if (!r.image.empty()) uploadTexture(cameraTexture[0], r.image);

    glViewport(0, 0, glutGet(GLUT_WINDOW_WIDTH), glutGet(GLUT_WINDOW_HEIGHT));
    glClearColor(0, 0, 0, 0);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glDisable(GL_LIGHTING);
    glEnable(GL_DEPTH_TEST);

    if (viewCamera < 0) {                          // 自由に動かせる視点
        setFreeView3D(viewAzimuth, viewElevation, viewDistance);
        drawScene(r, false);
    } else {                                       // カメラの視点（AR）。位置と向きが求まっているときだけ、3D の図を重ねる
        if (setCameraView3D(cameraTexture[1], r.image, K, dist, r.R, r.tvec, r.solved)) drawScene(r, true);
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
    if (key == 'v') viewCamera = (viewCamera < 0) ? 0 : -1;   // 視点の切りかえ（自由に動かせる視点 ⇔ カメラの視点）
    if (key == 'f') showTargetFigure = !showTargetFigure;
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
    // 較正の結果（day3_1_calibration）を読み込む
    FileStorage file("../day3_1_calibration/output/camera.yml", FileStorage::READ);
    if (file.isOpened()) {
        file["K"] >> K;
        file["dist"] >> dist;
    }
    if (K.empty()) {
        cout << "較正の結果を読み込めません。先に day3_1_calibration を手順 5 まで実行してください。" << endl;
        return 1;
    }

    // 色の範囲（day3_2_pnp で調整した値）を読み込む。対象の色（手順 6）がなくても、動く（対象の追跡だけを、行わない）
    bool loaded = loadColor(colorOrigin, "../day3_2_pnp/output/origin.yml");
    loaded = loadColor(colorOthers, "../day3_2_pnp/output/others.yml") && loaded;
    if (!loaded) return 1;
    hasTargetColor = loadColor(colorTarget, "../day3_2_pnp/output/target.yml");

    // ESC キーで終了するとき、動いているスレッドが、片付け中のデータを使って異常終了するのを防ぐ
    atexit([]{ cout.flush(); _Exit(0); });

    thread measureThread(measure);                 // 計測を、別のスレッドで始める

    app_gl.setDisplayFunction(display);            // 描画の関数を登録する
    app_gl.init(argc, argv);                       // ウィンドウを作る
    glutSetWindowTitle("day3_4_ar_playground");
    glutKeyboardFunc(keyboard);                    // キーとマウスの関数を登録する（共通の部品のものと、入れ替える）
    glutSpecialFunc(specialKey);
    glutMouseFunc(mouseButton);
    glutMotionFunc(mouseDrag);
    glGenTextures(2, cameraTexture);

    // CG を読み込む。大きさは、1 辺 4 cm ほどにして、底が面（z = 0）に付くように、2 cm 持ち上げる
    loadOBJ(models[0], "../common_data/CG_objects/lego.obj");
    glmScale(models[0], 4.0);
    glmTranslateModel(models[0], 0.0f, 0.0f, 2.0f);
    loadOBJ(models[1], "../common_data/CG_objects/wall.obj");
    glmScale(models[1], 4.01);
    glmTranslateModel(models[1], 0.0f, 0.0f, 2.005f);
    // サンタは、帽子のぶんだけ背が高い（高さ 5 cm ほど。体の大きさは、レゴの人形と同じ）。トナカイとそりは、前後の長さが 8.4 cm
    loadOBJ(models[2], "../common_data/CG_objects/santa.obj");
    glmScale(models[2], 4.97);
    glmTranslateModel(models[2], 0.0f, 0.0f, 2.485f);
    loadOBJ(models[3], "../common_data/CG_objects/reindeer_sleigh.obj");
    glmScale(models[3], 8.4);
    glmTranslateModel(models[3], 0.0f, 0.0f, 2.11f);

    app_gl.run();                                  // 描画のくり返しに入る（ここからは、戻らない）
    return 0;
}
