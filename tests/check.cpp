#include "../src/main.cpp"
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <vector>
#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "Failed line %d: %s\n", __LINE__, #x); std::exit(1); } } while (0)

void gameCheck(const char* path) {
    // Read a local copy of the game's code as data. Never load or execute it.
    std::ifstream file(path, std::ios::binary);
    IMAGE_DOS_HEADER dos{};
    IMAGE_NT_HEADERS64 nt{};
    CHECK(file.read((char*)&dos, sizeof dos) && dos.e_magic == IMAGE_DOS_SIGNATURE);
    file.seekg(dos.e_lfanew);
    CHECK(file.read((char*)&nt, sizeof nt) && nt.FileHeader.TimeDateStamp == supportedBuild);
    std::vector<unsigned char> image(nt.OptionalHeader.SizeOfImage);
    for (int i=0; i<nt.FileHeader.NumberOfSections; ++i) {
        IMAGE_SECTION_HEADER h{};
        CHECK(file.read((char*)&h, sizeof h));
        auto pos = file.tellg();
        CHECK(size_t(h.VirtualAddress) + h.SizeOfRawData <= image.size());
        file.seekg(h.PointerToRawData);
        CHECK(file.read((char*)&image[h.VirtualAddress], h.SizeOfRawData));
        file.seekg(pos);
    }
    auto base = image.data();
    win::Sites sites{};
    auto a = base + 0x7562d0, s = base + 0x754ac0, p = base + 0x7551d0;
    CHECK(!win::decode_apply(a, 0x4c9, uintptr_t(a), sites));
    CHECK(!win::decode_page(s, 0x250, uintptr_t(s), base + 0x7606c0, 0x3c1, page));
    CHECK(page.mode == 0x154 && page.row == 0x78 && page.choices == 0x78);
    CHECK(p[0x96] == 0xe8 && p + 0x9b + win::i32(p + 0x97) == base + 0x90d5b0);
    puts("Game layout passed");
}

int main(int argc, char** argv) {
    if (argc > 1) gameCheck(argv[1]);
    HWND hwnd = CreateWindowExW(0,L"STATIC",L"Test",WS_OVERLAPPEDWINDOW,100,100,640,480,
                                 nullptr,nullptr,nullptr,nullptr);
    CHECK(hwnd);
    RECT before{}, after{};
    MONITORINFO info{sizeof info};
    CHECK(GetMonitorInfoW(MonitorFromWindow(hwnd, MONITOR_DEFAULTTONEAREST), &info));
    CHECK(GetWindowRect(hwnd,&before));
    LONG style = GetWindowLongW(hwnd,GWL_STYLE);
    CHECK(desktop.fit(hwnd) && desktop.fit(hwnd));
    CHECK(!(GetWindowLongW(hwnd,GWL_STYLE) & DesktopWindow::decorations));
    CHECK(GetWindowRect(hwnd,&after) && EqualRect(&after,&info.rcMonitor));
    CHECK(desktop.restore() && GetWindowLongW(hwnd,GWL_STYLE) == style);
    CHECK(GetWindowRect(hwnd,&after) && EqualRect(&before,&after));
    DestroyWindow(hwnd);
    puts("Window fit and restore passed");

    alignas(8) unsigned char tab[512]{}, view[512]{}, row[256]{}, choices[256]{};
    page.mode=0x154; page.row=page.choices=0x78; page.shown=0x5c; page.tab=0xc0;
    at<void*>(tab,page.row)=row;
    at<void*>(row,page.choices)=choices;
    at<unsigned>(choices,0x90)=2;
    populateOriginal=[](void*,void*,void*,uint32_t,void*){};
    makeString=[](GameString* str,const char* text){ CHECK(!strcmp(text,"Borderless")); return str; };
    addChoice=[](void* c,void*,uint32_t index,GameString*){ CHECK(index==2); ++at<unsigned>(c,0x90); };
    ready=true;
    populate(tab,nullptr,nullptr,0,nullptr);
    populate(tab,nullptr,nullptr,0,nullptr);
    CHECK(at<unsigned>(choices,0x90)==3);
    at<void*>(view,page.tab)=tab;
    at<unsigned char>(view,page.shown)=1;
    changedOriginal=[](void* v,void* settings)->uint64_t{
        return mode(at<void*>(v,page.tab)) != *static_cast<int*>(settings);
    };
    applyOriginal=[](void* t,void*,void*,void* settings){ *static_cast<int*>(settings)=mode(t); };
    for(int saved=0;saved<3;++saved) {
        for(int next=0;next<3;++next) {
            enabled = saved==2;
            int native = saved==1;
            showOriginal=[](void*,void*,void*){};
            mode(tab)=native;
            show(tab,nullptr,nullptr);
            CHECK(mode(tab)==saved);
            mode(tab)=next;
            CHECK(changed(view,&native)==(next!=saved));
            CHECK(mode(tab)==next);
            apply(tab,nullptr,nullptr,&native);
            CHECK(native==(next==1) && enabled==(next==2) && mode(tab)==next);
        }
    }
    puts("Selector and nine Apply transitions passed");
}
