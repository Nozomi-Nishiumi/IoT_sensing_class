// ============================================================
// iot_net — 同じ Wi-Fi につないだ PC どうしで、カメラの計測の結果を送り合う（day3_6_iot_cam・day3_6_iot_viewer で使う）
//
// しくみ
//   UDP という、手紙を投げるような通信を使う。相手とつなぐ手続きがなく、送る側は、あて先を書いて送るだけである。
//   あて先を「同じネットワークの全員」（ブロードキャスト。255.255.255.255）にすると、同じ Wi-Fi の全員に届く。
//   受ける側は、決まった番号（ポート）で待っていれば、届いたものを受け取れる。相手の IP アドレスを知らなくてよい。
//   UDP は、届かなかった手紙を送り直さない。計測の結果は、次々に新しいものを送るので、1 通なくなっても困らない。
//
// 送るもの（CamMessage）
//   1 台のカメラの、1 コマぶんの結果。文字（数字を空白で区切った 1 行）にして送る。
//   中身は、カメラの名前、カメラの位置と向き、対象へ向かう光線の向きである。画像は送らない。
//
// 使い方
//   IotLink link;
//   link.open();                 // 通信を始める（送るのにも、受けるのにも、はじめに 1 回）
//   link.send(message);          // 送る
//   while (link.receive(message)) { ... }   // 届いているものを、全部受け取る（届いていなければ、すぐに false が返る）
//
// 届かないとき
//   ・Windows では、はじめて実行したときに、通信を許可するかどうかを聞かれる。「許可」を選ぶ。
//   ・大学などの Wi-Fi は、PC どうしの通信を止めていることがある。そのときは、自分たちで用意した Wi-Fi（ルーターや、スマホのテザリング）につなぐ。
//   ・ブロードキャストが届かない Wi-Fi では、addDestination() で、相手の IP アドレスを足す。
// ============================================================
#pragma once
#include <string>
#include <vector>

// 1 台のカメラの、1 コマぶんの結果（世界座標の単位は cm）
struct CamMessage {
    std::string name;              // カメラの名前（PC ごとに、ちがう名前にする。空白は使えない）
    int count = 0;                 // 何通目か（送るたびに 1 増える）
    bool solved = false;           // カメラの位置と向きが、求まっているか
    double position[3] = {0, 0, 0};                        // カメラの位置（世界座標）
    double R[9] = {1, 0, 0, 0, 1, 0, 0, 0, 1};             // 世界座標をカメラ座標に直す回転の行列（3 行 3 列を、1 行目から順に並べたもの）
    double fx = 0, fy = 0, cx = 0, cy = 0;                 // カメラ行列 K の中身（カメラの形を描くのに使う）
    int width = 0, height = 0;                             // 画像の大きさ [画素]
    bool hasRay = false;           // 対象が見つかって、光線の向きが求まっているか
    double direction[3] = {0, 0, 0};                       // 対象へ向かう光線の向き（世界座標）
};

// CamMessage を、送るための 1 行の文字にする／届いた 1 行を、CamMessage に戻す（戻せなかったときは false）
std::string encodeCamMessage(const CamMessage& message);
bool decodeCamMessage(const std::string& line, CamMessage& message);

// この PC の名前（カメラの名前の、はじめの値に使う）
std::string hostName();

// 通信の窓口
class IotLink {
public:
    IotLink();
    ~IotLink();
    // 通信を始める。port は、送る側と受ける側で同じ番号にする。失敗したら false を返し、理由を lastError に入れる
    bool open(int port = 50506);
    // 送り先を足す（"192.168.1.23" のような IP アドレス）。足さなくても、同じ Wi-Fi の全員（ブロードキャスト）には送る
    void addDestination(const std::string& ip);
    // 送る。1 つでも送り先に出せたら true
    bool send(const CamMessage& message);
    // 届いているものを 1 つ受け取る。届いていなければ、待たずに false を返す。from には、送ってきた PC の IP アドレスが入る
    bool receive(CamMessage& message, std::string* from = nullptr);
    std::string lastError;         // 最後に起きたエラーの説明

private:
    long long sock = -1;           // 通信の口（ソケット）の番号
    int port = 0;
    std::vector<std::string> destinations;
};
