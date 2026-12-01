// opencv_all.hpp — OpenCV 4 / 5 のどちらでもビルドできるようにするための共通ヘッダ
//
// この講義のプログラムは、OpenCV を読み込むとき <opencv2/opencv.hpp> ではなく、このファイルを読み込む。
//
// 理由: OpenCV 5 では、カメラの姿勢推定・座標変換などの関数（Rodrigues, solvePnP, findHomography,
// undistortPoints, moments など）が新しい geometry モジュールに移った。ところが OpenCV 5.0 の
// opencv2/opencv.hpp は geometry モジュールを読み込まないため、これらが「見つからない」エラーになる。
// ここで geometry.hpp を追加で読み込んで補う。OpenCV 4 では何もしない。
#pragma once
#include <opencv2/opencv.hpp>

#if CV_VERSION_MAJOR >= 5
  #if __has_include(<opencv2/geometry.hpp>)
    #include <opencv2/geometry.hpp>
  #endif
  #if __has_include(<opencv2/calib.hpp>)
    #include <opencv2/calib.hpp>
  #endif
#else
  #include <opencv2/calib3d.hpp>
#endif
