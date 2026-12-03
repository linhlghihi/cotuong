# Cờ Tướng 2D — Visual Studio

Project C++17 dùng SFML 3, giao diện truyền thống và chữ vàng.
Mở solution trực tiếp trong Visual Studio; không dùng CMake.

## Mở và chạy trên Windows

1. Cài Visual Studio với workload **Desktop development with C++**, gồm
   **MSVC v143 (VS 2022)** và **Windows 10/11 SDK**. Nếu dùng Visual Studio mới hơn,
   cài thêm thành phần v143 trong Visual Studio Installer để dùng cấu hình này.
2. Dùng bộ **SFML 3.1.0 — Visual C++ 17 (2022), 64-bit**:
   [tải SDK chính thức](https://www.sfml-dev.org/download/sfml/3.1.0/).
   Không chọn bản MinGW hoặc 32-bit.
3. Giải nén SFML. Project tìm theo thứ tự:
   - thuộc tính MSBuild `SFMLRoot` nếu được truyền khi build;
   - biến môi trường Windows `SFML_ROOT`;
   - `external/SFML-3.1.0/` nằm cạnh solution;
   - `E:\SFML-3.1.0` giống project cũ.
   Có thể đổi dòng mặc định `SFMLRoot` trong **VisualStudio.props**.
   Thư mục này phải chứa `include`, `lib`, `bin`.
4. Mở **GAME_CT.sln** bằng **Open a project or solution**.
5. Chọn **Debug | x64**. Nhấp phải **GAME_CT → Set as Startup Project**.
6. **Build → Build Solution**, rồi **F5** hoặc **Ctrl+F5**.

Bản chạy nằm trong `build/vs/x64/Debug/cotuong.exe`; bản Release nằm trong
`build/vs/x64/Release/cotuong.exe`. Build tự sao chép assets và đúng bốn DLL
SFML tương ứng Debug/Release vào cạnh executable.

Project liên kết SFML động: Debug dùng `sfml-*-d.lib` và `/MDd`, Release dùng
`sfml-*.lib` và `/MD`. Không thêm `SFML_STATIC`, không trộn thư viện `-s` vào cấu hình này.
Chi tiết theo [tài liệu SFML cho Visual Studio](https://www.sfml-dev.org/tutorials/3.0/getting-started/visual-studio/).

## Các project trong solution

- **GAME_CT**: game chính, gồm toàn bộ source trong `src/`.
- **CoreTests**: kiểm thử luật, AI và lưu/tải; không phụ thuộc SFML.
- **UITests**: kiểm thử giao diện, thao tác, replay, resize và fullscreen; cần desktop.

Build Solution biên dịch cả ba, nhưng chỉ project được chọn làm Startup Project
chạy khi nhấn F5. Để chạy UITests trong Visual Studio, đặt **Debugging → Command
Arguments** thành `"$(OutDir)assets"` (đã cấu hình sẵn trong UITests.vcxproj).

Trong **Developer PowerShell for Visual Studio**, có thể chạy không cần CMake:

```powershell
msbuild GAME_CT.sln /m /p:Configuration=Debug /p:Platform=x64
.\build\vs\x64\Debug\CoreTests.exe
.\build\vs\x64\Debug\tests\ui\UITests.exe "$PWD\build\vs\x64\Debug\tests\ui\assets"
```

Nếu SFML ở chỗ khác, thêm `/p:SFMLRoot="D:\Libraries\SFML-3.1.0"` vào lệnh build.
Để chia sẻ game, dùng **Release** và gửi `cotuong.exe`, bốn DLL SFML cùng thư mục
`assets` cạnh executable. Máy nhận cần Visual C++ Redistributable x64 phù hợp.

## Phạm vi kiểm tra

Các file project được kiểm tra XML, danh sách source/header, cấu hình Debug/Release
và đường dẫn sao chép tài nguyên. Phiên tạo solution chạy trên macOS, không có
MSBuild/MSVC nên chưa biên dịch hoặc chạy thử bản Windows tại đây.
Workflow GitHub Actions dùng MSBuild trên Windows, build cả ba project và chạy
CoreTests; UITests cần chạy trên máy có desktop. Workflow chưa được kích hoạt
trong phiên này. Bản SFML macOS có sẵn trong `build/sfml/` được giữ nguyên.

## Chơi game

- Click quân của bên tới lượt, sau đó click vị trí đích. Dấu chấm là nước đi hợp lệ; vòng cam là nước ăn quân.
- WASD di chuyển con trỏ; Enter chọn/đi; Esc bỏ chọn hoặc tạm dừng; Q xác nhận thoát; F11 fullscreen.
- Hai người cùng máy hoặc AI ba mức. Có thể cầm Đen để máy đi trước.
- Đồng hồ 5/10/15 phút hoặc không giới hạn. Animation chuyển quân không tính vào thời gian bên kế tiếp.
- Cờ chấp Xe/Mã/Pháo trái: bên được chọn mất quân tương ứng ở cột a hoặc b, theo hướng nhìn từ bên Đỏ. Đây là quy ước cố định của đồ án.
- Ba ô lưu; lưu giữ lịch sử, thời gian, cấu hình và kết quả. Dữ liệu trên Windows nằm trong `%LOCALAPPDATA%/CoTuong`, trên macOS trong `~/Library/Application Support/CoTuong`.
- Lùi nước phục hồi quân bị ăn và đồng hồ ngay trước nước đi. Với AI, lùi tới lượt người. Xem lại lịch sử nước đi tự tạm dừng đồng hồ.
- Cuộn chuột trong panel lịch sử nước đi để xem nước cũ. Chọn Tiếp tục để rời chế độ xem lại.
- Cài đặt cho phép chỉnh nhạc/SFX, số hạt, rung và ánh sáng shader (tĩnh). Nhạc được tổng hợp nguyên bản; hình ảnh truyền thống được lấy từ project cũ. Không còn tia sét, chớp sáng hay tiếng sấm, kể cả khi nạp cấu hình cũ.

## Luật và giới hạn có chủ ý

Có đủ bảy loại quân, luật cản Mã, mắt Tượng, cung, sông, ngòi Pháo, Tốt qua sông, hai Tướng đối mặt và cấm tự chiếu. Chiếu bí hoặc hết nước hợp lệ đều thua; không thực hiện nước ăn Tướng. Hết giờ và đầu hàng cũng kết thúc ván.

Lặp cùng thế cờ và lượt ba lần được xử hòa theo quy ước của đồ án; **chưa triển khai luật giải đấu về chiếu dai/đuổi dai**. Hai người có thể đồng thuận hòa. AI ưu tiên dễ giải thích, không phải engine thi đấu. Chưa có chơi mạng, tài khoản, redo hoặc trình sửa thế cờ.


## Cấu trúc

- `src/core`: luật và trạng thái ván cờ.
- `src/ai`: các chiến lược AI.
- `src/storage`: lưu/tải ván cờ.
- `src/ui`: giao diện, tài nguyên, âm thanh và lớp vẽ SFML.
- `src/app/main.cpp`: điểm vào của game.
- `tests`: kiểm thử logic và giao diện.
- `assets`: hình ảnh, font, âm thanh và shader.

`VisualStudio.props` dùng chung cấu hình C++17, UTF-8, thư mục output và SFML.
Các file `.vcxproj.filters` chỉ nhóm source thành thư mục trong Solution Explorer.
