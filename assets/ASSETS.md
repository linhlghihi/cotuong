# Tài nguyên Cờ Tướng

## Hình ảnh truyền thống

Ngày 2026-11-30, tích hợp nguyên bản 16 PNG do người dùng cung cấp từ project
`25310003_25310054_/assets/`. Các ảnh nằm trong `assets/textures/`, không cần
project cũ khi chạy hoặc đóng gói game. 

| Tệp | Mục đích | Kích thước |
|---|---|---|
| `textures/menu.png` | Nền rồng đỏ và tiêu đề CỜ TƯỚNG có sẵn trong ảnh | 1200×1080 |
| `textures/board.png` | Mặt bàn xanh ngọc, đường lưới và viền truyền thống | 1200×1080 |
| `textures/red_*.png` | 7 quân Đỏ: general, advisor, elephant, horse, chariot, cannon, soldier | 91×91 RGBA |
| `textures/black_*.png` | 7 quân Đen cùng tên loại | 91×91 RGBA |

`Resources` nạp trước cả 16 texture qua SFML `sf::Texture`, lọc bilinear và giải phóng
khi kết thúc. `PieceType::Rook` ánh xạ đến `*_chariot`. Quân cờ dùng trực tiếp
sprite có chữ sẵn, giữ tỷ lệ ảnh, không vẽ phôi gỗ hay chữ Hán đè lên.

Lưới trong ảnh có góc trên trái tại (226, 149), góc dưới phải tại (970, 1000).
`BoardView` ánh xạ hình chữ nhật này đến (410, 175)–(930, 760) với ô 65×65,
đồng thời cắt bớt phần nền đỏ bên ngoài để vừa hai bảng điều khiển. Tọa độ
logic, nhận chuột, hoạt ảnh và các dấu gợi ý vẫn dùng `BoardView::point`.

Các ảnh `wood.png`, `piece.png`, `piece-dark.png` cũ của Huyền Kỳ được giữ
trong tài nguyên để tương thích nhưng không còn dùng để vẽ giao diện mặc định.

## Font và giấy phép

- `NotoSans.ttf`: [Google Fonts / Noto Sans](https://github.com/google/fonts/tree/main/ofl/notosans), SIL Open Font License 1.1. Bản giấy phép trong `fonts/NotoSans-LICENSE.txt`.
- `NotoSerifCJK.otf`: [Noto CJK / Serif Simplified Chinese](https://github.com/notofonts/noto-cjk/tree/main/Serif), SIL Open Font License 1.1. Bản giấy phép trong `fonts/NotoSerifCJK-LICENSE.txt`.
- Font được phân phối nguyên bản, nạp riêng bảng glyph Việt/Hán cần dùng. Không phụ thuộc font cài trên máy người chơi.
- SFML 3 dùng zlib/png license; bản giấy phép trong `licenses/SFML-LICENSE.txt`.
- `licenses/raylib-LICENSE.txt` chỉ còn là bản lưu từ backend cũ, không còn liên kết raylib.

## Âm thanh nguyên bản

Tất cả WAV do `tools/generate_audio.py` tổng hợp, không lấy từ game hoặc thư viện sample thương mại. Python chỉ cần khi muốn tái tạo asset.

- 22050 Hz, PCM 16-bit, mono; SFML chuyển sang thiết bị âm thanh.
- `select`, `move`, `capture`: dao động tắt dần trộn nhiễu lọc để mô phỏng chạm và đặt quân.
- `thunder`: nhiễu thấp và dao động trầm, đuôi 1,3 giây.
- `menu`, `invalid`, `check`, `win`, `lose`: chuỗi nốt gảy dùng mô hình dây Karplus–Strong.
- `ambient`: vòng 24 giây, giai điệu đàn gảy, nền trầm và echo. Đuôi các nốt được trộn vòng để nối loop.
- Mỗi file chuẩn hóa peak dưới 0 dBFS; nhạc mặc định 25%, SFX 70%. Có thể tắt riêng trong Settings.

## Shader và hiệu ứng

`shaders/glow.fs` dùng GLSL 120 tương thích SFML, tạo quầng sáng tĩnh và tắt mặc định.
`ParticleEffect` vẫn giữ hạt nhỏ khi ăn quân; không có `LightningEffect`, `FlashEffect`
hay phát tiếng sấm. Cài đặt không còn công tắc sét/chớp. File WAV sấm cũ được giữ
trong tài nguyên nhưng không nạp hoặc phát. Rung và shader vẫn là tùy chọn riêng.
Cấu hình cũ vẫn được đọc; cờ chớp sáng cũ bị bỏ qua và ghi lại bằng 0.
