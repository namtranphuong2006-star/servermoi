#ifndef LOCALDIRECTORY_H_INCLUDED
#define LOCALDIRECTORY_H_INCLUDED

#include <string>
#include <vector>

using namespace std;

/**
 *  Liet ke file trong thu muc tren may Client (UC-C08: nop bai hang loat)
 */
class LocalDirectory
{
public:
    // Tra ve ten (khong kem duong dan) cac file thuong trong thu muc dir co duoi nam trong
    // danh sach extensions (vd: ".cpp", ".h"). So khop khong phan biet hoa/thuong, ket qua
    // duoc sap xep theo ten.
    static vector<string> listFiles(const string& dir, const vector<string>& extensions);

private:
    static bool hasExtension(const string& name, const vector<string>& extensions);
};

#endif // LOCALDIRECTORY_H_INCLUDED
