#include <iostream>
#include <string>
#include <sys/socket.h> // Linux 网络编程核心头文件
#include <netinet/in.h> // 包含 sockaddr_in 结构体
#include <unistd.h>     // 包含 close() 函数
#include <arpa/inet.h>  // 包含 inet_pton() 函数
#include <cstring>
#include <nlohmann/json.hpp> // JSON 库

using json = nlohmann::json;

int main(){
    
    json req;

    //1 组装RPC请求
    req["method"] = "plan_cleaning_route";
    req["params"]["area_id"] = "Clean-Room-AREA-001";

    //2 序列化 把立体的json对象，拍扁为走网络的字符串
    std::string req_str = req.dump();
    std::cout << "客户端准备发送的数据:" << req_str << std::endl;

    //todo: 3 创建 Socket 连接服务器
    int sock = socket(AF_INET, SOCK_STREAM, 0);
    if (sock == -1) {
        std::cerr << "Socket 创建失败!" << std::endl;
        return -1;
    }

    sockaddr_in server_addr;
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(8888);

    if (inet_pton(AF_INET, "127.0.0.1", &server_addr.sin_addr) <= 0) {
        std::cerr << "无效的地址!" << std::endl;
        return -1;
    }


    //todo: 4 连接服务器
    if (connect(sock, (struct sockaddr*)&server_addr, sizeof(server_addr)) < 0) {
        std::cerr << "连接服务器失败!" << std::endl;
        return -1;
    }

    std::cout << "成功连接到服务器!" << std::endl;

    //todo: 5 发送数据
    // send(sock, req_str.c_str(), req_str.size(), 0);
    // std::cout << "指令发送成功，等待天车系统调度中心响应..." << std::endl;
    // 计算数据长度 转换成网络字节序
    //uint32_t 是精确的无符号 32位整数类型，确保在不同平台上具有相同的大小
    uint32_t data_length = htonl(req_str.size());
    uint32_t net_len = htonl(data_length);

    std::cout << "准备发送包头 (数据长度): " << data_len << " 字节" << std::endl;

    // 先发送包头
    if (send(sock, &net_len, sizeof(net_len), 0) != sizeof(net_len)) {
        std::cerr << "发送包头失败!" << std::endl;
        close(sock);
        return -1;
    }
    std::cout << "包头发送成功!" << std::endl;

    // 再发送数据
    if (send(sock, req_str.c_str(), req_str.size(), 0) != (ssize_t)req_str.size()) {
        std::cerr << "发送数据失败!" << std::endl;
        close(sock);    
    }
    std::cout << "数据发送成功，等待服务器响应..." << std::endl;

    // todo: 6 接收服务器响应
    // char buffer[1024] = {0};
    // read(sock,buffer,1024);
    // std::cout << "收到服务器响应: " << buffer << std::endl;

    // 先读取包头，知道数据长度
    uint32_t resp_len_net{0};
    int header_bytes = read(sock, &resp_len_net, sizeof(resp_len_net));

    if (header_bytes != sizeof(resp_len_net)) {
        std::cerr << "读取包头失败!" << std::endl;
        close(sock);
        return -1;
    }

    // 将网络字节序转换回主机字节序，得到数据长度
    uint32_t resp_len = ntohl(resp_len_net);
    std::cout << "预计接收数据长度: " << resp_len << " 字节" << std::endl;

    // 根据长度读取数据
    std::string resp_buffer;
    resp_buffer.resize(resp_len); // 调整字符串大小以容纳数据
    size_t total_bytes_read = 0;
    while (total_bytes_read < resp_len) {
        int bytes_read = read(sock, &resp_buffer[total_bytes_read], resp_len - total_bytes_read);
        if (bytes_read < 0) {
            std::cerr << "读取数据失败!" << std::endl;
            close(sock);
            return -1;
        }
        total_bytes_read += bytes_read;
    }

    std::cout << "收到服务器响应: " << resp_buffer << std::endl;

    close(sock);

    return 0;
}
