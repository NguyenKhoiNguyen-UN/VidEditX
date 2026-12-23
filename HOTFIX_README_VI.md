# VidUI 0.1.0 — UI Hotfix 1

1. Giải nén patch này tại thư mục repo (cùng cấp CMakeLists.txt).
2. Ghi đè bốn file source/test đúng đường dẫn.
3. Workflow .github/workflows/build.yml hiện tại không đổi: giữ Windows-only và SHA-256.
4. Commit và chạy Actions mới, tải bản portable từ Artifact mới, giải nén vào thư mục khác.
5. Test lại khi maximize ở 1366x768, click tab Media/Edit/Motion/Color/Audio/Deliver và chọn thumbnail.
6. Gửi ảnh mới nếu còn lỗi.

Đây là phiên bản hotfix của showcase framework. Không có VidCore, không thể
chỉnh sửa/xuất video thật; các tham số UI giả lập không phải tính năng editor.
