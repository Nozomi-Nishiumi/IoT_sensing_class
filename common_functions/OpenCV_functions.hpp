#pragma once
#include <iostream>
#include "basic_processing.hpp"
#include "opencv_all.hpp"
#include <string>

using namespace std;
using namespace cv;

// バーで範囲を決める画像の、色の表し方。バーの帯の色と、行の名前（H・S・V か、B・G・R）が、これに合わせて変わる
enum class BarColor { HSV, BGR };

class ColorPanel;   // カメラごとに、色のバーを 1 つのウィンドウにまとめたもの（colorBar(name, camera) が使う）

class Trackbar {
    friend class ColorPanel;
public:
    // 識別子（必ず setIdentifiers() で設定）
    std::string camID   = "cam0";
    std::string roleName= "ori";
    std::string name    = "cam0_ori"; // = camID + "_" + roleName（ウィンドウ名/ファイル名）

    // レンジ値
    int ch0_min = 0,   ch0_max = 180;
    int ch1_min = 0,   ch1_max = 255;
    int ch2_min = 0,   ch2_max = 255;
    int N = 1;

    // 上限値（HSVなら 180,255,255 など）
    void setMaxValues(int ch0_max_val_, int ch1_max_val_, int ch2_max_val_);
    // バーで範囲を決める画像の、色の表し方（HSV か BGR）。指定しなければ HSV。createTrackbar() の前に呼ぶ
    void setColorSpace(BarColor space_);
    // 選んでいる範囲の色の、平均（B, G, R の順）。範囲の中の色を、すべて BGR に直してから平均する
    cv::Scalar meanColor() const;
    // 色のウィンドウの輪郭の色（B, G, R の順）。meanColor() の色を、色合いを変えずに、いちばん明るくしたもの
    // （B・G・R のうち最大のものが 255 になるように、同じ倍率を掛ける）。カメラの画像に付ける丸などを、輪郭と同じ色にするときに使う
    cv::Scalar lineColor() const;
    // パネルを表示する倍率（1 でもとの大きさ。0.7 なら、縦・横とも 0.7 倍に縮めて表示する）。createTrackbar() の前に呼ぶ
    void setPanelZoom(double zoom_);

    // N の上限値（デフォルト100）。0 にすると、N のバーを出さない
    void setNMaxValue(int n_max_val_);

    // camID / roleName を与え、name を確定
    void setIdentifiers(const std::string& camID_, const std::string& role_);

    // 任意名を直接セット（単体利用向け）
        void setName(const std::string& name_);  // 例："colortrack"
    // 設定ロード（GUIなしで使う場面用にも分離維持）
    void loadparameters();

    // トラックバー生成（値変更時に自動保存）
    // 1) Cam_data用：内部の name を使う
       void createTrackbar(int ch0_max_val_, int ch1_max_val_, int ch2_max_val_);
       // 2) 単体用：渡された名前をそのまま name として使う
       void createTrackbar(const std::string& name_,
                           int ch0_max_val_, int ch1_max_val_, int ch2_max_val_);

private:
    // 内部実装
    std::string filename() const;   // "camID_role.yml"
    void saveToFile() const;        // 変更時に即保存（外部からは呼ばない）
    void setupTrackbars();          // 引数なし。name をそのまま使う

    // 調整用のパネル（1 本のバーに min と max の 2 つのつまみを置く。自前で描画し、マウスで操作する）
    bool handleMouse(int event, int x, int y, int flags); // 値が変わったら true
    cv::Mat renderPanel() const;                          // パネルの画像を作る
    cv::Mat shownPanel() const;                           // パネルの画像を、表示する倍率に合わせたもの
    BarColor space = BarColor::HSV;                       // 色の表し方
    double panelZoom = 1.0;                               // パネルを表示する倍率
    int  dragRow = -1;     // ドラッグ中の行（0〜2: ch0〜ch2、3: N）。-1 はドラッグしていない
    bool dragMax = false;  // ドラッグ中のつまみが max 側なら true

    int ch0_max_val = 180, ch1_max_val = 255, ch2_max_val = 255;
    int N_max_val = 100;
};


class Cam_data {
public:
    // 1) 従来のコンストラクタ（IDを渡したら即初期化＆ロード）
       explicit Cam_data(const std::string& cam_id);

       // 2) 追加：デフォルトコンストラクタ（ID未設定・ロードもしない）
       Cam_data();

       // 3) 追加：後からIDを与えて従来と同じ初期化を実行
       void setID(const std::string& cam_id);

