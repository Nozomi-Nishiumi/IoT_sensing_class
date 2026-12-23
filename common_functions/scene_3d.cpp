// OpenGL の 3D 表示に、計測の結果を描く関数（使い方は、scene_3d.hpp を見る）
#include "scene_3d.hpp"
#include <cmath>

using namespace std;
using namespace cv;

static void vertex(const Mat& p) { glVertex3d(p.at<double>(0), p.at<double>(1), p.at<double>(2)); }

void uploadTexture(GLuint texture, const Mat& image)
{
    Mat rgb;
    cvtColor(image, rgb, COLOR_BGR2RGB);                   // OpenGL に渡すときは、色の順番を、赤・緑・青にする
    glBindTexture(GL_TEXTURE_2D, texture);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_REPLACE);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, rgb.cols, rgb.rows, 0, GL_RGB, GL_UNSIGNED_BYTE, rgb.data);
}

// ---- 視点 ----

void setFreeView3D(double azimuth, double elevation, double distance)
{
    const double center[3] = {7.5, 7.5, 5};                // 注目する点（シートの中心の、5 cm 上）
    int width = glutGet(GLUT_WINDOW_WIDTH), height = glutGet(GLUT_WINDOW_HEIGHT);
    glViewport(0, 0, width, height);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluPerspective(45, (double)width / height, 1, 3000);   // 画角 45 度。1 cm 〜 30 m の範囲を描く
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    double az = azimuth * CV_PI / 180, el = elevation * CV_PI / 180;
    gluLookAt(center[0] + distance * cos(el) * cos(az), center[1] + distance * cos(el) * sin(az), center[2] + distance * sin(el),
              center[0], center[1], center[2], 0, 0, 1);   // 見る位置、注目する点、上の向き（z）
}

bool setCameraView3D(GLuint backgroundTexture, const Mat& image, const Mat& K, const Mat& dist, const Mat& R, const Mat& tvec, bool solved)
{
    if (image.empty()) return false;
    // ウィンドウの中で、映像を描く範囲を決める（縦と横の比を、映像と同じにして、まん中に置く）
    int width = glutGet(GLUT_WINDOW_WIDTH), height = glutGet(GLUT_WINDOW_HEIGHT);
    int w = image.cols, h = image.rows;
    int vw = width, vh = width * h / w;
    if (vh > height) { vh = height; vw = height * w / h; }
    glViewport((width - vw) / 2, (height - vh) / 2, vw, vh);

    // 背景 : ゆがみを取り除いた映像（位置と向きが求まっていないときは、もとの映像）
    Mat background;
    if (solved) undistort(image, background, K, dist);
    else background = image;
    uploadTexture(backgroundTexture, background);
    glMatrixMode(GL_PROJECTION); glLoadIdentity();
    glOrtho(0, 1, 0, 1, -1, 1);
    glMatrixMode(GL_MODELVIEW); glLoadIdentity();
    glDisable(GL_DEPTH_TEST);
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, backgroundTexture);
    glBegin(GL_QUADS);
    glTexCoord2d(0, 1); glVertex2d(0, 0);
    glTexCoord2d(1, 1); glVertex2d(1, 0);
    glTexCoord2d(1, 0); glVertex2d(1, 1);
    glTexCoord2d(0, 0); glVertex2d(0, 1);
    glEnd();
    glDisable(GL_TEXTURE_2D);
    glEnable(GL_DEPTH_TEST);
    if (!solved) return false;

    // 画角 : カメラ行列 K の fx・fy・cx・cy から決める。カメラから 1 cm 先の面で、画像のはしが来る位置を、glFrustum に渡す
    double fx = K.at<double>(0, 0), fy = K.at<double>(1, 1), cx = K.at<double>(0, 2), cy = K.at<double>(1, 2);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glFrustum(-cx / fx, (w - cx) / fx, -(h - cy) / fy, cy / fy, 1, 3000);
    // 視点 : 世界座標をカメラ座標に直す R と t を、そのまま使う。
    //        OpenCV のカメラ座標は「y が下、z が前」、OpenGL は「y が上、z が手前」なので、y と z の符号を逆にする。
    //        OpenGL の行列は、縦に 1 列ずつ並べて渡す
    double m[16] = {
         R.at<double>(0, 0), -R.at<double>(1, 0), -R.at<double>(2, 0), 0,
         R.at<double>(0, 1), -R.at<double>(1, 1), -R.at<double>(2, 1), 0,
         R.at<double>(0, 2), -R.at<double>(1, 2), -R.at<double>(2, 2), 0,
         tvec.at<double>(0), -tvec.at<double>(1), -tvec.at<double>(2), 1 };
    glMatrixMode(GL_MODELVIEW);
    glLoadMatrixd(m);
    return true;
}

