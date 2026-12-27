
#include "OpenCV_functions.hpp"
#include <algorithm>
#include <iostream>
#include <filesystem>   // std::filesystem::exists / create_directories（MinGWでは明示includeが必要）
#include <map>
#include <ctime>

using namespace std;
using namespace cv;



// colorRange() が、この画像と、この範囲で呼ばれたことを、色のバーのウィンドウに知らせる（うしろで定義する）
static void colorRangeUsed(const cv::Mat& src, int a, int b, int c, int d, int e, int f);

void colorRange(Mat src, Mat &dst, int a, int b, int c, int d, int e, int f,bool and_or){

    Mat hue, hue1, hue2, saturation,saturation1,saturation2, value,value1,value2, hue_saturation;
    vector<Mat> singlechannels;
    split(src, singlechannels);
    threshold(singlechannels[0], hue1, a-1, 255, THRESH_BINARY);
    threshold(singlechannels[0], hue2, b, 255, THRESH_BINARY_INV);
    threshold(singlechannels[1], saturation1, c-1, 255, THRESH_BINARY);
    threshold(singlechannels[1], saturation2, d, 255, THRESH_BINARY_INV);
    threshold(singlechannels[2], value1, e-1, 255, THRESH_BINARY);
    threshold(singlechannels[2], value2, f, 255, THRESH_BINARY_INV);

    if(a<=b){
        bitwise_and(hue1, hue2, hue);
    }else{
        bitwise_or(hue1, hue2, hue);
    }

    if(c<=d){
        bitwise_and(saturation1, saturation2, saturation);
    }else{
        bitwise_or(saturation1, saturation2, saturation);
    }

    if(e<=f){
        bitwise_and(value1, value2, value);
    }else{
        bitwise_or(value1, value2, value);
    }


    if(and_or){
        bitwise_and(hue, saturation, hue_saturation);
        bitwise_and(hue_saturation, value, dst);
    }else{
        bitwise_or(hue, saturation, hue_saturation);
        bitwise_or(hue_saturation, value, dst);
    }

    // この範囲を決めているバーのウィンドウがあれば、その右側に、この画像と、範囲に入った所の輪郭を出す
    colorRangeUsed(src, a, b, c, d, e, f);


//    Mat dummy;
//    singlechannels[0].copyTo(dummy);
//    resize(dummy, dummy, cv::Size(), 600.0/(double)dummy.cols,600.0/(double)dummy.cols);
//    imshow("ch0",dummy);
//
//    
//    singlechannels[1].copyTo(dummy);
//    resize(dummy, dummy, cv::Size(), 600.0/(double)dummy.cols,600.0/(double)dummy.cols);
//    imshow("ch1",dummy);
//
//    singlechannels[2].copyTo(dummy);
//    resize(dummy, dummy, cv::Size(), 600.0/(double)dummy.cols,600.0/(double)dummy.cols);
//    imshow("ch2",dummy);
//
//    hue.copyTo(dummy);
//    resize(dummy, dummy, cv::Size(), 600.0/(double)dummy.cols,600.0/(double)dummy.cols);
//    imshow("ch0-bin",dummy);
//
//    saturation.copyTo(dummy);
//    resize(dummy, dummy, cv::Size(), 600.0/(double)dummy.cols,600.0/(double)dummy.cols);
//    imshow("ch1-bin",dummy);
//
//    value.copyTo(dummy);
//    resize(dummy, dummy, cv::Size(), 600.0/(double)dummy.cols,600.0/(double)dummy.cols);
//    imshow("ch2-bin",dummy);
//
//    imshow("ch0",singlechannels[0]);
//    imshow("ch1",singlechannels[1]);
//    imshow("ch2",singlechannels[2]);
//
//    imshow("ch0-bin",hue);
//    imshow("ch1-bin",saturation);
//    imshow("ch2-bin",value);

//    imshow("bin",dst);


}

void multiChannelRangeMask(const cv::Mat& src,
                           cv::Mat& dst,
                           const std::vector<cv::Point2i>& ranges,
                           bool useAnd)
{
    CV_Assert(src.channels() == static_cast<int>(ranges.size()));

    std::vector<cv::Mat> channels;
    if (src.channels() == 1) {
        channels.push_back(src);
    } else {
        cv::split(src, channels);
    }

    std::vector<cv::Mat> masks;
    for (int i = 0; i < src.channels(); ++i) {
        int minVal = ranges[i].x;
        int maxVal = ranges[i].y;

        cv::Mat lowerMask, upperMask, combined;
        cv::threshold(channels[i], lowerMask, minVal - 1, 255, cv::THRESH_BINARY);
        cv::threshold(channels[i], upperMask, maxVal, 255, cv::THRESH_BINARY_INV);

        if (minVal <= maxVal) {
            cv::bitwise_and(lowerMask, upperMask, combined);
        } else {
            cv::bitwise_or(lowerMask, upperMask, combined); // 巡回範囲
        }

        masks.push_back(combined);
    }

    dst = masks[0].clone();
    for (size_t i = 1; i < masks.size(); ++i) {
        if (useAnd)
            cv::bitwise_and(dst, masks[i], dst);
        else
            cv::bitwise_or(dst, masks[i], dst);
    }
}

Point2d colorTrack(Mat &src, int a, int b, int c, int d, int e, int f, bool and_or){
    Mat dst;
    colorRange(src, dst, a,b,c,d,e,f);

    Moments oMoments = moments(dst);
    Point2d centertmp;
    centertmp.x = oMoments.m10 / oMoments.m00;
    centertmp.y = oMoments.m01 / oMoments.m00;
    cout<<centertmp<<endl;
    return centertmp;
}

Point2d colorTrack2(Mat &src, const std::vector<cv::Point2i> &ranges, bool useAnd){
    Mat dst;
    multiChannelRangeMask(src, dst, ranges,useAnd);
    Moments oMoments = moments(dst);
    Point2d centertmp;
    centertmp.x = oMoments.m10 / oMoments.m00;
    centertmp.y = oMoments.m01 / oMoments.m00;
    cout<<centertmp<<endl;
    return centertmp;
}

Point2f getContourCenter(const vector<Point>& contour) {
    Moments m = moments(contour);
    if (m.m00 != 0){
        return Point2f(float(m.m10 / m.m00), float(m.m01 / m.m00));
    }else{
        return Point2f(0, 0);
    }
}


// HSV (Scalar) → BGR (Scalar)
cv::Scalar hsvScalarToBgr(const cv::Scalar& hsv_scalar) {
    float h = static_cast<float>(hsv_scalar[0]) * 2.0f;  // [0, 179] → [0, 360)
    float s = static_cast<float>(hsv_scalar[1]) / 255.0f;
    float v = static_cast<float>(hsv_scalar[2]) / 255.0f;

    float c = v * s;
    float x = c * (1.0f - std::fabs(std::fmod(h / 60.0f, 2.0f) - 1.0f));
    float m = v - c;

    float r_prime = 0, g_prime = 0, b_prime = 0;

    if (0 <= h && h < 60) {
        r_prime = c; g_prime = x; b_prime = 0;
    } else if (60 <= h && h < 120) {
        r_prime = x; g_prime = c; b_prime = 0;
    } else if (120 <= h && h < 180) {
        r_prime = 0; g_prime = c; b_prime = x;
    } else if (180 <= h && h < 240) {
        r_prime = 0; g_prime = x; b_prime = c;
    } else if (240 <= h && h < 300) {
        r_prime = x; g_prime = 0; b_prime = c;
    } else if (300 <= h && h < 360) {
        r_prime = c; g_prime = 0; b_prime = x;
    }

    uchar b = static_cast<uchar>(std::round((b_prime + m) * 255));
    uchar g = static_cast<uchar>(std::round((g_prime + m) * 255));
    uchar r = static_cast<uchar>(std::round((r_prime + m) * 255));

    return cv::Scalar(b, g, r);  // OpenCVはBGR順
}

float angleRelativeTo(const Point2f& baseVec, const Point2f& vec) {
    float angle = atan2(vec.y, vec.x) - atan2(baseVec.y, baseVec.x);
    if (angle < 0) angle += 2 * CV_PI;
    return angle;
}

vector<Point2f> sortClockwise(const vector<Point2f>& points) {
    CV_Assert(points.size() == 4);
    Point2f center(0, 0);
    for (const auto& p : points) center += p;
    center *= 1.0f / points.size();

    Point2f baseVec = points[0] - center;

    vector<Point2f> sorted = points;
    sort(sorted.begin(), sorted.end(), [&](const Point2f& a, const Point2f& b) {
        return angleRelativeTo(baseVec, a - center) < angleRelativeTo(baseVec, b - center);
    });
    return sorted;
}

vector<Point3f> sortClockwise3D(const vector<Point3f>& points) {
    CV_Assert(points.size() == 4);
    Point2f center(0, 0);
    for (const auto& p : points) center += Point2f(p.x, p.y);
    center *= 1.0f / points.size();

    Point2f baseVec = Point2f(points[0].x, points[0].y) - center;

    vector<Point3f> sorted = points;
    sort(sorted.begin(), sorted.end(), [&](const Point3f& a, const Point3f& b) {
        return angleRelativeTo(baseVec, Point2f(a.x, a.y) - center) <
               angleRelativeTo(baseVec, Point2f(b.x, b.y) - center);
    });
    return sorted;
}

pair<vector<Point2f>, vector<Point3f>> matchCorrespondingPoints(
    const vector<Point2f>& imagePointsRaw,
    const vector<Point3f>& objectPointsRaw)
{
    CV_Assert(imagePointsRaw.size() == 4 && objectPointsRaw.size() == 4);

//    vector<Point2f> dummy=imagePointsRaw;
//    for(int i=0;i<imagePointsRaw.size(); i++){
//        dummy[i].y=-imagePointsRaw[i].y;
//    }
    vector<Point2f> sorted2D = sortClockwise(imagePointsRaw);

//    dummy=sorted2D;
//    for(int i=0;i<sorted2D.size(); i++){
//        dummy[i].y=-sorted2D[i].y;
//    }
    vector<Point3f> sorted3D = sortClockwise3D(objectPointsRaw);

//    // 並び替えられた3D点のインデックスを元の順序と照合
//    vector<int> indices;
//    for (const auto& p : sorted3D) {
//        auto it = find(objectPointsRaw.begin(), objectPointsRaw.end(), p);
//        if (it == objectPointsRaw.end()) return {};
//        indices.push_back(distance(objectPointsRaw.begin(), it));
//    }
//
//    // sorted2Dをその順に並べ直す
//    vector<Point2f> reordered2D(4);
//    for (int i = 0; i < 4; ++i) {
//        reordered2D[indices[i]] = sorted2D[i];
//    }

    return { sorted2D, sorted3D };
}

vector<Point2f> get_N_targetpoints(Mat& proc, int n){
    vector<vector<Point>> contours;
    findContours(proc, contours, RETR_EXTERNAL, CHAIN_APPROX_SIMPLE);

    // 面積順にソート（大きい順）
    sort(contours.begin(), contours.end(),
         [](const vector<Point>& a, const vector<Point>& b) {
        return contourArea(a) > contourArea(b);
    });

    // 上位 n 個に切り捨て（コンテツが n 未満の場合は増やさない）
    if ((int)contours.size() > n) contours.resize(n);

    // 重心取得（空の輪郭と、面積が 0 の輪郭はスキップ → 検出0件なら空ベクタを返す）
    vector<Point2f> centers;
    for (int i = 0; i < (int)contours.size(); i++) {
        if (contours[i].empty() || contourArea(contours[i]) <= 0) continue;   // 面積が 0 の輪郭（1 画素だけの点や、細い線）は、重心が決まらないので数えない
        centers.push_back(getContourCenter(contours[i]));
    }
    return centers;
}

