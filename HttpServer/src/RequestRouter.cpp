#include "RequestRouter.h"

#include <cctype>
#include <vector>

#include "Utils.h"

// ------------------------------------------------------------------ Router
HttpResponse RequestRouter::dispatch(const HttpRequest& req) const {
    if (req.method == "POST") return handlePost(req);
    if (req.method == "PUT") return handlePut(req);
    return rejectUnsupported(req);
}

HttpResponse RequestRouter::rejectUnsupported(const HttpRequest& req) const {
    HttpResponse r = HttpResponse::text(
        405, "405 Method Not Allowed: method " + req.method + " không được hỗ trợ. Allowed: POST, PUT");
    r.headers["Allow"] = "POST, PUT";
    return r;
}

// ------------------------------------------------------------- PostHandler
namespace {
// Mã sinh viên: 4-20 ký tự chữ hoặc số (vd: 2021603456, N21DCCN001).
bool validStudentId(const std::string& id) {
    if (id.size() < 4 || id.size() > 20) return false;
    for (unsigned char c : id)
        if (!std::isalnum(c)) return false;
    return true;
}
}  // namespace

HttpResponse PostHandler::handle(const HttpRequest& req) const {
    if (req.path() != "/api/submit")
        return HttpResponse::json(404, R"({"status":"error","message":"Tuyến không tồn tại"})");

    const std::string* ct = req.header("content-type");
    std::string type = ct ? util::toLower(util::trim(ct->substr(0, ct->find(';')))) : "";
    if (type != "application/x-www-form-urlencoded")
        return HttpResponse::json(
            415, R"({"status":"error","message":"Chỉ hỗ trợ application/x-www-form-urlencoded"})");

    bool ok = true;
    auto form = util::parseForm(req.body, ok);
    if (!ok)
        return HttpResponse::json(400, R"({"status":"error","message":"Body form-urlencoded sai định dạng"})");

    // Tham số bắt buộc: mssv (mã sinh viên) - khớp với chức năng điểm danh của Client.
    auto it = form.find("mssv");
    std::string mssv = (it == form.end()) ? "" : util::trim(it->second);
    if (mssv.empty())
        return HttpResponse::json(400, R"({"status":"error","message":"Thiếu tham số mssv"})");
    if (!validStudentId(mssv))
        return HttpResponse::json(
            400, R"({"status":"error","message":"mssv phải gồm 4-20 ký tự chữ hoặc số"})");

    return HttpResponse::json(200, "{\"status\":\"ok\",\"message\":\"Diem danh thanh cong\",\"mssv\":\"" +
                                       util::jsonEscape(mssv) + "\"}");
}

// -------------------------------------------------------------- PutHandler
HttpResponse PutHandler::handle(const HttpRequest& req) const {
    // 3. Tách và giải mã từng path segment.
    std::string path = req.path();
    std::vector<std::string> segments;
    size_t pos = 1;  // bỏ '/' đầu
    while (pos <= path.size()) {
        size_t slash = path.find('/', pos);
        std::string raw = path.substr(pos, slash == std::string::npos ? std::string::npos : slash - pos);
        std::string dec;
        if (!util::urlDecode(raw, dec, false))
            return HttpResponse::json(400, R"({"status":"error","message":"Percent-encoding sai"})");
        segments.push_back(dec);
        if (slash == std::string::npos) break;
        pos = slash + 1;
    }

    // 4-5. FileStore xác thực và ghi tệp.
    StoreResult r = store_.saveAtomic(segments, req.body);
    using Code = StoreResult::Code;
    switch (r.code) {
        case Code::Created:
        case Code::Replaced: {
            HttpResponse resp = HttpResponse::json(
                r.code == Code::Created ? 201 : 200,
                "{\"status\":\"saved\",\"path\":\"/" + util::jsonEscape(r.relPath) +
                    "\",\"bytes\":" + std::to_string(r.bytes) + "}");
            if (r.code == Code::Created) resp.headers["Location"] = "/" + r.relPath;
            return resp;
        }
        case Code::BadPath:
            return HttpResponse::json(400, "{\"status\":\"error\",\"message\":\"" + util::jsonEscape(r.message) + "\"}");
        case Code::Conflict:
            return HttpResponse::json(409, "{\"status\":\"error\",\"message\":\"" + util::jsonEscape(r.message) + "\"}");
        default:
            util::log("PUT lỗi I/O: " + r.message);
            return HttpResponse::json(500, R"({"status":"error","message":"Lỗi lưu tệp"})");
    }
}
