#ifndef HTTPCLIENTCLI_H_INCLUDED
#define HTTPCLIENTCLI_H_INCLUDED

#include "cli.h"
#include "httpclient.h"
#include "localfilestore.h"

class HttpClientCLI : public CmdLineInterface
{
private:
    HttpClient client_;
    LocalFileStore store_;

public:
    HttpClientCLI();
    virtual void initCmd();

private:
    void doOpen(char* cmd_argv[], int cmd_argc);
    void doGet(char* cmd_argv[], int cmd_argc);
    void doHead(char* cmd_argv[], int cmd_argc);
    void doPost(char* cmd_argv[], int cmd_argc);
    void doPut(char* cmd_argv[], int cmd_argc);
    void doClose(char* cmd_argv[], int cmd_argc);
    void doHelp(char* cmd_argv[], int cmd_argc);
    void doCheckin(char* cmd_argv[], int cmd_argc);   // diem danh: POST ma sinh vien
    void doUpload(char* cmd_argv[], int cmd_argc);    // PUT mot file len Server
    void doSubmit(char* cmd_argv[], int cmd_argc);    // nop bai: PUT tat ca .cpp/.h (non-persistent)

    void printStatusAndHeaders(const HttpResponse& res);
    void printResult(const HttpResponse& res);
    void askAndSave(const string& path, const HttpResponse& res);

    // Dam bao co ket noi: neu Server da dong (non-persistent) thi tu dong open lai
    bool ensureConnection();
    string promptLine(const string& prompt);

    static bool isValidStudentId(const string& id);
    static string baseName(const string& path);
    static string encodePathSegment(const string& s);
};

#endif // HTTPCLIENTCLI_H_INCLUDED