bool hasDuplicatePoints(const std::vector<cv::Point2f>& points) {
    std::set<std::pair<float, float>> seen;
    for (const auto& pt : points) {
        auto key = std::make_pair(pt.x, pt.y);
        if (seen.count(key)) return true;  // 重複が見つかった！
        seen.insert(key);
    }
    return false;  // 重複なし
}

vector<Point3f> intersect(Point3f from,vector<Point3f> to, double surfacelevel){

    vector<Point3f> intersectPoints;
    for (const auto& pt : to) {
        cv::Point3f dir = pt - from;
        if (std::abs(dir.z) < 1e-6) continue; // 水平で交差しない
        float t = (surfacelevel-from.z) / dir.z;

        cv::Point3f intersect = from + dir * t;
        intersectPoints.push_back(intersect);
    }
    return intersectPoints;
}


void Point3d_csvwriter(vector<string> firstcolumn, vector<vector<cv::Point3d>> data,
                       std::string filename, std::string mode_label){
    ofstream ofs(filename);
    if (!mode_label.empty()) {
        // mode_label は呼び出し側が "# " 以降のフルテキストを提供する
        ofs << "# " << mode_label << "\n";
    }
    if(firstcolumn.size()<1){
        firstcolumn={"frameNo."};
        for(int i=0; i<data[0].size();i++){
            firstcolumn.push_back(to_string(i));
        }
    }

    string x="_x";
    string y="_y";
    string z="_z";

    int tgt_num=(int)data.size();
    ofs <<firstcolumn[0]<<",";
    for(int i=0;i<tgt_num;i++){
        char id[20];
        sprintf(id, "%i", i+1);
        string name_x=id+x;
        string name_y=id+y;
        string name_z=id+z;
        ofs <<
        (char*)name_x.c_str()<<","<<
        (char*)name_y.c_str()<<","<<
        (char*)name_z.c_str();

        if(i!=tgt_num-1){
            ofs<<",";
        }
    }
    ofs<<endl;



    for (int i = 0; i < data[0].size(); i++){

        ofs << firstcolumn[i+1] << ",";
        for(int k=0;k<tgt_num;k++){


            ofs << data[k][i].x << ","
            <<data[k][i].y<<","
            <<data[k][i].z;
            if(k!=tgt_num-1){
                ofs<<",";
            }

        }
        ofs << endl;
    }
}

vector<vector<double>> convert_array(vector<cv::Point3d> data){
    vector<vector<double>> result;
    for(const auto i:data){
        vector<double> each={i.x,i.y,i.z};
        result.push_back(each);
    }
    return(result);
}


cv::Scalar averageHueRange(int hue1, int hue2) {
    hue1 = (hue1 + 180) % 180;
    hue2 = (hue2 + 180) % 180;

    std::vector<int> hue_values;
    int h = hue1;
    do {
        hue_values.push_back(h);
        h = (h + 1) % 180;
    } while (h != (hue2 + 1) % 180);  // 終点も含める

    int n = hue_values.size();

    // HSV配列作成（n x 1 のMat）
    cv::Mat hsv(n, 1, CV_8UC3);
    for (int i = 0; i < n; ++i) {
        hsv.at<cv::Vec3b>(i, 0) = cv::Vec3b(hue_values[i], 255, 255);
    }

    // 一括変換
    cv::Mat bgr;
    cv::cvtColor(hsv, bgr, cv::COLOR_HSV2BGR);

    // BGR平均を求める
    cv::Vec3d sum(0, 0, 0);
    for (int i = 0; i < n; ++i) {
        cv::Vec3b pix = bgr.at<cv::Vec3b>(i, 0);
        sum[0] += pix[0];  // B
        sum[1] += pix[1];  // G
        sum[2] += pix[2];  // R
    }

    sum /= n;

    // 平均BGR → HSV変換（1ピクセル）
    cv::Mat avg_bgr(1, 1, CV_8UC3, cv::Scalar(sum[0], sum[1], sum[2]));
    cv::Mat avg_hsv;
    cv::cvtColor(avg_bgr, avg_hsv, cv::COLOR_BGR2HSV);
    cv::Vec3b avg_hsv_val = avg_hsv.at<cv::Vec3b>(0, 0);

    return cv::Scalar(avg_hsv_val[0], avg_hsv_val[1], avg_hsv_val[2]);
}


Scalar averageHSV(Scalar hsv1, Scalar hsv2){

    Scalar blendH=averageHueRange(hsv1[0], hsv2[0]);
    int H=blendH[0];
    int S=(blendH[1]+hsv1[1]+hsv2[1])/3;
    int V=(blendH[2]+hsv1[2]+hsv2[2])/3;

    cv::Mat hsv(1, 1, CV_8UC3, cv::Scalar(H,S,V));
    cv::Mat bgr;
    cv::cvtColor(hsv, bgr, cv::COLOR_HSV2BGR);
    Scalar outputhsv(bgr.at<cv::Vec3b>(0, 0)[0],
                     bgr.at<cv::Vec3b>(0, 0)[1],
                     bgr.at<cv::Vec3b>(0, 0)[2]);
    return outputhsv;
}


void Trackbar::setIdentifiers(const std::string& camID_, const std::string& role_) {
    camID = camID_;
    roleName = role_;
    name = camID + "_" + roleName; // ウィンドウ名 = ファイル名のベース
}

void Trackbar::setName(const std::string& name_) {
    name = name_; // 例: "colortrack"
}

void Trackbar::setMaxValues(int a, int b, int c) {
    ch0_max_val = a; ch1_max_val = b; ch2_max_val = c;
}

void Trackbar::setNMaxValue(int nmax) {
    N_max_val = nmax;
    if (N > N_max_val) N = N_max_val;
    if (N < 0) N = 0;
}

std::string Trackbar::filename() const {
    return "output/" + name + ".yml"; // 例: "output/cam0_ori.yml"（06 の出力と同じ output フォルダに統一）
}

void Trackbar::loadparameters() {
    const auto fname = filename();
      if (!std::filesystem::exists(fname)) {
          // 初回はデフォルト値でファイル新規作成
          saveToFile();
          return;
      }

    cv::FileStorage fs(filename(), cv::FileStorage::READ);
    if (!fs.isOpened()) {
        // ファイルが存在しない場合、新規作成して保存
        saveToFile();
        return;
    }
    fs["ch0_min"] >> ch0_min; fs["ch0_max"] >> ch0_max;
    fs["ch1_min"] >> ch1_min; fs["ch1_max"] >> ch1_max;
    fs["ch2_min"] >> ch2_min; fs["ch2_max"] >> ch2_max;
    fs["N"] >> N;
}

void Trackbar::saveToFile() const {
    std::filesystem::create_directories("output"); // 出力先フォルダが無ければ作成
    cv::FileStorage fs(filename(), cv::FileStorage::WRITE);
    fs << "ch0_min" << ch0_min << "ch0_max" << ch0_max
       << "ch1_min" << ch1_min << "ch1_max" << ch1_max
       << "ch2_min" << ch2_min << "ch2_max" << ch2_max
       << "N"      << N;
}

std::string timeStamp() {
    std::time_t now = std::time(nullptr);
    std::tm local = *std::localtime(&now);
    char text[32];
    std::strftime(text, sizeof(text), "%m%d_%H%M%S", &local);
    return text;
}

void printMatrix(const std::string& title, const cv::Mat& matrix) {
    cv::Mat m;
    matrix.convertTo(m, CV_64F);
    std::cout << title << "（" << m.rows << " 行 " << m.cols << " 列）" << std::endl;
    for (int r = 0; r < m.rows; r++) {
        for (int c = 0; c < m.cols; c++) {
            double v = m.at<double>(r, c);
            if (std::abs(v) < 0.00005) v = 0;   // -0.0000 と表示されないようにする
            std::cout << cv::format("%12.4f", v);
        }
        std::cout << std::endl;
    }
}

// ---- ツール : カーソルの位置を表示する ----
namespace cursortool {
struct Entry {
    std::string name;   // ウィンドウの名前
    cv::Mat image;      // そのウィンドウに表示している画像（点を描く前のもの）
};
std::map<std::string, Entry*> watched;   // 見張っているウィンドウ
std::string currentWindow;               // いまカーソルがあるウィンドウ
cv::Point current(-1, -1);               // いまのカーソルの位置
struct Click {
    std::string window;   // クリックしたウィンドウ
    cv::Point at;         // クリックした位置
};
std::vector<Click> clicks;               // クリックした位置の記録（古い順。最大 MAX_CLICKS 個）
const int MAX_CLICKS = 4;

// 「cursor」ウィンドウに出す画像
cv::Mat render() {
    cv::Mat img(84 + 26 * MAX_CLICKS + 10, 380, CV_8UC3, cv::Scalar(32, 32, 32));
    const cv::Scalar text(228, 228, 228), dim(150, 150, 150), accent(40, 150, 245);
    if (current.x < 0) {
        cv::putText(img, "move the cursor over an image", cv::Point(12, 44), cv::FONT_HERSHEY_SIMPLEX, 0.55, dim, 1, cv::LINE_AA);
    } else {
        cv::putText(img, "window: " + currentWindow, cv::Point(12, 24), cv::FONT_HERSHEY_SIMPLEX, 0.5, dim, 1, cv::LINE_AA);
        cv::putText(img, cv::format("x = %d   y = %d", current.x, current.y), cv::Point(12, 62), cv::FONT_HERSHEY_SIMPLEX, 0.9, text, 2, cv::LINE_AA);
    }
    // クリックした位置（古い順に、最大 MAX_CLICKS 個。いちばん新しいものに new と書く）
    cv::line(img, cv::Point(12, 80), cv::Point(img.cols - 12, 80), cv::Scalar(70, 70, 70), 1);
    for (int i = 0; i < (int)clicks.size(); i++) {
        bool newest = (i == (int)clicks.size() - 1);
        int y = 104 + 26 * i;
        std::string line = cv::format("click  (%d, %d)   ", clicks[i].at.x, clicks[i].at.y) + clicks[i].window;
        cv::putText(img, line, cv::Point(12, y), cv::FONT_HERSHEY_SIMPLEX, 0.55, newest ? text : dim, 1, cv::LINE_AA);
        if (newest) cv::putText(img, "new", cv::Point(img.cols - 50, y), cv::FONT_HERSHEY_SIMPLEX, 0.55, accent, 2, cv::LINE_AA);
    }
    return img;
}

// 画像の写しに、カーソルの位置の点を描いたもの（もとの画像は変えない）
cv::Mat withDot(const cv::Mat& image, cv::Point at) {
    cv::Mat view;
    if (image.channels() == 1) cv::cvtColor(image, view, cv::COLOR_GRAY2BGR);
    else view = image.clone();
    cv::circle(view, at, 4, cv::Scalar(255, 255, 255), cv::FILLED, cv::LINE_AA);   // 白いふち
    cv::circle(view, at, 3, cv::Scalar(255, 0, 255), cv::FILLED, cv::LINE_AA);     // 赤紫の点
    return view;
}

void onMouse(int event, int x, int y, int, void* userdata) {
    Entry* entry = static_cast<Entry*>(userdata);
    bool changed = (entry->name != currentWindow) || (cv::Point(x, y) != current);
    // カーソルが別のウィンドウから移ってきたときは、前のウィンドウに残っている点を消す
    if (entry->name != currentWindow && watched.count(currentWindow) && !watched[currentWindow]->image.empty())
        cv::imshow(currentWindow, watched[currentWindow]->image);
    currentWindow = entry->name;
    current = cv::Point(x, y);
    if (event == cv::EVENT_LBUTTONDOWN) {
        clicks.push_back(Click{ entry->name, current });
        if ((int)clicks.size() > MAX_CLICKS) clicks.erase(clicks.begin());   // いちばん古いものを捨てる
        std::cout << "クリックした位置 [" << entry->name << "]  (" << x << ", " << y << ")" << std::endl;
        changed = true;
    }
    if (changed) {
        cv::imshow("cursor", render());
        if (!entry->image.empty()) cv::imshow(entry->name, withDot(entry->image, current));
    }
}

int silentError(int, const char*, const char*, const char*, int, void*) { return 0; }

// ウィンドウがあるかどうかを調べる（ないときに OpenCV が出すエラーの表示は、出さないようにする）
bool windowExists(const std::string& name) {
    bool exists = false;
    cv::ErrorCallback previous = cv::redirectError(silentError);
    try {
        exists = cv::getWindowProperty(name, cv::WND_PROP_VISIBLE) > 0;
    } catch (const cv::Exception&) {
        exists = false;
    }
    cv::redirectError(previous);
    return exists;
}
} // namespace cursortool

