// ============================================================
// day2_2_camera_check — カメラの番号と、使える解像度を調べる（2 日目 #3 実践 B の手順 1）
//
// していること
//   1. カメラの番号 0〜4 を順に開いて、使えるカメラを探す
//   2. 見つけたカメラごとに、候補の解像度を設定して、実際にその大きさになるかを確かめる
//   3. 使えるいちばん大きい解像度で 30 コマ撮り、1 秒あたりのコマ数（フレームレート）を測る
//   4. 最後の 1 コマを、output フォルダに画像として保存する
//
// 結果はターミナルに表示される。ここで調べた番号と解像度を、day2_3_live_tracking で使う。
// 使えない番号を開こうとしたときに OpenCV が出す英語のメッセージは、無視してよい。
//
// もとにしたもの: 配布環境の 03_check_camera.cpp
// ============================================================
#include "opencv_all.hpp"
#include <algorithm>
#include <filesystem>
#include <iostream>
#include <string>
#include <utility>
#include <vector>

namespace {

const int MAX_CAMERA_ID = 4;   // 調べるカメラの番号の上限
const int TEST_FRAMES = 30;    // フレームレートを測るために撮るコマ数

// 確かめる解像度の候補（幅, 高さ）
const std::vector<std::pair<int, int>> CANDIDATES = {
    {320, 240}, {640, 480}, {800, 600}, {1280, 720}, {1920, 1080}
};

}  // namespace

int main() {
    std::cout << "=== カメラの確認 ===" << std::endl;
    std::filesystem::create_directories("output");
    int foundCameras = 0;

    for (int id = 0; id <= MAX_CAMERA_ID; ++id) {
        cv::VideoCapture cap(id);
        if (!cap.isOpened()) continue;
        ++foundCameras;
        std::cout << std::endl << "カメラ " << id << " が使えます。" << std::endl;

        // 候補の解像度を設定し、実際にその大きさになったものを記録する
        std::vector<std::pair<int, int>> supported;
        for (const auto& [width, height] : CANDIDATES) {
            cap.set(cv::CAP_PROP_FRAME_WIDTH, width);
            cap.set(cv::CAP_PROP_FRAME_HEIGHT, height);
            const int actualWidth = static_cast<int>(cap.get(cv::CAP_PROP_FRAME_WIDTH));
            const int actualHeight = static_cast<int>(cap.get(cv::CAP_PROP_FRAME_HEIGHT));
            if (actualWidth == width && actualHeight == height) supported.emplace_back(width, height);
        }
        std::cout << "  使える解像度: ";
        for (const auto& [width, height] : supported) std::cout << width << "x" << height << "  ";
        std::cout << std::endl;
        if (supported.empty()) continue;

        // いちばん大きい解像度で撮り、フレームレートを測る
        const auto [bestWidth, bestHeight] = supported.back();
        cap.set(cv::CAP_PROP_FRAME_WIDTH, bestWidth);
        cap.set(cv::CAP_PROP_FRAME_HEIGHT, bestHeight);

        cv::Mat frame;
        for (int i = 0; i < 5; ++i) cap.read(frame);   // 撮り始めの数コマは、明るさの調整中なので捨てる
        cv::TickMeter timer;
        timer.start();
        int count = 0;
        for (int i = 0; i < TEST_FRAMES; ++i) {
            if (cap.read(frame) && !frame.empty()) ++count;
        }
        timer.stop();
        if (count == 0) {
            std::cout << "  画像を取得できませんでした。" << std::endl;
            continue;
        }
        const double fps = count / timer.getTimeSec();
        std::cout << "  " << bestWidth << "x" << bestHeight << " での実測: 1 秒あたり " << cv::format("%.1f", fps)
                  << " コマ（1 コマあたり " << cv::format("%.1f", 1000.0 / fps) << " ms）" << std::endl;

        const std::string filename = cv::format("output/camera%d_%dx%d.jpg", id, bestWidth, bestHeight);
        cv::imwrite(filename, frame);
        std::cout << "  1 コマを保存しました: " << filename << std::endl;
    }

    if (foundCameras == 0) {
        std::cout << "使えるカメラがありません。カメラの接続と、カメラの使用許可を確認してください。" << std::endl;
        return 1;
    }
    return 0;
}
