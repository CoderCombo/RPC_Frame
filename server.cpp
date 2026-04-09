#include <iostream>
#include <cstring>
#include <sys/socket.h> // Linux 网络编程核心头文件
#include <netinet/in.h> // 包含 sockaddr_in 结构体
#include <unistd.h>     // 包含 close() 函数
#include <nlohmann/json.hpp> // JSON 库
#include <unordered_map>
#include <functional>
#include <thread>
#include <chrono>

using json = nlohmann::json;

using RpcFunction = std::function<json(const json&)>;

std::unordered_map<std::string, RpcFunction> service_registry;

//业务函数1，查询设备状态
json get_vehicle_status(json params) {
    std::string vehicle_id = params["vehicle_id"];
    // 模拟查询数据库，获取车辆状态
    json response;
    response["vehicle_id"] = vehicle_id;
    response["status"] = "running";
    return response;
}
//业务函数2，清洁车路径规划
json plan_cleaning_route(json params) {
    std::string area_id = params["area_id"];

    // 模拟耗时操作，让当前线程卡住5s
    std::cout << "[子线程 " << std::this_thread::get_id() << "] 正在规划清洁路线，预计需要 5 秒钟..." << std::endl;
    std::this_thread::sleep_for(std::chrono::seconds(5));


    // 模拟路径规划算法，生成清洁车的行驶路线
    json response;
    response["area_id"] = area_id;
    response["route"] = {"pointA", "pointB", "pointC"};
    response["estimated_time"] = "15 minutes";
    return response;
}




int main() {

    // 注册 RPC 服务
    service_registry["get_vehicle_status"] = get_vehicle_status;
    service_registry["plan_cleaning_route"] = plan_cleaning_route;

    // 1. 创建 Socket (相当于买一部手机)
    // AF_INET: IPv4, SOCK_STREAM: TCP协议
    int server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd == -1) {
        std::cerr << "Socket 创建失败!" << std::endl;
        return -1;
    }

    // 2. 绑定 IP 和端口 (相当于给手机办一张电话卡)
    sockaddr_in address;
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = INADDR_ANY; // 监听任意 IP 地址
    address.sin_port = htons(8888);       // 绑定 8888 端口 (htons 是为了转换字节序)

    if (bind(server_fd, (struct sockaddr*)&address, sizeof(address)) < 0) {
        std::cerr << "绑定端口失败!" << std::endl;
        return -1;
    }

    // 3. 开始监听 (相当于手机开机，等待别人打电话进来)
    // 10 是 backlog，表示最多允许几个客户端排队等候
    if (listen(server_fd, 10) < 0) {
        std::cerr << "监听失败!" << std::endl;
        return -1;
    }
    //std::cout << "RPC 服务端启动成功，正在监听 8888 端口..." << std::endl;
    std::cout << "V3.0 并发 RPC 服务端启动成功，正在 7x24 小时监听 8888 端口..." << std::endl;