void showCursorPosition(const std::string& name, const cv::Mat& image) {
    using namespace cursortool;
    if (image.empty()) return;
    if (!watched.count(name)) {
        if (!windowExists(name)) return;        // imshow() より前に呼ばれた場合は、何もしない
        Entry* entry = new Entry{ name, cv::Mat() };   // プログラムが終わるまで使い続けるので、解放しない
        watched[name] = entry;
        cv::setMouseCallback(name, onMouse, entry);
        if (watched.size() == 1) cv::imshow("cursor", render());
    }
    watched[name]->image = image.clone();
    // カーソルがこのウィンドウの上にあるときは、点を描いた画像に差し替える
    if (currentWindow == name && current.x >= 0) cv::imshow(name, withDot(image, current));
}

// ---- 調整用のパネル ----
// OpenCV 標準のトラックバーは 1 本につき値が 1 つなので、範囲（min〜max）を 1 本で扱えるよう自前で描画する。
//   ・バーの上の ▼ が max、下の ▲ が min。近いほうのつまみをドラッグして動かす。
//   ・min が max より大きいときは、「0〜max」と「min〜上限」の 2 か所を選んだことになる（色相のように値が循環する場合に使う）。
//     この扱いは colorRange() と同じ。
namespace {
const int PANEL_W   = 640;  // パネルの幅
const int ROW_H     = 80;   // 1 行の高さ（ch0, ch1, ch2, N の 4 行）
const int BAR_X0    = 64;   // バーの左端
const int BAR_X1    = 600;  // バーの右端
const int BAR_TOP   = 30;   // 行の上端からバーの上端まで
const int BAR_BOTTOM= 48;   // 行の上端からバーの下端まで
const int MARK      = 12;   // つまみ（三角形）の大きさ

// 配色（暗い背景。値は B, G, R の順）
const cv::Scalar COL_BG(32, 32, 32), COL_TRACK(84, 84, 84), COL_SELECT(40, 150, 245),
                 COL_TEXT(228, 228, 228), COL_MIN(255, 180, 90), COL_MAX(110, 110, 255);

int valueToX(int v, int limit) {
    return BAR_X0 + cvRound((double)v * (BAR_X1 - BAR_X0) / std::max(limit, 1));
}
int xToValue(int x, int limit) {
    int v = cvRound((double)(x - BAR_X0) * limit / (BAR_X1 - BAR_X0));
    return std::clamp(v, 0, limit);
}
// v が、lo 〜 hi の範囲に入っているか（lo > hi のときは、「lo 以上」か「hi 以下」。colorRange() と同じ扱い）
bool inBarRange(int v, int lo, int hi) {
    return (lo <= hi) ? (lo <= v && v <= hi) : (v >= lo || v <= hi);
}
// lo 〜 hi の範囲に入る値を、step おきに並べる（両端は必ず入れる。lo > hi のときは、lo 〜 limit と 0 〜 hi）
std::vector<int> barValues(int lo, int hi, int limit, int step) {
    std::vector<int> v;
    auto add = [&](int a, int b) { for (int x = a; x < b; x += step) v.push_back(x); v.push_back(b); };
    if (lo <= hi) add(lo, hi); else { add(lo, limit); add(0, hi); }
    return v;
}
// 文字を描いて、右端の x を返す
int drawText(cv::Mat& img, const std::string& text, int x, int y, const cv::Scalar& color, double scale = 0.5) {
    cv::putText(img, text, cv::Point(x, y), cv::FONT_HERSHEY_SIMPLEX, scale, color, 1, cv::LINE_AA);
    return x + cv::getTextSize(text, cv::FONT_HERSHEY_SIMPLEX, scale, 1, nullptr).width;
}
// 文字を、cx を中心にして描く（パネルからはみ出す場合は内側へ寄せる）
void drawTextCentered(cv::Mat& img, const std::string& text, int cx, int y, const cv::Scalar& color) {
    int w = cv::getTextSize(text, cv::FONT_HERSHEY_SIMPLEX, 0.5, 1, nullptr).width;
    drawText(img, text, std::clamp(cx - w / 2, 4, img.cols - w - 4), y, color);
}
// 三角形のつまみ。down が true なら下向き（先端が tip）、false なら上向き
void drawMarker(cv::Mat& img, cv::Point tip, bool down, const cv::Scalar& color) {
    int dy = down ? -MARK : MARK;
    std::vector<cv::Point> tri = { tip, cv::Point(tip.x - MARK * 2 / 3, tip.y + dy), cv::Point(tip.x + MARK * 2 / 3, tip.y + dy) };
    cv::fillConvexPoly(img, tri, color, cv::LINE_AA);
}
} // namespace

cv::Mat Trackbar::renderPanel() const {
    const int rows = (N_max_val > 0) ? 4 : 3; // N の上限が 0 のときは、N のバーを出さない
    cv::Mat img(ROW_H * rows, PANEL_W, CV_8UC3, COL_BG);
    const int lo[3]  = { ch0_min, ch1_min, ch2_min };
    const int hi[3]  = { ch0_max, ch1_max, ch2_max };
    const int lim[3] = { ch0_max_val, ch1_max_val, ch2_max_val };

    for (int r = 0; r < rows; r++) {
        int y0 = r * ROW_H;
        int limit = (r < 3) ? lim[r] : N_max_val;
        cv::Rect track(BAR_X0, y0 + BAR_TOP, BAR_X1 - BAR_X0, BAR_BOTTOM - BAR_TOP);
        cv::rectangle(img, track, COL_TRACK, cv::FILLED);
        const char* rowName[2][3] = { { "H", "S", "V" }, { "B", "G", "R" } };
        drawText(img, (r < 3) ? rowName[space == BarColor::BGR][r] : "N", 10, y0 + BAR_BOTTOM - 3, COL_TEXT);
        drawText(img, "0", BAR_X0 - 14, y0 + BAR_BOTTOM, COL_TEXT, 0.4);
        drawText(img, std::to_string(limit), BAR_X1 + 8, y0 + BAR_BOTTOM, COL_TEXT, 0.4);

        if (r == 3) { // N：つまみは 1 つ
            int xn = valueToX(N, limit);
            cv::rectangle(img, cv::Point(BAR_X0, y0 + BAR_TOP), cv::Point(xn, y0 + BAR_BOTTOM - 1), COL_SELECT, cv::FILLED);
            cv::circle(img, cv::Point(xn, y0 + (BAR_TOP + BAR_BOTTOM) / 2), 9, COL_TEXT, cv::FILLED, cv::LINE_AA);
            drawTextCentered(img, std::to_string(N), xn, y0 + BAR_TOP - 14, COL_TEXT);
            continue;
        }

        int xlo = valueToX(lo[r], limit), xhi = valueToX(hi[r], limit);
        // 帯に、その値の色を付ける。HSV のとき : H の帯は色相、S の帯と V の帯は、選んでいる色相の中央の色で、S・V だけを変えたもの。
        //                           BGR のとき : その行の成分だけを変えた色（ほかの 2 つは 0）。
        cv::Mat colors(1, BAR_X1 - BAR_X0, CV_8UC3);
        for (int x = BAR_X0; x < BAR_X1; x++) {
            int v = xToValue(x, limit);
            cv::Vec3b c(0, 0, 0);
            if (space == BarColor::BGR) {
                c[r] = (uchar)v;
            } else {
                int hueCenter = (lo[0] <= hi[0]) ? (lo[0] + hi[0]) / 2 : ((lo[0] + hi[0] + 180) / 2) % 180;
                int sTop = (lo[1] <= hi[1]) ? hi[1] : 255, vTop = (lo[2] <= hi[2]) ? hi[2] : 255;
                c = (r == 0) ? cv::Vec3b(v % 180, 255, 255) : (r == 1) ? cv::Vec3b(hueCenter % 180, v, vTop) : cv::Vec3b(hueCenter % 180, sTop, v);
            }
            colors.at<cv::Vec3b>(0, x - BAR_X0) = c;
        }
        if (space == BarColor::HSV) cv::cvtColor(colors, colors, cv::COLOR_HSV2BGR);
        for (int x = BAR_X0; x < BAR_X1; x++) {
            cv::Vec3b c = colors.at<cv::Vec3b>(0, x - BAR_X0);
            cv::Scalar color(c[0], c[1], c[2]);
            if (!inBarRange(xToValue(x, limit), lo[r], hi[r])) color = color * 0.28 + cv::Scalar(24, 24, 24);   // 範囲の外は、暗くする
            cv::line(img, cv::Point(x, y0 + BAR_TOP), cv::Point(x, y0 + BAR_BOTTOM - 1), color);
        }
        // 選んでいる範囲を、白い枠で囲む
        if (lo[r] <= hi[r]) { // 通常：min〜max
            cv::rectangle(img, cv::Point(xlo, y0 + BAR_TOP - 1), cv::Point(xhi, y0 + BAR_BOTTOM), COL_TEXT, 1);
        } else {              // min > max：0〜max と min〜上限
            cv::rectangle(img, cv::Point(BAR_X0, y0 + BAR_TOP - 1), cv::Point(xhi, y0 + BAR_BOTTOM), COL_TEXT, 1);
            cv::rectangle(img, cv::Point(xlo, y0 + BAR_TOP - 1), cv::Point(BAR_X1 - 1, y0 + BAR_BOTTOM), COL_TEXT, 1);
        }
        drawMarker(img, cv::Point(xhi, y0 + BAR_TOP - 2), true, COL_MAX);      // max：バーの上
        drawMarker(img, cv::Point(xlo, y0 + BAR_BOTTOM + 1), false, COL_MIN);  // min：バーの下

        // 値は、それぞれのつまみのそばに書く（max は ▼ の上、min は ▲ の下）
        drawTextCentered(img, cv::format("max %d", hi[r]), xhi, y0 + BAR_TOP - MARK - 7, COL_MAX);
        drawTextCentered(img, cv::format("min %d", lo[r]), xlo, y0 + BAR_BOTTOM + MARK + 17, COL_MIN);
    }
    return img;
}

bool Trackbar::handleMouse(int event, int x, int y, int flags) {
    int* lo[3] = { &ch0_min, &ch1_min, &ch2_min };
    int* hi[3] = { &ch0_max, &ch1_max, &ch2_max };
    const int lim[3] = { ch0_max_val, ch1_max_val, ch2_max_val };

    if (event == cv::EVENT_LBUTTONDOWN) {
        int r = y / ROW_H;
        if (r < 0 || r > 3 || (r == 3 && N_max_val <= 0)) return false;
        dragRow = r;
        if (r < 3) { // 近いほうのつまみを選ぶ（max はバーの上、min はバーの下にある）
            int xhi = valueToX(*hi[r], lim[r]), xlo = valueToX(*lo[r], lim[r]);
            double dMax = std::hypot(x - xhi, y - (r * ROW_H + BAR_TOP - MARK / 2));
            double dMin = std::hypot(x - xlo, y - (r * ROW_H + BAR_BOTTOM + MARK / 2));
            dragMax = (dMax < dMin) || (dMax == dMin && x >= xhi);
        }
    } else if (event == cv::EVENT_LBUTTONUP) {
        dragRow = -1;
        return false;
    } else if (!(event == cv::EVENT_MOUSEMOVE && (flags & cv::EVENT_FLAG_LBUTTON))) {
        if (event == cv::EVENT_MOUSEMOVE) dragRow = -1; // ボタンを離したことを取りこぼした場合
        return false;
    }
    if (dragRow < 0) return false;

    int* target = (dragRow == 3) ? &N : (dragMax ? hi[dragRow] : lo[dragRow]);
    int v = xToValue(x, (dragRow == 3) ? N_max_val : lim[dragRow]);
    if (*target == v) return false;
    *target = v;
    return true;
}

