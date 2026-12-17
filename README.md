# Cờ Tướng 2D

Trò chơi cờ tướng viết bằng C++17 và SFML 3. Có chế độ hai người cùng máy và chế độ đấu với máy ở ba mức độ khó.

## Chơi ngay trên Windows 10/11 x64

1. Nhận tệp `25310003_25310054.zip`.
2. Nhấp phải vào tệp ZIP, chọn **Extract All** và giải nén toàn bộ.
3. Mở `cotuong.exe` trong thư mục đã giải nén. Giữ các tệp DLL và thư mục `assets` cạnh `cotuong.exe`.

Bản ZIP đã kèm thư viện cần thiết để chạy game. Nếu bạn nhận mã nguồn có tệp `GAME_CT.sln`, làm theo phần dưới để tạo bản chạy.

## Build từ mã nguồn trên máy Windows

### Cài công cụ

1. Cài **Visual Studio 2022 Community**. Trong Visual Studio Installer, chọn **Desktop development with C++** và kiểm tra đã chọn **MSVC v143 — VS 2022 C++ x64/x86 build tools** cùng một bộ **Windows 10 SDK** hoặc **Windows 11 SDK**. [Tải Visual Studio 2022 từ Microsoft](https://learn.microsoft.com/en-us/visualstudio/releases/2022/release-history)
2. Tải **SFML 3.1.0** dành cho **Visual C++ 17 (2022), 64-bit**. [Tải SFML 3.1.0](https://www.sfml-dev.org/download/sfml/3.1.0/)
3. Giải nén toàn bộ mã nguồn. Tạo thư mục `external` cạnh `GAME_CT.sln` rồi giải nén thư mục `SFML-3.1.0` vào đó.

```text
GAME_CT/
├── GAME_CT.sln
├── assets/
├── src/
└── external/
    └── SFML-3.1.0/
        ├── bin/
        ├── include/
        └── lib/
```

Kiểm tra tệp `external/SFML-3.1.0/include/SFML/Graphics.hpp` để xác nhận đã giải nén đúng cấp thư mục.

### Mở và chạy bằng Visual Studio

1. Mở `GAME_CT.sln` và chọn cấu hình **Release | x64**.
2. Trong **Solution Explorer**, nhấp phải vào project **GAME_CT** và chọn **Set as Startup Project**.
3. Chọn **Build → Build Solution**, sau đó nhấn **Ctrl+F5** để chạy.

Bản chạy nằm tại `build\vs\x64\Release\cotuong.exe`. Quá trình build chép các DLL SFML và thư mục `assets` vào cùng thư mục.

### Build bằng PowerShell

Mở **Developer PowerShell for VS 2022** trong thư mục chứa `GAME_CT.sln` để build và chạy game.

```powershell
msbuild GAME_CT.sln /m /p:Configuration=Release /p:Platform=x64
.\build\vs\x64\Release\cotuong.exe
```

Nếu đã giải nén SFML ở thư mục khác, thêm `"/p:SFMLRoot=D:\Libraries\SFML-3.1.0"` vào lệnh `msbuild` và dùng đường dẫn trên máy của bạn.

## Tạo bản ZIP để gửi

Trên máy Windows đã build thành công cấu hình **Release | x64**, cài Python 3 rồi chạy lệnh dưới đây trong thư mục chứa `GAME_CT.sln`. [Tải Python cho Windows](https://www.python.org/downloads/windows/)

```powershell
python tools/package_windows.py
```

Sau khi đóng gói thành công, gửi trực tiếp tệp `out/25310003_25310054.zip`.

## Build từ mã nguồn trên macOS

Nếu chưa có công cụ biên dịch của Apple, chạy `xcode-select --install` rồi hoàn tất cài đặt. Cài Homebrew nếu máy chưa có. [Cài Homebrew](https://brew.sh/)

Trong Terminal, chuyển đến thư mục chứa `GAME_CT.sln` để cài SFML, build và chạy game. [SFML trên Homebrew](https://formulae.brew.sh/formula/sfml)

```bash
brew install sfml
bash tools/build_macos.sh && ./build/sfml/cotuong
```

## Chạy kiểm thử

Trên Windows, sau khi build **Release | x64**, chạy hai lệnh sau trong thư mục chứa `GAME_CT.sln`. `UITests` mở cửa sổ game để chạy kiểm thử giao diện.

```powershell
.\build\vs\x64\Release\CoreTests.exe
.\build\vs\x64\Release\tests\ui\UITests.exe "$PWD\build\vs\x64\Release\tests\ui\assets"
```

Trên macOS, chạy `bash tools/build_macos.sh --test` để build và chạy cả hai bộ kiểm thử.

## Điều khiển và lưu ván

- Dùng chuột để chọn quân và ô đích. Bạn cũng có thể dùng **WASD** để di chuyển con trỏ và **Enter** để chọn quân hoặc đi.
- Nhấn **Esc** để bỏ chọn, tạm dừng hoặc quay về tùy màn hình. Nhấn **F11** để bật hoặc tắt toàn màn hình và **Q** để mở hộp thoại thoát.
- Chọn **Lưu ván cờ**, nhập tên rồi chọn một trong 12 ô lưu. Trong **Tải ván cờ**, chọn ván theo tên để mở lại cùng lịch sử và đồng hồ.
- Ván lưu và cài đặt nằm trong `%LOCALAPPDATA%\CoTuong` trên Windows và `~/Library/Application Support/CoTuong` trên macOS.
