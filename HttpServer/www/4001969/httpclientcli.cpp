#include "httpclientcli.h"
#include "localdirectory.h"
#include <iostream>
#include <cstdlib>
#include <cctype>
#include <sstream>

HttpClientCLI::HttpClientCLI() : CmdLineInterface("http>")
{
    initCmd();
}

void HttpClientCLI::initCmd()
{
    addCmd("open",    CLI_CAST(&HttpClientCLI::doOpen));
    addCmd("get",     CLI_CAST(&HttpClientCLI::doGet));
    addCmd("head",    CLI_CAST(&HttpClientCLI::doHead));
    addCmd("post",    CLI_CAST(&HttpClientCLI::doPost));
    addCmd("put",     CLI_CAST(&HttpClientCLI::doPut));
    addCmd("checkin", CLI_CAST(&HttpClientCLI::doCheckin));
    addCmd("upload",  CLI_CAST(&HttpClientCLI::doUpload));
    addCmd("submit",  CLI_CAST(&HttpClientCLI::doSubmit));
    addCmd("close",   CLI_CAST(&HttpClientCLI::doClose));
    addCmd("help",    CLI_CAST(&HttpClientCLI::doHelp));
}

// ---------------------------------------------------------------- tien ich
bool HttpClientCLI::ensureConnection()
{
    if(client_.isConnected())
        return true;
    if(!client_.hasEndpoint())
    {
        cout << "Chua ket noi. Hay dung lenh open truoc." << endl;
        return false;
    }
    // Server non-persistent da dong ket noi sau request truoc -> mo lai toi cung Server
    if(!client_.reconnect())
    {
        cout << "Loi ket noi lai toi " << client_.host() << ":" << client_.port() << endl;
        return false;
    }
    return true;
}

string HttpClientCLI::promptLine(const string& prompt)
{
    string line;
    cout << prompt;
    getline(cin, line);
    size_t b = line.find_first_not_of(" \t\r");
    if(b == string::npos)
        return "";
    size_t e = line.find_last_not_of(" \t\r");
    return line.substr(b, e - b + 1);
}

// Khop voi kiem tra o Server: 4-20 ky tu chu hoac so
bool HttpClientCLI::isValidStudentId(const string& id)
{
    if(id.size() < 4 || id.size() > 20)
        return false;
    for(size_t i = 0; i < id.size(); i++)
        if(!isalnum((unsigned char)id[i]))
            return false;
    return true;
}

string HttpClientCLI::baseName(const string& path)
{
    size_t slash = path.find_last_of("/\\");
    return (slash == string::npos) ? path : path.substr(slash + 1);
}

// Ma hoa phan tram cac ky tu khong an toan trong 1 segment cua URL (vd: dau cach)
string HttpClientCLI::encodePathSegment(const string& s)
{
    static const char hex[] = "0123456789ABCDEF";
    string out;
    for(size_t i = 0; i < s.size(); i++)
    {
        unsigned char c = (unsigned char)s[i];
        if(isalnum(c) || c == '-' || c == '_' || c == '.' || c == '~')
            out += (char)c;
        else
        {
            out += '%';
            out += hex[c >> 4];
            out += hex[c & 0x0F];
        }
    }
    return out;
}

void HttpClientCLI::printResult(const HttpResponse& res)
{
    cout << res.getVersion() << " " << res.getStatusCode() << " " << res.getReason() << endl;
    if(!res.getBody().empty())
        cout << res.getBody() << endl;
}

/*
    open <server> [<port>]      (UC-C01)
*/
void HttpClientCLI::doOpen(char* cmd_argv[], int cmd_argc)
{
    if(cmd_argc != 2 && cmd_argc != 3)
    {
        cout << "Loi cu phap. Dung: open <server> [<port>]" << endl;
        return;
    }
    if(client_.isConnected())
    {
        cout << "Dang co ket noi. Hay dung lenh close truoc." << endl;
        return;
    }
    unsigned short port = 8080;
    if(cmd_argc == 3)
    {
        int p = atoi(cmd_argv[2]);
        if(p <= 0 || p > 65535)
        {
            cout << "Loi cu phap: cong khong hop le." << endl;
            return;
        }
        port = (unsigned short)p;
    }
    if(client_.open(cmd_argv[1], port))
        cout << "Server san sang nhan request." << endl;
    else
        cout << "Loi ket noi. Chua ket noi toi Server." << endl;
}

