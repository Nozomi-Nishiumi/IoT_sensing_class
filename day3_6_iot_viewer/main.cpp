// ============================================================
// day3_6_iot_viewer — Wi-Fi で集めた光線から、対象の 3 次元の位置を求める（3 日目 #5 の発展）
//
// day3_6_iot_cam と対になるプログラムである。空白はなく、そのまま動く。
//   day3_6_iot_cam（各 PC で動かす）       : 1 台のカメラで、カメラの位置と、対象へ向かう光線を求めて、Wi-Fi に送る。
//   このプログラム（どの PC でもよい）      : 送られてきた光線を集めて、対象の 3 次元の位置を求め、3D 表示に描く。
// このプログラムは、カメラを使わない。同じ Wi-Fi につないだ PC なら、何台で動かしてもよく、
// day3_6_iot_cam を動かしている PC で、一緒に動かしてもよい（全員の画面に、同じ結果が出る）。
//
// 使い方
//   1. 全員の PC を、同じ Wi-Fi につなぐ。
//   2. 実行すると、3D 表示のウィンドウが開く。day3_6_iot_cam を動かしている PC があると、左上に、カメラの名前が並ぶ。
//   3. カメラの位置が求まると、3D 表示に、そのカメラ（四角すい）が出る。対象が見つかると、光線が出る。
//   4. 2 台以上のカメラから光線が届くと、対象の位置（黄色の球）が求まる。通った所に、線（軌跡）が残る。
//
// 対象の位置の求め方
//   day3_3_two_cameras では、2 本の光線が最も近づく所を、対象の位置にした。ここでは、光線が何本でも使える形にする。
//   「どの光線からも、できるだけ近い点」を、最小二乗法で求める（光線までの距離を、それぞれ 2 乗して足したものが、最も小さくなる点）。
//   光線が 2 本のときは、day3_3_two_cameras と同じ答え（すれ違いのまん中）になる。
//   カメラが増えると、1 台ぶんの誤差がならされて、位置が安定する。1 台が対象を見失っても、残りが 2 台以上あれば、求め続けられる。
//   式は、nearestPointToRays() に書いてある。
//
// 操作（3D 表示のウィンドウを選んで行う。day3_5_3d_playground と共通）
//   マウスの左ボタンを押したまま動かす : 視点を回す        矢印キー : 視点を回す
//   z / x   : 近づく / 離れる（マウスのホイールでもよい）
//   1       : 手前の斜め上から見る（はじめの視点）    2 : 真上から    3 : 正面から    4 : 横から
//   t       : 軌跡を描く / 描かない             c : 軌跡を消し、動いた長さを 0 に戻す
//   ESC     : 終了
//
// 3D 表示に描かれるもの（単位は cm。座標は、day3_2_pnp と同じ）
//   灰色の格子・白い四角・軸 : マーカーを置いた面（z = 0）。
//   四角すい       : カメラ（カメラごとに、色がちがう）。頂点がカメラの位置。
//   細い線         : カメラから対象へ向かう光線。
//   黄色の球       : 求めた対象の位置。球から面へ下ろした線の長さが、高さ z である。
//   赤い線         : 対象の位置から、それぞれの光線までの隔たり。短いほど、結果を信用できる。
//   黄色の線       : 対象の軌跡（最近の 300 点）。
//
// 時刻について
//   光線は、PC ごとに、別々の瞬間に写した画像から求めたものである。このプログラムは、届いてから 0.3 秒以内の光線だけを使う。
//   対象を速く動かすと、光線どうしの時刻のずれのぶんだけ、位置がずれる（赤い線が長くなる）。
//
// 通信のしくみと、届かないときの対処は、common_functions/iot_net.hpp のはじめに書いてある。
//
// もとにしたもの: day3_5_3d_playground（OpenGL の表示）
// ============================================================
#define GL_SILENCE_DEPRECATION
// scene_3d.hpp を、はじめに読み込む（Windows では、OpenGL のヘッダを、OpenCV より先に読み込む必要がある）
#include "scene_3d.hpp"
#include "iot_net.hpp"
#include <chrono>
#include <cmath>
#include <deque>
#include <map>
#include <mutex>
#include <thread>
using namespace std;
using namespace cv;

