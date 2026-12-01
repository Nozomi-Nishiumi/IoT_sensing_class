// ============================================================
// day1_setup_check — 開発環境の動作確認（1 日目）
//
// 次の 3 つがそろって動くことを、1 つの画面で確かめる。
//   1. OpenGL  : 3D モデル（レゴの人形）が回転して表示される
//   2. OpenCV  : 画像処理ライブラリが使える（文字入りの画像を作って貼る）
//   3. カメラ  : ウェブカメラの映像が、人形の胸のパネルに映る
//
// カメラが使えないときは、胸のパネルに「camera: NOT FOUND」と表示される。
// 確認できたら ESC キーかウィンドウの閉じるボタンで終了する。
//
// もとにしたもの: DX_test_program_vscode_distribution（TA 用の環境テスト）。
// 画像ファイルの代わりに、文字入りの画像をプログラムの中で作るようにした。
// ============================================================
#define GL_SILENCE_DEPRECATION

#include "OpenGL_world.hpp"      // Windows では <windows.h> を OpenCV より先に読み込む必要があるため、先頭に置く
#include "CV_GL_combination.hpp"
#include "opencv_all.hpp"
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <iostream>
#include <string>

namespace {

MyGLApp& app = MyGLApp::getInstance();
GLMmodel* model = nullptr;
GLuint panelTexture[1];

cv::VideoCapture cap;
bool cameraOK = false;
int lastTryMs = -100000;      // カメラを最後に開こうとした時刻 [ms]

// 胸のパネルに貼る画像（640 x 427、縦横比 3:2）を作る
cv::Mat makePanel(const cv::Mat& frame) {
    cv::Mat panel(427, 640, CV_8UC3, cv::Scalar(255, 255, 255));
    if (!frame.empty()) {
        cv::resize(frame, panel, panel.size());
    }
    // 上部に帯と文字を描く（OpenCV の描画機能の確認を兼ねる）
    cv::rectangle(panel, cv::Rect(0, 0, panel.cols, 70), cv::Scalar(255, 255, 255), cv::FILLED);
    cv::putText(panel, "SETUP COMPLETE", cv::Point(70, 52), cv::FONT_HERSHEY_DUPLEX, 1.6,
                cv::Scalar(90, 90, 235), 3, cv::LINE_AA);
    const std::string cam = cameraOK ? "camera: OK" : "camera: NOT FOUND";
    cv::putText(panel, cam, cv::Point(20, panel.rows - 20), cv::FONT_HERSHEY_SIMPLEX, 1.0,
                cameraOK ? cv::Scalar(40, 160, 40) : cv::Scalar(40, 40, 220), 2, cv::LINE_AA);
    return panel;
}

// カメラを開く。macOS では初回に使用許可の確認が出るため、失敗したら 2 秒おきに開き直す
void tryOpenCamera(int nowMs) {
    if (cameraOK || nowMs - lastTryMs < 2000) return;
    lastTryMs = nowMs;
    cap.open(0);
    if (cap.isOpened()) {
        cap.set(cv::CAP_PROP_FRAME_WIDTH, 1280);
        cap.set(cv::CAP_PROP_FRAME_HEIGHT, 720);
        cameraOK = true;
        std::cout << "[OK] camera 0: " << (int)cap.get(cv::CAP_PROP_FRAME_WIDTH) << " x "
                  << (int)cap.get(cv::CAP_PROP_FRAME_HEIGHT) << std::endl;
    } else {
        std::cout << "[--] camera 0 を開けません。カメラの接続と使用許可を確認してください（2 秒後にもう一度試します）" << std::endl;
    }
}

void display() {
    const int now = glutGet(GLUT_ELAPSED_TIME);
    const int W = glutGet(GLUT_WINDOW_WIDTH);
    const int H = glutGet(GLUT_WINDOW_HEIGHT);

    // カメラの映像を取り込み、胸のパネルの画像を更新する
    tryOpenCamera(now);
    cv::Mat frame;
    if (cameraOK && !cap.read(frame)) {
        cameraOK = false;
        cap.release();
    }
    LoadCameraTextures(makePanel(frame), panelTexture[0]);

    // 視点：人形の周りをゆっくり回る
    glClearColor(0.0, 0.0, 0.0, 0.0);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glViewport(0, 0, W, H);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluPerspective(60.0, (double)W / (H > 0 ? H : 1), 0.01, 1000.0);
    const float t = now / 5000.0f;
    gluLookAt(40 * std::cos(t), 40 * std::sin(t), 10, 0, 0, 0, 0, 0, 1);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    // 胸のパネル
    glDisable(GL_LIGHTING);
    glPushMatrix();
    glTranslated(4.5, 3, 0);
    glRotated(180, 0, 0, 1);
    glRotated(90, 1, 0, 0);
    DRAW_SQU(panelTexture[0], 9, 6);
    glPopMatrix();

    // 人形
    GLfloat amb[] = {0.5f, 0.5f, 0.5f, 1.0f};
    GLfloat dif[] = {1.0f, 1.0f, 1.0f, 1.0f};
    GLfloat spec[] = {0.1f, 0.1f, 0.1f, 0.1f};
    glLightfv(GL_LIGHT0, GL_AMBIENT, amb);
    glLightfv(GL_LIGHT0, GL_DIFFUSE, dif);
    glLightfv(GL_LIGHT0, GL_SPECULAR, spec);
    glEnable(GL_LIGHTING);
    glEnable(GL_LIGHT0);
    glPushMatrix();
    glRotated(-90, 0, 0, 1);   // 人形の正面を手前に向ける
    glmDraw(model, GLM_SMOOTH | GLM_COLOR);
    glPopMatrix();
}

}  // namespace

int main(int argc, char* argv[]) {
    std::cout << "=== 開発環境の動作確認 ===" << std::endl;
    std::cout << "実行フォルダ: " << std::filesystem::current_path() << std::endl;
    std::cout << "[OK] OpenCV " << CV_VERSION << std::endl;

    model = glmReadOBJ((char*)"../common_data/CG_objects/lego.obj");
    if (!model) {
        std::cerr << "[NG] 3D モデル（common_data/CG_objects/lego.obj）を読み込めません。"
                     "day1_setup_check フォルダの main.cpp を開いた状態で実行してください" << std::endl;
        return 1;
    }
    glmFacetNormals(model);
    glmVertexNormals(model, 90.0);
    glmUnitize(model);
    glmScale(model, 39.0);
    std::cout << "[OK] 3D モデル" << std::endl;

    app.setDisplayFunction(display);
    app.init(argc, argv);
    glGenTextures(1, panelTexture);
    std::cout << "[OK] OpenGL のウィンドウ（ESC キーで終了）" << std::endl;
    app.run();
    return 0;
}