       // データ
       cv::Mat im_ori, im_undistorted, im_ref, im_ref_undistorted, im_track;
       cv::Mat rvec = cv::Mat(cv::Matx31d(0, 0, 0));   // OpenCV 5.1 でカンマ初期化子（Mat_ << ...）が廃止されたため Matx で作る
       cv::Mat tvec = cv::Mat(cv::Matx31d(0, 0, 0));
       cv::Mat cam_mat, new_cam_mat;
        cv::Mat dist_coefs;
        cv::Mat transmat;
       cv::Size capsize;
    cv::Point3f cam_position;
    cv::Point3d cam_position_opt;
       std::vector<cv::Point2d> refpoint2d,refpoint2d_u;
       std::vector<cv::Point3d> refpoint3d;
    std::vector<cv::Point2d> refpoint2d_opt,refpoint2d_opt_u;
    std::vector<cv::Point3d> refpoint3d_opt, refpoint3d_estimated;
    std::vector<cv::Point2d> tgtpoint2d, tgtpoint2d_u;
    std::vector<cv::Point3d> tgtpoint3d;
    std::vector<cv::Point3d> intersections,intersections2;
    std::vector<cv::Point3d> ref_on_interface, tgt_on_interface;

    std::array<double,4> interface;
    std::vector<cv::Point3d> refractedRayDirs,refractedRayDirs_tgt;
    std::vector<cv::Point3d> reversed_refractedRayDirs;
    std::vector<cv::Point3f> transport_3d{cv::Point3f(0,0,0)};
    std::vector<cv::Point3f> trackdata_3d{cv::Point3f(0,0,0)};

       // 役割ごとに用意
       Trackbar ori, oth, tgt;

       std::string camID;

   private:
       // 共通初期化（識別子設定＋ロード）を一箇所に集約
       void initFromCamID(const std::string& cam_id);
};





void colorRange(Mat src, Mat &dst, int a, int b, int c, int d, int e, int f, bool and_or=1);

// 色の範囲を決めるバー（H・S・V の 3 本）を用意して返す。バーは、"color" という名前の 1 つのウィンドウに、呼ばれた順に、縦に並ぶ（それぞれの上に name が出る）。
// はじめて呼ばれたときに作り、2 回目からは同じものを返す。くり返しの中で、毎回呼んでよい。
// パネルは、小さめ（0.7 倍）に表示する。バーの値は output/name.yml に保存され、次に起動したときも使われる。
// space は、範囲を決める画像の色の表し方。書かなければ HSV（上限は 180・255・255）。BGR の画像に使うときは、BarColor::BGR と書く（上限は 3 本とも 255）。
// バーの帯には、その値の色が付く。選んでいる範囲は明るく、範囲の外は暗く表示される。
// ウィンドウの右側には、このバーの値で colorRange() を呼んだときの画像が出て、それぞれのバーの範囲に入った所が、すべて輪郭で囲まれる。
// （colorRange() が、渡された範囲と同じ値のバーをさがして、そのウィンドウに画像を知らせる。Trackbar::createTrackbar() で作ったウィンドウも同じ。）
// 輪郭の色は、そのバーで選んでいる範囲の色の平均（meanColor()）を、色合いを変えずに、いちばん明るくしたもの（lineColor()）。最後に動かしたバーの輪郭が、いちばん手前に描かれる。
Trackbar& colorBar(const std::string& name, BarColor space = BarColor::HSV);

// カメラごとの、色の範囲を決めるバーを返す（2 台のカメラで、色の範囲を別々に決めたいときに使う）。
// camera 番のカメラのバーは、"color_camera0" のような名前の 1 つのウィンドウに、呼ばれた順に、縦に並ぶ（それぞれの上に name が出る）。
// はじめて呼ばれたときに作り、2 回目からは同じものを返す。くり返しの中で、毎回呼んでよい。
// カメラ 1 以降のウィンドウの上には、「copy camera0」のチェックの欄がある（はじめは、チェックなし）。
// クリックしてチェックを入れると、カメラ 0 のバーの値がそのまま写され、カメラ 0 のバーを動かすたびに、同じ値になる。
// チェックがある間は、そのウィンドウのバーは動かせない。チェックを外すと、そのときの値から、別々に動かせる。
// バーの値は output/camera0_name.yml のような名前で保存され、次に起動したときも使われる。
// space は、上の colorBar(name) と同じ（書かなければ HSV）。
Trackbar& colorBar(const std::string& name, int camera, BarColor space = BarColor::HSV);