namespace {

const double RAY_LIFE = 0.3;             // 届いてから、この時間 [秒] 以内の光線だけを使う
const double CAMERA_LIFE = 1.0;          // この時間 [秒]、何も届かないカメラは、「lost」と表示する
const double FORGET = 10.0;              // この時間 [秒]、何も届かないカメラは、一覧から消す

// ---- 届いたもの（receiveLoop() が書き、display() が読む） ----
struct Camera {
    CamMessage message;                  // そのカメラから、最後に届いたもの
    double heard = 0;                    // それが届いた時刻 [秒]（プログラムを始めてからの時間）
    string from;                         // 送ってきた PC の IP アドレス
    int color = 0;                       // 描く色の番号
};
map<string, Camera> cameras;             // カメラの名前ごとの、最新の結果
int received = 0;                        // これまでに届いた数
mutex camerasMutex;                      // cameras と received を使うときに掛ける、かぎ
auto startTime = chrono::steady_clock::now();
double now() { return chrono::duration<double>(chrono::steady_clock::now() - startTime).count(); }

const double COLORS[6][3] = { {1, 0, 1}, {0, 1, 1}, {1, 0.55, 0}, {0.4, 1, 0.3}, {0.5, 0.6, 1}, {1, 0.4, 0.6} };   // カメラの色（紫・水色・オレンジ・黄緑・青・ピンク）

// ---- 視点（display() と、キー・マウスの関数が使う） ----
double viewAzimuth = -100, viewElevation = 35, viewDistance = 105;   // 見る向き [度] と、注目する点からの距離 [cm]
int mouseX = 0, mouseY = 0;                                         // マウスを押している間の、直前の位置
GLuint cameraTexture[6];                                            // カメラの四角すいの、底の面に貼る色（カメラの画像は、届かないので）

// ---- 軌跡・速さ・動いた長さ ----
bool showTrail = true;
deque<Point3d> trail;                                               // 対象の軌跡（最近の 300 点）
deque<double> trailTime;
int lastReceived = -1;
double speed = 0;                                                   // 対象の速さ [cm/s]
double pathLength = 0;                                              // 対象が動いた長さ [cm]
Point3d pathFrom;
bool hasPathFrom = false;

// ============================================================
// 受信（別のスレッドで動く）。届いたものを、カメラの名前ごとに、最新のものに置きかえる
// ============================================================
void receiveLoop()
{
    IotLink link;
    if (!link.open()) {
        cout << "通信を始められません: " << link.lastError << endl;
        exit(1);
    }
    while (1) {
        CamMessage message;
        string from;
        while (link.receive(message, &from)) {
            lock_guard<mutex> lock(camerasMutex);
            bool isNew = (cameras.count(message.name) == 0);
            Camera& camera = cameras[message.name];
            if (isNew) {
                camera.color = ((int)cameras.size() - 1) % 6;           // 届いた順に、色を割り当てる
                cout << "カメラが参加しました: " << message.name << "（" << from << "）" << endl;
            }
            camera.message = message;
            camera.heard = now();
            camera.from = from;
            received++;
        }
        this_thread::sleep_for(chrono::milliseconds(2));
    }
}

// ============================================================
// 対象の位置を求める
// ============================================================
// どの光線からも、できるだけ近い点を求める。
//   positions[i]  : i 本目の光線が通る点（カメラの位置。3 行 1 列）
//   directions[i] : i 本目の光線の向き（3 行 1 列。長さは自由）
//   point         : 求まった点
//   feet[i]       : i 本目の光線の上で、point に最も近い点（point から光線へ下ろした垂線の足）
// 光線が 2 本より少ないときと、光線がどれもほぼ平行なとき（点が決まらない）は、false を返す。
//
// 考え方
//   向き d（長さ 1）の光線と、点 p との隔たりは、(I − d dᵀ)(p − C) である（p − C から、光線に沿った成分を取り除いたもの）。
//   これを、すべての光線について 2 乗して足したものが、最も小さくなる p を求める。
//   p で微分して 0 と置くと、次の連立 1 次方程式になる（M は、I − d dᵀ）。
//       (M₀ + M₁ + …) p ＝ M₀ C₀ + M₁ C₁ + …
//   左辺の行列は 3 行 3 列なので、光線が何本でも、解く式の大きさは変わらない。
bool nearestPointToRays(const vector<Mat>& positions, const vector<Mat>& directions, Point3d& point, vector<Point3d>& feet)
{
    if (positions.size() < 2) return false;
    Mat A = Mat::zeros(3, 3, CV_64F), b = Mat::zeros(3, 1, CV_64F);
    vector<Mat> units;                                     // 長さを 1 にした向き
    for (int i = 0; i < (int)positions.size(); i++) {
        Mat d = directions[i] / norm(directions[i]);
        Mat M = Mat::eye(3, 3, CV_64F) - d * d.t();
        A += M;
        b += M * positions[i];
        units.push_back(d);
    }
    Mat w;                                                 // A の特異値（大きい順）。いちばん小さいものが 0 に近いと、点が決まらない
    SVD::compute(A, w, SVD::NO_UV);
    if (w.at<double>(2) < 1e-4 * w.at<double>(0)) return false;
    Mat p;
    solve(A, b, p, DECOMP_SVD);
    point = Point3d(Vec3d(p));
    feet.clear();
    for (int i = 0; i < (int)positions.size(); i++) {
        Mat foot = positions[i] + units[i] * units[i].dot(p - positions[i]);
        feet.push_back(Point3d(Vec3d(foot)));
    }
    return true;
}

// ---- 1 回の描画で使う、まとめた結果 ----
struct Scene {
    vector<Camera> list;                 // カメラ（名前の順）
    int count = 0;                       // これまでに届いた数
    bool hasPoint = false;               // 対象の位置が、求まっているか
    Point3d point;                       // 対象の位置
    vector<Point3d> feet;                // それぞれの光線の上で、対象の位置に最も近い点
    int rays = 0;                        // 使った光線の数
    double gap = 0;                      // 対象の位置から光線までの隔たりの、最大 [cm]
};

Mat toMat(const double* values, int rows, int cols) { return Mat(rows, cols, CV_64F, (void*)values).clone(); }
bool alive(const Camera& c, double t)  { return t - c.heard < CAMERA_LIFE; }
bool hasRay(const Camera& c, double t) { return t - c.heard < RAY_LIFE && c.message.solved && c.message.hasRay; }

Scene makeScene()
{
    Scene s;
    double t = now();
    {
        lock_guard<mutex> lock(camerasMutex);              // かぎを掛けてから、写しを取る
        for (auto it = cameras.begin(); it != cameras.end();) {
            if (t - it->second.heard > FORGET) it = cameras.erase(it);   // 長い間届かないカメラは、消す
            else { s.list.push_back(it->second); ++it; }
        }
        s.count = received;
    }
    vector<Mat> positions, directions;
    for (const Camera& c : s.list) {
        if (!hasRay(c, t)) continue;
        positions.push_back(toMat(c.message.position, 3, 1));
        directions.push_back(toMat(c.message.direction, 3, 1));
    }
    s.rays = (int)positions.size();
    s.hasPoint = nearestPointToRays(positions, directions, s.point, s.feet);
    if (s.hasPoint) {
        for (Point3d f : s.feet) s.gap = max(s.gap, norm(s.point - f));
    }
    return s;
}

// ============================================================
// 描画（メインスレッドで動く）
// ============================================================
void vertex(Point3d p) { glVertex3d(p.x, p.y, p.z); }

void drawScene(const Scene& s)
{
    drawFloor3D();                                         // マーカーを置いた面（共通の関数）
    double t = now();
    for (const Camera& c : s.list) {
        const CamMessage& m = c.message;
        if (!alive(c, t) || !m.solved) continue;
        const double k[9] = { m.fx, 0, m.cx,  0, m.fy, m.cy,  0, 0, 1 };   // カメラ行列 K
        Mat K = toMat(k, 3, 3), R = toMat(m.R, 3, 3), position = toMat(m.position, 3, 1);
        drawCamera3D(cameraTexture[c.color], K, R, position, Size(m.width, m.height), COLORS[c.color], m.name);
        if (hasRay(c, t)) drawRay3D(position, toMat(m.direction, 3, 1), COLORS[c.color]);   // 対象へ向かう光線
    }

    if (showTrail && trail.size() > 1) {                   // 軌跡
        glColor3d(1, 0.85, 0);
        glLineWidth(2);
        glBegin(GL_LINE_STRIP);
        for (Point3d p : trail) vertex(p);
        glEnd();
    }

    if (s.hasPoint) {
        glLineWidth(1);
        glColor3d(0.6, 0.6, 0.6);                          // 対象から、面へ下ろした線（長さが、高さ z）
        glBegin(GL_LINES);
        vertex(s.point); glVertex3d(s.point.x, s.point.y, 0);
        glEnd();
        glLineWidth(4);
        glColor3d(1, 0, 0);                                // 対象の位置から、それぞれの光線までの隔たり
        glBegin(GL_LINES);
        for (Point3d f : s.feet) { vertex(s.point); vertex(f); }
        glEnd();
        glPushMatrix();
        glTranslated(s.point.x, s.point.y, s.point.z);
        glEnable(GL_LIGHTING);                             // 光を当てて、立体に見える球にする（半径 1.2 cm）
        glEnable(GL_LIGHT0);
        glEnable(GL_COLOR_MATERIAL);
        GLfloat light[] = {0.3f, -0.5f, 1.0f, 0.0f};
        glLightfv(GL_LIGHT0, GL_POSITION, light);
        glColor3d(1, 0.9, 0);
        glutSolidSphere(1.2, 24, 16);
        glDisable(GL_LIGHTING);
        glPopMatrix();
        glColor3d(1, 1, 0);
        drawText3D(s.point.x, s.point.y, s.point.z + 3, format("(%.1f, %.1f, %.1f)", s.point.x, s.point.y, s.point.z));
    }
}

// 画面の左上に、カメラの一覧を書き、左下に、結果と、キーの案内を書く
void drawOverlay(const Scene& s)
{
    int height = glutGet(GLUT_WINDOW_HEIGHT);
    double t = now();
    double y = height - 26;
    glColor3d(1, 1, 1);
    drawText2D(12, y, s.list.empty() ? "waiting for cameras (run day3_6_iot_cam on the same Wi-Fi)" : format("cameras: %d", (int)s.list.size()));
    for (const Camera& c : s.list) {
        const CamMessage& m = c.message;
        y -= 24;
        string state = !alive(c, t) ? "lost" : !m.solved ? "show 4 markers" : hasRay(c, t) ? "ray" : "no target";
        string where = m.solved ? format("  (%.1f, %.1f, %.1f)", m.position[0], m.position[1], m.position[2]) : "";
        if (alive(c, t)) glColor3dv(COLORS[c.color]); else glColor3d(0.5, 0.5, 0.5);
        drawText2D(12, y, m.name + "  [" + c.from + "]" + where + "  " + state);
    }
    // 下の文字は、下の行から順に書く
    y = 14;
    glColor3d(0.6, 0.6, 0.6);
    drawText2D(12, y, "drag / arrows: rotate   z x: zoom   1 2 3 4: views   t: trail   c: clear   ESC: quit");
    y += 26;
    glColor3d(1, 0.85, 0);
    drawText2D(12, y, format("speed=%.1f cm/s    path=%.1f cm", speed, pathLength));
    y += 26;
    if (s.hasPoint) {
        glColor3d(1, 1, 0);
        drawText2D(12, y, format("target: x=%.1f  y=%.1f  z=%.1f cm    rays=%d    gap=%.2f cm", s.point.x, s.point.y, s.point.z, s.rays, s.gap));
    } else {
        glColor3d(1, 0.6, 0.4);
        drawText2D(12, y, format("target: not found (rays=%d, need 2 or more)", s.rays));
    }
}

// 新しいものが届いていたら、軌跡に足し、速さと、動いた長さを求め直す（day3_5_3d_playground と同じ）
void updateTrail(const Scene& s)
{
    if (s.count == lastReceived) return;                   // 前に描いたときから、何も届いていない
    lastReceived = s.count;
    if (!s.hasPoint) { speed = 0; return; }
    double t = now();
    trail.push_back(s.point);
    trailTime.push_back(t);
    if (trail.size() > 300) { trail.pop_front(); trailTime.pop_front(); }

    // 速さ : いまの位置と、0.5 秒以上前の位置（そのうち、いちばん新しいもの）との間の長さを、その間の時間で割る
    speed = 0;
    for (int i = (int)trail.size() - 1; i >= 0; i--) {
        double dt = t - trailTime[i];
        if (dt >= 0.5) {
            if (dt < 1.5) speed = norm(s.point - trail[i]) / dt;
            break;
        }
    }
    // 動いた長さ : 前に数えた位置から 0.5 cm 以上離れたら、その長さを足して、数えた位置を進める
    if (!hasPathFrom) { pathFrom = s.point; hasPathFrom = true; }
    double step = norm(s.point - pathFrom);
    if (step >= 0.5) { pathLength += step; pathFrom = s.point; }
}

void display()
{
    Scene s = makeScene();
    updateTrail(s);

    glViewport(0, 0, glutGet(GLUT_WINDOW_WIDTH), glutGet(GLUT_WINDOW_HEIGHT));
    glClearColor(0, 0, 0, 0);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glDisable(GL_LIGHTING);
    glEnable(GL_DEPTH_TEST);

    setFreeView3D(viewAzimuth, viewElevation, viewDistance);
    drawScene(s);
    drawOverlay(s);
}

// ---- キーとマウス ----
void setView(double azimuth, double elevation, double distance)
{
    viewAzimuth = azimuth; viewElevation = elevation; viewDistance = distance;
}

void keyboard(unsigned char key, int, int)
{
    if (key == 27) exit(0);                        // ESC
    if (key == 'z') viewDistance = max(20.0, viewDistance * 0.9);
    if (key == 'x') viewDistance = min(600.0, viewDistance / 0.9);
    if (key == '1') setView(-100, 35, 105);        // 手前の斜め上から
    if (key == '2') setView(-90, 89, 130);         // 真上から（右が x、上が y）
    if (key == '3') setView(-90, 0, 110);          // 正面から（右が x、上が z）
    if (key == '4') setView(0, 0, 110);            // 横から（右が y、上が z）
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
    // ESC キーで終了するとき、動いているスレッドが、片付け中のデータを使って異常終了するのを防ぐ
    atexit([]{ cout.flush(); _Exit(0); });

    thread receiveThread(receiveLoop);             // 受信を、別のスレッドで始める

    app_gl.setDisplayFunction(display);            // 描画の関数を登録する
    app_gl.init(argc, argv);                       // ウィンドウを作る
    glutSetWindowTitle("day3_6_iot_viewer");
    glutKeyboardFunc(keyboard);                    // キーとマウスの関数を登録する（共通の部品のものと、入れ替える）
    glutSpecialFunc(specialKey);
    glutMouseFunc(mouseButton);
    glutMotionFunc(mouseDrag);
    glGenTextures(6, cameraTexture);
    for (int i = 0; i < 6; i++) {                  // カメラごとの色を、暗くしたもの（四角すいの、底の面に貼る）
        Mat plain(8, 8, CV_8UC3, Scalar(COLORS[i][2] * 90, COLORS[i][1] * 90, COLORS[i][0] * 90));
        uploadTexture(cameraTexture[i], plain);
    }

    app_gl.run();                                  // 描画のくり返しに入る（ここからは、戻らない）
    return 0;
}
