#include "localdirectory.h"
#include <algorithm>
#include <cctype>
#include <sys/stat.h>
#include <sys/types.h>
#ifdef _WIN32
#include <windows.h>
#else
#include <dirent.h>
#endif

static string toLowerCopy(const string& s)
{
    string r = s;
    for(size_t i = 0; i < r.size(); i++)
        r[i] = (char)tolower((unsigned char)r[i]);
    return r;
}

bool LocalDirectory::hasExtension(const string& name, const vector<string>& extensions)
{
    string lower = toLowerCopy(name);
    for(size_t i = 0; i < extensions.size(); i++)
    {
        string ext = toLowerCopy(extensions[i]);
        if(lower.size() > ext.size() && lower.compare(lower.size() - ext.size(), ext.size(), ext) == 0)
            return true;
    }
    return false;
}

vector<string> LocalDirectory::listFiles(const string& dir, const vector<string>& extensions)
{
    vector<string> result;
#ifdef _WIN32
    WIN32_FIND_DATAA fd;
    HANDLE h = FindFirstFileA((dir + "\\*").c_str(), &fd);
    if(h == INVALID_HANDLE_VALUE)
        return result;
    do
    {
        if((fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) == 0 && hasExtension(fd.cFileName, extensions))
            result.push_back(fd.cFileName);
    }
    while(FindNextFileA(h, &fd));
    FindClose(h);
#else
    DIR* d = opendir(dir.c_str());
    if(d == NULL)
        return result;
    struct dirent* e;
    while((e = readdir(d)) != NULL)
    {
        string name = e->d_name;
        if(!hasExtension(name, extensions))
            continue;
        struct stat st;
        if(stat((dir + "/" + name).c_str(), &st) == 0 && S_ISREG(st.st_mode))
            result.push_back(name);
    }
    closedir(d);
#endif
    sort(result.begin(), result.end());
    return result;
}
