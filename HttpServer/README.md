# HTTP Server - Nhóm 13 (Giai đoạn 2)

C++17, giao diện dòng lệnh, đa luồng, non-persistent (1 request / 1 kết nối). Không có SMTP.

## Build
    cmake -S . -B build && cmake --build build
    # hoặc: g++ -std=c++17 -pthread -o HttpServer src/*.cpp      (Windows/MinGW thêm -lws2_32)

## Chạy
    ./build/HttpServer [--start] [key=value ...]
    server> start port=8080 root=./www workers=4
    server> status | config <key> <value> | restart | stop | exit
Tham số: host, port, workers, queue, max_header, max_body, root, stop_timeout_ms

## Thử nghiệm
    curl -i -X POST http://localhost:8080/api/submit -d 'mssv=2021603456'
    curl -i -X PUT  http://localhost:8080/docs/a.txt --data-binary 'noi dung'
    curl -i -X PUT  http://localhost:8080/2021603456/main.cpp --data-binary @main.cpp   # nộp bài vào thư mục theo MSSV
    curl -i http://localhost:8080/          # 405, Allow: POST, PUT (GET/HEAD/DELETE... không hỗ trợ)

## Ánh xạ báo cáo -> mã nguồn
| Báo cáo | File |
|---|---|
| ServerCLI (UC-S01..S04) | ServerCLI.* |
| HttpServer (state, start/stop/restart, acceptLoop = UC-S05, handleSession = UC-S06) | HttpServer.* |
| TcpServerSocket | TcpServerSocket.* |
| WorkerPool | WorkerPool.* |
| HttpRequest / HttpResponse / Serializer | HttpMessage.h |
| HttpRequestParser | HttpRequestParser.* |
| RequestRouter, PostHandler (UC-S06.1), PutHandler (UC-S06.2), 405 (UC-S06.3) | RequestRouter.* |
| FileStore (resolveSafePath, saveAtomic) | FileStore.* |

Tuyến POST là `/api/submit`, tham số bắt buộc `mssv` (4-20 ký tự chữ/số) - khớp với chức năng điểm danh của Client theo đề bài. Đổi trong RequestRouter.cpp nếu nhóm thống nhất khác.
