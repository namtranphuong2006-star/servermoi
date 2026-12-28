#pragma once
// Tầng Ứng dụng: Router chọn handler theo method; PostHandler/PutHandler tạo HttpResponse.
#include "FileStore.h"
#include "HttpMessage.h"

// UC-S06.1: POST /api/submit, Content-Type application/x-www-form-urlencoded,
// tham số bắt buộc: mssv (mã sinh viên). Thống nhất với chức năng điểm danh của Client.
class PostHandler {
public:
    HttpResponse handle(const HttpRequest& req) const;
};

// UC-S06.2: PUT /<đường/dẫn/tệp> lưu body thành tệp trong root.
class PutHandler {
public:
    explicit PutHandler(FileStore& store) : store_(store) {}
    HttpResponse handle(const HttpRequest& req) const;

private:
    FileStore& store_;
};

class RequestRouter {
public:
    explicit RequestRouter(FileStore& store) : put_(store) {}

    HttpResponse dispatch(const HttpRequest& req) const;
    HttpResponse handlePost(const HttpRequest& req) const { return post_.handle(req); }
    HttpResponse handlePut(const HttpRequest& req) const { return put_.handle(req); }

private:
    HttpResponse rejectUnsupported(const HttpRequest& req) const;  // UC-S06.3

    PostHandler post_;
    PutHandler put_;
};