while (true) {
    // 4. 阻塞等待客户端连接 (相当于等电话响，没人打过来就一直卡在这里)
    //1.主线程在这里死等连接
    int client_socket = accept(server_fd, nullptr, nullptr);
    if (client_socket < 0) {
        std::cerr << "接收连接失败!" << std::endl;
        //return -1;
        continue; // 出现错误，继续等待下一个连接
    }
    //std::cout << "有客户端连接进来了!" << std::endl;
    std::cout << "\n[主线程] 接到新连接！分配给子线程处理..." << std::endl;

    //2. 创建一个线程来处理这个客户端的请求
    std::thread([client_socket]() {
        char buffer[1024] = {0};
        int bytes_read = read(client_socket, buffer, 1024);
        if (bytes_read < 0) {
            std::cerr << "读取客户端数据失败!" << std::endl;
            close(client_socket);
            return;
        }
        std::cout << "[子线程 " << std::this_thread::get_id() << "] 正在处理请求: " << std::endl;
    // // 5. 读取客户端发来的数据
    // char buffer[1024] = {0};
    // read(client_socket, buffer, 1024);
    // std::cout << "收到客户端消息: " << buffer << std::endl;

    uint32_t net_len{0};
    int header_bytes = read(client_socket, &net_len, sizeof(net_len));
    if (header_bytes != sizeof(net_len)) {
        std::cerr << "读取包头失败!" << std::endl;
        close(client_socket);
        return;
    }

    // 将网络字节序转换回主机字节序，得到数据长度
    uint32_t data_len = ntohl(net_len);
    std::cout << "[子线程 " << std::this_thread::get_id() << "] 预计接收数据长度: " << data_len << " 字节" << std::endl;


    // 根据长度 精确读取包体
    std::string json_buffer(data_len, '\0'); // 创建一个足够大的字符串来存储数据

    // 读取数据时可能会分多次接收，所以需要循环读取直到接收完整个数据
    size_t total_bytes_read = 0;
    while (total_bytes_read < data_len) {
        int bytes_read = read(client_socket, &json_buffer[total_bytes_read], data_len
    - total_bytes_read);
        if (bytes_read < 0) {
            std::cerr << "读取数据失败!" << std::endl;
            close(client_socket);
            return;
        }
        total_bytes_read += bytes_read;
    }

    std::cout << "[子线程 " << std::this_thread::get_id() << "] 完整接收数据: " << json_buffer << std::endl;    

    // 解析 JSON 请求 服务端的分发大脑
    // 查字典 RPC 分发 (原封不动搬进来)
    json response;

    try {
        json req = json::parse(json_buffer);//把buffer换成json_buffer，之前的buffer是个char数组，不能直接解析成json对象
        std::string method = req["method"];
        // if (method == "get_vehicle_status") {
        //     std::string vehicle_id = req["params"]["vehicle_id"];
        //     // 模拟查询数据库，获取车辆状态
        //     response["status"] = "success";
        //     response["data"]["vehicle_id"] = vehicle_id;
        //     response["data"]["status"] = "running";
        // } else {
        //     response["status"] = "error";
        //     response["message"] = "未知的 RPC 方法!";
        // }

        // 注册服务
        if (service_registry.count(method)) {
            // 调用对应的业务函数
            response["result"] = service_registry[method](req["params"]);
            response["error"] = nullptr;
        } else {
            response["result"] = nullptr;
            response["error"] = "未知的 RPC 方法!" + method;
        }
    } catch (json::parse_error& e) {
        response["status"] = "error";
        response["message"] = "无效的 JSON 格式!";
    }


    // 6. 给客户端回信
    //const char* response = "Hello! 你的消息我收到了。\n";
    std::string response_str = response.dump();
    //send(client_socket, response_str.c_str(), response_str.size(), 0);

    uint32_t resp_len = htonl(response_str.size());
    // 先发送包头
    if (send(client_socket, &resp_len, sizeof(resp_len), 0) != sizeof(resp_len)) {
        std::cerr << "发送包头失败!" << std::endl;
        close(client_socket);
        return;
    }
    std::cout << "[子线程 " << std::this_thread::get_id() << "] 响应包头发送成功!" << std::endl;

    // 再发送数据
    if (send(client_socket, response_str.c_str(), response_str.size(), 0)   != (ssize_t)response_str.size()) {
        std::cerr << "发送响应数据失败!" << std::endl;
        close(client_socket);
        return;
    }
    std::cout << "[子线程 " << std::this_thread::get_id() << "] 响应数据发送成功!" << std::endl;


    


    // 7. 关闭连接 (挂电话)

    // 临时工服务完毕，负责挂电话
    close(client_socket);
    std::cout << "[子线程 " << std::this_thread::get_id() << "] 请求处理完毕，连接已关闭。" << std::endl;

}).detach(); // 分离线程，让它自己运行，主线程不需要等待它

}

    // 8. 关闭服务器 Socket (相当于关机)
    // 这个代码永远不会执行到，因为服务器在死循环中一直等待连接
    //close(server_fd) 的作用是释放服务器 Socket 资源，虽然在这个例子中它永远不会被调用，
    // 但在实际应用中，如果你想优雅地关闭服务器，应该在适当的时候调用 close(server_fd) 
    // 来释放资源。
    close(server_fd);

    return 0;
}