void Trackbar::setColorSpace(BarColor space_) {
    space = space_;
}

cv::Scalar Trackbar::meanColor() const {
    std::vector<int> a = barValues(ch0_min, ch0_max, ch0_max_val, (space == BarColor::HSV) ? 2 : 8);
    std::vector<int> b = barValues(ch1_min, ch1_max, ch1_max_val, 8);
    std::vector<int> c = barValues(ch2_min, ch2_max, ch2_max_val, 8);
    cv::Mat colors((int)(a.size() * b.size()), (int)c.size(), CV_8UC3);   // 範囲の中の色を、すき間をあけて並べる
    for (int i = 0; i < (int)a.size(); i++)
        for (int j = 0; j < (int)b.size(); j++)
            for (int k = 0; k < (int)c.size(); k++)
                colors.at<cv::Vec3b>(i * (int)b.size() + j, k) = cv::Vec3b((space == BarColor::HSV) ? a[i] % 180 : a[i], b[j], c[k]);
    if (space == BarColor::HSV) cv::cvtColor(colors, colors, cv::COLOR_HSV2BGR);   // BGR に直してから、平均する
    return cv::mean(colors);
}

cv::Scalar Trackbar::lineColor() const {
    cv::Scalar c = meanColor();
    double top = std::max({c[0], c[1], c[2]});
    if (top <= 0) return cv::Scalar(255, 255, 255);
    return cv::Scalar(c[0] * 255 / top, c[1] * 255 / top, c[2] * 255 / top);
}

void Trackbar::setPanelZoom(double zoom_) {
    panelZoom = (zoom_ > 0) ? zoom_ : 1.0;
}

cv::Mat Trackbar::shownPanel() const {
    cv::Mat panel = renderPanel();
    if (panelZoom == 1.0) return panel;
    cv::Mat small;
    cv::resize(panel, small, cv::Size(), panelZoom, panelZoom, panelZoom < 1 ? cv::INTER_AREA : cv::INTER_LINEAR);
    return small;
}

// ---- 色のバーのウィンドウ ----
// 左側 : 上から、見出しの行（カメラの名前と、「copy camera0」のチェックの欄）、バー（名前の行と、3 本のバー）を、縦に並べる。
//        バーが 1 つだけのウィンドウ（Trackbar::createTrackbar() で作ったもの）には、見出しの行と、名前の行は付けない。
// 右側 : 範囲を決めている画像に、それぞれのバーの範囲に入った所の輪郭を重ねたもの（画像を受け取ったときだけ出る）。
namespace {
const int HEAD_H  = 40;            // 見出しの行の高さ
const int TITLE_H = 30;            // バーの名前の行の高さ
const int VIEW_W  = 640;           // 右側に出す画像の幅（これより大きい画像・小さい画像は、この幅に合わせる）
const int VIEW_PAD = 10;           // 右側の画像のまわりの余白
const int LEGEND_H = 26;           // 凡例の 1 行の高さ
const cv::Rect CHECK_BOX(150, 10, 20, 20); // チェックの欄の四角
const cv::Rect CHECK_AREA(140, 0, 220, HEAD_H);   // クリックを受け付ける範囲（四角と、右の文字）
bool insidePanelCode = false;      // ウィンドウの側から colorRange() を呼んでいる間は true（知らせを、もう一度受け取らないようにする）
}

class ColorPanel {
public:
    std::string window;                 // ウィンドウの名前
    std::string label;                  // 見出しに出す名前（空なら、見出しの行を付けない）
    bool showTitles = true;             // バーの名前の行を付けるか
    bool imageGiven = false;            // colorBarImage() で画像を渡されたことがあるか（あれば、colorRange() からの知らせは使わない）
    std::vector<Trackbar*> bars;        // このウィンドウに並べるバー
    std::vector<std::string> titles;    // バーの名前
    std::vector<int> order;             // 輪郭を描く順（バーの番号）。最後に動かしたバーが、いちばんうしろ（＝いちばん手前に描かれる）
    ColorPanel* source = nullptr;       // 値を写すもと（カメラ 0 のウィンドウ）。なければ nullptr
    std::vector<ColorPanel*> followers; // このウィンドウの値を写すことがあるウィンドウ
    bool copy = false;                  // チェックが入っていれば true
    double zoom = 0.7;                  // 表示する倍率
    int active = -1;                    // ドラッグ中のバーの番号。-1 はドラッグしていない
    cv::Mat left;                       // 左側（バー）の画像。値が変わったときだけ作り直す
    cv::Mat view;                       // 右側に出す画像（輪郭を描いたもの）。画像を受け取るまでは空
    double lastDrawn = 0;               // colorRange() からの知らせで、最後に描き直した時刻 [秒]

    cv::Scalar contourColor(int i) const { return bars[i]->lineColor(); }   // i 番のバーの、輪郭の色

    int headH() const { return label.empty() ? 0 : HEAD_H; }
    int titleH() const { return showTitles ? TITLE_H : 0; }
    int barH(int i) const { return ROW_H * ((bars[i]->N_max_val > 0) ? 4 : 3); }   // i 番のバーの高さ（N のバーがあれば 4 行）
    int blockTop(int i) const {                                                    // i 番のバーの、名前の行の上端
        int y = headH();
        for (int k = 0; k < i; k++) y += titleH() + barH(k);
        return y;
    }

    // 左側（見出しと、バー）を作り直す
    void renderLeft() {
        cv::Mat img(blockTop((int)bars.size()), PANEL_W, CV_8UC3, COL_BG);
        if (headH() > 0) drawText(img, label, 10, 27, COL_TEXT, 0.65);
        if (source) {
            cv::rectangle(img, CHECK_BOX, COL_TEXT, 1, cv::LINE_AA);
            if (copy) {
                cv::line(img, CHECK_BOX.tl() + cv::Point(4, 10), CHECK_BOX.tl() + cv::Point(9, 15), COL_SELECT, 2, cv::LINE_AA);
                cv::line(img, CHECK_BOX.tl() + cv::Point(9, 15), CHECK_BOX.tl() + cv::Point(16, 4), COL_SELECT, 2, cv::LINE_AA);
            }
            drawText(img, "copy " + source->label, CHECK_BOX.x + 30, 26, COL_TEXT, 0.55);
        }
        for (int i = 0; i < (int)bars.size(); i++) {
            int y0 = blockTop(i);
            if (showTitles) {
                cv::line(img, cv::Point(0, y0), cv::Point(PANEL_W, y0), COL_TRACK, 1);
                drawText(img, titles[i], 10, y0 + 22, COL_SELECT, 0.6);
            }
            cv::Mat area = img(cv::Rect(0, y0 + titleH(), PANEL_W, barH(i)));
            bars[i]->renderPanel().copyTo(area);
            if (copy) area.convertTo(area, -1, 0.45, 18);   // 写している間は、動かせないので、うすく描く
        }
        left = img;
    }

    void show() {
        if (bars.empty()) return;
        if (left.empty()) renderLeft();
        cv::Mat img = left;
        if (!view.empty()) {            // 右側に、画像と、凡例を並べる
            int h = std::max(left.rows, VIEW_PAD * 2 + view.rows + LEGEND_H * (int)bars.size());
            img = cv::Mat(h, PANEL_W + view.cols + VIEW_PAD * 2, CV_8UC3, COL_BG);
            left.copyTo(img(cv::Rect(0, 0, left.cols, left.rows)));
            cv::line(img, cv::Point(PANEL_W, 0), cv::Point(PANEL_W, h), COL_TRACK, 1);
            view.copyTo(img(cv::Rect(PANEL_W + VIEW_PAD, VIEW_PAD, view.cols, view.rows)));
            for (int i = 0; i < (int)bars.size(); i++) {   // 凡例 : 輪郭の色と、バーの名前
                int y = VIEW_PAD + view.rows + LEGEND_H * i + 18;
                cv::line(img, cv::Point(PANEL_W + VIEW_PAD + 4, y), cv::Point(PANEL_W + VIEW_PAD + 50, y), contourColor(i), 2, cv::LINE_AA);
                drawText(img, titles[i], PANEL_W + VIEW_PAD + 62, y + 5, COL_TEXT, 0.55);
            }
        }
        if (zoom != 1.0) cv::resize(img, img, cv::Size(), zoom, zoom, zoom < 1 ? cv::INTER_AREA : cv::INTER_LINEAR);
        cv::imshow(window, img);
    }

    // 画像を受け取り、それぞれのバーの範囲に入った所を、輪郭で囲んで、右側に出す。
    // image は、BGR の画像。hsv は、それを HSV に直したもの（なければ空でよい）。
    void setImage(cv::Mat image, cv::Mat hsv) {
        if (bars.empty() || image.empty() || image.type() != CV_8UC3) return;
        if (image.cols != VIEW_W) {     // 幅をそろえる（HSV の画像は、そろえたあとの画像から作り直す）
            cv::resize(image, image, cv::Size(VIEW_W, std::max(1, VIEW_W * image.rows / image.cols)), 0, 0, cv::INTER_AREA);
            hsv.release();
        }
        view = image.clone();
        insidePanelCode = true;
        for (int i : order) {           // 最後に動かしたバーを、最後に描く（いちばん手前になる）
            const Trackbar& b = *bars[i];
            cv::Mat src = image, mask;
            if (b.space == BarColor::HSV) {
                if (hsv.empty()) cv::cvtColor(image, hsv, cv::COLOR_BGR2HSV);
                src = hsv;
            }
            colorRange(src, mask, b.ch0_min, b.ch0_max, b.ch1_min, b.ch1_max, b.ch2_min, b.ch2_max);
            std::vector<std::vector<cv::Point>> contours;
            cv::findContours(mask, contours, cv::RETR_EXTERNAL, cv::CHAIN_APPROX_SIMPLE);
            cv::drawContours(view, contours, -1, contourColor(i), 2, cv::LINE_AA);
        }
        insidePanelCode = false;
        show();
    }

    // colorRange() が、src と、この範囲で呼ばれた。このウィンドウのバーの範囲と同じなら、src を右側に出す
    void rangeUsed(const cv::Mat& src, int a, int b, int c, int d, int e, int f) {
        if (imageGiven || src.type() != CV_8UC3) return;
        const Trackbar* hit = nullptr;
        for (const Trackbar* t : bars) {
            if (t->ch0_min == a && t->ch0_max == b && t->ch1_min == c && t->ch1_max == d && t->ch2_min == e && t->ch2_max == f) hit = t;
        }
        if (!hit) return;
        double now = (double)cv::getTickCount() / cv::getTickFrequency();
        if (now - lastDrawn < 0.05) return;   // 1 コマの中で何度も呼ばれるので、描き直すのは、0.05 秒に 1 回まで
        lastDrawn = now;
        if (hit->space == BarColor::HSV) {    // src は HSV の画像。表示のために、BGR に直す
            cv::Mat bgr;
            cv::cvtColor(src, bgr, cv::COLOR_HSV2BGR);
            setImage(bgr, src);
        } else {
            setImage(src, cv::Mat());
        }
    }

