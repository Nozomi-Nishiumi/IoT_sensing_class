// iot_net — 同じ Wi-Fi につないだ PC どうしで、カメラの計測の結果を送り合う。使い方は、iot_net.hpp のはじめに書いてある。
// Windows と、Mac・Linux とで、通信の関数の名前や型が少しちがう。そのちがいを、このファイルの中に閉じ込めてある。
#ifdef _WIN32
#include <winsock2.h>          // Windows の通信の関数（ほかの Windows のヘッダより、先に読み込む）
#include <ws2tcpip.h>
typedef int socklen_t_;
#else
#include <arpa/inet.h>
#include <fcntl.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>
typedef socklen_t socklen_t_;
#endif
#include "iot_net.hpp"
#include <cstring>
#include <sstream>

using namespace std;

namespace {
const char* HEADER = "IOTCAM1";    // 1 行のはじめに付ける目印（ほかの通信と、まちがえないため。形式を変えたら、数字を増やす）

void closeSocket(long long s)
{
#ifdef _WIN32
    closesocket((SOCKET)s);
#else
    close((int)s);
#endif
}
}  // namespace

string encodeCamMessage(const CamMessage& m)
{
    ostringstream out;
    out.precision(6);
    out << HEADER << ' ' << (m.name.empty() ? "noname" : m.name) << ' ' << m.count << ' ' << (m.solved ? 1 : 0);
    for (double v : m.position) out << ' ' << v;
    for (double v : m.R) out << ' ' << v;
    out << ' ' << m.fx << ' ' << m.fy << ' ' << m.cx << ' ' << m.cy << ' ' << m.width << ' ' << m.height << ' ' << (m.hasRay ? 1 : 0);
    for (double v : m.direction) out << ' ' << v;
    return out.str();
}

bool decodeCamMessage(const string& line, CamMessage& m)
{
    istringstream in(line);
    string header;
    int solved = 0, hasRay = 0;
    in >> header >> m.name >> m.count >> solved;
    if (header != HEADER) return false;
    for (double& v : m.position) in >> v;
    for (double& v : m.R) in >> v;
    in >> m.fx >> m.fy >> m.cx >> m.cy >> m.width >> m.height >> hasRay;
    for (double& v : m.direction) in >> v;
    if (in.fail()) return false;   // 数が足りない、数字でないものが混ざっている、など
    m.solved = (solved != 0);
    m.hasRay = (hasRay != 0);
    return true;
}

string hostName()
{
#ifdef _WIN32
    WSADATA data;
    WSAStartup(MAKEWORD(2, 2), &data);
#endif
    char name[256] = "";
    gethostname(name, sizeof(name) - 1);
    string s(name);
    s = s.substr(0, s.find('.'));                      // "pc.local" のような名前は、はじめの部分だけを使う
    for (char& c : s) if (c == ' ' || c == '\t') c = '_';
    return s.empty() ? "pc" : s;
}

IotLink::IotLink() {}

IotLink::~IotLink()
{
    if (sock >= 0) closeSocket(sock);
}

bool IotLink::open(int portNumber)
{
#ifdef _WIN32
    WSADATA data;
    if (WSAStartup(MAKEWORD(2, 2), &data) != 0) { lastError = "WSAStartup に失敗しました"; return false; }
#endif
    port = portNumber;
    long long s = (long long)socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (s < 0) { lastError = "通信の口（ソケット）を作れません"; return false; }
    int yes = 1;
    setsockopt((int)s, SOL_SOCKET, SO_BROADCAST, (const char*)&yes, sizeof(yes));   // 全員あて（ブロードキャスト）に送ることを、許可する
    setsockopt((int)s, SOL_SOCKET, SO_REUSEADDR, (const char*)&yes, sizeof(yes));   // 同じ PC の中で、2 つ以上のプログラムが、同じ番号で待てるようにする
#ifdef SO_REUSEPORT
    setsockopt((int)s, SOL_SOCKET, SO_REUSEPORT, (const char*)&yes, sizeof(yes));
#endif
    sockaddr_in address;
    memset(&address, 0, sizeof(address));
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = htonl(INADDR_ANY);       // どのネットワークから届いたものも、受け取る
    address.sin_port = htons((unsigned short)port);
    if (::bind((int)s, (sockaddr*)&address, sizeof(address)) != 0) {
        lastError = "ポート " + to_string(port) + " で待てません（ほかのプログラムが使っているかもしれません）";
        closeSocket(s);
        return false;
    }
    // 届いていないときに、待たずに戻るようにする
#ifdef _WIN32
    u_long nonBlocking = 1;
    ioctlsocket((SOCKET)s, FIONBIO, &nonBlocking);
#else
    fcntl((int)s, F_SETFL, fcntl((int)s, F_GETFL, 0) | O_NONBLOCK);
#endif
    sock = s;
    return true;
}

void IotLink::addDestination(const string& ip)
{
    destinations.push_back(ip);
}

bool IotLink::send(const CamMessage& message)
{
    if (sock < 0) { lastError = "open() が済んでいません"; return false; }
    string line = encodeCamMessage(message);
    vector<string> to = destinations;
    to.push_back("255.255.255.255");                   // 同じネットワークの全員
    bool sent = false;
    for (const string& ip : to) {
        sockaddr_in address;
        memset(&address, 0, sizeof(address));
        address.sin_family = AF_INET;
        address.sin_port = htons((unsigned short)port);
        if (inet_pton(AF_INET, ip.c_str(), &address.sin_addr) != 1) { lastError = "IP アドレスの書き方が正しくありません: " + ip; continue; }
        long long n = sendto((int)sock, line.c_str(), (int)line.size(), 0, (sockaddr*)&address, sizeof(address));
        if (n == (long long)line.size()) sent = true;
        else lastError = ip + " に送れません（ネットワークにつながっていないかもしれません）";
    }
    return sent;
}

bool IotLink::receive(CamMessage& message, string* from)
{
    if (sock < 0) return false;
    char buffer[2048];
    while (1) {
        sockaddr_in address;
        socklen_t_ length = sizeof(address);
        long long n = recvfrom((int)sock, buffer, sizeof(buffer) - 1, 0, (sockaddr*)&address, &length);
        if (n <= 0) return false;                      // 届いているものが、もうない
        buffer[n] = '\0';
        if (!decodeCamMessage(buffer, message)) continue;   // 形式のちがうもの（ほかのプログラムの通信など）は、読み飛ばす
        if (from) {
            char text[64] = "";
            inet_ntop(AF_INET, &address.sin_addr, text, sizeof(text));
            *from = text;
        }
        return true;
    }
}