// colorBar(name, camera) で作ったウィンドウの右側に出す画像を、渡す。image は、camera 番のカメラから受け取った画像（BGR）。
// くり返しの中で、1 コマごとに呼ぶ。そのカメラのバーがまだないときは、何もしない。
// 2 台のカメラのバーが同じ値のとき、colorRange() からの知らせだけでは、どちらのカメラの画像かを区別できないので、これで渡す。
// 輪郭は、範囲に入った所を、すべて描く（プログラムが使うのは、そのうちの面積の大きいものだけである）。
void colorBarImage(int camera, const cv::Mat& image);


// いまの日時を、「月日_時分秒」の形の文字列にして返す（例 : 12 月 10 日 15 時 30 分 45 秒なら "1210_153045"）
std::string timeStamp();

// 行列の中身を、title を見出しにして、ターミナルに表示する（小数点以下 4 けた。計算の誤差で出るごく小さな値は 0 と表示する）
void printMatrix(const std::string& title, const cv::Mat& matrix);

// ツール : カーソルの位置を表示する（使い方が分かれば十分。しくみは、授業では扱わない）。
// imshow(name, image) のすぐあとに、同じ name と image で呼ぶ。くり返しの中では、毎回呼ぶ。
// name のウィンドウの上にカーソルを置くと、その位置に小さな点を描き、位置 [画素] を「cursor」ウィンドウに表示する。
// クリックすると、その位置を「cursor」ウィンドウに残し、ターミナルにも表示する。
// 「cursor」ウィンドウには、クリックした位置が古い順に 4 つまで残る。いちばん新しいものには new と付く。
// image そのものは書き換えない（点は、表示用の写しに描く）。
// 位置は、ウィンドウに表示されている画像の上での位置である（表示の前に縮小した画像では、縮小したあとの位置になる）。
void showCursorPosition(const std::string& name, const cv::Mat& image);
void multiChannelRangeMask(const cv::Mat& src,
                           cv::Mat& dst,
                           const std::vector<cv::Point2i>& ranges,
                           bool useAnd = true);
Point2d colorTrack(Mat &src, int a, int b, int c, int d, int e, int f, bool and_or=1);
Point2d colorTrack2(Mat &src, const std::vector<cv::Point2i> &ranges, bool useAnd=true);

Point2f getContourCenter(const vector<Point>& contour);

cv::Scalar hsvScalarToBgr(const cv::Scalar& hsv_scalar);

float angleRelativeTo(const Point2f& baseVec, const Point2f& vec);

vector<Point2f> sortClockwise(const vector<Point2f>& points);

vector<Point3f> sortClockwise3D(const vector<Point3f>& points);

pair<vector<Point2f>, vector<Point3f>> matchCorrespondingPoints(
    const vector<Point2f>& imagePointsRaw,
    const vector<Point3f>& objectPointsRaw);

vector<Point2f> get_N_targetpoints(Mat& proc, int n);

bool hasDuplicatePoints(const std::vector<cv::Point2f>& points);

vector<Point3f> intersect(Point3f from,vector<Point3f> to, double surfacelevel=0.0);

void Point3d_csvwriter(vector<string> firstcolumn, vector<vector<cv::Point3d>> data,
                       std::string filename, std::string mode_label = "");
vector<vector<double>> convert_array(vector<cv::Point3d> data);

cv::Scalar averageHueRange(int hue1, int hue2);

cv::Scalar averageHSV(Scalar hsv1, Scalar hsv2);

// ======================================================================
// カメラデータ操作（08/09/11 共通）
// ======================================================================
void add_camID_interface(std::vector<Cam_data>& cams, std::string dir);
std::string clean_num(const std::string& s);
void add_refpoints(std::vector<Cam_data>& cams, std::string dir);
void add_refpoints_OPT_calib(std::vector<Cam_data>& cams, std::string dir);
void add_ref_image(std::vector<Cam_data>& cams, std::string dir);
void add_cam_intrinsics(std::vector<Cam_data>& cams, std::string dir);
void add_newCameraMatrix(std::vector<Cam_data>& cams);
void add_undistortedimages(std::vector<Cam_data>& cams);
void add_undistortedpoints(std::vector<Cam_data>& cams,
                           std::vector<cv::Point2d> Cam_data::* mbr_src,
                           std::vector<cv::Point2d> Cam_data::* mbr_dst);
void apply_undistortion(std::vector<Cam_data>& cams);
void add_RTvec(std::vector<Cam_data>& cams);
void add_2d_3d_point(std::vector<Cam_data>& cams,
                     std::vector<cv::Point2d> Cam_data::* mbr_pt2,
                     std::vector<cv::Point3d> Cam_data::* mbr_pt3,
                     std::string dir,
                     std::string filename);