    // i 番のバーを、輪郭を描く順のいちばんうしろに移す
    void bringToFront(int i) {
        order.erase(std::remove(order.begin(), order.end(), i), order.end());
        order.push_back(i);
    }

    // 値を写すもとのウィンドウの、同じ名前のバーの値を写す。輪郭を描く順も、合わせる
    void copyFromSource() {
        if (!source) return;
        for (int i = 0; i < (int)bars.size(); i++) {
            for (int j = 0; j < (int)source->bars.size(); j++) {
                if (source->titles[j] != titles[i]) continue;
                Trackbar& to = *bars[i];
                const Trackbar& from = *source->bars[j];
                to.ch0_min = from.ch0_min; to.ch0_max = from.ch0_max;
                to.ch1_min = from.ch1_min; to.ch1_max = from.ch1_max;
                to.ch2_min = from.ch2_min; to.ch2_max = from.ch2_max;
                to.saveToFile();
            }
        }
        for (int j : source->order) {
            for (int i = 0; i < (int)bars.size(); i++) {
                if (titles[i] == source->titles[j]) bringToFront(i);
            }
        }
        left.release();
    }

    // followers のうち、チェックが入っているものに、値を写す
    void updateFollowers() {
        for (ColorPanel* f : followers) {
            if (f->copy) { f->copyFromSource(); f->show(); }
        }
    }

    void add(Trackbar* bar, const std::string& title) {
        bars.push_back(bar);
        titles.push_back(title);
        order.push_back((int)bars.size() - 1);
        left.release();
        if (copy) copyFromSource();
        updateFollowers();
        show();
        cv::setMouseCallback(window, onMouse, this);
    }

    void mouse(int event, int x, int y, int flags) {
        if (source && event == cv::EVENT_LBUTTONDOWN && CHECK_AREA.contains(cv::Point(x, y))) {
            copy = !copy;                 // チェックを入れる・外す
            if (copy) copyFromSource();
            active = -1;
            left.release();
            show();
            return;
        }
        if (copy) return;                 // 写している間は、バーを動かせない
        if (event == cv::EVENT_LBUTTONDOWN) {
            active = -1;
            for (int i = 0; i < (int)bars.size(); i++) {   // 押した所にあるバーをさがす（右側の画像の上や、名前の行では、何もしない）
                int top = blockTop(i) + titleH();
                if (x < PANEL_W && y >= top && y < top + barH(i)) active = i;
            }
        }
        if (active < 0) return;
        int i = active;
        if (event == cv::EVENT_LBUTTONUP || (event == cv::EVENT_MOUSEMOVE && !(flags & cv::EVENT_FLAG_LBUTTON))) active = -1;
        if (!bars[i]->handleMouse(event, x, y - blockTop(i) - titleH(), flags)) return;
        bars[i]->saveToFile();            // 変更のたびに保存する
        bringToFront(i);                  // 動かしたバーの輪郭を、いちばん手前にする
        left.release();
        show();
        updateFollowers();
    }

    static void onMouse(int event, int x, int y, int flags, void* userdata) {
        auto* self = static_cast<ColorPanel*>(userdata);
        self->mouse(event, cvRound(x / self->zoom), cvRound(y / self->zoom), flags);   // もとの大きさでの位置に直す
    }
};

namespace {
// 作ったウィンドウ（プログラムが終わるまで使い続けるので、解放しない）。名前は、ウィンドウの名前
std::map<std::string, ColorPanel*>& colorPanels() {
    static std::map<std::string, ColorPanel*> panels;
    return panels;
}
// window という名前のウィンドウ（なければ、create が true のときだけ作る）
ColorPanel* colorPanelOf(const std::string& window, bool create) {
    auto found = colorPanels().find(window);
    if (found != colorPanels().end()) return found->second;
    if (!create) return nullptr;
    ColorPanel* panel = new ColorPanel();
    panel->window = window;
    colorPanels()[window] = panel;
    return panel;
}
}

static void colorRangeUsed(const cv::Mat& src, int a, int b, int c, int d, int e, int f) {
    if (insidePanelCode) return;
    for (auto& p : colorPanels()) p.second->rangeUsed(src, a, b, c, d, e, f);
}

// バーが 1 つだけのウィンドウを作る（見出しの行と、名前の行は付けない）
void Trackbar::setupTrackbars() {
    ColorPanel* panel = colorPanelOf(name, true);
    if (!panel->bars.empty()) return;          // 同じ名前のウィンドウが、すでにある
    panel->showTitles = false;
    panel->zoom = panelZoom;
    panel->add(this, name);
}

// name という名前のバーを、1 つのウィンドウ（"color"）に、呼ばれた順に、縦に並べる
Trackbar& colorBar(const std::string& name, BarColor space) {
    static std::map<std::string, Trackbar*> bars;   // 作ったバー（プログラムが終わるまで使い続けるので、解放しない）
    auto it = bars.find(name);
    if (it != bars.end()) return *it->second;
    Trackbar* bar = new Trackbar();
    bar->setName(name);            // 保存するファイルは output/name.yml
    bar->setNMaxValue(0);          // 対象の数（N）のバーは出さない
    bar->setColorSpace(space);
    bar->setMaxValues((space == BarColor::HSV) ? 180 : 255, 255, 255);
    if (space == BarColor::BGR) bar->ch0_max = 255;   // BGR のときの、はじめの範囲（保存した値があれば、次の行で読み込まれる）
    bar->loadparameters();
    bars[name] = bar;
    colorPanelOf("color", true)->add(bar, name);
    return *bar;
}

Trackbar& colorBar(const std::string& name, int camera, BarColor space) {
    static std::map<std::pair<int, std::string>, Trackbar*> bars;   // 作ったバー（プログラムが終わるまで使い続けるので、解放しない）
    auto it = bars.find({camera, name});
    if (it != bars.end()) return *it->second;

    auto panelOf = [](int c) {
        ColorPanel* p = colorPanelOf("color_camera" + std::to_string(c), true);
        p->label = "camera" + std::to_string(c);
        return p;
    };
    ColorPanel* panel = panelOf(camera);
    if (camera != 0 && !panel->source) {      // カメラ 0 以外には、カメラ 0 の値を写すチェックの欄を付ける
        panel->source = panelOf(0);
        panel->source->followers.push_back(panel);
    }

    Trackbar* bar = new Trackbar();
    bar->setName(panel->label + "_" + name);   // 保存するファイルは output/camera0_origin.yml のようになる
    bar->setNMaxValue(0);                      // 対象の数（N）のバーは出さない
    bar->setColorSpace(space);
    bar->setMaxValues((space == BarColor::HSV) ? 180 : 255, 255, 255);
    if (space == BarColor::BGR) bar->ch0_max = 255;   // BGR のときの、はじめの範囲（保存した値があれば、下で読み込まれる）
    // カメラごとのファイルがまだなく、カメラを分ける前のファイル（output/name.yml）があるときは、その値から始める
    const std::string own = "output/" + bar->name + ".yml", shared = "output/" + name + ".yml";
    if (!std::filesystem::exists(own) && std::filesystem::exists(shared)) std::filesystem::copy_file(shared, own);
    bar->loadparameters();
    bars[{camera, name}] = bar;
    panel->add(bar, name);
    return *bar;
}

void colorBarImage(int camera, const cv::Mat& image) {
    ColorPanel* panel = colorPanelOf("color_camera" + std::to_string(camera), false);
    if (!panel) return;
    panel->imageGiven = true;
    panel->setImage(image, cv::Mat());
}

void Trackbar::createTrackbar(int a, int b, int c) {
    setMaxValues(a, b, c);
    setupTrackbars(); // 既に setIdentifiers() か setName() で name が決まっている前提
}

void Trackbar::createTrackbar(const std::string& name_,
                              int a, int b, int c) {
    setName(name_);
    setMaxValues(a, b, c);
    setupTrackbars();
}

void Cam_data::initFromCamID(const std::string& cam_id) {
    camID = cam_id;

    // 各 Trackbar に camID と role を設定
    ori.setIdentifiers(camID, "ori");
    oth.setIdentifiers(camID, "oth");
    tgt.setIdentifiers(camID, "tgt");

    // 設定をロード（ファイルが無ければ Trackbar 側で新規作成される前提の実装）
    ori.loadparameters();
    oth.loadparameters();
    tgt.loadparameters();
}

// 従来のコンストラクタ：IDを与えたら即初期化＆ロード
Cam_data::Cam_data(const std::string& cam_id) {
    initFromCamID(cam_id);
}

// 追加：デフォルトコンストラクタ（ロードしない）
Cam_data::Cam_data() = default;

// 追加：後からIDを与える
void Cam_data::setID(const std::string& cam_id) {
    initFromCamID(cam_id);
}

// ======================================================================
// カメラデータ操作（08/09/11 共通）
// ======================================================================

void add_camID_interface(std::vector<Cam_data>& cams, std::string dir){

    std::vector<std::string> setting_path = basic_processing::scan_filepath(dir, {"camera_setting"}, "");

    std::vector<std::vector<std::string>> datasheet = basic_processing::csvloader_str(setting_path[0]);

    int N = (int)datasheet[0].size()-1;
    cams.resize(N);

    for (int i = 0; i < N; i++) {
        cams[i].setID(datasheet[1][i+1]);
        cams[i].interface[0]=stod(datasheet[2][i+1]);
        cams[i].interface[1]=stod(datasheet[3][i+1]);
        cams[i].interface[2]=stod(datasheet[4][i+1]);
        cams[i].interface[3]=stod(datasheet[5][i+1]);
    }
}

std::string clean_num(const std::string& s) {
    auto is_valid_char = [](unsigned char c) {
        return std::isdigit(c) || c == '.' || c == '+' || c == '-' || c == 'e' || c == 'E';
    };

    std::string out;
    for (char c : s) {
        if (is_valid_char(c)) out += c;
    }
    return out;
}

void add_refpoints(std::vector<Cam_data>& cams, std::string dir){

    std::vector<std::string> ref_path = basic_processing::scan_filepath(dir, {"reference_points_near."}, "");

    std::vector<std::vector<std::string>> ref = basic_processing::csvloader_str(ref_path[0]);

    int N = (int)cams.size();
    for (int i = 1; i < (int)ref.size(); i++) {
        const std::vector<std::string>& row = ref[i];

        if (row.empty()) continue;
        if ((int)row.size() < 3 + 2 * N) continue;

        try {
            for (int j = 0; j < N; j++) {
                cv::Point2d pt2d(
                                 std::stod(clean_num(row[1 + 2*j])),
                                 std::stod(clean_num(row[2 + 2*j]))
                                 );

                cv::Point3d pt3d(
                                 std::stod(clean_num(row[1 + 2*N])),
                                 std::stod(clean_num(row[2 + 2*N])),
                                 std::stod(clean_num(row[3 + 2*N]))
                                 );

                cams[j].refpoint2d.push_back(pt2d);
                cams[j].refpoint3d.push_back(pt3d);
            }
        }
        catch (const std::exception& e) {
            std::cerr << "Warning: CSV row " << i
            << " is invalid (" << e.what() << "), skipped.\n";
            continue;
        }
    }
}

void add_refpoints_OPT_calib(std::vector<Cam_data>& cams, std::string dir){

    std::vector<std::string> ref_path = basic_processing::scan_filepath(dir, {"reference_points_far."}, "");

    std::vector<std::vector<std::string>> ref = basic_processing::csvloader_str(ref_path[0]);

    int N = (int)cams.size();
    for (int i = 1; i < (int)ref.size(); i++) {
        const std::vector<std::string>& row = ref[i];

        if (row.empty()) continue;
        if ((int)row.size() < 3 + 2 * N) continue;

        try {
            for (int j = 0; j < N; j++) {
                cv::Point2d pt2d(
                                 std::stod(clean_num(row[1 + 2*j])),
                                 std::stod(clean_num(row[2 + 2*j]))
                                 );

                cv::Point3d pt3d(
                                 std::stod(clean_num(row[1 + 2*N])),
                                 std::stod(clean_num(row[2 + 2*N])),
                                 std::stod(clean_num(row[3 + 2*N]))
                                 );

                cams[j].refpoint2d_opt.push_back(pt2d);
                cams[j].refpoint3d_opt.push_back(pt3d);
            }
        }
        catch (const std::exception& e) {
            std::cerr << "Warning: CSV row " << i
            << " is invalid (" << e.what() << "), skipped.\n";
            continue;
        }
    }
}