// ---- 3D の図 ----

void drawFloor3D()
{
    glLineWidth(1);
    glColor3d(0.25, 0.25, 0.25);                           // 格子（10 cm ごと）
    glBegin(GL_LINES);
    for (int g = -100; g <= 100; g += 10) {
        glVertex3d(g, -100, 0); glVertex3d(g, 100, 0);
        glVertex3d(-100, g, 0); glVertex3d(100, g, 0);
    }
    glEnd();
    glLineWidth(2);
    glColor3d(1, 1, 1);                                    // マーカーの正方形
    glBegin(GL_LINE_LOOP);
    glVertex3d(0, 0, 0); glVertex3d(15, 0, 0); glVertex3d(15, 15, 0); glVertex3d(0, 15, 0);
    glEnd();
    glLineWidth(3);
    glBegin(GL_LINES);                                     // 世界座標の軸（5 cm）
    glColor3d(1, 0, 0);     glVertex3d(0, 0, 0); glVertex3d(5, 0, 0);
    glColor3d(0, 0.8, 0);   glVertex3d(0, 0, 0); glVertex3d(0, 5, 0);
    glColor3d(0.2, 0.5, 1); glVertex3d(0, 0, 0); glVertex3d(0, 0, 5);
    glEnd();
    const double marks[4][2] = { {0, 0}, {0, 15}, {15, 15}, {15, 0} };
    for (int i = 0; i < 4; i++) {                          // マーカー（原点はオレンジ、ほかは黄緑）
        if (i == 0) glColor3d(1.0, 0.43, 0.08); else glColor3d(0.67, 0.9, 0.12);
        double x = marks[i][0], y = marks[i][1];
        glBegin(GL_QUADS);
        glVertex3d(x - 0.8, y - 0.8, 0.02); glVertex3d(x + 0.8, y - 0.8, 0.02); glVertex3d(x + 0.8, y + 0.8, 0.02); glVertex3d(x - 0.8, y + 0.8, 0.02);
        glEnd();
    }
    glLineWidth(1);
}