void HttpClientCLI::printStatusAndHeaders(const HttpResponse& res)
{
    cout << res.getVersion() << " " << res.getStatusCode() << " " << res.getReason() << endl;
    const HeaderMap& h = res.getHeaders();
    for(HeaderMap::const_iterator it = h.begin(); it != h.end(); ++it)
        cout << it->first << ": " << it->second << endl;
}

/*
    get <path>      (UC-C02, mo rong UC-C05)
*/
void HttpClientCLI::doGet(char* cmd_argv[], int cmd_argc)
{
    if(cmd_argc != 2)
    {
        cout << "Loi cu phap. Dung: get <path>" << endl;
        return;
    }
    if(!ensureConnection())
        return;
    try
    {
        HttpResponse res = client_.get(cmd_argv[1]);
        printStatusAndHeaders(res);
        if(res.getStatusCode() == 200 && !res.getBody().empty())
            askAndSave(cmd_argv[1], res);
        if(!client_.isConnected())
            cout << "(Ket noi da dong, dung open de ket noi lai)" << endl;
    }
    catch(exception& e)
    {
        cout << "Loi: " << e.what() << endl;
        cout << "Ket noi da dong. Chua ket noi toi Server." << endl;
    }
}

// UC-C05
void HttpClientCLI::askAndSave(const string& path, const HttpResponse& res)
{
    string answer;
    cout << "Luu noi dung (" << res.getBody().size() << " byte)? (y/n): ";
    getline(cin, answer);
    if(answer.empty() || (answer[0] != 'y' && answer[0] != 'Y'))
        return;

    string file = store_.nextPath(path);
    if(file.empty())
    {
        cout << "Loi: khong tao duoc thu muc luu " << store_.directory() << endl;
        return;
    }
    if(store_.saveBody(file, res.getBody()))
        cout << "Da luu: " << file << endl;
    else
        cout << "Loi: khong ghi duoc file " << file << endl;
}

/*
    head <path>     (UC-C06)
*/
void HttpClientCLI::doHead(char* cmd_argv[], int cmd_argc)
{
    if(cmd_argc != 2)
    {
        cout << "Loi cu phap. Dung: head <path>" << endl;
        return;
    }
    if(!ensureConnection())
        return;
    try
    {
        HttpResponse res = client_.head(cmd_argv[1]);
        printStatusAndHeaders(res);
        if(!client_.isConnected())
            cout << "(Ket noi da dong, dung open de ket noi lai)" << endl;
    }
    catch(exception& e)
    {
        cout << "Loi: " << e.what() << endl;
        cout << "Ket noi da dong. Chua ket noi toi Server." << endl;
    }
}

/*
    post <path>     (UC-C03)
    Nhap du lieu dang name=..&email=..&age=.. (co the tach nhieu dong, se duoc
    noi bang '&'), ket thuc bang dong chi co dau cham
*/
void HttpClientCLI::doPost(char* cmd_argv[], int cmd_argc)
{
    if(cmd_argc != 2)
    {
        cout << "Loi cu phap. Dung: post <path>" << endl;
        return;
    }
    if(!ensureConnection())
        return;

    cout << "Nhap du lieu, ket thuc bang dong chi co dau cham (.):" << endl;
    string line, data;
    bool first = true;
    while(getline(cin, line) && line != ".")
    {
        if(line.empty())
            continue;
        if(!first)
            data += "&";
        data += line;
        first = false;
    }
    if(first)
    {
        cout << "Khong co du lieu. Huy lenh post." << endl;
        return;
    }

    try
    {
        HttpResponse res = client_.post(cmd_argv[1], data);
        cout << res.getVersion() << " " << res.getStatusCode() << " " << res.getReason() << endl;
        if(!res.getBody().empty())
            cout << res.getBody() << endl;
        if(!client_.isConnected())
            cout << "(Ket noi da dong, dung open de ket noi lai)" << endl;
    }
    catch(exception& e)
    {
        cout << "Loi: " << e.what() << endl;
        cout << "Ket noi da dong. Chua ket noi toi Server." << endl;
    }
}