void add_ref_image(std::vector<Cam_data>& cams, std::string dir){

    // 対応拡張子（小文字・大文字両方を試す）。OpenCV imread が
    // 内容から自動判別するので、拡張子は単にファイル探索用。
    static const std::vector<std::string> kImageExts = {
        ".jpg", ".jpeg", ".png", ".tiff", ".tif", ".bmp",
        ".JPG", ".JPEG", ".PNG", ".TIFF", ".TIF", ".BMP"
    };

    for (int i = 0; i < (int)cams.size(); i++){
        std::string found_path;
        for (const auto& ext : kImageExts) {
            std::string imagename = std::to_string(i) + ext;
            std::vector<std::string> im_path = basic_processing::scan_filepath(
                dir + "/reference_data", {imagename}, "");
            if (!im_path.empty()) { found_path = im_path[0]; break; }
        }
        if (found_path.empty()) {
            std::cerr << "[add_ref_image] cam " << i
                      << ": no image found in " << dir
                      << "/reference_data (tried jpg/jpeg/png/tiff/tif/bmp)\n";
            continue;
        }
        cams[i].im_ref = imread(found_path);
        if (cams[i].im_ref.empty()) {
            std::cerr << "[add_ref_image] cam " << i
                      << ": imread failed for " << found_path << "\n";
            continue;
        }

        Mat im=cams[i].im_ref;
        // NEAR refpoint (refpoint2d) を描画
        for(int j=0;j<(int)cams[i].refpoint2d.size();j++){
            Point2d p2=cams[i].refpoint2d[j];
            Point3d p3=cams[i].refpoint3d[j];
            circle(im, p2, 5, Scalar(255,255,255), -1);
            putText(im,to_string(j),p2,
                    FONT_HERSHEY_SIMPLEX,1,Scalar(255,255,255),3);

            std::ostringstream x;
            x << std::fixed << std::setprecision(1) << p3.x;
            std::ostringstream y;
            y << std::fixed << std::setprecision(1) << p3.y;
            std::ostringstream z;
            z << std::fixed << std::setprecision(1) << p3.z;

            string point3d=x.str()+", "+y.str()+", "+z.str();
            putText(im,point3d,Point2d(p2.x,p2.y+30),
                    FONT_HERSHEY_SIMPLEX,1,Scalar(100,255,100),3);
        }
        // FAR refpoint (refpoint2d_opt) を NEAR と同様の様式で描画。
        // 歪み対応: raw im_ref に描画 → 後段の add_undistortedimages で画像と
        // 一緒に歪み補正されるので、表示される im_ref_undistorted 上では
        // 自動的に refpoint2d_opt_u 相当の位置に来る。
        for(int j=0;j<(int)cams[i].refpoint2d_opt.size();j++){
            Point2d p2=cams[i].refpoint2d_opt[j];
            Point3d p3=cams[i].refpoint3d_opt[j];
            circle(im, p2, 5, Scalar(255,255,255), -1);
            putText(im,to_string(j),p2,
                    FONT_HERSHEY_SIMPLEX,1,Scalar(255,255,255),3);

            std::ostringstream x;
            x << std::fixed << std::setprecision(1) << p3.x;
            std::ostringstream y;
            y << std::fixed << std::setprecision(1) << p3.y;
            std::ostringstream z;
            z << std::fixed << std::setprecision(1) << p3.z;

            string point3d=x.str()+", "+y.str()+", "+z.str();
            putText(im,point3d,Point2d(p2.x,p2.y+30),
                    FONT_HERSHEY_SIMPLEX,1,Scalar(100,255,100),3);
        }

    }
}

void add_cam_intrinsics(std::vector<Cam_data>& cams, std::string dir){
    std::string filename = "/cam_intrinsic_prameters_new.yml";
    for (int i = 0; i < (int)cams.size(); i++){
        std::string yml_dir = basic_processing::scan_filepath(
                                                              dir + "/cam_info", { "setting" + cams[i].camID }, "", 1, 0
                                                              )[0];

        std::string yml = yml_dir + filename;
        cv::FileStorage fs(yml, cv::FileStorage::READ);
        fs["cameraMatrix"] >> cams[i].cam_mat;
        fs["distCoeffs"]   >> cams[i].dist_coefs;
        fs.release();
    }
}

void add_newCameraMatrix(std::vector<Cam_data>& cams){
    for (auto& cam : cams) {

        cam.new_cam_mat = cv::getOptimalNewCameraMatrix(cam.cam_mat,
                                                        cam.dist_coefs,
                                                        cam.im_ref.size(),
                                                        0,
                                                        cam.im_ref.size(),
                                                        0);
    }
}

void add_undistortedimages(std::vector<Cam_data>& cams){
    for (auto& cam : cams) {

        cv::undistort(cam.im_ref,
                      cam.im_ref_undistorted,
                      cam.cam_mat,
                      cam.dist_coefs,
                      cam.new_cam_mat);
    }
}

void add_undistortedpoints(std::vector<Cam_data>& cams,
                           std::vector<cv::Point2d> Cam_data::* mbr_src,
                           std::vector<cv::Point2d> Cam_data::* mbr_dst){
    for (auto& cam : cams) {
        auto& pointsrc = cam.*mbr_src;

        if(pointsrc.size()>0){
            cv::undistortPoints(pointsrc, cam.*mbr_dst, cam.cam_mat, cam.dist_coefs, cv::noArray(), cam.new_cam_mat);
        }else{
            cam.*mbr_dst=pointsrc;
        }
    }
}

void apply_undistortion(std::vector<Cam_data>& cams){
    for (auto& cam : cams) {

        cam.new_cam_mat = cv::getOptimalNewCameraMatrix(
                                                                cam.cam_mat, cam.dist_coefs, cam.im_ref.size(), 0, cam.im_ref.size(), 0
                                                                );
        cv::undistort(cam.im_ref,
                      cam.im_ref_undistorted,
                      cam.cam_mat,
                      cam.dist_coefs,
                      cam.new_cam_mat);

        cv::undistortPoints(cam.refpoint2d, cam.refpoint2d_u, cam.cam_mat, cam.dist_coefs, cv::noArray(), cam.new_cam_mat);

        cv::undistortPoints(cam.refpoint2d_opt, cam.refpoint2d_opt_u, cam.cam_mat, cam.dist_coefs, cv::noArray(), cam.new_cam_mat);

        for(int j=0;j<(int)cam.refpoint2d_opt_u.size();j++){
            circle(cam.im_ref_undistorted, cam.refpoint2d_opt_u[j], 5, Scalar(255,255,255), -1);
            circle(cam.im_ref_undistorted, cam.refpoint2d_opt[j], 5, Scalar(15,255,25), -1);
            putText(cam.im_ref_undistorted,to_string(j),cam.refpoint2d_opt[j],
                    FONT_HERSHEY_SIMPLEX,1,Scalar(255,255,255),3);
        }

        for(int j=0;j<(int)cam.refpoint2d_opt.size();j++){
            circle(cam.im_ref, cam.refpoint2d_opt_u[j], 5, Scalar(255,255,255), -1);
            circle(cam.im_ref, cam.refpoint2d_opt[j], 5, Scalar(15,255,25), -1);
            putText(cam.im_ref_undistorted,to_string(j),cam.refpoint2d_opt[j],
                    FONT_HERSHEY_SIMPLEX,1,Scalar(255,255,255),3);
        }

    }
}

void add_RTvec(std::vector<Cam_data>& cams){
    for (auto& cam : cams) {

        bool success = cv::solvePnP(cam.refpoint3d,
                                    cam.refpoint2d,
                                    cam.cam_mat,
                                    cam.dist_coefs,
                                    cam.rvec,
                                    cam.tvec,
                                    false,
                                    cv::SOLVEPNP_ITERATIVE);

        if (!success) {
            std::cerr << "solvePnP failed!" << std::endl;
            std::exit(0);
        }

        cv::Mat R;
        cv::Rodrigues(cam.rvec, R);
        cv::Mat cameraPosition = -R.t() * cam.tvec;
        cam.cam_position = cv::Point3d(cameraPosition);
    }
}

void add_2d_3d_point(std::vector<Cam_data>& cams,
                     std::vector<cv::Point2d> Cam_data::* mbr_pt2,
                     std::vector<cv::Point3d> Cam_data::* mbr_pt3,
                     std::string dir,
                     std::string filename){

    std::vector<std::string> ref_path = basic_processing::scan_filepath(dir, {filename}, "");

    std::vector<std::vector<std::string>> ref = basic_processing::csvloader_str(ref_path[0]);

    int N = (int)cams.size();
    for (int i = 1; i < (int)ref.size(); i++) {
        const std::vector<std::string>& row = ref[i];

        if (row.empty()) continue;
        if ((int)row.size() < 3 + 2 * N) continue;

        try {
            for (int j = 0; j < N; j++) {
                auto& pt2 = cams[j].*mbr_pt2;
                auto& pt3 = cams[j].*mbr_pt3;

                cv::Point2d pt2d(
                                 std::stod(row[1 + 2*j]),
                                 std::stod(row[2 + 2*j])
                                 );

                cv::Point3d pt3d(
                                 std::stod(row[1 + 2*N]),
                                 std::stod(row[2 + 2*N]),
                                 std::stod(row[3 + 2*N])
                                 );

                pt2.push_back(pt2d);
                pt3.push_back(pt3d);
            }
        }
        catch (const std::exception& e) {
            std::cerr << "Warning: CSV row " << i
            << " is invalid (" << e.what() << "), skipped.\n";
            continue;
        }
    }
}

// per-cam CSV 形式（pointNo, u, v, X, Y, Z）から1台分だけ読み込む
void add_2d_3d_point_percam(Cam_data& cam,
                             std::vector<cv::Point2d> Cam_data::* mbr_pt2,
                             std::vector<cv::Point3d> Cam_data::* mbr_pt3,
                             const std::string& csv_path) {
    std::ifstream f(csv_path);
    if (!f.is_open()) {
        std::cerr << "add_2d_3d_point_percam: cannot open " << csv_path << "\n";
        return;
    }
    std::string line;
    std::getline(f, line); // ヘッダ行をスキップ
    while (std::getline(f, line)) {
        if (line.empty()) continue;
        std::stringstream ss(line);
        std::string token;
        std::vector<std::string> row;
        while (std::getline(ss, token, ',')) {
            token.erase(std::remove_if(token.begin(), token.end(),
                        [](unsigned char c){ return std::isspace(c) || c == '\r'; }),
                        token.end());
            row.push_back(token);
        }
        if ((int)row.size() < 6) continue;
        try {
            cv::Point2d pt2d(std::stod(row[1]), std::stod(row[2]));
            cv::Point3d pt3d(std::stod(row[3]), std::stod(row[4]), std::stod(row[5]));
            (cam.*mbr_pt2).push_back(pt2d);
            (cam.*mbr_pt3).push_back(pt3d);
        } catch (const std::exception& e) {
            std::cerr << "add_2d_3d_point_percam: parse error (" << e.what() << "), skipped\n";
        }
    }
}