// per-cam CSV 形式（pointNo, u, v, X, Y, Z）から1台分だけ読む
void add_2d_3d_point_percam(Cam_data& cam,
                             std::vector<cv::Point2d> Cam_data::* mbr_pt2,
                             std::vector<cv::Point3d> Cam_data::* mbr_pt3,
                             const std::string& csv_path);
std::vector<std::string> get_column(int column, std::string dir, std::string filename);
void add_2d_point(std::vector<Cam_data>& cams,
                  std::vector<cv::Point2d> Cam_data::* mbr_pt2,
                  std::string dir,
                  std::string filename);
void add_interface(std::vector<Cam_data>& cams,
                   std::array<double,4> Cam_data::* mbr_interface);

// erase_data はテンプレート関数のためヘッダに定義
template<typename T>
void erase_data(std::vector<Cam_data>& cams, T Cam_data::* mbr) {
    for (auto& cam : cams) {
        auto& data = cam.*mbr;
        data.erase(data.begin(), data.end());
    }
}

// ======================================================================
// インターフェース交点・ホモグラフィ・誤差計算（08/09 共通）
// ======================================================================
void add_points_on_interface(std::vector<Cam_data>& cams,
                             const std::vector<cv::Point2d> Cam_data::* mbr,
                             std::vector<cv::Point3d> Cam_data::* mbr_dst);
void add_transformMat(std::vector<Cam_data>& cams,
                      cv::Mat Cam_data::* mbr_transformMat,
                      std::vector<cv::Point2d> Cam_data::* mbr_ref2d,
                      std::vector<cv::Point3d> Cam_data::* mbr_ref3d);
void add_points_on_interface2(std::vector<Cam_data>& cams,
                              const std::vector<cv::Point2d> Cam_data::* mbr,
                              std::vector<cv::Point3d> Cam_data::* mbr_dst,
                              const cv::Mat Cam_data::* mbr_transformMat,
                              const std::array<double,4> Cam_data::* mbr_interface);
std::vector<double> calcError(std::vector<cv::Point3d> tgt_p, std::vector<cv::Point3d> base_p);

// ======================================================================
// 屈折・レイ計算（08/09/11 共通）
// ======================================================================
void add_Refracted_vector(std::vector<Cam_data>& cams,
                          cv::Point3d Cam_data::* mbr_from,
                          std::vector<cv::Point3d> Cam_data::* mbr_to,
                          std::vector<cv::Point3d> Cam_data::* mbr_dst,
                          double n1, double n2);
void add_Refracted_vector(std::vector<Cam_data>& cams,
                          std::vector<cv::Point3d> Cam_data::* mbr_from,
                          std::vector<cv::Point3d> Cam_data::* mbr_to,
                          std::vector<cv::Point3d> Cam_data::* mbr_dst,
                          double n1, double n2);
void add_Reversed_Refracted_vector(std::vector<Cam_data>& cams,
                                   std::vector<cv::Point3d> Cam_data::* mbr_from,
                                   std::vector<cv::Point3d> Cam_data::* mbr_to,
                                   std::vector<cv::Point3d> Cam_data::* mbr_dst,
                                   double n1, double n2);
bool multiRayLeastSquares(const std::vector<cv::Point3d>& origins,
                          const std::vector<cv::Point3d>& dirs,
                          cv::Point3d& outX,
                          double* rms = nullptr);
void estimate_all_focus_points( std::vector<Cam_data>& cams,
                                                    const std::vector<cv::Point3d> Cam_data::* mbr_ori,
                                                    const std::vector<cv::Point3d> Cam_data::* mbr_dir,
                               std::vector<cv::Point3d> Cam_data::* mbr_dst,
                               std::vector<double>* rms_list = nullptr);
void estimate_reversed_focus_points(std::vector<Cam_data>& cams,
                                    const std::vector<cv::Point3d> Cam_data::* mbr_ori,
                                    const std::vector<cv::Point3d> Cam_data::* mbr_dir,
                                    cv::Point3d Cam_data::* mbr_dst);
void csvwriter_report(std::vector<std::vector<double>> data,
                      std::vector<double> data2,
                      std::string filename,
                      std::vector<cv::Point3d> cam_positions = {},
                      std::string mode_label = "");

// ======================================================================
// カメラスタンバイ（08/09/11 共通）
// ======================================================================
void standbyCamera(std::vector<Cam_data>& camera,
                   double *n,
                   std::string dir,
                   std::string dset_path);