/*
    put <path> [<file>]     (UC-C07)
    Gui noi dung len Server de luu thanh file tai <path> trong thu muc goc cua Server.
    Co <file>: doc noi dung tu file cuc bo; khong co: nhap tay, ket thuc bang dong dau cham.
*/
void HttpClientCLI::doPut(char* cmd_argv[], int cmd_argc)
{
    if(cmd_argc != 2 && cmd_argc != 3)
    {
        cout << "Loi cu phap. Dung: put <path> [<file>]" << endl;
        return;
    }
    if(!ensureConnection())
        return;

    string data;
    if(cmd_argc == 3)
    {
        if(!LocalFileStore::loadFile(cmd_argv[2], data))
        {
            cout << "Loi: khong doc duoc file " << cmd_argv[2] << endl;
            return;
        }
    }
    else
    {
        cout << "Nhap noi dung, ket thuc bang dong chi co dau cham (.):" << endl;
        string line;
        bool first = true;
        while(getline(cin, line) && line != ".")
        {
            if(!first)
                data += "\n";
            data += line;
            first = false;
        }
        if(first)
        {
            cout << "Khong co du lieu. Huy lenh put." << endl;
            return;
        }
    }

    try
    {
        HttpResponse res = client_.put(cmd_argv[1], data);
        cout << res.getVersion() << " " << res.getStatusCode() << " " << res.getReason() << endl;
        if(!res.getBody().empty())
            cout << res.getBody() << endl;
        if(!client_.isConnected())
            cout << "(Ket noi da dong, dung open de ket noi lai)" << endl;
    }
    catch(exception& e)
    {
        cout << "Loi: " << e.what() << endl;
        cout << "Ket noi da dong. Chua ket noi toi Server." << endl;
    }
}

/*
    checkin [<path>]     (UC-C09: diem danh)
    Nhap ma sinh vien tu ban phim, gui POST <path> voi tham so mssv=<ma sinh vien>.
*/
void HttpClientCLI::doCheckin(char* cmd_argv[], int cmd_argc)
{
    if(cmd_argc != 1 && cmd_argc != 2)
    {
        cout << "Loi cu phap. Dung: checkin [<path>]" << endl;
        return;
    }
    string path = (cmd_argc == 2) ? cmd_argv[1] : "/api/submit";
    if(path[0] != '/')
        path = "/" + path;

    string mssv = promptLine("Nhap ma sinh vien: ");
    if(!isValidStudentId(mssv))
    {
        cout << "Ma sinh vien khong hop le (4-20 ky tu chu hoac so). Huy lenh checkin." << endl;
        return;
    }
    if(!ensureConnection())
        return;

    try
    {
        HttpResponse res = client_.post(path, "mssv=" + mssv);
        printResult(res);
        if(!client_.isConnected())
            cout << "(Ket noi da dong, lenh tiep theo se tu dong ket noi lai)" << endl;
    }
    catch(exception& e)
    {
        cout << "Loi: " << e.what() << endl;
        cout << "Ket noi da dong. Chua ket noi toi Server." << endl;
    }
}

/*
    upload [<file> [<path>]]     (UC-C10)
    Nhap ten file tren may Client, gui PUT de upload len Server.
    Khong chi dinh <path>: luu tai /uploads/<ten file>.
*/
void HttpClientCLI::doUpload(char* cmd_argv[], int cmd_argc)
{
    if(cmd_argc > 3)
    {
        cout << "Loi cu phap. Dung: upload [<file> [<path>]]" << endl;
        return;
    }
    string file = (cmd_argc >= 2) ? string(cmd_argv[1]) : promptLine("Nhap ten file tren may Client: ");
    if(file.empty())
    {
        cout << "Chua nhap ten file. Huy lenh upload." << endl;
        return;
    }
    string data;
    if(!LocalFileStore::loadFile(file, data))
    {
        cout << "Loi: khong doc duoc file " << file << endl;
        return;
    }
    string path;
    if(cmd_argc == 3)
    {
        path = cmd_argv[2];
        if(path[0] != '/')
            path = "/" + path;
    }
    else
        path = "/uploads/" + encodePathSegment(baseName(file));

    if(!ensureConnection())
        return;
    try
    {
        cout << "PUT " << path << " (" << data.size() << " byte)" << endl;
        HttpResponse res = client_.put(path, data);
        printResult(res);
        if(!client_.isConnected())
            cout << "(Ket noi da dong, lenh tiep theo se tu dong ket noi lai)" << endl;
    }
    catch(exception& e)
    {
        cout << "Loi: " << e.what() << endl;
        cout << "Ket noi da dong. Chua ket noi toi Server." << endl;
    }
}

