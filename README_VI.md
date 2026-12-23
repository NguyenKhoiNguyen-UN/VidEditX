# VidUI v0.1.0 — Hướng dẫn build

1. Giải nén source ZIP.
2. Mở thư mục VidUI. Tạo repo GitHub riêng; upload **nội dung bên trong**
   thư mục VidUI, kể cả thư mục ẩn .github (workflow nằm ở
   .github/workflows/build.yml). Cần chọn license trước khi công khai.
3. Commit lên main. Vào tab Actions và theo dõi job windows-x64.
4. Sau khi job xanh, tải artifact VidUI-0.1.0-Windows-x64. GitHub bọc
   artifact trong một ZIP; giải nén, sau đó giải nén ZIP Release bên trong.
5. Chạy VidUI-Demo.exe tại thư mục cùng VidUI.dll và assets/.
6. Có thể push tag v0.1.0 để xuất GitHub Release tự động.

Nếu muốn chạy smoke test renderer trên runner, vào Actions → Run workflow
và chọn windows_smoke. Khi test laptop thật, mở demo, chọn thumbnail, chọn
workspace, bấm Play/Stop, click timeline và dùng Tab/Enter. Demo dùng ảnh
tĩnh và playhead giả lập, **chưa phải phần mềm edit video**.

Source có 8 SVG thiết kế đã duyệt trong design/, AGENTS.md, tài liệu kiến
trúc, manifest phiên bản, CMake, test và benchmark. Không cần upload
thư mục build hay binary khác. Không cần cài thêm dependency runtime nếu
bản Release được build đúng; Windows 10/11 x64 và driver đồ họa vẫn cần có.

Lưu ý: build Windows chưa được xác nhận ở môi trường Linux hiện tại.
Xem docs/STATUS.md và docs/TEST_RESULTS.md để biết rõ giới hạn.