std::vector<std::string> get_column(int column, std::string dir, std::string filename){

    std::vector<std::string> ref_path = basic_processing::scan_filepath(dir, {filename}, "");
    std::vector<std::vector<std::string>> ref = basic_processing::csvloader_str(ref_path[0]);

    vector<string> result;
    for (const auto& row:ref) {

        if (std::any_of(row.begin(), row.end(),
                          [](const std::string& cell) { return cell.empty(); })) {
              continue;
          }
        
        try {
            result.push_back(row[column]);
        } catch (const std::exception& e) {
            std::cerr << "Warning: CSV row  is invalid (" << e.what() << "), skipped.\n";
            continue;
        }

    }
    return result;
}

void add_2d_point(std::vector<Cam_data>& cams,
                  std::vector<cv::Point2d> Cam_data::* mbr_pt2,
                  std::string dir,
                  std::string filename){

    std::vector<std::string> ref_path = basic_processing::scan_filepath(dir, {filename}, "");

    std::vector<std::vector<std::string>> ref = basic_processing::csvloader_str(ref_path[0]);

    int N = (int)cams.size();
    for (int i = 1; i < (int)ref.size(); i++) {
        const std::vector<std::string>& row = ref[i];

        if (row.empty()) continue;

        try {
            for (int j = 0; j < N; j++) {
                auto& pt2 = cams[j].*mbr_pt2;

                cv::Point2d pt2d(
                                 std::stod(row[1 + 2*j]),
                                 std::stod(row[2 + 2*j])
                                 );

                pt2.push_back(pt2d);
            }
        }
        catch (const std::exception& e) {
            std::cerr << "Warning: CSV row " << i
            << " is invalid (" << e.what() << "), skipped.\n";
            continue;
        }
    }
}

void add_interface(std::vector<Cam_data>& cams,
                   std::array<double,4> Cam_data::* mbr_interface){
    for (auto& cam : cams){
        auto& interface = cam.*mbr_interface;

        interface[0] = 0.0; // a
        interface[1] = 1.0; // b
        interface[2] = 0.0; // c
        interface[3] = 0.0; // d
    }
}

// ======================================================================
// 屈折・レイ計算（08/09/11 共通） -- 内部ヘルパー
// ======================================================================

static inline cv::Point3d normalize(const cv::Point3d& v, double eps=1e-15){
    double n2 = v.dot(v);
    if (n2 < eps) return cv::Point3d(0,0,0);
    return v * (1.0 / std::sqrt(n2));
}

static inline double sin_between(const cv::Point3d& a, const cv::Point3d& b){
    double na = std::sqrt(a.dot(a)), nb = std::sqrt(b.dot(b));
    if(na < 1e-12 || nb < 1e-12) return 0.0;
    cv::Point3d c = a.cross(b);
    return std::sqrt(c.dot(c)) / (na*nb);
}

static inline cv::Point3d rotate_in_plane(const cv::Point3d& a, const cv::Point3d& b, double rad){
    cv::Point3d axis = a.cross(b);
    double n = std::sqrt(axis.dot(axis));
    if(n < 1e-12) return a;
    cv::Point3d k = axis * (1.0/n);
    double c = std::cos(rad), s = std::sin(rad);
    cv::Point3d kxa = k.cross(a);
    double kda = k.dot(a);
    return a*c + kxa*s + k*(kda*(1.0-c));
}

static inline std::vector<cv::Point3d> operator-(const cv::Point3d& v, const std::vector<cv::Point3d>& vs){
    std::vector<cv::Point3d> out; out.reserve(vs.size());
    for(const auto& e : vs) out.emplace_back(v - e);
    return out;
}
static inline std::vector<cv::Point3d> operator-(const std::vector<cv::Point3d>& a, const std::vector<cv::Point3d>& b){
    std::vector<cv::Point3d> out; out.reserve(a.size());
    for(size_t i=0; i<a.size(); ++i) out.emplace_back(a[i] - b[i]);
    return out;
}

// ======================================================================
// 屈折・レイ計算（08/09/11 共通） -- 本体
// ======================================================================

void add_Refracted_vector( std::vector<Cam_data>& cams,
                          cv::Point3d Cam_data::* mbr_from,
                          std::vector<cv::Point3d> Cam_data::* mbr_to,
                          std::vector<cv::Point3d> Cam_data::* mbr_dst,
                          double n1,
                          double n2
){
    for(auto& cam:cams){
         cv::Point3d normal={cam.interface[0], cam.interface[1], cam.interface[2]};
        auto& from = cam.*mbr_from;
        auto& to   = cam.*mbr_to;

        vector<cv::Point3d> vec_n1 = from - to;
        vector<cv::Point3d> vec_n2(vec_n1.size());

        for(int i=0; i<(int)vec_n1.size(); i++){
            cv::Point3d v1 = vec_n1[i];
            if(normal.dot(v1)>0){ normal = normal*(-1); }
            const double sin_n1 = sin_between(normal, v1);
            const double sin_n2 = sin_n1*n1/n2;
            if(sin_n1 > 1.0){
                cerr << "Total internal reflection occurred\n";
                vec_n1[i] = cv::Point3d(0,0,0);
                continue;
            }
            const double rad_n2 = asin(sin_n2);
            cv::Point3d v2 = rotate_in_plane(normal, -v1, rad_n2);
            const double sin_n2_check = sin_between(-normal, v2);
            vec_n2[i] = v2;
            cout << "normal:"<<normal << endl;
        }
        cam.*mbr_dst = vec_n2;
    }
}

void add_Refracted_vector( std::vector<Cam_data>& cams,
                          std::vector<cv::Point3d> Cam_data::* mbr_from,
                          std::vector<cv::Point3d> Cam_data::* mbr_to,
                          std::vector<cv::Point3d> Cam_data::* mbr_dst,
                          double n1,
                          double n2
){
    for(auto& cam:cams){
        cv::Point3d normal={cam.interface[0], cam.interface[1], cam.interface[2]};
        auto& from = cam.*mbr_from;
        auto& to   = cam.*mbr_to;

        vector<cv::Point3d> vec_n1 = from - to;
        vector<cv::Point3d> vec_n2(vec_n1.size());

        for(int i=0; i<(int)vec_n1.size(); i++){
            cv::Point3d v1 = vec_n1[i];
            if(normal.dot(v1)>0){ normal = normal*(-1); }

            const double sin_n1 = sin_between(normal, v1);
            const double sin_n2 = sin_n1*n1/n2;
            if(sin_n1 > 1.0){
                cerr << "Total internal reflection occurred\n";
                vec_n1[i] = cv::Point3d(0,0,0);
                continue;
            }
            const double rad_n2 = asin(sin_n2);
            cv::Point3d v2 = rotate_in_plane(normal, -v1, rad_n2);
            const double sin_n2_check = sin_between(-normal, v2);
            vec_n2[i] = v2;
            cout << "normal:"<<normal << endl;
        }
        cam.*mbr_dst = vec_n2;
    }
}

void add_Reversed_Refracted_vector( std::vector<Cam_data>& cams,
                                   std::vector<cv::Point3d> Cam_data::* mbr_from,
                                   std::vector<cv::Point3d> Cam_data::* mbr_to,
                                   std::vector<cv::Point3d> Cam_data::* mbr_dst,
                                   double n1,
                                   double n2
){
    for(auto& cam : cams){
        const cv::Point3d normal = {cam.interface[0], cam.interface[1], cam.interface[2]};
        auto& from = cam.*mbr_from;
        auto& to   = cam.*mbr_to;

        vector<cv::Point3d> vec_n2 = from - to;
        vector<cv::Point3d> vec_n1(vec_n2.size());

        for(int i=0; i<(int)vec_n2.size(); i++){
            cv::Point3d v2 = vec_n2[i];
            const double sin_n2 = sin_between(-normal, v2);
            const double sin_n1 = sin_n2 * n2 / n1;
            if(sin_n1 > 1.0){
                cerr << "Total internal reflection occurred\n";
                vec_n1[i] = cv::Point3d(0,0,0);
                continue;
            }
            const double rad_n1 = asin(sin_n1);
            cv::Point3d v1 = rotate_in_plane(normal, -v2, rad_n1);
            vec_n1[i] = v1;
            const double sin_check = sin_between(normal, v1);
            cout << "sin_n1_check=" << sin_check << endl;
        }
        cam.*mbr_dst = vec_n1;
    }
}

bool multiRayLeastSquares(
    const std::vector<cv::Point3d>& origins,
    const std::vector<cv::Point3d>& dirs,
    cv::Point3d& outX,
    double* rms
){
    const size_t n = std::min(origins.size(), dirs.size());
    if (n < 2) return false;

    cv::Matx33d A = cv::Matx33d::zeros();
    cv::Vec3d b(0,0,0);
    const cv::Matx33d I = cv::Matx33d::eye();

    for (size_t i=0; i<n; ++i){
        cv::Point3d d_unit = normalize(dirs[i]);
        if (d_unit.x==0.0 && d_unit.y==0.0 && d_unit.z==0.0) continue;
        cv::Vec3d d(d_unit.x, d_unit.y, d_unit.z);
        cv::Matx33d ddT(d[0]*d[0], d[0]*d[1], d[0]*d[2],
                        d[1]*d[0], d[1]*d[1], d[1]*d[2],
                        d[2]*d[0], d[2]*d[1], d[2]*d[2]);
        cv::Matx33d Pi = I - ddT;
        cv::Vec3d p(origins[i].x, origins[i].y, origins[i].z);
        A += Pi;
        b += Pi * p;
    }

    cv::Mat A_mat(3,3,CV_64F,(void*)A.val);
    cv::Mat b_mat(3,1,CV_64F);
    b_mat.at<double>(0)=b[0]; b_mat.at<double>(1)=b[1]; b_mat.at<double>(2)=b[2];
    cv::Mat x_mat;
    if (!cv::solve(A_mat, b_mat, x_mat, cv::DECOMP_SVD)) return false;

    cv::Vec3d x(x_mat.at<double>(0), x_mat.at<double>(1), x_mat.at<double>(2));
    outX = cv::Point3d(x[0], x[1], x[2]);

    if (rms){
        double sum2=0; size_t m=0;
        const cv::Matx33d I3 = cv::Matx33d::eye();
        for (size_t i=0; i<n; ++i){
            cv::Point3d d_unit = normalize(dirs[i]);
            if (d_unit.x==0.0 && d_unit.y==0.0 && d_unit.z==0.0) continue;
            cv::Vec3d d(d_unit.x, d_unit.y, d_unit.z);
            cv::Matx33d ddT(d[0]*d[0], d[0]*d[1], d[0]*d[2],
                            d[1]*d[0], d[1]*d[1], d[1]*d[2],
                            d[2]*d[0], d[2]*d[1], d[2]*d[2]);
            cv::Matx33d Pi = I3 - ddT;
            cv::Vec3d r = Pi * (x - cv::Vec3d(origins[i].x, origins[i].y, origins[i].z));
            sum2 += r.dot(r);
            ++m;
        }
        *rms = (m>0)? std::sqrt(sum2/m) : std::numeric_limits<double>::quiet_NaN();
    }
    return true;
}

void estimate_all_focus_points(
     std::vector<Cam_data>& cams,
    const std::vector<cv::Point3d> Cam_data::* mbr_ori,
    const std::vector<cv::Point3d> Cam_data::* mbr_dir,
          std::vector<cv::Point3d> Cam_data::* mbr_dst,
          std::vector<double>* rms_list
){
    std::vector<cv::Point3d> results;
    if (cams.empty()) return ;
    const size_t X = std::min((cams[0].*mbr_ori).size(), (cams[0].*mbr_dir).size());
    results.resize(X);
    if (rms_list) rms_list->resize(X);

    for (size_t j=0; j<X; ++j){
        std::vector<cv::Point3d> origins, dirs;
        origins.reserve(cams.size());
        dirs.reserve(cams.size());
        for (const auto& cam : cams){
            const auto& ori = cam.*mbr_ori;
            const auto& dir = cam.*mbr_dir;
            if (j < ori.size() && j < dir.size()){
                origins.push_back(ori[j]);
                dirs.push_back(dir[j]);
            }
        }
        cv::Point3d Xj; double rms;
        bool ok = multiRayLeastSquares(origins, dirs, Xj, &rms);
        results[j] = ok ? Xj : cv::Point3d(0,0,0);
        if (rms_list) (*rms_list)[j] = ok ? rms : std::numeric_limits<double>::quiet_NaN();
    }

    for(auto& cam:cams){
        cam.*mbr_dst =results;
    }
}