/*
    submit [<mssv>]     (UC-C08: nop bai)
    Upload tat ca file .cpp va .h trong thu muc hien tai bang nhieu request PUT,
    moi request dung 1 ket noi rieng (non-persistent), URL /<mssv>/<ten file>
    tro toi thu muc tren Server co ten trung voi ma sinh vien.
*/
void HttpClientCLI::doSubmit(char* cmd_argv[], int cmd_argc)
{
    if(cmd_argc != 1 && cmd_argc != 2)
    {
        cout << "Loi cu phap. Dung: submit [<mssv>]" << endl;
        return;
    }
    if(!client_.hasEndpoint())
    {
        cout << "Chua ket noi. Hay dung lenh open truoc." << endl;
        return;
    }
    string mssv = (cmd_argc == 2) ? string(cmd_argv[1]) : promptLine("Nhap ma sinh vien: ");
    if(!isValidStudentId(mssv))
    {
        cout << "Ma sinh vien khong hop le (4-20 ky tu chu hoac so). Huy lenh submit." << endl;
        return;
    }

    vector<string> exts;
    exts.push_back(".cpp");
    exts.push_back(".h");
    vector<string> files = LocalDirectory::listFiles(".", exts);
    if(files.empty())
    {
        cout << "Khong co file .cpp hoac .h nao trong thu muc hien tai." << endl;
        return;
    }
    cout << "Tim thay " << files.size() << " file, nop vao /" << mssv << "/" << endl;

    size_t okCount = 0;
    for(size_t i = 0; i < files.size(); i++)
    {
        string path = "/" + mssv + "/" + encodePathSegment(files[i]);
        cout << "[" << (i + 1) << "/" << files.size() << "] PUT " << path << endl;

        string data;
        if(!LocalFileStore::loadFile(files[i], data))
        {
            cout << "  Loi: khong doc duoc file " << files[i] << endl;
            continue;
        }
        try
        {
            // Non-persistent: moi file mot ket noi TCP moi
            if(!client_.reconnect())
            {
                cout << "  Loi ket noi toi " << client_.host() << ":" << client_.port() << endl;
                continue;
            }
            HttpResponse res = client_.put(path, data);
            cout << "  ";
            printResult(res);
            if(res.getStatusCode() == 200 || res.getStatusCode() == 201)
                okCount++;
            if(client_.isConnected())
                client_.closeSession();
        }
        catch(exception& e)
        {
            cout << "  Loi: " << e.what() << endl;
        }
    }
    cout << "Hoan tat: " << okCount << "/" << files.size() << " file nop thanh cong." << endl;
}

/*
    close           (UC-C04)
*/
void HttpClientCLI::doClose(char* cmd_argv[], int cmd_argc)
{
    if(cmd_argc != 1)
    {
        cout << "Loi cu phap. Dung: close" << endl;
        return;
    }
    if(!client_.isConnected())
    {
        cout << "Khong co ket noi de dong." << endl;
        return;
    }
    client_.closeSession();
    cout << "Da dong ket noi." << endl;
}

void HttpClientCLI::doHelp(char* cmd_argv[], int cmd_argc)
{
    cout << "Cac lenh duoc ho tro:" << endl;
    cout << "- open <server> [<port>]   Mo ket noi toi HTTP server (mac dinh cong 8080)" << endl;
    cout << "- get <path>               Lay tai nguyen (Server Nhom 13 tra 405: chi ho tro POST, PUT)" << endl;
    cout << "- head <path>              Lay header cua tai nguyen, khong tai body" << endl;
    cout << "- post <path>              Gui form name=..&email=..&age=.. (vd: post /api/submit)" << endl;
    cout << "- put <path> [<file>]      Gui noi dung/file len server de luu (vd: put /docs/a.txt)" << endl;
    cout << "- checkin [<path>]         Diem danh: nhap ma sinh vien, gui POST mssv=... (mac dinh /api/submit)" << endl;
    cout << "- upload [<file> [<path>]] Upload 1 file bang PUT (mac dinh luu tai /uploads/<ten file>)" << endl;
    cout << "- submit [<mssv>]          Nop bai: PUT tat ca file .cpp, .h trong thu muc hien tai len /<mssv>/" << endl;
    cout << "                           (moi file 1 ket noi rieng - non-persistent)" << endl;
    cout << "- close                    Dong ket noi hien tai" << endl;
    cout << "- help                     Tro giup" << endl;
    cout << "- quit                     Ket thuc chuong trinh" << endl;
}