void drawCamera3D(GLuint texture, const Mat& K, const Mat& R, const Mat& position, Size imageSize, const double color[3], const string& label)
{
    double x = position.at<double>(0), y = position.at<double>(1), z = position.at<double>(2);
    double corners[4][2] = { {0, 0}, {(double)imageSize.width, 0}, {(double)imageSize.width, (double)imageSize.height}, {0, (double)imageSize.height} };
    Mat direction[4], ends[4];                             // 画像の 4 つの角を通る光線の向きと、その 10 cm 先の点（世界座標）
    for (int i = 0; i < 4; i++) {
        direction[i] = R.t() * (K.inv() * Mat(Vec3d(corners[i][0], corners[i][1], 1)));
        ends[i] = position + direction[i] * 10;
    }
    // カメラに写る範囲（面の上の四角）: 4 本の光線が、どれも面（z = 0）に当たるときだけ描く
    bool allHit = (z > 0);
    for (int i = 0; i < 4; i++) allHit = allHit && (direction[i].at<double>(2) < 0);
    if (allHit) {
        glLineWidth(1);
        glColor3d(color[0] * 0.5, color[1] * 0.5, color[2] * 0.5);
        glBegin(GL_LINE_LOOP);
        for (int i = 0; i < 4; i++) vertex(position + direction[i] * (-z / direction[i].at<double>(2)));
        glEnd();
    }
    glColor3d(0.6, 0.6, 0.6);                              // カメラから、面へ下ろした線
    glBegin(GL_LINES);
    glVertex3d(x, y, z); glVertex3d(x, y, 0);
    glEnd();
    glEnable(GL_TEXTURE_2D);                               // 底の面に、カメラの画像を貼る
    glBindTexture(GL_TEXTURE_2D, texture);
    const double textureCorner[4][2] = { {0, 0}, {1, 0}, {1, 1}, {0, 1} };
    glBegin(GL_QUADS);
    for (int i = 0; i < 4; i++) { glTexCoord2d(textureCorner[i][0], textureCorner[i][1]); vertex(ends[i]); }
    glEnd();
    glDisable(GL_TEXTURE_2D);
    glColor3dv(color);                                     // 四角すいの辺
    glLineWidth(2);
    glBegin(GL_LINES);
    for (int i = 0; i < 4; i++) {
        vertex(position); vertex(ends[i]);
        vertex(ends[i]); vertex(ends[(i + 1) % 4]);
    }
    glEnd();
    glLineWidth(1);
    glPointSize(10);
    glBegin(GL_POINTS);
    vertex(position);
    glEnd();
    drawText3D(x, y, z + 2, label + format(" (%.1f, %.1f, %.1f)", x, y, z));
}

void drawRay3D(const Mat& position, const Mat& direction, const double color[3])
{
    double z = position.at<double>(2), dz = direction.at<double>(2);
    bool hits = (dz < 0 && z > 0);                         // 面より上から、下を向いているか（面に当たるか）
    double length = hits ? -z / dz : 100 / norm(direction);
    Mat end = position + length * direction;
    glColor3dv(color);
    glLineWidth(1.5);
    glBegin(GL_LINES);
    vertex(position); vertex(end);
    glEnd();
    glLineWidth(1);
    if (hits) {
        glPointSize(6);
        glBegin(GL_POINTS);
        vertex(end);
        glEnd();
    }
}

void drawText3D(double x, double y, double z, const string& text)
{
    glRasterPos3d(x, y, z);
    for (char ch : text) glutBitmapCharacter(GLUT_BITMAP_HELVETICA_18, ch);
}

// ---- 画面の上の位置に描く ----

// 画面の左下を (0, 0)、右上を（ウィンドウの幅, 高さ）にして、3D の図より手前に描けるようにする。終わったら、endScreen() で、もとに戻す
static void beginScreen()
{
    int width = glutGet(GLUT_WINDOW_WIDTH), height = glutGet(GLUT_WINDOW_HEIGHT);
    glViewport(0, 0, width, height);
    glMatrixMode(GL_PROJECTION); glPushMatrix(); glLoadIdentity();
    glOrtho(0, width, 0, height, -1, 1);
    glMatrixMode(GL_MODELVIEW); glPushMatrix(); glLoadIdentity();
    glDisable(GL_DEPTH_TEST);
}

static void endScreen()
{
    glEnable(GL_DEPTH_TEST);
    glMatrixMode(GL_PROJECTION); glPopMatrix();
    glMatrixMode(GL_MODELVIEW); glPopMatrix();
}

void drawImage2D(GLuint texture, double x, double y, double w, double h)
{
    beginScreen();
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, texture);
    glBegin(GL_QUADS);
    glTexCoord2d(0, 1); glVertex2d(x, y);
    glTexCoord2d(1, 1); glVertex2d(x + w, y);
    glTexCoord2d(1, 0); glVertex2d(x + w, y + h);
    glTexCoord2d(0, 0); glVertex2d(x, y + h);
    glEnd();
    glDisable(GL_TEXTURE_2D);
    endScreen();
}

void drawText2D(double x, double y, const string& text)
{
    beginScreen();
    glRasterPos2d(x, y);
    for (char ch : text) glutBitmapCharacter(GLUT_BITMAP_HELVETICA_18, ch);
    endScreen();
}