void estimate_reversed_focus_points(std::vector<Cam_data>& cams,
                                    const std::vector<cv::Point3d> Cam_data::* mbr_ori,
                                    const std::vector<cv::Point3d> Cam_data::* mbr_dir,
                                    cv::Point3d Cam_data::* mbr_dst){
    for (auto& cam : cams){
        cv::Point3d Xj; double rms;
        bool ok = multiRayLeastSquares(cam.*mbr_ori, cam.*mbr_dir, Xj, &rms);
        cam.*mbr_dst = ok ? Xj : cv::Point3d(0,0,0);
    }
}

// ======================================================================
// インターフェース交点・ホモグラフィ・誤差計算（08/09 共通）
// ======================================================================

static std::vector<cv::Point3d> tgtvector(Cam_data& cam,
                                          const std::vector<cv::Point2d> Cam_data::* mbr)
{
    const auto& pts2d = cam.*mbr;
    std::vector<cv::Point2d> normPoints;
    cv::undistortPoints(pts2d, normPoints, cam.cam_mat, cam.dist_coefs);

    std::vector<cv::Point3d> camPoints;
    camPoints.reserve(normPoints.size());
    for (const auto& p : normPoints)
        camPoints.emplace_back(p.x, p.y, 1.0);

    cv::Mat R;
    cv::Rodrigues(cam.rvec, R);
    std::vector<cv::Point3d> exportdata;
    exportdata.reserve(camPoints.size());
    for (const auto& pt : camPoints) {
        cv::Mat X_cam = cv::Mat(cv::Matx31d(pt.x, pt.y, pt.z));
        cv::Mat worldPt = R.t() * (X_cam - cam.tvec);
        exportdata.push_back(cv::Point3d(worldPt));
    }
    return exportdata;
}

static int intersectLinePlane(
    const cv::Point3d& from,
    const cv::Point3d& to,
    std::array<double,4> p,
    cv::Point3d& X,
    double* t_out = nullptr,
    double eps = 1e-12)
{
    const double a = p[0], b = p[1], c = p[2], d = p[3];
    const cv::Point3d dir = to - from;
    const double denom = a*dir.x + b*dir.y + c*dir.z;
    const double num   = d - (a*from.x + b*from.y + c*from.z);
    if (std::fabs(denom) < eps) {
        if (std::fabs(num) < eps) { X = from; if (t_out) *t_out = 0.0; return 2; }
        return 0;
    }
    const double t = num / denom;
    X = cv::Point3d(from.x + t*dir.x, from.y + t*dir.y, from.z + t*dir.z);
    if (t_out) *t_out = t;
    return 1;
}

void add_points_on_interface(
    std::vector<Cam_data>& cams,
    const std::vector<cv::Point2d> Cam_data::* mbr,
    std::vector<cv::Point3d> Cam_data::* mbr_dst)
{
    for (auto& cam : cams) {
        const cv::Point3d from = cam.cam_position;
        std::vector<cv::Point3d> to = tgtvector(cam, mbr);
        auto& interface_pts3d = cam.*mbr_dst;
        interface_pts3d.clear();
        interface_pts3d.reserve(to.size());
        for (const auto& tip : to) {
            cv::Point3d X; double t;
            if (intersectLinePlane(from, tip, cam.interface, X, &t) == 1 && t >= 0.0)
                interface_pts3d.push_back(X);
        }
    }
}

void add_transformMat(
    std::vector<Cam_data>& cams,
    cv::Mat Cam_data::* mbr_transformMat,
    std::vector<cv::Point2d> Cam_data::* mbr_ref2d,
    std::vector<cv::Point3d> Cam_data::* mbr_ref3d)
{
    for (auto& cam : cams) {
        std::vector<int> plane_axes, vertical_axis;
        for (int i = 0; i < 3; i++) {
            if (cam.interface[i] < 0.000001) plane_axes.push_back(i);
            else vertical_axis.push_back(i);
        }
        if (plane_axes.size() != 2) { cout << "axes search failed..." << endl; exit(0); }
        std::vector<cv::Point2d>& src = cam.*mbr_ref2d;
        std::vector<cv::Point2d> dist;
        for (auto r3d : cam.*mbr_ref3d) {
            double* data = &r3d.x;
            dist.push_back(cv::Point2d(data[plane_axes[0]], data[plane_axes[1]]));
        }
        cam.*mbr_transformMat = cv::findHomography(src, dist, 0);
    }
}

void add_points_on_interface2(
    std::vector<Cam_data>& cams,
    const std::vector<cv::Point2d> Cam_data::* mbr,
    std::vector<cv::Point3d> Cam_data::* mbr_dst,
    const cv::Mat Cam_data::* mbr_transformMat,
    const std::array<double,4> Cam_data::* mbr_interface)
{
    for (auto& cam : cams) {
        const auto& src = cam.*mbr;
        const auto& interface = cam.*mbr_interface;
        const auto& transformmat = cam.*mbr_transformMat;
        auto& interface_pts3d = cam.*mbr_dst;
        if (src.size() < 1) continue;
        std::vector<cv::Point2d> dst;
        cv::perspectiveTransform(src, dst, transformmat);
        cout << "checkpoint:787" << endl;
        for (auto dist : dst) {
            double* data = &dist.x;
            cout << "x:" << data[0] << ", \ty:" << data[1] << endl;
            std::vector<double> dst3d;
            int k = 0;
            for (int i = 0; i < 3; i++) {
                if (interface[i] < 0.000001) { dst3d.push_back(data[k]); k++; }
                else dst3d.push_back(interface[3]);
            }
            interface_pts3d.push_back(cv::Point3d(dst3d[0], dst3d[1], dst3d[2]));
        }
    }
}

std::vector<double> calcError(std::vector<cv::Point3d> tgt_p, std::vector<cv::Point3d> base_p){
    vector<vector<double>> tgt  = convert_array(tgt_p);
    vector<vector<double>> base = convert_array(base_p);
    vector<double> error, errorlist;
    for (int i = 0; i < (int)tgt.size(); i++) {
        double error_abs = 0.0;
        for (int j = 0; j < 3; j++)
            error_abs += pow((tgt[i][j+1] - base[i][j+1]), 2.0);
        errorlist.push_back(sqrt(error_abs));
    }
    auto iter = max_element(errorlist.begin(), errorlist.end());
    size_t index = std::distance(errorlist.begin(), iter);
    double mean = accumulate(errorlist.begin(), errorlist.end(), 0.0) / errorlist.size();
    error.push_back(mean);
    error.push_back(*iter);
    error.push_back((double)index);
    cout << "error_mean:" << error[0] << endl;
    cout << "error_max:"  << error[1] << endl;
    cout << "error_max_index:" << error[2] << endl;
    return error;
}

// ======================================================================
// カメラスタンバイ（08/09/11 共通）
// ======================================================================
void standbyCamera(std::vector<Cam_data>& camera, double *n, std::string dir, std::string dset_path){
    add_camID_interface(camera, dset_path);
    add_cam_intrinsics(camera, dir);
    add_2d_3d_point(camera,&Cam_data::refpoint2d, &Cam_data::refpoint3d,
                    dset_path,"reference_points_near.");
    add_2d_3d_point(camera, &Cam_data::refpoint2d_opt, &Cam_data::refpoint3d_opt,
                    dset_path,"reference_points_far.");

    add_ref_image(camera, dset_path);
    add_newCameraMatrix(camera);
    add_undistortedimages(camera);
    add_undistortedpoints(camera,&Cam_data::refpoint2d,&Cam_data::refpoint2d_u);
    add_undistortedpoints(camera,&Cam_data::refpoint2d_opt,&Cam_data::refpoint2d_opt_u);
    add_RTvec(camera);

    add_transformMat(camera,&Cam_data::transmat,
                     &Cam_data::refpoint2d_u,
                     &Cam_data::refpoint3d);
    add_points_on_interface2(camera,
                             &Cam_data::refpoint2d_opt_u,
                             &Cam_data::ref_on_interface,
                             &Cam_data::transmat,
                             &Cam_data::interface);
    add_Refracted_vector(camera,
                         &Cam_data::refpoint3d_opt,
                         &Cam_data::ref_on_interface,
                         &Cam_data::reversed_refractedRayDirs,
                         n[1],n[0]);

    estimate_reversed_focus_points(camera,
                                   &Cam_data::ref_on_interface,
                                   &Cam_data::reversed_refractedRayDirs,
                                   &Cam_data::cam_position_opt);

    add_Refracted_vector(camera,
                         &Cam_data::cam_position_opt,
                         &Cam_data::ref_on_interface,
                         &Cam_data::refractedRayDirs,
                         n[0], n[1]);

    std::vector<double> rms_list;
    estimate_all_focus_points(camera,
                                                              &Cam_data::ref_on_interface,
                                                              &Cam_data::refractedRayDirs,
                                                               &Cam_data::refpoint3d_estimated,
                                                              &rms_list);

    for (size_t j = 0; j < camera[0].refpoint3d_estimated.size(); ++j) {
        std::cout << "focus[" << j << "] = " << camera[0].refpoint3d_estimated[j]
        << " (RMS=" << rms_list[j] << ")\n";
    }

    vector<double> error=calcError(camera[0].refpoint3d_estimated,
                                   camera[0].refpoint3d_opt);
    std::vector<cv::Point3d> cam_positions;
    cam_positions.reserve(camera.size());
    for (const auto& c : camera) cam_positions.push_back(c.cam_position_opt);
    csvwriter_report(convert_array(camera[0].refpoint3d_estimated),
                     error, dset_path+"/reference_data/precision_report.csv",
                     cam_positions,
                     "Refpoint validation: ray-intersection (target-mode-independent)");
}

void csvwriter_report(vector<vector<double>> data, vector<double> data2, string filename,
                      vector<cv::Point3d> cam_positions, string mode_label){
    ofstream ofs(filename);
    if (!mode_label.empty()) {
        // mode_label は呼び出し側が "# " 以降のフルテキストを提供する
        ofs << "# " << mode_label << endl;
    }
    ofs <<"cornerNo."<<","<<"x"<<","<<"y"<<","<<"z"<<endl;
    for (int i = 0; i < (int)data.size(); i++){
        ofs << to_string(i) << ",";
        for (int j = 0; j < (int)data[0].size(); j++){
            ofs << (double)data[i][j];
            if(j != (int)data[0].size()-1) ofs << ",";
        }
        ofs << endl;
    }
    ofs << endl << "," << endl << endl;
    ofs << "mean Error" << "," << "max Error" << "," << "max Index" << endl;
    for (int i = 0; i < (int)data2.size(); i++){
        ofs << (double)data2[i] << ",";
    }
    ofs << endl << "," << endl << endl;

    // カメラ位置（cam_position_opt）— PnP/3D 推定の検証用
    if (!cam_positions.empty()) {
        ofs << "camNo.,x,y,z" << endl;
        for (int i = 0; i < (int)cam_positions.size(); i++) {
            ofs << i << ","
                << cam_positions[i].x << ","
                << cam_positions[i].y << ","
                << cam_positions[i].z << endl;
        }
        ofs << endl << "," << endl << endl;
    }
}
